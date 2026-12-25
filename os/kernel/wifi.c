/* ROS (RealOS) Wi-Fi hardware detection.
   ROS 1.0.0 has no Wi-Fi radio driver and no fake network list. It scans the
   PCI bus for a real Wi-Fi card and reports it. Real networking uses the
   Ethernet drivers (Intel e1000/e1000e, Realtek RTL8139, virtio-net). */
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

static const char *wifi_vendor(u16 ven) {
    switch (ven) {
    case 0x8086: return "Intel";
    case 0x14E4: return "Broadcom";
    case 0x10EC: return "Realtek";
    case 0x168C: return "Qualcomm Atheros";
    case 0x1814: return "Ralink";
    case 0x14C3: return "MediaTek";
    case 0x11AB: return "Marvell";
    default: return "PCI";
    }
}
static void wifi_scan(void) {
    int dev, fn;
    static const char hx[] = "0123456789ABCDEF";
    hw_found = 0; hw_name[0] = 0;
    for (dev = 0; dev < 32 && !hw_found; dev++) {
        for (fn = 0; fn < 8 && !hw_found; fn++) {
            u32 id = pci_read32((u8)dev, (u8)fn, 0);
            u32 cls;
            u16 ven, did;
            if (id == 0xFFFFFFFFu) continue;
            ven = (u16)(id & 0xFFFF); did = (u16)(id >> 16);
            cls = pci_read32((u8)dev, (u8)fn, 8);
            /* PCI class 0x0280: other network controller (wireless). */
            if (((cls >> 24) & 0xFF) != 0x02 || ((cls >> 16) & 0xFF) != 0x80) continue;
            hw_found = 1; hw_ven = ven; hw_dev = did;
            ksnprintf(hw_name, sizeof(hw_name), "%s Wi-Fi card [%x:%x]",
                      wifi_vendor(ven), (u32)ven, (u32)did);
            (void)hx;
        }
    }
}

void wifi_init(void) { wifi_scan(); }
int wifi_hw_present(void) { return hw_found; }
const char *wifi_hw_name(void) { return hw_found ? hw_name : "none"; }
int wifi_is_connected(void) { return 0; }
const char *wifi_connected_ssid(void) { return ""; }

const char *wifi_short_status(void) {
    return hw_found ? "card found, no driver" : "no card";
}
const char *wifi_status_line(void) {
    static char b[200];
    if (hw_found)
        ksnprintf(b, sizeof(b), "%s found, but ROS 1.0.0 has no Wi-Fi driver. Use Ethernet.", hw_name);
    else
        ksnprintf(b, sizeof(b), "no Wi-Fi card found. ROS uses the real Ethernet card.");
    return b;
}

void wifi_cli_status(void) {
    term_print_col("ROS (RealOS) Wi-Fi hardware", 0x7FE6EA);
    if (hw_found) term_printf("  Card        %s", hw_name);
    else term_print("  Card        no Wi-Fi card found by the PCI scan");
    term_print("  Driver      NONE. ROS 1.0.0 has no Wi-Fi driver (no scan, no WPA).");
    term_print("  Fake list   No. ROS does not show fake Wi-Fi networks.");
    term_printf("  Ethernet    %s, IP %s (real NIC driver)", net_link_text(), net_ip_text());
    term_print("  Type netinfo for the real network card and DHCP address.");
}

void wifi_cli_list(void) {
    term_print_col("ROS (RealOS) Wi-Fi scan", 0x7FE6EA);
    if (hw_found) term_printf("  Card: %s", hw_name);
    term_print("  Scan is not available: ROS 1.0.0 has no Wi-Fi driver.");
    term_print("  No fake networks are shown. Use Ethernet (type netinfo).");
}

void wifi_cli_off(void) {
    term_print("There is no Wi-Fi driver in ROS 1.0.0. Nothing to turn off.");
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
    gfx_text(18, 34, "Real PCI detection only. No fake networks and no simulated adapter.", 1, dim);
    gfx_text(gfx_w - 18 - gfx_text_w("Esc: close", 1), 12, "Esc: close", 1, dim);
    gfx_text(48, 120, "[ WI-FI CARD ]", 1, amber);
    if (hw_found) {
        ksnprintf(b, sizeof(b), "Found: %s", hw_name);
        gfx_text(48, 154, b, 1, white);
        gfx_text(48, 184, "Driver: NONE in ROS 1.0.0. Scan and WPA2 are not available.", 1, white);
    } else {
        gfx_text(48, 154, "No Wi-Fi card was found on the PCI bus.", 1, white);
        gfx_text(48, 184, "Check the card in BIOS or connect a supported USB Wi-Fi card later.", 1, dim);
    }
    gfx_text(48, 260, "[ REAL ETHERNET ]", 1, amber);
    ksnprintf(b, sizeof(b), "Card: %s", net_nic_name());
    gfx_text(48, 294, b, 1, white);
    ksnprintf(b, sizeof(b), "Link: %s   IP: %s   Gateway: %s", net_link_text(), net_ip_text(), net_gw_text());
    gfx_text(48, 324, b, 1, net_my_ip() ? green : dim);
    gfx_text(48, 384, "Wi-Fi support needs a real driver and firmware. ROS 1.0.0 does not have one.", 1, dim);
    gfx_text(48, 410, "Use the Ethernet port for real network access: type netinfo in the terminal.", 1, dim);
    gfx_fill(0, gfx_h - 54, gfx_w, 54, 0x0A1A22);
    gfx_fill(0, gfx_h - 54, gfx_w, 1, 0x1B3A44);
    gfx_text(18, gfx_h - 36, "Esc or Enter: close", 1, 0x9FC2C8);
    gfx_present();
    gfx_target_screen();
}

int wifi_manager(void) {
    int done = 0;
    wifi_scan();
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
