/* ROS (RealOS) Wi-Fi hardware detection and Intel/Realtek/Atheros/MediaTek/Broadcom/Ralink/Marvell probe.
   No fake networks. RealOS has no complete Wi-Fi connection stack yet. It scans
   the PCI bus for a real Wi-Fi card, runs the Intel, Realtek, Qualcomm Atheros,
   MediaTek, Broadcom, Ralink and Marvell probe-only driver cores, and reports the honest state. Real networking uses the
   Ethernet drivers (Intel e1000/e1000e, Realtek RTL8139, virtio-net).
   USB Wi-Fi cards are not supported (PCI scan only). */
#include "os.h"

static int hw_found;
static u16 hw_ven, hw_dev;
static char hw_name[80];

static inline void outl_(u16 port, u32 v) { __asm__ volatile("outl %0, %1" : : "a"(v), "Nd"(port)); }
static inline u32 inl_(u16 port) { u32 v; __asm__ volatile("inl %1, %0" : "=a"(v) : "Nd"(port)); return v; }
static u32 pci_read32(u8 dev, u8 fn, u8 off) {
    outl_(0xCF8, 0x80000000u | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC));
    return inl_(0xCFC);
}

/* Probe core accessors: Intel, Realtek, Atheros, MediaTek, Broadcom, Ralink, Marvell. */
static int probe_present(void) { return intel_wifi_present() || realtek_wifi_present() || atheros_wifi_present() || mediatek_wifi_present() || broadcom_wifi_present() || ralink_wifi_present() || marvell_wifi_present(); }
static int probe_is_intel(void) { return intel_wifi_present(); }
static int probe_ok(void) {
    if (intel_wifi_present()) return intel_wifi_probe_ok();
    if (realtek_wifi_present()) return realtek_wifi_probe_ok();
    if (atheros_wifi_present()) return atheros_wifi_probe_ok();
    if (mediatek_wifi_present()) return mediatek_wifi_probe_ok();
    if (broadcom_wifi_present()) return broadcom_wifi_probe_ok();
    if (ralink_wifi_present()) return ralink_wifi_probe_ok();
    if (marvell_wifi_present()) return marvell_wifi_probe_ok();
    return 0;
}
static const char *probe_name(void) {
    if (intel_wifi_present()) return intel_wifi_name();
    if (realtek_wifi_present()) return realtek_wifi_name();
    if (atheros_wifi_present()) return atheros_wifi_name();
    if (mediatek_wifi_present()) return mediatek_wifi_name();
    if (broadcom_wifi_present()) return broadcom_wifi_name();
    if (ralink_wifi_present()) return ralink_wifi_name();
    if (marvell_wifi_present()) return marvell_wifi_name();
    return "none";
}
static const char *probe_brand(void) {
    if (probe_is_intel()) return "Intel";
    if (realtek_wifi_present()) return "Realtek";
    if (atheros_wifi_present()) return "Qualcomm Atheros";
    if (mediatek_wifi_present()) return "MediaTek";
    if (broadcom_wifi_present()) return "Broadcom";
    if (ralink_wifi_present()) return "Ralink";
    return "Marvell";
}
static const char *probe_fw(void) {
    if (intel_wifi_present()) return intel_wifi_firmware_name();
    if (realtek_wifi_present()) return realtek_wifi_firmware_name();
    if (atheros_wifi_present()) return atheros_wifi_firmware_name();
    if (mediatek_wifi_present()) return mediatek_wifi_firmware_name();
    if (broadcom_wifi_present()) return broadcom_wifi_firmware_name();
    if (ralink_wifi_present()) return ralink_wifi_firmware_name();
    if (marvell_wifi_present()) return marvell_wifi_firmware_name();
    return "";
}
static const char *probe_hw_line(void) {
    if (intel_wifi_present()) return intel_wifi_hw_line();
    if (realtek_wifi_present()) return realtek_wifi_hw_line();
    if (atheros_wifi_present()) return atheros_wifi_hw_line();
    if (mediatek_wifi_present()) return mediatek_wifi_hw_line();
    if (broadcom_wifi_present()) return broadcom_wifi_hw_line();
    if (ralink_wifi_present()) return ralink_wifi_hw_line();
    if (marvell_wifi_present()) return marvell_wifi_hw_line();
    return "none";
}

