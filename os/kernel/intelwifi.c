/* RealOS Intel Wi-Fi driver core. PROBE ONLY.
   This matches Intel Wi-Fi PCI functions (vendor 0x8086, class 0x0280), enables
   memory space and bus mastering, maps BAR0, and reads the hardware revision
   and RF ID registers (offsets from OpenBSD iwx / Linux iwlwifi).
   It does NOT load firmware, boot the radio, scan, associate, or connect.
   RealOS has no Intel firmware files and no 802.11/WPA2 stack yet.
   This code has NOT been tested on a real Intel Wi-Fi card. */
#include "os.h"

#define CSR_HW_REV   0x028
#define CSR_HW_RF_ID 0x09C

struct IwModel { u16 dev; const char *name; const char *fw; };
static const struct IwModel iw_models[] = {
    { 0x2723, "Intel Wi-Fi 6 AX200", "iwlwifi-cc-a0-77.ucode" },
    { 0x2725, "Intel Wi-Fi 6E AX210", "iwlwifi-ty-a0-gf-a0-*.ucode" },
    { 0x2729, "Intel Wi-Fi 7 Ma series", "model-specific iwlwifi .ucode" },
    { 0x7E40, "Intel Wi-Fi 7 Ma series", "model-specific iwlwifi .ucode" },
    { 0x272B, "Intel Wi-Fi 7 BE200", "model-specific iwlwifi .ucode" },
    { 0xA840, "Intel Wi-Fi 7 BE201", "model-specific iwlwifi .ucode" },
    { 0x7740, "Intel Wi-Fi 7 BE201", "model-specific iwlwifi .ucode" },
    { 0x4D40, "Intel Wi-Fi 7 BE201", "model-specific iwlwifi .ucode" },
    { 0x02F0, "Intel Wi-Fi 6 AX201", "iwlwifi-Qu*-77.ucode" },
    { 0x06F0, "Intel Wi-Fi 6 AX201", "iwlwifi-Qu*-77.ucode" },
    { 0x34F0, "Intel Wi-Fi 6 AX201", "iwlwifi-Qu*-77.ucode" },
    { 0x3DF0, "Intel Wi-Fi 6 AX201", "iwlwifi-Qu*-77.ucode" },
    { 0x4DF0, "Intel Wi-Fi 6 AX201", "iwlwifi-Qu*-77.ucode" },
    { 0x43F0, "Intel Wi-Fi 6 AX201", "iwlwifi-Qu*-77.ucode" },
    { 0xA0F0, "Intel Wi-Fi 6 AX201", "iwlwifi-Qu*-77.ucode" },
    { 0x51F0, "Intel Wi-Fi 6E AX211", "iwlwifi-so-a0-gf-a0-*.ucode" },
    { 0x51F1, "Intel Wi-Fi 6E AX211", "iwlwifi-so-a0-gf-a0-*.ucode" },
    { 0x54F0, "Intel Wi-Fi 6E AX211", "iwlwifi-so-a0-gf-a0-*.ucode" },
    { 0x7A70, "Intel Wi-Fi 6E AX211", "iwlwifi-so-a0-gf-a0-*.ucode" },
    { 0x7AF0, "Intel Wi-Fi 6E AX211", "iwlwifi-so-a0-gf-a0-*.ucode" },
    { 0x7F70, "Intel Wi-Fi 6E AX211", "iwlwifi-so-a0-gf-a0-*.ucode" },
    { 0x2526, "Intel Wireless-AC 9000 series", "iwlwifi-9000-*.ucode" },
    { 0x271B, "Intel Wireless-AC 9000 series", "iwlwifi-9000-*.ucode" },
    { 0x271C, "Intel Wireless-AC 9000 series", "iwlwifi-9000-*.ucode" },
    { 0x30DC, "Intel Wireless-AC 9560", "iwlwifi-9000-*.ucode" },
    { 0x31DC, "Intel Wireless-AC 9560", "iwlwifi-9000-*.ucode" },
    { 0x9DF0, "Intel Wireless-AC 9560", "iwlwifi-9000-*.ucode" },
    { 0xA370, "Intel Wireless-AC 9560", "iwlwifi-9000-*.ucode" },
    { 0x24F3, "Intel Wireless 8260 series", "iwlwifi-8000-*.ucode" },
    { 0x24FD, "Intel Wireless 8265 series", "iwlwifi-8000-*.ucode" },
    { 0x08B1, "Intel Wireless 7260", "iwlwifi-7260-*.ucode" },
    { 0x08B2, "Intel Wireless 7260", "iwlwifi-7260-*.ucode" },
    { 0x095A, "Intel Wireless 7265", "iwlwifi-7265-*.ucode" },
    { 0x095B, "Intel Wireless 7265", "iwlwifi-7265-*.ucode" },
    { 0x3165, "Intel Wireless 3165", "iwlwifi-7265D-*.ucode" },
    { 0x3166, "Intel Wireless 3165", "iwlwifi-7265D-*.ucode" },
    { 0x08B3, "Intel Wireless 3160", "iwlwifi-3160-*.ucode" },
    { 0x08B4, "Intel Wireless 3160", "iwlwifi-3160-*.ucode" },
    { 0x4232, "Intel Wireless 5000 series", "iwlwifi-5000-*.ucode" },
    { 0x4235, "Intel Wireless 5000 series", "iwlwifi-5000-*.ucode" },
    { 0x4236, "Intel Wireless 5000 series", "iwlwifi-5000-*.ucode" },
    { 0x4237, "Intel Wireless 5000 series", "iwlwifi-5000-*.ucode" },
    { 0x422B, "Intel Wireless 6000 series", "iwlwifi-6000-*.ucode" },
    { 0x422C, "Intel Wireless 6000 series", "iwlwifi-6000-*.ucode" },
    { 0x4238, "Intel Wireless 6000 series", "iwlwifi-6000-*.ucode" },
    { 0x4239, "Intel Wireless 6000 series", "iwlwifi-6000-*.ucode" },
    { 0x0082, "Intel Wireless 6005/1000 series", "iwlwifi-6000g2*-*.ucode" },
    { 0x0085, "Intel Wireless 6005/1000 series", "iwlwifi-6000g2*-*.ucode" },
    { 0x0087, "Intel Wireless 6050 series", "iwlwifi-6050-*.ucode" },
    { 0x0090, "Intel Wireless 6030 series", "iwlwifi-6000g2*-*.ucode" },
    { 0x0091, "Intel Wireless 6030 series", "iwlwifi-6000g2*-*.ucode" },
    { 0x4229, "Intel Wireless WiFi Link 4965AGN", "iwlwifi-4965-2.ucode" },
    { 0x4230, "Intel Wireless WiFi Link 4965AGN", "iwlwifi-4965-2.ucode" },
    { 0x4222, "Intel PRO/Wireless 3945ABG", "iwlwifi-3945-2.ucode" },
    { 0x4227, "Intel PRO/Wireless 3945ABG", "iwlwifi-3945-2.ucode" },
    { 0x4220, "Intel PRO/Wireless 2200BG", "ipw2200 firmware" },
    { 0x4221, "Intel PRO/Wireless 2200BG", "ipw2200 firmware" },
    { 0x1043, "Intel PRO/Wireless 2100", "ipw2100 firmware" }
};

