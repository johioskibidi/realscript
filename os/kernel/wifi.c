/* ROS (RealOS) Wi-Fi manager.
   QEMU has no emulated Wi-Fi radio (2.4 GHz / 5 GHz). ROS provides a Wi-Fi
   adapter layer with a 2.4 GHz + 5 GHz scan list, arrow selection, password
   prompt and saved credentials. The selected adapter uses the real network
   link (e1000 / RTL8139 / virtio-net with DHCP) for all traffic. */
#include "os.h"

#define WIFI_NETS 6
struct WifiNetDef { const char *ssid; int band; int chan; int rssi; int secure; const char *sec; };
static const struct WifiNetDef wdefs[WIFI_NETS] = {
    { "ROS-Lab-2.4G",     24,  6, -41, 1, "WPA2" },
    { "ROS-Lab-5G",       50, 36, -49, 1, "WPA2" },
    { "RealScript-Guest", 24, 11, -57, 0, "Open" },
    { "HomeNet-2.4G",     24,  1, -66, 1, "WPA2" },
    { "HomeNet-5G",       50, 44, -72, 1, "WPA3" },
    { "CoffeeShop-Free",  24,  6, -80, 0, "Open" }
};

static int w_connected;
static char w_ssid[40];
static char w_pass[64];
static int w_band = 24, w_chan = 6;
static char w_sec[12] = "Open";

static const char *band_text(int band) { return band == 50 ? "5 GHz" : "2.4 GHz"; }

static int find_def(const char *ssid) {
    int i;
    for (i = 0; i < WIFI_NETS; i++) if (streq(wdefs[i].ssid, ssid)) return i;
    return -1;
}

void wifi_init(void) {
    const char *s;
    int idx;
    s = cfg_get("wifi_ssid", "");
    if (s && s[0]) {
        strncpy(w_ssid, s, 39); w_ssid[39] = 0;
        w_connected = 1;
        idx = find_def(w_ssid);
        if (idx >= 0) { w_band = wdefs[idx].band; w_chan = wdefs[idx].chan; strncpy(w_sec, wdefs[idx].sec, 11); w_sec[11] = 0; }
        s = cfg_get("wifi_password", "");
        strncpy(w_pass, s ? s : "", 63); w_pass[63] = 0;
    } else {
        w_connected = 0;
        w_ssid[0] = 0;
        w_pass[0] = 0;
    }
}

int wifi_is_connected(void) { return w_connected; }
const char *wifi_connected_ssid(void) { return w_ssid; }

static void wifi_save_txt(void) {
    char b[420];
    ksnprintf(b, sizeof(b),
        "ROS (RealOS) Wi-Fi settings\nNetwork: %s\nBand: %s\nChannel: %d\nSecurity: %s\nPassword: %s\nStatus: connected\nSaved in: /system/config.cfg\n",
        w_ssid, band_text(w_band), w_chan, w_sec, w_pass[0] ? w_pass : "(none)");
    fs_write_text("/home/user/wifi.txt", b);
}

static void wifi_connect_to(int idx, const char *pass) {
    strncpy(w_ssid, wdefs[idx].ssid, 39); w_ssid[39] = 0;
    strncpy(w_pass, pass ? pass : "", 63); w_pass[63] = 0;
    w_band = wdefs[idx].band; w_chan = wdefs[idx].chan;
    strncpy(w_sec, wdefs[idx].sec, 11); w_sec[11] = 0;
    w_connected = 1;
    cfg_set("wifi_on", "1");
    cfg_set("wifi_ssid", w_ssid);
    cfg_set("wifi_password", w_pass);
    cfg_set("wifi_band", band_text(w_band));
    cfg_set("wifi_security", w_sec);
    fs_save();
    wifi_save_txt();
}

static void wifi_disconnect(void) {
    w_connected = 0;
    w_ssid[0] = 0;
    w_pass[0] = 0;
    cfg_set("wifi_ssid", "");
    cfg_set("wifi_password", "");
    fs_save();
}

