/* RealOS Marvell Wi-Fi driver core. PROBE ONLY.
   This matches Marvell Wi-Fi PCI functions (vendor 0x11AB, class 0x0280),
   enables memory space and bus mastering, maps BAR0, and reads the revision
   ID and one MMIO register. Device IDs are common Marvell PCI Wi-Fi IDs
   (from Linux mwifiex). It does NOT load firmware, boot the radio, scan,
   associate, or connect. RealOS has no Marvell firmware files and no
   802.11/WPA2 stack yet.
   This code has NOT been tested on a real Marvell Wi-Fi card. */
#include "os.h"

#define MV_REG0 0x0000

struct MvModel { u16 dev; const char *name; const char *fw; };
static const struct MvModel mv_models[] = {
    { 0x2B40, "Marvell 88W8997", "mrvl/pcie8997_wlan firmware (model-specific)" },
    { 0x2B38, "Marvell 88W8897", "mrvl/pcie8897_uapsta.bin" },
    { 0x8766, "Marvell 88W8766", "mrvl/pcie8766_uapsta.bin" }
};

static int mv_present, mv_ok;
static u16 mv_dev, mv_subven, mv_subdev;
static u8 mv_devno, mv_fn, mv_rev;
static u32 mv_bar, mv_reg, mv_cmd;
static const char *mv_name = "Marvell Wi-Fi card";
static const char *mv_fw = "model-specific Marvell Wi-Fi firmware";
static const char *mv_err;

static inline void mv_outl(u16 port, u32 v) { __asm__ volatile("outl %0, %1" : : "a"(v), "Nd"(port)); }
static inline u32 mv_inl(u16 port) { u32 v; __asm__ volatile("inl %1, %0" : "=a"(v) : "Nd"(port)); return v; }
static u32 mv_cfg_r(u8 dev, u8 fn, u8 off) {
    mv_outl(0xCF8, 0x80000000u | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC));
    return mv_inl(0xCFC);
}
static void mv_cfg_w(u8 dev, u8 fn, u8 off, u32 v) {
    mv_outl(0xCF8, 0x80000000u | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC));
    mv_outl(0xCFC, v);
}
static u32 mv_mmio_r(u32 reg) { return *(volatile u32 *)(mv_bar + reg); }

void marvell_wifi_probe(void) {
    int dev, fn;
    mv_present = 0; mv_ok = 0; mv_err = 0; mv_bar = 0; mv_reg = 0; mv_rev = 0;
    mv_name = "Marvell Wi-Fi card";
    mv_fw = "model-specific Marvell Wi-Fi firmware";
    for (dev = 0; dev < 32; dev++) {
        for (fn = 0; fn < 8; fn++) {
            u32 id = mv_cfg_r((u8)dev, (u8)fn, 0x00);
            u32 cls, bar0, bar1;
            u16 ven, did;
            int i;
            if (id == 0xFFFFFFFFu) continue;
            ven = (u16)(id & 0xFFFF); did = (u16)(id >> 16);
            cls = mv_cfg_r((u8)dev, (u8)fn, 0x08);
            if (ven != 0x11AB || ((cls >> 24) & 0xFF) != 0x02 || ((cls >> 16) & 0xFF) != 0x80) continue;
            mv_present = 1;
            mv_dev = did; mv_devno = (u8)dev; mv_fn = (u8)fn;
            mv_rev = (u8)(cls & 0xFF);
            mv_subven = (u16)(mv_cfg_r((u8)dev, (u8)fn, 0x2C) & 0xFFFF);
            mv_subdev = (u16)(mv_cfg_r((u8)dev, (u8)fn, 0x2C) >> 16);
            for (i = 0; i < (int)(sizeof(mv_models) / sizeof(mv_models[0])); i++) {
                if (mv_models[i].dev == did) {
                    mv_name = mv_models[i].name;
                    mv_fw = mv_models[i].fw;
                    break;
                }
            }
            mv_cmd = mv_cfg_r((u8)dev, (u8)fn, 0x04);
            mv_cfg_w((u8)dev, (u8)fn, 0x04, mv_cmd | 0x6u); /* memory space + bus master */
            bar0 = mv_cfg_r((u8)dev, (u8)fn, 0x10);
            bar1 = mv_cfg_r((u8)dev, (u8)fn, 0x14);
            if (bar0 & 1u) { mv_err = "BAR0 is I/O space"; return; }
            if ((bar0 & 6u) == 4u && bar1 != 0) { mv_err = "64-bit BAR above 4 GB"; return; }
            mv_bar = bar0 & ~0xFu;
            if (!mv_bar) { mv_err = "BAR0 is not assigned"; return; }
            mv_reg = mv_mmio_r(MV_REG0);
            if (mv_reg == 0xFFFFFFFFu) { mv_err = "MMIO read failed"; return; }
            mv_ok = 1;
            wifi_fw_stage_rel(mv_fw);
            return;
        }
    }
}

int marvell_wifi_present(void) { return mv_present; }
int marvell_wifi_probe_ok(void) { return mv_ok; }
const char *marvell_wifi_name(void) { return mv_name; }
const char *marvell_wifi_firmware_name(void) { return mv_fw; }
const char *marvell_wifi_status(void) {
    if (!mv_present) return "no Marvell Wi-Fi card found";
    if (!mv_ok) return mv_err ? mv_err : "probe failed";
    return "probe only: firmware not loaded, no scan, no connection";
}
const char *marvell_wifi_hw_line(void) {
    static char b[180];
    if (!mv_present) return "none";
    if (!mv_ok)
        ksnprintf(b, sizeof(b), "%s [11ab:%x] PCI 0:%u.%u, probe failed: %s",
                  mv_name, (u32)mv_dev, (u32)mv_devno, (u32)mv_fn, mv_err ? mv_err : "unknown");
    else
        ksnprintf(b, sizeof(b), "%s [11ab:%x] PCI 0:%u.%u, BAR0 0x%x, rev 0x%x, reg0 0x%x, sub %x:%x",
                  mv_name, (u32)mv_dev, (u32)mv_devno, (u32)mv_fn, mv_bar, (u32)mv_rev, mv_reg,
                  (u32)mv_subven, (u32)mv_subdev);
    return b;
}
