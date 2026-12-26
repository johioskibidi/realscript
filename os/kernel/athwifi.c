/* RealOS Qualcomm Atheros Wi-Fi driver core. PROBE ONLY.
   This matches Qualcomm Atheros Wi-Fi PCI functions (vendor 0x168C, class
   0x0280), enables memory space and bus mastering, maps BAR0, and reads the
   revision ID and the AR_SREV register (0x4020; offset from Linux ath9k).
   It does NOT load firmware, boot the radio, scan, associate, or connect.
   RealOS has no Qualcomm Atheros firmware files and no 802.11/WPA2 stack yet.
   This code has NOT been tested on a real Qualcomm Atheros Wi-Fi card. */
#include "os.h"

#define AR_SREV 0x4020

struct AwModel { u16 dev; const char *name; const char *fw; };
static const struct AwModel aw_models[] = {
    { 0x1104, "Qualcomm QCN9074", "ath11k/QCN9074/hw1.0/amss.bin" },
    { 0x1103, "Qualcomm WCN6855", "ath11k/WCN6855/hw2.0/amss.bin" },
    { 0x1101, "Qualcomm QCA6390", "ath11k/QCA6390/hw2.0/amss.bin" },
    { 0x0056, "Qualcomm Atheros QCA9888", "ath10k/QCA9888/hw2.0/firmware-5.bin" },
    { 0x0046, "Qualcomm Atheros QCA9984", "ath10k/QCA9984/hw1.0/firmware-5.bin" },
    { 0x0042, "Qualcomm Atheros QCA9377", "ath10k/QCA9377/hw1.0/firmware-5.bin" },
    { 0x003E, "Qualcomm Atheros QCA6174", "ath10k/QCA6174/hw3.0/firmware-6.bin" },
    { 0x003C, "Qualcomm Atheros QCA9880", "ath10k/QCA988X/hw2.0/firmware-5.bin" },
    { 0x0036, "Qualcomm Atheros AR9565", "no firmware file (card EEPROM); init not implemented" },
    { 0x0034, "Qualcomm Atheros AR9462", "no firmware file (card EEPROM); init not implemented" },
    { 0x0033, "Qualcomm Atheros AR9580", "no firmware file (card EEPROM); init not implemented" },
    { 0x0032, "Qualcomm Atheros AR9485", "no firmware file (card EEPROM); init not implemented" },
    { 0x0030, "Qualcomm Atheros AR9380", "no firmware file (card EEPROM); init not implemented" },
    { 0x002E, "Qualcomm Atheros AR9287", "no firmware file (card EEPROM); init not implemented" },
    { 0x002D, "Qualcomm Atheros AR9287", "no firmware file (card EEPROM); init not implemented" },
    { 0x002C, "Qualcomm Atheros AR2427", "no firmware file (card EEPROM); init not implemented" },
    { 0x002B, "Qualcomm Atheros AR9285", "no firmware file (card EEPROM); init not implemented" },
    { 0x002A, "Qualcomm Atheros AR9281", "no firmware file (card EEPROM); init not implemented" },
    { 0x0029, "Qualcomm Atheros AR9280", "no firmware file (card EEPROM); init not implemented" },
    { 0x0027, "Qualcomm Atheros AR9160", "no firmware file (card EEPROM); init not implemented" },
    { 0x0024, "Qualcomm Atheros AR5418", "no firmware file (card EEPROM); init not implemented" },
    { 0x0023, "Qualcomm Atheros AR5416", "no firmware file (card EEPROM); init not implemented" }
};

static int aw_present, aw_ok;
static u16 aw_ven, aw_dev, aw_subven, aw_subdev;
static u8 aw_devno, aw_fn, aw_rev;
static u32 aw_bar, aw_srev, aw_cmd;
static const char *aw_name = "Qualcomm Atheros Wi-Fi card";
static const char *aw_fw = "model-specific Qualcomm Atheros Wi-Fi firmware";
static const char *aw_err;

static inline void aw_outl(u16 port, u32 v) { __asm__ volatile("outl %0, %1" : : "a"(v), "Nd"(port)); }
static inline u32 aw_inl(u16 port) { u32 v; __asm__ volatile("inl %1, %0" : "=a"(v) : "Nd"(port)); return v; }
static u32 aw_cfg_r(u8 dev, u8 fn, u8 off) {
    aw_outl(0xCF8, 0x80000000u | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC));
    return aw_inl(0xCFC);
}
static void aw_cfg_w(u8 dev, u8 fn, u8 off, u32 v) {
    aw_outl(0xCF8, 0x80000000u | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC));
    aw_outl(0xCFC, v);
}
static u32 aw_mmio_r(u32 reg) { return *(volatile u32 *)(aw_bar + reg); }