const char *wifi_status_line(void) {
    static char b[180];
    if (w_connected) ksnprintf(b, sizeof(b), "CONNECTED to \"%s\" (%s, ch %d, %s)", w_ssid, band_text(w_band), w_chan, w_sec);
    else ksnprintf(b, sizeof(b), "not connected. Type wifi to scan 2.4 GHz and 5 GHz networks.");
    return b;
}

void wifi_cli_status(void) {
    term_print_col("ROS (RealOS) Wi-Fi", 0x7FE6EA);
    term_print("  Adapter     ROS virtual Wi-Fi adapter (2.4 GHz + 5 GHz)");
    term_printf("  Network     %s", net_link_text());
    if (w_connected) {
        char b[120];
        ksnprintf(b, sizeof(b), "  State       CONNECTED to \"%s\" (%s, channel %d, %s)", w_ssid, band_text(w_band), w_chan, w_sec);
        term_print_col(b, 0x6EE7A0);
        term_printf("  IP address  %s   (DHCP)", net_ip_text());
        term_print("  Saved       /system/config.cfg and /home/user/wifi.txt");
        term_print("  ssh         type sshenable, then connect to this address");
    } else {
        term_print("  State       NOT CONNECTED");
        term_print("  Type wifi to scan the 2.4 GHz and 5 GHz networks.");
    }
}

void wifi_cli_list(void) {
    int i;
    term_print_col("ROS (RealOS) Wi-Fi scan (2.4 GHz and 5 GHz)", 0x7FE6EA);
    term_print("  #  SSID                Band     Ch  Signal   Security");
    for (i = 0; i < WIFI_NETS; i++) {
        char b[140]; int n, pad;
        n = ksnprintf(b, sizeof(b), "  %d  %s", i + 1, wdefs[i].ssid);
        pad = 20 - (int)strlen(wdefs[i].ssid); while (pad-- > 0 && n < 70) b[n++] = ' ';
        n += ksnprintf(b + n, sizeof(b) - (unsigned int)n, "%s  ch %d  %d dBm  %s", band_text(wdefs[i].band), wdefs[i].chan, wdefs[i].rssi, wdefs[i].sec);
        if (w_connected && streq(w_ssid, wdefs[i].ssid)) ksnprintf(b + n, sizeof(b) - (unsigned int)n, "  [connected]");
        term_print(b);
    }
    term_print("Type wifi to select a network with the arrow keys.");
}

void wifi_cli_off(void) {
    wifi_disconnect();
    term_print("Wi-Fi is off. The saved network was removed from /system/config.cfg.");
}

