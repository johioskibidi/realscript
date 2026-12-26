/* RealOS MediaTek Wi-Fi driver core. PROBE ONLY.
   This matches MediaTek Wi-Fi PCI functions (vendor 0x14C3, class 0x0280),
   enables memory space and bus mastering, maps BAR0, and reads the revision
   ID and one MMIO register (values from Linux mt76 driver family).
   It does NOT load firmware, boot the radio, scan, associate, or connect.
   RealOS has no MediaTek firmware files and no 802.11/WPA2 stack yet.
   This code has NOT been tested on a real MediaTek Wi-Fi card. */
#include "os.h"

#define MT_MISC 0x0000

struct MtModel { u16 dev; const char *name; const char *fw; };
static const struct MtModel mt_models[] = {
    { 0x7925, "MediaTek MT7925E", "mediatek/mt7925_*.bin" },
    { 0x0616, "MediaTek MT7922E", "mediatek/mt7922_*.bin" },
    { 0x7961, "MediaTek MT7921E", "mediatek/mt7921_*.bin" },
    { 0x0608, "MediaTek MT7920", "mediatek/mt7921_*.bin" },
    { 0x7906, "MediaTek MT7916", "mediatek/mt7916_*.bin" },
    { 0x7915, "MediaTek MT7915E", "mediatek/mt7915_*.bin" },
    { 0x7663, "MediaTek MT7663E", "mediatek/mt7663e.bin" },
    { 0x7615, "MediaTek MT7615E", "mediatek/mt7615e.bin" },
    { 0x7603, "MediaTek MT7603E", "mediatek/mt7603e.bin" },
    { 0x7662, "MediaTek MT7662E", "mediatek/mt7662e.bin" },
    { 0x7612, "MediaTek MT7612E", "mediatek/mt7612e.bin" },
    { 0x7650, "MediaTek MT7650E", "mediatek/mt7650e.bin" },
    { 0x7630, "MediaTek MT7630E", "mediatek/mt7630e.bin" },
    { 0x7610, "MediaTek MT7610E", "mediatek/mt7610e.bin" }
};

static int mt_present, mt_ok;
static u16 mt_dev, mt_subven, mt_subdev;
static u8 mt_devno, mt_fn, mt_rev;
static u32 mt_bar, mt_reg, mt_cmd;
static const char *mt_name = "MediaTek Wi-Fi card";
static const char *mt_fw = "model-specific MediaTek Wi-Fi firmware";
static const char *mt_err;

static inline void mt_outl(u16 port, u32 v) { __asm__ volatile("outl %0, %1" : : "a"(v), "Nd"(port)); }
static inline u32 mt_inl(u16 port) { u32 v; __asm__ volatile("inl %1, %0" : "=a"(v) : "Nd"(port)); return v; }
static u32 mt_cfg_r(u8 dev, u8 fn, u8 off) {
    mt_outl(0xCF8, 0x80000000u | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC));
    return mt_inl(0xCFC);
}
static void mt_cfg_w(u8 dev, u8 fn, u8 off, u32 v) {
    mt_outl(0xCF8, 0x80000000u | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC));
    mt_outl(0xCFC, v);
}
static u32 mt_mmio_r(u32 reg) { return *(volatile u32 *)(mt_bar + reg); }

void mediatek_wifi_probe(void) {
    int dev, fn;
    mt_present = 0; mt_ok = 0; mt_err = 0; mt_bar = 0; mt_reg = 0; mt_rev = 0;
    mt_name = "MediaTek Wi-Fi card";
    mt_fw = "model-specific MediaTek Wi-Fi firmware";
    for (dev = 0; dev < 32; dev++) {
        for (fn = 0; fn < 8; fn++) {
            u32 id = mt_cfg_r((u8)dev, (u8)fn, 0x00);
            u32 cls, bar0, bar1;
            u16 ven, did;
            int i;
            if (id == 0xFFFFFFFFu) continue;
            ven = (u16)(id & 0xFFFF); did = (u16)(id >> 16);
            cls = mt_cfg_r((u8)dev, (u8)fn, 0x08);
            if (ven != 0x14C3 || ((cls >> 24) & 0xFF) != 0x02 || ((cls >> 16) & 0xFF) != 0x80) continue;
            mt_present = 1;
            mt_dev = did; mt_devno = (u8)dev; mt_fn = (u8)fn;
            mt_rev = (u8)(cls & 0xFF);
            mt_subven = (u16)(mt_cfg_r((u8)dev, (u8)fn, 0x2C) & 0xFFFF);
            mt_subdev = (u16)(mt_cfg_r((u8)dev, (u8)fn, 0x2C) >> 16);
            for (i = 0; i < (int)(sizeof(mt_models) / sizeof(mt_models[0])); i++) {
                if (mt_models[i].dev == did) {
                    mt_name = mt_models[i].name;
                    mt_fw = mt_models[i].fw;
                    break;
                }
            }
            mt_cmd = mt_cfg_r((u8)dev, (u8)fn, 0x04);
            mt_cfg_w((u8)dev, (u8)fn, 0x04, mt_cmd | 0x6u); /* memory space + bus master */
            bar0 = mt_cfg_r((u8)dev, (u8)fn, 0x10);
            bar1 = mt_cfg_r((u8)dev, (u8)fn, 0x14);
            if (bar0 & 1u) { mt_err = "BAR0 is I/O space"; return; }
            if ((bar0 & 6u) == 4u && bar1 != 0) { mt_err = "64-bit BAR above 4 GB"; return; }
            mt_bar = bar0 & ~0xFu;
            if (!mt_bar) { mt_err = "BAR0 is not assigned"; return; }
            mt_reg = mt_mmio_r(MT_MISC);
            if (mt_reg == 0xFFFFFFFFu) { mt_err = "MMIO read failed"; return; }
            mt_ok = 1;
            wifi_fw_stage_rel(mt_fw);
            return;
        }
    }
}

int mediatek_wifi_present(void) { return mt_present; }
int mediatek_wifi_probe_ok(void) { return mt_ok; }
const char *mediatek_wifi_name(void) { return mt_name; }
const char *mediatek_wifi_firmware_name(void) { return mt_fw; }
const char *mediatek_wifi_status(void) {
    if (!mt_present) return "no MediaTek Wi-Fi card found";
    if (!mt_ok) return mt_err ? mt_err : "probe failed";
    return "probe only: firmware not loaded, no scan, no connection";
}
const char *mediatek_wifi_hw_line(void) {
    static char b[180];
    if (!mt_present) return "none";
    if (!mt_ok)
        ksnprintf(b, sizeof(b), "%s [14c3:%x] PCI 0:%u.%u, probe failed: %s",
                  mt_name, (u32)mt_dev, (u32)mt_devno, (u32)mt_fn, mt_err ? mt_err : "unknown");
    else
        ksnprintf(b, sizeof(b), "%s [14c3:%x] PCI 0:%u.%u, BAR0 0x%x, rev 0x%x, reg0 0x%x, sub %x:%x",
                  mt_name, (u32)mt_dev, (u32)mt_devno, (u32)mt_fn, mt_bar, (u32)mt_rev, mt_reg,
                  (u32)mt_subven, (u32)mt_subdev);
    return b;
}