static const char *wifi_vendor(u16 ven) {
    switch (ven) {
    case 0x8086: return "Intel";
    case 0x14E4: return "Broadcom";
    case 0x10EC: return "Realtek";
    case 0x168C: return "Qualcomm Atheros";
    case 0x17CB: return "Qualcomm";
    case 0x1814: return "Ralink";
    case 0x14C3: return "MediaTek";
    case 0x11AB: return "Marvell";
    case 0x104C: return "Texas Instruments";
    case 0x1106: return "VIA";
    case 0x1260: return "Intersil";
    case 0x1137: return "Cisco";
    case 0x17F7: return "Airgo";
    case 0x1B9A: return "Quantenna";
    case 0x1AE9: return "Wilocity";
    case 0x1114: return "Atmel";
    case 0x0ACE: return "ZyDAS";
    default: return "PCI";
    }
}
static void wifi_scan(void) {
    int dev, fn, have_other = 0;
    u16 other_ven = 0, other_dev = 0;
    char other_name[80];
    other_name[0] = 0;
    hw_found = 0; hw_name[0] = 0;
    for (dev = 0; dev < 32; dev++) {
        for (fn = 0; fn < 8; fn++) {
            u32 id = pci_read32((u8)dev, (u8)fn, 0);
            u32 cls;
            u16 ven, did;
            if (id == 0xFFFFFFFFu) continue;
            ven = (u16)(id & 0xFFFF); did = (u16)(id >> 16);
            cls = pci_read32((u8)dev, (u8)fn, 8);
            /* PCI class 0x0280: other network controller (wireless). */
            if (((cls >> 24) & 0xFF) != 0x02 || ((cls >> 16) & 0xFF) != 0x80) continue;
            if (ven == 0x8086 && intel_wifi_present()) {
                hw_found = 1; hw_ven = ven; hw_dev = did;
                ksnprintf(hw_name, sizeof(hw_name), "%s [%x:%x]", intel_wifi_name(), (u32)ven, (u32)did);
                return;
            }
            if (ven == 0x10EC && realtek_wifi_present()) {
                hw_found = 1; hw_ven = ven; hw_dev = did;
                ksnprintf(hw_name, sizeof(hw_name), "%s [%x:%x]", realtek_wifi_name(), (u32)ven, (u32)did);
                return;
            }
            if ((ven == 0x168C || ven == 0x17CB) && atheros_wifi_present()) {
                hw_found = 1; hw_ven = ven; hw_dev = did;
                ksnprintf(hw_name, sizeof(hw_name), "%s [%x:%x]", atheros_wifi_name(), (u32)ven, (u32)did);
                return;
            }
            if (ven == 0x14C3 && mediatek_wifi_present()) {
                hw_found = 1; hw_ven = ven; hw_dev = did;
                ksnprintf(hw_name, sizeof(hw_name), "%s [%x:%x]", mediatek_wifi_name(), (u32)ven, (u32)did);
                return;
            }
            if (ven == 0x14E4 && broadcom_wifi_present()) {
                hw_found = 1; hw_ven = ven; hw_dev = did;
                ksnprintf(hw_name, sizeof(hw_name), "%s [%x:%x]", broadcom_wifi_name(), (u32)ven, (u32)did);
                return;
            }
            if (ven == 0x1814 && ralink_wifi_present()) {
                hw_found = 1; hw_ven = ven; hw_dev = did;
                ksnprintf(hw_name, sizeof(hw_name), "%s [%x:%x]", ralink_wifi_name(), (u32)ven, (u32)did);
                return;
            }
            if (ven == 0x11AB && marvell_wifi_present()) {
                hw_found = 1; hw_ven = ven; hw_dev = did;
                ksnprintf(hw_name, sizeof(hw_name), "%s [%x:%x]", marvell_wifi_name(), (u32)ven, (u32)did);
                return;
            }
            if (!have_other) {
                have_other = 1; other_ven = ven; other_dev = did;
                ksnprintf(other_name, sizeof(other_name), "%s Wi-Fi card [%x:%x]",
                          wifi_vendor(ven), (u32)ven, (u32)did);
            }
        }
    }
    if (have_other) {
        hw_found = 1; hw_ven = other_ven; hw_dev = other_dev;
        strncpy(hw_name, other_name, sizeof(hw_name) - 1);
        hw_name[sizeof(hw_name) - 1] = 0;
    }
}

void wifi_init(void) { wifi_fw_reset(); intel_wifi_probe(); realtek_wifi_probe(); atheros_wifi_probe(); mediatek_wifi_probe(); broadcom_wifi_probe(); ralink_wifi_probe(); marvell_wifi_probe(); wifi_scan(); }
int wifi_hw_present(void) { return hw_found || probe_present(); }
const char *wifi_hw_name(void) {
    if (hw_found) return hw_name;
    if (probe_present()) return probe_name();
    return "none";
}
int wifi_is_connected(void) { return 0; }
const char *wifi_connected_ssid(void) { return ""; }