static int iw_present, iw_ok;
static u16 iw_ven, iw_dev, iw_subven, iw_subdev;
static u8 iw_devno, iw_fn;
static u32 iw_bar, iw_rev, iw_rf, iw_cmd;
static const char *iw_name = "Intel Wi-Fi card";
static const char *iw_fw = "model-specific Intel Wi-Fi firmware";
static const char *iw_err;

static inline void iw_outl(u16 port, u32 v) { __asm__ volatile("outl %0, %1" : : "a"(v), "Nd"(port)); }
static inline u32 iw_inl(u16 port) { u32 v; __asm__ volatile("inl %1, %0" : "=a"(v) : "Nd"(port)); return v; }
static u32 iw_cfg_r(u8 dev, u8 fn, u8 off) {
    iw_outl(0xCF8, 0x80000000u | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC));
    return iw_inl(0xCFC);
}
static void iw_cfg_w(u8 dev, u8 fn, u8 off, u32 v) {
    iw_outl(0xCF8, 0x80000000u | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC));
    iw_outl(0xCFC, v);
}
static u32 iw_mmio_r(u32 reg) { return *(volatile u32 *)(iw_bar + reg); }

void intel_wifi_probe(void) {
    int dev, fn;
    iw_present = 0; iw_ok = 0; iw_err = 0; iw_bar = 0; iw_rev = 0; iw_rf = 0;
    iw_name = "Intel Wi-Fi card";
    iw_fw = "model-specific Intel Wi-Fi firmware";
    for (dev = 0; dev < 32; dev++) {
        for (fn = 0; fn < 8; fn++) {
            u32 id = iw_cfg_r((u8)dev, (u8)fn, 0x00);
            u32 cls, bar0, bar1;
            u16 ven, did;
            int i;
            if (id == 0xFFFFFFFFu) continue;
            ven = (u16)(id & 0xFFFF); did = (u16)(id >> 16);
            cls = iw_cfg_r((u8)dev, (u8)fn, 0x08);
            if (ven != 0x8086 || ((cls >> 24) & 0xFF) != 0x02 || ((cls >> 16) & 0xFF) != 0x80) continue;
            iw_present = 1;
            iw_ven = ven; iw_dev = did; iw_devno = (u8)dev; iw_fn = (u8)fn;
            iw_subven = (u16)(iw_cfg_r((u8)dev, (u8)fn, 0x2C) & 0xFFFF);
            iw_subdev = (u16)(iw_cfg_r((u8)dev, (u8)fn, 0x2C) >> 16);
            for (i = 0; i < (int)(sizeof(iw_models) / sizeof(iw_models[0])); i++) {
                if (iw_models[i].dev == did) {
                    iw_name = iw_models[i].name;
                    iw_fw = iw_models[i].fw;
                    break;
                }
            }
            iw_cmd = iw_cfg_r((u8)dev, (u8)fn, 0x04);
            iw_cfg_w((u8)dev, (u8)fn, 0x04, iw_cmd | 0x6u); /* memory space + bus master */
            bar0 = iw_cfg_r((u8)dev, (u8)fn, 0x10);
            bar1 = iw_cfg_r((u8)dev, (u8)fn, 0x14);
            if (bar0 & 1u) { iw_err = "BAR0 is I/O space"; return; }
            if ((bar0 & 6u) == 4u && bar1 != 0) { iw_err = "64-bit BAR above 4 GB"; return; }
            iw_bar = bar0 & ~0xFu;
            if (!iw_bar) { iw_err = "BAR0 is not assigned"; return; }
            iw_rev = iw_mmio_r(CSR_HW_REV);
            iw_rf = iw_mmio_r(CSR_HW_RF_ID);
            if (iw_rev == 0xFFFFFFFFu) { iw_err = "MMIO read failed"; return; }
            iw_ok = 1;
            wifi_fw_stage_rel(iw_fw);
            return;
        }
    }
}

