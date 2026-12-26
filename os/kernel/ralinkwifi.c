/* RealOS Ralink Wi-Fi driver core. PROBE ONLY.
   This matches Ralink Wi-Fi PCI functions (vendor 0x1814, class 0x0280),
   enables memory space and bus mastering, maps BAR0, and reads the revision
   ID and one MMIO register. Device IDs are common Ralink PCI Wi-Fi IDs
   (from Linux rt2x00). It does NOT load firmware, boot the radio, scan,
   associate, or connect. RealOS has no Ralink firmware files and no
   802.11/WPA2 stack yet.
   This code has NOT been tested on a real Ralink Wi-Fi card. */
#include "os.h"

#define RA_REG0 0x0000

struct RaModel { u16 dev; const char *name; const char *fw; };
static const struct RaModel ra_models[] = {
    { 0x5592, "Ralink RT5592", "rt2x00/rt2870.bin" },
    { 0x5392, "Ralink RT5392", "rt2x00/rt2870.bin" },
    { 0x5390, "Ralink RT5390", "rt2x00/rt2870.bin" },
    { 0x3593, "Ralink RT3593", "rt2x00/rt2870.bin" },
    { 0x3572, "Ralink RT3572", "rt2x00/rt2870.bin" },
    { 0x3562, "Ralink RT3562", "rt2x00/rt2870.bin" },
    { 0x3390, "Ralink RT3390", "rt2x00/rt2870.bin" },
    { 0x3290, "Ralink RT3290", "rt2x00/rt3290.bin" },
    { 0x3092, "Ralink RT3092", "rt2x00/rt2870.bin" },
    { 0x3091, "Ralink RT3091", "rt2x00/rt2870.bin" },
    { 0x3090, "Ralink RT3090", "rt2x00/rt2870.bin" },
    { 0x3062, "Ralink RT3062", "rt2x00/rt2870.bin" },
    { 0x3060, "Ralink RT3060", "rt2x00/rt2870.bin" },
    { 0x0781, "Ralink RT2790", "rt2x00/rt2870.bin" },
    { 0x0701, "Ralink RT2760", "rt2x00/rt2870.bin" },
    { 0x0681, "Ralink RT2800", "rt2x00/rt2870.bin" },
    { 0x0601, "Ralink RT2860", "rt2x00/rt2870.bin" },
    { 0x0401, "Ralink RT2661", "rt2x00/rt2661.bin" },
    { 0x0302, "Ralink RT2561S", "rt2x00/rt2561s.bin" },
    { 0x0301, "Ralink RT2561", "rt2x00/rt2561.bin" },
    { 0x0201, "Ralink RT2560", "no firmware file (card EEPROM); init not implemented" }
};

static int ra_present, ra_ok;
static u16 ra_dev, ra_subven, ra_subdev;
static u8 ra_devno, ra_fn, ra_rev;
static u32 ra_bar, ra_reg, ra_cmd;
static const char *ra_name = "Ralink Wi-Fi card";
static const char *ra_fw = "model-specific Ralink Wi-Fi firmware";
static const char *ra_err;

static inline void ra_outl(u16 port, u32 v) { __asm__ volatile("outl %0, %1" : : "a"(v), "Nd"(port)); }
static inline u32 ra_inl(u16 port) { u32 v; __asm__ volatile("inl %1, %0" : "=a"(v) : "Nd"(port)); return v; }
static u32 ra_cfg_r(u8 dev, u8 fn, u8 off) {
    ra_outl(0xCF8, 0x80000000u | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC));
    return ra_inl(0xCFC);
}
static void ra_cfg_w(u8 dev, u8 fn, u8 off, u32 v) {
    ra_outl(0xCF8, 0x80000000u | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC));
    ra_outl(0xCFC, v);
}
static u32 ra_mmio_r(u32 reg) { return *(volatile u32 *)(ra_bar + reg); }