const char *wifi_short_status(void) {
    if (probe_present()) return probe_ok() ? "Wi-Fi probe OK, no connection" : "Wi-Fi probe failed";
    return hw_found ? "card found, no driver" : "no card";
}
const char *wifi_status_line(void) {
    static char b[220];
    if (probe_present()) {
        if (wifi_fw_staged())
            ksnprintf(b, sizeof(b), "%s: %s driver probe OK. Firmware file staged in RAM (not uploaded). No scan or WPA2 connection.", probe_name(), probe_brand());
        else if (wifi_fw_failed())
            ksnprintf(b, sizeof(b), "%s: %s driver probe OK. Firmware %s. No scan or WPA2 connection.", probe_name(), probe_brand(), wifi_fw_info_line());
        else
            ksnprintf(b, sizeof(b), "%s: %s driver %s. No firmware upload, no 802.11 or WPA2 connection.",
                      probe_name(), probe_brand(), probe_ok() ? "probe OK" : "probe FAILED");
    }
    else if (hw_found)
        ksnprintf(b, sizeof(b), "%s found, but ROS has no driver for this card. Use Ethernet.", hw_name);
    else
        ksnprintf(b, sizeof(b), "no Wi-Fi card found. ROS uses the real Ethernet card.");
    return b;
}

void wifi_cli_status(void) {
    term_print_col("ROS (RealOS) Wi-Fi hardware", 0x7FE6EA);
    if (hw_found) term_printf("  Card        %s", hw_name);
    else if (probe_present()) term_printf("  Card        %s", probe_name());
    else term_print("  Card        no Wi-Fi card found by the PCI scan");
    if (probe_present()) {
        term_printf("  Driver      %s Wi-Fi core: %s.", probe_brand(), probe_ok() ? "PCI probe OK" : "PCI probe FAILED");
        term_printf("  Hardware    %s", probe_hw_line());
        if (wifi_fw_staged()) {
            term_printf("  Firmware    %s (staged in RAM)", wifi_fw_info_line());
            term_print("  Upload      NOT uploaded to the card. Upload, scan and WPA2 are next.");
        } else if (wifi_fw_failed()) {
            term_printf("  Firmware    %s", wifi_fw_info_line());
            term_print("  Upload      NOT uploaded to the card. No scan, no WPA2.");
        } else {
            term_printf("  Firmware    NOT loaded. Needs %s", probe_fw());
            term_print("  Upload      NOT implemented. No scan, no WPA2.");
        }
        term_print("  Connection  No firmware upload, no scan, no WPA2. No fake networks.");
    } else {
        term_print("  Driver      NONE for this card. No scan, no WPA2.");
    }
    term_print("  USB Wi-Fi   Not supported. ROS scans PCI cards only.");
    term_print("  Fake list   No. ROS does not show fake Wi-Fi networks.");
    term_printf("  Ethernet    %s, IP %s (real NIC driver)", net_link_text(), net_ip_text());
    term_print("  Type netinfo for the real network card and DHCP address.");
}

void wifi_cli_list(void) {
    term_print_col("ROS (RealOS) Wi-Fi scan", 0x7FE6EA);
    if (hw_found) term_printf("  Card: %s", hw_name);
    if (probe_present())
        term_printf("  Scan is not available: the %s Wi-Fi core is probe-only (no firmware).", probe_brand());
    else
        term_print("  Scan is not available: ROS has no driver for this Wi-Fi card.");
    term_print("  No fake networks are shown. Use Ethernet (type netinfo).");
}

void wifi_cli_firmware(void) {
    struct FsEntry ents[16];
    int n, i;
    term_print_col("ROS (RealOS) Wi-Fi firmware", 0x7FE6EA);
    term_print("  Files in /system/firmware/rtlwifi:");
    n = fs_list("/system/firmware/rtlwifi", ents, 16);
    if (n <= 0) term_print("    (none)");
    for (i = 0; i < n; i++) {
        if (ents[i].isdir) continue;
        term_printf("    %s  %u bytes", ents[i].name, (u32)ents[i].size);
        if (ends_with(ents[i].name, ".bin")) {
            char fp[128], msg[160];
            ksnprintf(fp, sizeof(fp), "/system/firmware/rtlwifi/%s", ents[i].name);
            if (wifi_fw_check_file(fp, msg, sizeof(msg))) term_printf("      Check: %s", msg);
            else term_printf("      Check: FAILED %s", msg);
        }
    }
    if (wifi_fw_staged())
        term_printf("  Staged      %s", wifi_fw_info_line());
    else if (wifi_fw_failed())
        term_printf("  Staged      FAILED: %s", wifi_fw_info_line());
    else
        term_print("  Staged      none (a supported card must be found first)");
    term_print("  Note        Staged means loaded into RAM only. It is NOT uploaded to the card.");
    term_print("  Connection  No scan, no WPA2, no connection yet. No fake networks.");
}

