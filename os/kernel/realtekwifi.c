/* RealOS Realtek Wi-Fi driver core. PROBE ONLY.
   This matches Realtek Wi-Fi PCI functions (vendor 0x10EC, class 0x0280),
   enables memory space and bus mastering, maps BAR0, and reads the hardware
   revision and one MMIO register (values from Linux rtlwifi/rtw88/rtw89).
   It does NOT load firmware, boot the radio, scan, associate, or connect.
   RealOS has no Realtek firmware files and no 802.11/WPA2 stack yet.
   USB Realtek Wi-Fi cards (for example RTL8822BU) are not PCI and are not
   handled here.
   This code has NOT been tested on a real Realtek Wi-Fi card. */
#include "os.h"

#define RT_SYS_CFG 0x0F0

struct RwModel { u16 dev; const char *name; const char *fw; };
static const struct RwModel rw_models[] = {
    { 0xC822, "Realtek RTL8822CE", "rtw88/rtw8822c_fw.bin" },
    { 0xC821, "Realtek RTL8821CE", "rtw88/rtw8821c_fw.bin" },
    { 0xB852, "Realtek RTL8852BE", "rtw89/rtw8852b_fw.bin" },
    { 0x8852, "Realtek RTL8852AE", "rtw89/rtw8852a_fw.bin" },
    { 0x8812, "Realtek RTL8812AE", "rtlwifi/rtl8812aefw.bin" },
    { 0x8821, "Realtek RTL8821AE", "rtlwifi/rtl8821aefw.bin" },
    { 0xB723, "Realtek RTL8723BE", "rtlwifi/rtl8723befw_36.bin" },
    { 0x8723, "Realtek RTL8723AE", "rtlwifi/rtl8723fw.bin" },
    { 0x818B, "Realtek RTL8192EE", "rtlwifi/rtl8192eefw.bin" },
    { 0x8179, "Realtek RTL8188EE", "rtlwifi/rtl8188efw.bin" },
    { 0x8178, "Realtek RTL8192CE", "rtlwifi/rtl8192cfw.bin" },
    { 0x8176, "Realtek RTL8188CE", "rtlwifi/rtl8192cfwU.bin" },
    { 0x8174, "Realtek RTL8192SE", "rtlwifi/rtl8192sefw.bin" },
    { 0x8173, "Realtek RTL8192SE", "rtlwifi/rtl8192sefw.bin" },
    { 0x8172, "Realtek RTL8192SE", "rtlwifi/rtl8192sefw.bin" },
    { 0x8171, "Realtek RTL8192SE", "rtlwifi/rtl8192sefw.bin" }
};

static int rw_present, rw_ok;
static u16 rw_dev, rw_subven, rw_subdev;
static u8 rw_devno, rw_fn, rw_rev;
static u32 rw_bar, rw_reg, rw_cmd;
static const char *rw_name = "Realtek Wi-Fi card";
static const char *rw_fw = "model-specific Realtek Wi-Fi firmware";
static const char *rw_err;

static inline void rw_outl(u16 port, u32 v) { __asm__ volatile("outl %0, %1" : : "a"(v), "Nd"(port)); }
static inline u32 rw_inl(u16 port) { u32 v; __asm__ volatile("inl %1, %0" : "=a"(v) : "Nd"(port)); return v; }
static u32 rw_cfg_r(u8 dev, u8 fn, u8 off) {
    rw_outl(0xCF8, 0x80000000u | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC));
    return rw_inl(0xCFC);
}
static void rw_cfg_w(u8 dev, u8 fn, u8 off, u32 v) {
    rw_outl(0xCF8, 0x80000000u | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC));
    rw_outl(0xCFC, v);
}
static u32 rw_mmio_r(u32 reg) { return *(volatile u32 *)(rw_bar + reg); }