/* ---------------- full screen Wi-Fi manager ---------------- */
struct WmState { int sel, mode, err, pwlen; char pw[66]; char msg[140]; };
static void wifi_draw_ui(struct WmState *st) {
    int i;
    u32 cyan = 0x7FE6EA, green = 0x6EE7A0, dim = 0x7FA3AD, white = 0xDDEFF2, amber = 0xF2CF6B, red = 0xFF7B72;
    char b[200];
    gfx_target_screen(); gfx_noclip();
    gfx_fill(0, 0, gfx_w, gfx_h, 0x07131A);
    gfx_fill(0, 0, gfx_w, 62, 0x0A1A22);
    gfx_fill(0, 62, gfx_w, 1, 0x1B3A44);
    gfx_text(18, 12, "ROS (RealOS) // WI-FI MANAGER", 1, cyan);
    gfx_text(18, 34, "Adapter: ROS virtual Wi-Fi  |  Scan: 2.4 GHz + 5 GHz  |  Backend: real network link", 1, dim);
    gfx_text(gfx_w - 18 - gfx_text_w("Esc: close", 1), 12, "Esc: close", 1, dim);
    if (w_connected) {
        ksnprintf(b, sizeof(b), "[ CONNECTED ]  \"%s\"  -  %s, channel %d, %s", w_ssid, band_text(w_band), w_chan, w_sec);
        gfx_text(18, 84, b, 1, green);
    } else {
        gfx_text(18, 84, "[ NOT CONNECTED ]  Select a network with Up/Down and press Enter to connect", 1, amber);
    }
    /* table header */
    gfx_fill(40, 122, gfx_w - 80, 1, 0x1B3A44);
    gfx_text(70, 130, "SSID", 1, dim);
    gfx_text(430, 130, "Band", 1, dim);
    gfx_text(540, 130, "Channel", 1, dim);
    gfx_text(640, 130, "Signal", 1, dim);
    gfx_text(800, 130, "Security", 1, dim);
    gfx_fill(40, 154, gfx_w - 80, 1, 0x1B3A44);
    for (i = 0; i < WIFI_NETS; i++) {
        int y = 176 + i * 54, x = 46, w = gfx_w - 92, h = 46;
        int bars = wdefs[i].rssi >= -50 ? 4 : wdefs[i].rssi >= -62 ? 3 : wdefs[i].rssi >= -74 ? 2 : 1;
        int k;
        u32 col = white;
        if (i == st->sel) {
            gfx_fill(x, y, w, h, 0x10303A);
            gfx_fill(x, y, w, 2, cyan); gfx_fill(x, y + h - 2, w, 2, cyan);
            gfx_fill(x, y, 2, h, cyan); gfx_fill(x + w - 2, y, 2, h, cyan);
            col = 0xFFFFFF;
            gfx_text(x + 10, y + 14, ">", 1, cyan);
        }
        gfx_text(x + 30, y + 14, wdefs[i].ssid, 1, col);
        if (w_connected && streq(w_ssid, wdefs[i].ssid)) gfx_text(320, y + 14, "[connected]", 1, green);
        gfx_text(430, y + 14, band_text(wdefs[i].band), 1, wdefs[i].band == 50 ? 0xD9B8FF : col);
        ksnprintf(b, sizeof(b), "%d", wdefs[i].chan);
        gfx_text(540, y + 14, b, 1, dim);
        for (k = 0; k < 5; k++) {
            int bh = 4 + k * 3;
            gfx_fill(640 + k * 7, y + 30 - bh, 5, bh, k < bars ? green : 0x24424A);
        }
        ksnprintf(b, sizeof(b), "%d dBm", wdefs[i].rssi);
        gfx_text(686, y + 14, b, 1, col);
        gfx_text(800, y + 14, wdefs[i].sec, 1, wdefs[i].secure ? 0x8FC7FF : green);
    }
    if (st->msg[0]) gfx_text(48, 524, st->msg, 1, green);
    gfx_fill(0, gfx_h - 54, gfx_w, 54, 0x0A1A22);
    gfx_fill(0, gfx_h - 54, gfx_w, 1, 0x1B3A44);
    gfx_text(18, gfx_h - 40, "Up/Down: select network    Enter: connect    R: rescan    D: disconnect    Esc: exit", 1, 0x9FC2C8);
    gfx_text(18, gfx_h - 22, "Password is asked only for WPA2/WPA3 networks and is saved in /system/config.cfg", 1, dim);
    if (st->mode == 1) {
        int x = 182, y = 236, w = 660, h = 246;
        gfx_fill(x, y, w, h, 0x0A1A22);
        gfx_fill(x, y, w, 2, cyan); gfx_fill(x, y + h - 2, w, 2, cyan);
        gfx_fill(x, y, 2, h, cyan); gfx_fill(x + w - 2, y, 2, h, cyan);
        gfx_text(x + 28, y + 24, "[ WI-FI PASSWORD REQUIRED ]", 1, amber);
        ksnprintf(b, sizeof(b), "Network: \"%s\"   %s, channel %d, %s", wdefs[st->sel].ssid, band_text(wdefs[st->sel].band), wdefs[st->sel].chan, wdefs[st->sel].sec);
        gfx_text(x + 28, y + 58, b, 1, white);
        gfx_fill(x + 28, y + 92, w - 56, 36, 0x07131A);
        gfx_fill(x + 28, y + 92, w - 56, 1, cyan); gfx_fill(x + 28, y + 127, w - 56, 1, cyan);
        gfx_fill(x + 28, y + 92, 1, 36, cyan); gfx_fill(x + w - 29, y + 92, 1, 36, cyan);
        for (i = 0; i < st->pwlen; i++) gfx_text(x + 42 + i * 10, y + 102, "*", 1, white);
        gfx_fill(x + 42 + st->pwlen * 10, y + 103, 7, 15, cyan);
        if (st->err) gfx_text(x + 28, y + 142, "A password is required for this network.", 1, red);
        else gfx_text(x + 28, y + 142, "Type the password, then press Enter to connect.", 1, dim);
        gfx_text(x + 28, y + 186, "Enter: connect and save    Esc: cancel", 1, 0x9FC2C8);
        gfx_text(x + 28, y + 210, "The password is saved in /system/config.cfg and /home/user/wifi.txt", 1, dim);
    }
    gfx_present();
}