void wifi_cli_off(void) {
    if (probe_present())
        term_printf("The %s Wi-Fi core is probe-only. The radio is not started. Nothing to turn off.", probe_brand());
    else
        term_print("There is no Wi-Fi driver for this card. Nothing to turn off.");
    term_print("Real networking uses the Ethernet card (type netinfo).");
}

static void wifi_draw_ui(void) {
    u32 cyan = 0x7FE6EA, amber = 0xF2CF6B, dim = 0x7FA3AD, white = 0xDDEFF2, green = 0x6EE7A0;
    char b[220];
    gfx_backbuffer(); gfx_noclip();
    gfx_fill(0, 0, gfx_w, gfx_h, 0x07131A);
    gfx_fill(0, 0, gfx_w, 62, 0x0A1A22);
    gfx_fill(0, 62, gfx_w, 1, 0x1B3A44);
    gfx_text(18, 12, "ROS (RealOS) // WI-FI HARDWARE", 1, cyan);
    gfx_text(18, 34, "PCI detection and Intel/Realtek/Atheros/MediaTek/Broadcom/Ralink/Marvell probe. No fake networks.", 1, dim);
    gfx_text(gfx_w - 18 - gfx_text_w("Esc: close", 1), 12, "Esc: close", 1, dim);
    gfx_text(48, 120, "[ WI-FI CARD ]", 1, amber);
    if (hw_found || probe_present()) {
        ksnprintf(b, sizeof(b), "Found: %s", wifi_hw_name());
        gfx_text(48, 154, b, 1, white);
        if (probe_present()) {
            ksnprintf(b, sizeof(b), "%s driver: %s. Probe only, no firmware upload.",
                      probe_brand(), probe_ok() ? "PCI probe OK" : "PCI probe FAILED");
            gfx_text(48, 184, b, 1, white);
            if (wifi_fw_staged())
                ksnprintf(b, sizeof(b), "Firmware file staged in RAM (NOT uploaded): %s", wifi_fw_path_name());
            else
                ksnprintf(b, sizeof(b), "Firmware: %s (NOT uploaded)", probe_fw());
            gfx_text(48, 210, b, 1, dim);
        } else {
            gfx_text(48, 184, "Driver: NONE for this card. Scan and WPA2 are not available.", 1, white);
        }
    } else {
        gfx_text(48, 154, "No Wi-Fi card was found on the PCI bus.", 1, white);
        gfx_text(48, 184, "PCI Wi-Fi cards only. USB Wi-Fi cards are not supported yet.", 1, dim);
    }
    gfx_text(48, 270, "[ REAL ETHERNET ]", 1, amber);
    ksnprintf(b, sizeof(b), "Card: %s", net_nic_name());
    gfx_text(48, 304, b, 1, white);
    ksnprintf(b, sizeof(b), "Link: %s   IP: %s   Gateway: %s", net_link_text(), net_ip_text(), net_gw_text());
    gfx_text(48, 334, b, 1, net_my_ip() ? green : dim);
    gfx_text(48, 394, "Wi-Fi connection needs firmware and a full 802.11/WPA2 stack. Not available yet.", 1, dim);
    gfx_text(48, 420, "Use the Ethernet port for real network access: type netinfo in the terminal.", 1, dim);
    gfx_fill(0, gfx_h - 54, gfx_w, 54, 0x0A1A22);
    gfx_fill(0, gfx_h - 54, gfx_w, 1, 0x1B3A44);
    gfx_text(18, gfx_h - 36, "Esc or Enter: close", 1, 0x9FC2C8);
    gfx_present();
    gfx_target_screen();
}

int wifi_manager(void) {
    int done = 0;
    wifi_init();
    while (!done) {
        int ev;
        wifi_draw_ui();
        while ((ev = key_pop_event())) {
            if (ev == 27 || ev == '\n' || ev == KM_ENTER) { done = 1; break; }
        }
        if (mouse_clicked(0)) done = 1;
        input_frame_end();
        if (!done) hlt();
    }
    return 0;
}