void ralink_wifi_probe(void) {
    int dev, fn;
    ra_present = 0; ra_ok = 0; ra_err = 0; ra_bar = 0; ra_reg = 0; ra_rev = 0;
    ra_name = "Ralink Wi-Fi card";
    ra_fw = "model-specific Ralink Wi-Fi firmware";
    for (dev = 0; dev < 32; dev++) {
        for (fn = 0; fn < 8; fn++) {
            u32 id = ra_cfg_r((u8)dev, (u8)fn, 0x00);
            u32 cls, bar0, bar1;
            u16 ven, did;
            int i;
            if (id == 0xFFFFFFFFu) continue;
            ven = (u16)(id & 0xFFFF); did = (u16)(id >> 16);
            cls = ra_cfg_r((u8)dev, (u8)fn, 0x08);
            if (ven != 0x1814 || ((cls >> 24) & 0xFF) != 0x02 || ((cls >> 16) & 0xFF) != 0x80) continue;
            ra_present = 1;
            ra_dev = did; ra_devno = (u8)dev; ra_fn = (u8)fn;
            ra_rev = (u8)(cls & 0xFF);
            ra_subven = (u16)(ra_cfg_r((u8)dev, (u8)fn, 0x2C) & 0xFFFF);
            ra_subdev = (u16)(ra_cfg_r((u8)dev, (u8)fn, 0x2C) >> 16);
            for (i = 0; i < (int)(sizeof(ra_models) / sizeof(ra_models[0])); i++) {
                if (ra_models[i].dev == did) {
                    ra_name = ra_models[i].name;
                    ra_fw = ra_models[i].fw;
                    break;
                }
            }
            ra_cmd = ra_cfg_r((u8)dev, (u8)fn, 0x04);
            ra_cfg_w((u8)dev, (u8)fn, 0x04, ra_cmd | 0x6u); /* memory space + bus master */
            bar0 = ra_cfg_r((u8)dev, (u8)fn, 0x10);
            bar1 = ra_cfg_r((u8)dev, (u8)fn, 0x14);
            if (bar0 & 1u) { ra_err = "BAR0 is I/O space"; return; }
            if ((bar0 & 6u) == 4u && bar1 != 0) { ra_err = "64-bit BAR above 4 GB"; return; }
            ra_bar = bar0 & ~0xFu;
            if (!ra_bar) { ra_err = "BAR0 is not assigned"; return; }
            ra_reg = ra_mmio_r(RA_REG0);
            if (ra_reg == 0xFFFFFFFFu) { ra_err = "MMIO read failed"; return; }
            ra_ok = 1;
            wifi_fw_stage_rel(ra_fw);
            return;
        }
    }
}

int ralink_wifi_present(void) { return ra_present; }
int ralink_wifi_probe_ok(void) { return ra_ok; }
const char *ralink_wifi_name(void) { return ra_name; }
const char *ralink_wifi_firmware_name(void) { return ra_fw; }
const char *ralink_wifi_status(void) {
    if (!ra_present) return "no Ralink Wi-Fi card found";
    if (!ra_ok) return ra_err ? ra_err : "probe failed";
    return "probe only: firmware not loaded, no scan, no connection";
}
const char *ralink_wifi_hw_line(void) {
    static char b[180];
    if (!ra_present) return "none";
    if (!ra_ok)
        ksnprintf(b, sizeof(b), "%s [1814:%x] PCI 0:%u.%u, probe failed: %s",
                  ra_name, (u32)ra_dev, (u32)ra_devno, (u32)ra_fn, ra_err ? ra_err : "unknown");
    else
        ksnprintf(b, sizeof(b), "%s [1814:%x] PCI 0:%u.%u, BAR0 0x%x, rev 0x%x, reg0 0x%x, sub %x:%x",
                  ra_name, (u32)ra_dev, (u32)ra_devno, (u32)ra_fn, ra_bar, (u32)ra_rev, ra_reg,
                  (u32)ra_subven, (u32)ra_subdev);
    return b;
}