int intel_wifi_present(void) { return iw_present; }
int intel_wifi_probe_ok(void) { return iw_ok; }
const char *intel_wifi_name(void) { return iw_name; }
const char *intel_wifi_firmware_name(void) { return iw_fw; }
const char *intel_wifi_status(void) {
    if (!iw_present) return "no Intel Wi-Fi card found";
    if (!iw_ok) return iw_err ? iw_err : "probe failed";
    return "probe only: firmware not loaded, no scan, no connection";
}
const char *intel_wifi_hw_line(void) {
    static char b[180];
    if (!iw_present) return "none";
    if (!iw_ok)
        ksnprintf(b, sizeof(b), "%s [8086:%x] PCI 0:%u.%u, probe failed: %s",
                  iw_name, (u32)iw_dev, (u32)iw_devno, (u32)iw_fn, iw_err ? iw_err : "unknown");
    else
        ksnprintf(b, sizeof(b), "%s [8086:%x] PCI 0:%u.%u, BAR0 0x%x, HW_REV 0x%x, RF_ID 0x%x, sub %x:%x",
                  iw_name, (u32)iw_dev, (u32)iw_devno, (u32)iw_fn, iw_bar, iw_rev, iw_rf,
                  (u32)iw_subven, (u32)iw_subdev);
    return b;
}