void realtek_wifi_probe(void) {
    int dev, fn;
    rw_present = 0; rw_ok = 0; rw_err = 0; rw_bar = 0; rw_reg = 0; rw_rev = 0;
    rw_name = "Realtek Wi-Fi card";
    rw_fw = "model-specific Realtek Wi-Fi firmware";
    for (dev = 0; dev < 32; dev++) {
        for (fn = 0; fn < 8; fn++) {
            u32 id = rw_cfg_r((u8)dev, (u8)fn, 0x00);
            u32 cls, bar0, bar1;
            u16 ven, did;
            int i;
            if (id == 0xFFFFFFFFu) continue;
            ven = (u16)(id & 0xFFFF); did = (u16)(id >> 16);
            cls = rw_cfg_r((u8)dev, (u8)fn, 0x08);
            if (ven != 0x10EC || ((cls >> 24) & 0xFF) != 0x02 || ((cls >> 16) & 0xFF) != 0x80) continue;
            rw_present = 1;
            rw_dev = did; rw_devno = (u8)dev; rw_fn = (u8)fn;
            rw_rev = (u8)(cls & 0xFF);
            rw_subven = (u16)(rw_cfg_r((u8)dev, (u8)fn, 0x2C) & 0xFFFF);
            rw_subdev = (u16)(rw_cfg_r((u8)dev, (u8)fn, 0x2C) >> 16);
            for (i = 0; i < (int)(sizeof(rw_models) / sizeof(rw_models[0])); i++) {
                if (rw_models[i].dev == did) {
                    rw_name = rw_models[i].name;
                    rw_fw = rw_models[i].fw;
                    break;
                }
            }
            rw_cmd = rw_cfg_r((u8)dev, (u8)fn, 0x04);
            rw_cfg_w((u8)dev, (u8)fn, 0x04, rw_cmd | 0x6u); /* memory space + bus master */
            bar0 = rw_cfg_r((u8)dev, (u8)fn, 0x10);
            bar1 = rw_cfg_r((u8)dev, (u8)fn, 0x14);
            if (bar0 & 1u) { rw_err = "BAR0 is I/O space"; return; }
            if ((bar0 & 6u) == 4u && bar1 != 0) { rw_err = "64-bit BAR above 4 GB"; return; }
            rw_bar = bar0 & ~0xFu;
            if (!rw_bar) { rw_err = "BAR0 is not assigned"; return; }
            rw_reg = rw_mmio_r(RT_SYS_CFG);
            if (rw_reg == 0xFFFFFFFFu) { rw_err = "MMIO read failed"; return; }
            rw_ok = 1;
            wifi_fw_stage_rel(rw_fw);
            return;
        }
    }
}

int realtek_wifi_present(void) { return rw_present; }
int realtek_wifi_probe_ok(void) { return rw_ok; }
const char *realtek_wifi_name(void) { return rw_name; }
const char *realtek_wifi_firmware_name(void) { return rw_fw; }
const char *realtek_wifi_status(void) {
    if (!rw_present) return "no Realtek Wi-Fi card found";
    if (!rw_ok) return rw_err ? rw_err : "probe failed";
    return "probe only: no firmware upload, no scan, no connection";
}
const char *realtek_wifi_hw_line(void) {
    static char b[180];
    if (!rw_present) return "none";
    if (!rw_ok)
        ksnprintf(b, sizeof(b), "%s [10ec:%x] PCI 0:%u.%u, probe failed: %s",
                  rw_name, (u32)rw_dev, (u32)rw_devno, (u32)rw_fn, rw_err ? rw_err : "unknown");
    else
        ksnprintf(b, sizeof(b), "%s [10ec:%x] PCI 0:%u.%u, BAR0 0x%x, rev 0x%x, SYS_CFG 0x%x, sub %x:%x",
                  rw_name, (u32)rw_dev, (u32)rw_devno, (u32)rw_fn, rw_bar, (u32)rw_rev, rw_reg,
                  (u32)rw_subven, (u32)rw_subdev);
    return b;
}
