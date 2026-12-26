/* RealOS Broadcom Wi-Fi driver core. PROBE ONLY.
   This matches Broadcom Wi-Fi PCI functions (vendor 0x14E4, class 0x0280),
   enables memory space and bus mastering, maps BAR0, and reads the revision
   ID and one MMIO register. Device IDs are common Broadcom PCI Wi-Fi IDs.
   It does NOT load firmware, boot the radio, scan, associate, or connect.
   RealOS has no Broadcom firmware files and no 802.11/WPA2 stack yet.
   This code has NOT been tested on a real Broadcom Wi-Fi card. */
#include "os.h"

#define BC_REG0 0x0000

struct BcModel { u16 dev; const char *name; const char *fw; };
static const struct BcModel bc_models[] = {
    { 0x43BC, "Broadcom BCM43752", "brcm/brcmfmac-pcie firmware (model-specific)" },
    { 0x43BB, "Broadcom BCM43711", "brcm/brcmfmac-pcie firmware (model-specific)" },
    { 0x43BA, "Broadcom BCM43684", "brcm/brcmfmac43684-pcie.bin" },
    { 0x43B1, "Broadcom BCM4350", "brcm/brcmfmac-pcie firmware (model-specific)" },
    { 0x43A3, "Broadcom BCM4352", "brcm/brcmfmac-pcie firmware (model-specific)" },
    { 0x4365, "Broadcom BCM43602", "brcm/brcmfmac43602-pcie.bin" },
    { 0x4360, "Broadcom BCM4360", "brcm/brcmfmac4360 firmware (model-specific)" },
    { 0x4357, "Broadcom BCM4357", "brcm/brcmfmac-pcie firmware (model-specific)" },
    { 0x4331, "Broadcom BCM4331", "b43 firmware (model-specific)" },
    { 0x432B, "Broadcom BCM4322", "b43 firmware (model-specific)" },
    { 0x4328, "Broadcom BCM4328", "b43 firmware (model-specific)" },
    { 0x4315, "Broadcom BCM4315", "b43 firmware (model-specific)" },
    { 0x4312, "Broadcom BCM4312", "b43 firmware (model-specific)" },
    { 0x4311, "Broadcom BCM4311", "b43 firmware (model-specific)" }
};

static int bc_present, bc_ok;
static u16 bc_dev, bc_subven, bc_subdev;
static u8 bc_devno, bc_fn, bc_rev;
static u32 bc_bar, bc_reg, bc_cmd;
static const char *bc_name = "Broadcom Wi-Fi card";
static const char *bc_fw = "model-specific Broadcom Wi-Fi firmware";
static const char *bc_err;

static inline void bc_outl(u16 port, u32 v) { __asm__ volatile("outl %0, %1" : : "a"(v), "Nd"(port)); }
static inline u32 bc_inl(u16 port) { u32 v; __asm__ volatile("inl %1, %0" : "=a"(v) : "Nd"(port)); return v; }
static u32 bc_cfg_r(u8 dev, u8 fn, u8 off) {
    bc_outl(0xCF8, 0x80000000u | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC));
    return bc_inl(0xCFC);
}
static void bc_cfg_w(u8 dev, u8 fn, u8 off, u32 v) {
    bc_outl(0xCF8, 0x80000000u | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC));
    bc_outl(0xCFC, v);
}
static u32 bc_mmio_r(u32 reg) { return *(volatile u32 *)(bc_bar + reg); }

void broadcom_wifi_probe(void) {
    int dev, fn;
    bc_present = 0; bc_ok = 0; bc_err = 0; bc_bar = 0; bc_reg = 0; bc_rev = 0;
    bc_name = "Broadcom Wi-Fi card";
    bc_fw = "model-specific Broadcom Wi-Fi firmware";
    for (dev = 0; dev < 32; dev++) {
        for (fn = 0; fn < 8; fn++) {
            u32 id = bc_cfg_r((u8)dev, (u8)fn, 0x00);
            u32 cls, bar0, bar1;
            u16 ven, did;
            int i;
            if (id == 0xFFFFFFFFu) continue;
            ven = (u16)(id & 0xFFFF); did = (u16)(id >> 16);
            cls = bc_cfg_r((u8)dev, (u8)fn, 0x08);
            if (ven != 0x14E4 || ((cls >> 24) & 0xFF) != 0x02 || ((cls >> 16) & 0xFF) != 0x80) continue;
            bc_present = 1;
            bc_dev = did; bc_devno = (u8)dev; bc_fn = (u8)fn;
            bc_rev = (u8)(cls & 0xFF);
            bc_subven = (u16)(bc_cfg_r((u8)dev, (u8)fn, 0x2C) & 0xFFFF);
            bc_subdev = (u16)(bc_cfg_r((u8)dev, (u8)fn, 0x2C) >> 16);
            for (i = 0; i < (int)(sizeof(bc_models) / sizeof(bc_models[0])); i++) {
                if (bc_models[i].dev == did) {
                    bc_name = bc_models[i].name;
                    bc_fw = bc_models[i].fw;
                    break;
                }
            }
            bc_cmd = bc_cfg_r((u8)dev, (u8)fn, 0x04);
            bc_cfg_w((u8)dev, (u8)fn, 0x04, bc_cmd | 0x6u); /* memory space + bus master */
            bar0 = bc_cfg_r((u8)dev, (u8)fn, 0x10);
            bar1 = bc_cfg_r((u8)dev, (u8)fn, 0x14);
            if (bar0 & 1u) { bc_err = "BAR0 is I/O space"; return; }
            if ((bar0 & 6u) == 4u && bar1 != 0) { bc_err = "64-bit BAR above 4 GB"; return; }
            bc_bar = bar0 & ~0xFu;
            if (!bc_bar) { bc_err = "BAR0 is not assigned"; return; }
            bc_reg = bc_mmio_r(BC_REG0);
            if (bc_reg == 0xFFFFFFFFu) { bc_err = "MMIO read failed"; return; }
            bc_ok = 1;
            wifi_fw_stage_rel(bc_fw);
            return;
        }
    }
}

int broadcom_wifi_present(void) { return bc_present; }
int broadcom_wifi_probe_ok(void) { return bc_ok; }
const char *broadcom_wifi_name(void) { return bc_name; }
const char *broadcom_wifi_firmware_name(void) { return bc_fw; }
const char *broadcom_wifi_status(void) {
    if (!bc_present) return "no Broadcom Wi-Fi card found";
    if (!bc_ok) return bc_err ? bc_err : "probe failed";
    return "probe only: firmware not loaded, no scan, no connection";
}
const char *broadcom_wifi_hw_line(void) {
    static char b[180];
    if (!bc_present) return "none";
    if (!bc_ok)
        ksnprintf(b, sizeof(b), "%s [14e4:%x] PCI 0:%u.%u, probe failed: %s",
                  bc_name, (u32)bc_dev, (u32)bc_devno, (u32)bc_fn, bc_err ? bc_err : "unknown");
    else
        ksnprintf(b, sizeof(b), "%s [14e4:%x] PCI 0:%u.%u, BAR0 0x%x, rev 0x%x, reg0 0x%x, sub %x:%x",
                  bc_name, (u32)bc_dev, (u32)bc_devno, (u32)bc_fn, bc_bar, (u32)bc_rev, bc_reg,
                  (u32)bc_subven, (u32)bc_subdev);
    return b;
}