void atheros_wifi_probe(void) {
    int dev, fn;
    aw_present = 0; aw_ok = 0; aw_err = 0; aw_bar = 0; aw_srev = 0; aw_rev = 0; aw_ven = 0;
    aw_name = "Qualcomm Atheros Wi-Fi card";
    aw_fw = "model-specific Qualcomm Atheros Wi-Fi firmware";
    for (dev = 0; dev < 32; dev++) {
        for (fn = 0; fn < 8; fn++) {
            u32 id = aw_cfg_r((u8)dev, (u8)fn, 0x00);
            u32 cls, bar0, bar1;
            u16 ven, did;
            int i;
            if (id == 0xFFFFFFFFu) continue;
            ven = (u16)(id & 0xFFFF); did = (u16)(id >> 16);
            cls = aw_cfg_r((u8)dev, (u8)fn, 0x08);
            if ((ven != 0x168C && ven != 0x17CB) || ((cls >> 24) & 0xFF) != 0x02 || ((cls >> 16) & 0xFF) != 0x80) continue;
            aw_present = 1;
            aw_ven = ven; aw_dev = did; aw_devno = (u8)dev; aw_fn = (u8)fn;
            aw_name = (ven == 0x17CB) ? "Qualcomm Wi-Fi card" : "Qualcomm Atheros Wi-Fi card";
            aw_rev = (u8)(cls & 0xFF);
            aw_subven = (u16)(aw_cfg_r((u8)dev, (u8)fn, 0x2C) & 0xFFFF);
            aw_subdev = (u16)(aw_cfg_r((u8)dev, (u8)fn, 0x2C) >> 16);
            for (i = 0; i < (int)(sizeof(aw_models) / sizeof(aw_models[0])); i++) {
                if (aw_models[i].dev == did) {
                    aw_name = aw_models[i].name;
                    aw_fw = aw_models[i].fw;
                    break;
                }
            }
            aw_cmd = aw_cfg_r((u8)dev, (u8)fn, 0x04);
            aw_cfg_w((u8)dev, (u8)fn, 0x04, aw_cmd | 0x6u); /* memory space + bus master */
            bar0 = aw_cfg_r((u8)dev, (u8)fn, 0x10);
            bar1 = aw_cfg_r((u8)dev, (u8)fn, 0x14);
            if (bar0 & 1u) { aw_err = "BAR0 is I/O space"; return; }
            if ((bar0 & 6u) == 4u && bar1 != 0) { aw_err = "64-bit BAR above 4 GB"; return; }
            aw_bar = bar0 & ~0xFu;
            if (!aw_bar) { aw_err = "BAR0 is not assigned"; return; }
            aw_srev = aw_mmio_r(AR_SREV);
            if (aw_srev == 0xFFFFFFFFu) { aw_err = "MMIO read failed"; return; }
            aw_ok = 1;
            wifi_fw_stage_rel(aw_fw);
            return;
        }
    }
}

int atheros_wifi_present(void) { return aw_present; }
int atheros_wifi_probe_ok(void) { return aw_ok; }
const char *atheros_wifi_name(void) { return aw_name; }
const char *atheros_wifi_firmware_name(void) { return aw_fw; }
const char *atheros_wifi_status(void) {
    if (!aw_present) return "no Qualcomm Atheros Wi-Fi card found";
    if (!aw_ok) return aw_err ? aw_err : "probe failed";
    return "probe only: firmware not loaded, no scan, no connection";
}
const char *atheros_wifi_hw_line(void) {
    static char b[180];
    if (!aw_present) return "none";
    if (!aw_ok)
        ksnprintf(b, sizeof(b), "%s [%x:%x] PCI 0:%u.%u, probe failed: %s",
                  aw_name, (u32)aw_ven, (u32)aw_dev, (u32)aw_devno, (u32)aw_fn, aw_err ? aw_err : "unknown");
    else
        ksnprintf(b, sizeof(b), "%s [%x:%x] PCI 0:%u.%u, BAR0 0x%x, rev 0x%x, AR_SREV 0x%x, sub %x:%x",
                  aw_name, (u32)aw_ven, (u32)aw_dev, (u32)aw_devno, (u32)aw_fn, aw_bar, (u32)aw_rev, aw_srev,
                  (u32)aw_subven, (u32)aw_subdev);
    return b;
}
