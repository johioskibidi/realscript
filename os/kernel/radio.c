/* RealOS radio settings: Wi-Fi (detection/probe only, no fake list) and Bluetooth. */
#include "os.h"

static const char *btd[] = { "RealPhone", "PixelBuds", "BT Keyboard", "Living Room Speaker" };
#define NBT ((int)(sizeof(btd) / sizeof(btd[0])))

/* No Wi-Fi connection and no fake SSID list (probe cores are in intelwifi.c, realtekwifi.c, athwifi.c, mtwifi.c, broadcomwifi.c, ralinkwifi.c and marvellwifi.c). */
int wifi_count(void) { return 0; }
const char *wifi_ssid_at(int i) { (void)i; return ""; }
int wifi_enabled(void) { return 0; }
void wifi_set_enabled(int on) { (void)on; }
int wifi_current_idx(void) { return -1; }
void wifi_connect(int i) { (void)i; }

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
