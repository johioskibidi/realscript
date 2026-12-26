/* RealOS Wi-Fi firmware staging.
   Reads a real firmware file from the RealOS filesystem into RAM and checks
   the firmware header. This is the first step to a real Wi-Fi driver.
   It does NOT upload the firmware to the card, start the radio, scan, or
   connect. Status text must keep that clear. */
#include "os.h"

static u8 *fw_buf;
static u32 fw_len;
static char fw_path[96];
static int fw_state; /* 0 = none, 1 = staged, 2 = failed */
static char fw_msg[160];
static u32 fw_sig, fw_ver, fw_sub, fw_ram;

void wifi_fw_reset(void) {
    if (fw_buf) { kfree(fw_buf); fw_buf = 0; }
    fw_len = 0; fw_state = 0; fw_path[0] = 0; fw_msg[0] = 0;
    fw_sig = 0; fw_ver = 0; fw_sub = 0; fw_ram = 0;
}

int wifi_fw_stage(const char *path) {
    u8 *b = 0;
    u32 n = 0, sig, ver, sub, ram;
    wifi_fw_reset();
    if (!path || !path[0]) { fw_state = 2; ksnprintf(fw_msg, sizeof(fw_msg), "no firmware file listed for this card"); return 0; }
    strncpy(fw_path, path, sizeof(fw_path) - 1);
    fw_path[sizeof(fw_path) - 1] = 0;
    if (!fs_read(path, &b, &n)) {
        fw_state = 2;
        ksnprintf(fw_msg, sizeof(fw_msg), "%s not found in image", path);
        return 0;
    }
    if (n < 32) {
        kfree(b); fw_state = 2;
        ksnprintf(fw_msg, sizeof(fw_msg), "%s is too small (%u bytes)", path, n);
        return 0;
    }
    sig = (u32)b[0] | ((u32)b[1] << 8);
    ver = (u32)b[4] | ((u32)b[5] << 8);
    sub = b[6];
    ram = (u32)b[12] | ((u32)b[13] << 8);
    if ((sig & 0xFFF0u) != 0x92C0u && (sig & 0xFFF0u) != 0x88C0u) {
        kfree(b); fw_state = 2;
        ksnprintf(fw_msg, sizeof(fw_msg), "%s bad Realtek firmware signature 0x%x", path, sig);
        return 0;
    }
    if (ram == 0 || ram + 32 > n) {
        kfree(b); fw_state = 2;
        ksnprintf(fw_msg, sizeof(fw_msg), "%s bad RAM code size 0x%x for %u bytes", path, ram, n);
        return 0;
    }
    fw_buf = b; fw_len = n;
    fw_sig = sig; fw_ver = ver; fw_sub = sub; fw_ram = ram;
    fw_state = 1;
    ksnprintf(fw_msg, sizeof(fw_msg), "%s: %u bytes, v%u.%u, sig 0x%x, RAM code %u bytes",
              path, n, ver, sub, sig, ram);
    return 1;
}

int wifi_fw_check_file(const char *path, char *out, int cap) {
    u8 *b = 0;
    u32 n = 0, sig, ver, sub, ram;
    if (!path || !fs_read(path, &b, &n)) {
        if (out && cap > 0) ksnprintf(out, cap, "%s not found", path);
        return 0;
    }
    if (n < 32) {
        kfree(b);
        if (out && cap > 0) ksnprintf(out, cap, "%s too small (%u bytes)", path, n);
        return 0;
    }
    sig = (u32)b[0] | ((u32)b[1] << 8);
    ver = (u32)b[4] | ((u32)b[5] << 8);
    sub = b[6];
    ram = (u32)b[12] | ((u32)b[13] << 8);
    if (((sig & 0xFFF0u) != 0x92C0u && (sig & 0xFFF0u) != 0x88C0u) || ram == 0 || ram + 32 > n) {
        kfree(b);
        if (out && cap > 0) ksnprintf(out, cap, "%s bad header (sig 0x%x, ram 0x%x, %u bytes)", path, sig, ram, n);
        return 0;
    }
    kfree(b);
    if (out && cap > 0) ksnprintf(out, cap, "%s: %u bytes, v%u.%u, sig 0x%x, RAM code %u bytes (header OK)", path, n, ver, sub, sig, ram);
    return 1;
}

int wifi_fw_stage_rel(const char *rel) {
    char fp[128];
    if (!rel || !rel[0]) return 0;
    if (!strchr(rel, '/') || strchr(rel, ' ')) return 0;
    ksnprintf(fp, sizeof(fp), "/system/firmware/%s", rel);
    return wifi_fw_stage(fp);
}

void wifi_fw_unload(void) { wifi_fw_reset(); }
int wifi_fw_staged(void) { return fw_state == 1; }
int wifi_fw_failed(void) { return fw_state == 2; }
u32 wifi_fw_size(void) { return fw_len; }
const char *wifi_fw_path_name(void) { return fw_path; }
const char *wifi_fw_info_line(void) { return fw_msg; }