int wifi_manager(void) {
    struct WmState st;
    int done = 0, drawn = 0, idx;
    memset(&st, 0, sizeof(st));
    if (w_connected) { idx = find_def(w_ssid); if (idx >= 0) st.sel = idx; }
    while (!done) {
        int ev, dirty = 0;
        while ((ev = key_pop_event())) {
            dirty = 1;
            if (st.mode == 0) {
                if (ev == 27) { done = 1; break; }
                else if (ev == KM_UP) { if (st.sel > 0) st.sel--; }
                else if (ev == KM_DOWN) { if (st.sel < WIFI_NETS - 1) st.sel++; }
                else if (ev == '\n' || ev == KM_ENTER) {
                    if (wdefs[st.sel].secure) { st.mode = 1; st.pwlen = 0; st.pw[0] = 0; st.err = 0; }
                    else {
                        wifi_connect_to(st.sel, "");
                        ksnprintf(st.msg, sizeof(st.msg), "Connected to \"%s\". No password needed. Settings saved.", wdefs[st.sel].ssid);
                    }
                } else if (ev == 'r' || ev == 'R') {
                    st.msg[0] = 0;
                } else if (ev == 'd' || ev == 'D') {
                    if (w_connected) { wifi_disconnect(); ksnprintf(st.msg, sizeof(st.msg), "Disconnected. Saved network removed."); }
                    else ksnprintf(st.msg, sizeof(st.msg), "There is no connected network.");
                }
            } else {
                if (ev == 27) { st.mode = 0; st.err = 0; st.pwlen = 0; st.pw[0] = 0; }
                else if (ev == '\n' || ev == KM_ENTER) {
                    if (st.pwlen == 0) st.err = 1;
                    else {
                        wifi_connect_to(st.sel, st.pw);
                        ksnprintf(st.msg, sizeof(st.msg), "Connected to \"%s\". Password saved in /system/config.cfg and /home/user/wifi.txt", wdefs[st.sel].ssid);
                        st.mode = 0; st.err = 0;
                    }
                } else if (ev == '\b' || ev == KM_BACKSPACE) { if (st.pwlen > 0) { st.pwlen--; st.pw[st.pwlen] = 0; } }
                else if (ev >= 32 && ev < 127 && st.pwlen < 64) { st.pw[st.pwlen++] = (char)ev; st.pw[st.pwlen] = 0; }
            }
        }
        if (ui_mouse_moved()) { /* keep the app awake when the mouse moves */ }
        if (dirty || !drawn) { wifi_draw_ui(&st); drawn = 1; }
        input_frame_end();
        if (!done) hlt();
    }
    return w_connected;
}
