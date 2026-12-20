/* RealOS radio settings: Wi-Fi and Bluetooth panels (simulated radios - no hardware driver yet). */
#include "os.h"

static const char *ssids[] = { "RealNet-5G", "HomeWiFi", "CoffeeGuest", "Lab-2.4G", "Neighbour_2G" };
static const char *btd[] = { "RealPhone", "PixelBuds", "BT Keyboard", "Living Room Speaker" };
#define NSSID ((int)(sizeof(ssids) / sizeof(ssids[0])))
#define NBT ((int)(sizeof(btd) / sizeof(btd[0])))

int wifi_count(void) { return NSSID; }
const char *wifi_ssid_at(int i) { return i >= 0 && i < NSSID ? ssids[i] : ""; }
int wifi_enabled(void) { return setting_get_int("wifi_on", 1); }
void wifi_set_enabled(int on) {
    setting_set_int("wifi_on", on);
    if (!on) cfg_set("wifi_net", "");
}
int wifi_current_idx(void) {
    const char *v;
    int i;
    if (!wifi_enabled()) return -1;
    v = cfg_get("wifi_net", "");
    for (i = 0; i < NSSID; i++) if (streq(ssids[i], v)) return i;
    return -1;
}
void wifi_connect(int i) {
    if (!wifi_enabled()) wifi_set_enabled(1);
    if (i >= 0 && i < NSSID) cfg_set("wifi_net", ssids[i]);
    else cfg_set("wifi_net", "");
}

int bt_count(void) { return NBT; }
const char *bt_device_at(int i) { return i >= 0 && i < NBT ? btd[i] : ""; }
int bt_enabled(void) { return setting_get_int("bt_on", 1); }
void bt_set_enabled(int on) { setting_set_int("bt_on", on); }
static int bt_mask(void) { return atoi_simple(cfg_get("bt_paired", "0")); }
int bt_paired(int i) { return i >= 0 && i < NBT && (bt_mask() & (1 << i)) != 0; }
int bt_pair(int i) {
    int m;
    if (i < 0 || i >= NBT) return 0;
    if (!bt_enabled()) bt_set_enabled(1);
    m = bt_mask();
    m ^= 1 << i;
    {
        char b[16];
        ksnprintf(b, sizeof(b), "%d", m);
        cfg_set("bt_paired", b);
    }
    return (m & (1 << i)) != 0;
}
