/* RealOS kernel common header. No external libraries. */
#ifndef OS_H
#define OS_H

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int i32;
typedef unsigned long long u64;
typedef long long i64;
typedef signed short i16;
typedef unsigned char bool;
#define NULL ((void *)0)
#define true 1
#define false 0

struct BootInfo {
    u32 magic;
    u32 bootdrv;
    u32 fb_addr, fb_w, fb_h, fb_pitch, fb_bpp, font_addr, flags;
    u32 part_lba;    /* start LBA of the ROS partition, 0 for a whole-disk install */
};

#define BI_FLAG_UEFI 1   /* booted from USB by the UEFI loader: live mode */
#define BI_FLAG_RGB  2   /* framebuffer is RGB order (red in the low byte) */

extern struct BootInfo *bootinfo;

/* lib.c */
void *memcpy(void *d, const void *s, unsigned int n);
void *memset(void *d, int c, unsigned int n);
void *memmove(void *d, const void *s, unsigned int n);
int memcmp(const void *a, const void *b, unsigned int n);
unsigned int strlen(const char *s);
int strcmp(const char *a, const char *b);
int strncmp(const char *a, const char *b, unsigned int n);
char *strcpy(char *d, const char *s);
char *strncpy(char *d, const char *s, unsigned int n);
char *strcat(char *d, const char *s);
char *strchr(const char *s, int c);
char *strstr(const char *h, const char *n);
int streq(const char *a, const char *b);
int starts_with(const char *s, const char *p);
int ends_with(const char *s, const char *p);
int atoi_simple(const char *s);
void fmt_num(double v, char *out);            /* short number text, max 48 */
int kvsnprintf(char *out, int cap, const char *fmt, __builtin_va_list ap);
int ksnprintf(char *out, int cap, const char *fmt, ...);
void kprintf(const char *fmt, ...);
void kputs(const char *s);
void *kmalloc(u32 n);
void *kcalloc(u32 n);
void *krealloc(void *p, u32 n);
void kfree(void *p);
void heap_init(u32 base, u32 size);
void heap_stats(u32 *used, u32 *total);
u32 str_hash(const char *s);

/* io ports */
static inline void outb(u16 port, u8 v) { __asm__ volatile("outb %0, %1" : : "a"(v), "Nd"(port)); }
static inline u8 inb(u16 port) { u8 v; __asm__ volatile("inb %1, %0" : "=a"(v) : "Nd"(port)); return v; }
static inline void outw(u16 port, u16 v) { __asm__ volatile("outw %0, %1" : : "a"(v), "Nd"(port)); }
static inline u16 inw(u16 port) { u16 v; __asm__ volatile("inw %1, %0" : "=a"(v) : "Nd"(port)); return v; }
static inline void io_wait(void) { outb(0x80, 0); }
static inline void cli(void) { __asm__ volatile("cli"); }
static inline void sti(void) { __asm__ volatile("sti"); }
static inline void hlt(void) { __asm__ volatile("hlt"); }

/* gfx.c */
extern int gfx_w, gfx_h;
void gfx_init(void);
void gfx_backbuffer(void);
void gfx_present(void);
void gfx_target_screen(void);
u32 *gfx_target_row(int y);
u32 gfx_pack_rgb(u32 c);
u32 gfx_unpack_rgb(u32 p);
u32 rgb(u8 r, u8 g, u8 b);
u32 gfx_hex(const char *s, u32 def);
void gfx_setclip(int x, int y, int w, int h);
void gfx_noclip(void);
void gfx_px(int x, int y, u32 c);
void gfx_fill(int x, int y, int w, int h, u32 c);
void gfx_rect(int x, int y, int w, int h, u32 c);
void gfx_hline(int x, int y, int w, u32 c);
void gfx_vline(int x, int y, int h, u32 c);
void gfx_line(int x1, int y1, int x2, int y2, u32 c);
void gfx_line_t(int x1, int y1, int x2, int y2, u32 c, int t);
void gfx_circle(int cx, int cy, int r, u32 c);
void gfx_circle_fill(int cx, int cy, int r, u32 c);
void gfx_round(int x, int y, int w, int h, int r, u32 c);
void gfx_round_line(int x, int y, int w, int h, int r, u32 c);
void gfx_grad_v(int x, int y, int w, int h, u32 top, u32 bot);
void gfx_grad_h(int x, int y, int w, int h, u32 left, u32 right);
void gfx_text(int x, int y, const char *s, int scale, u32 c);
void gfx_text_bg(int x, int y, const char *s, int scale, u32 fg, u32 bg);
int gfx_text_w(const char *s, int scale);
void gfx_text_limit(int x, int y, const char *s, int scale, u32 c, int maxw);
void gfx_text_clip(int x, int y, const char *s, int scale, u32 c, int maxch);
void gfx_shadow(int x, int y, int w, int h);
void gfx_blit_bgr(int dx, int dy, int dw, int dh, const u8 *src, int sw, int sh, int stride, int bpp, int topdown);

/* input.c */
enum {
    KM_LEFT = 0x100, KM_RIGHT, KM_UP, KM_DOWN, KM_SPACE, KM_ENTER, KM_BACKSPACE,
    KM_DELETE, KM_ESCAPE, KM_TAB, KM_HOME, KM_END, KM_PAGEUP, KM_PAGEDOWN,
    KM_F1, KM_F2, KM_F3, KM_F4, KM_F5, KM_F6, KM_F7, KM_F8, KM_F9, KM_F10,
    KM_F11, KM_F12, KM_LSHIFT, KM_RSHIFT, KM_CTRL, KM_ALT, KM_INSERT, KM_PRINT
};
void input_init(void);
void input_frame_end(void);
int key_down(const char *name);
int key_pressed(const char *name);
int key_ctrl(void);
int key_shift(void);
int key_pop_event(void);
int key_pop_char(void);
int key_has_char(void);
void key_flush_chars(void);
int mouse_x(void);
int mouse_y(void);
int mouse_down(int button);
int mouse_clicked(int button);
int mouse_consumed(void);
int mouse_wheel(void);
int mouse_dx(void);
int mouse_dy(void);
extern volatile u32 g_ticks_100;
u32 ticks_ms(void);
void sleep_ms(u32 ms);
int input_pending(void);
void mouse_set_pos(int x, int y);

/* idt/pit in main.c or input.c */
void idt_init(void);

/* ata.c */
int ata_init(void);
int ata_present(void);
u32 ata_sectors(void);
const char *ata_model(void);
int disk_count(void);
int disk_select(int i);
int disk_active(void);
const char *disk_model_at(int i);
u32 disk_sectors_at(int i);
int disk_is_ahci(int i);
int ata_read(u32 lba, void *buf, u32 count);
int ata_write(u32 lba, const void *buf, u32 count);
void ata_flush(void);

/* fs.c */
enum { FS_MAXNODES = 256, FS_MAXNAME = 24 };
struct FsEntry { char name[28]; int isdir; u32 size; };
struct FsNode { u8 used, isdir; i16 parent; char name[24]; u8 *data; u32 size, cap; };
extern char fs_cwd[160];
extern int fs_installed;
int fs_init(void);
void fs_save(void);
int fs_write_disk(void);
int fs_write_disk_at(u32 base);
void fs_reload_default(void);
int fs_abs(const char *path, char *out, int outcap);
int fs_find(const char *path);
int fs_isdir(const char *path);
int fs_exists(const char *path);
int fs_mkdir(const char *path);
int fs_rmdir(const char *path);
int fs_remove(const char *path);
int fs_rename(const char *path, const char *newname);
int fs_chdir(const char *path);
int fs_list(const char *path, struct FsEntry *out, int max);
int fs_read(const char *path, u8 **out, u32 *len);       /* buffer must be kfree'd */
int fs_write(const char *path, const void *data, u32 len, int append);
int fs_append_text(const char *path, const char *text);
int fs_read_text(const char *path, char *out, int cap);  /* always NUL terminates */
int fs_write_text(const char *path, const char *text);
int fs_size(const char *path);
u32 fs_used_bytes(void);
int fs_total_files(void);
const char *fs_home(void);
const char *cfg_get(const char *key, const char *def);
void cfg_set(const char *key, const char *value);
extern char cfg_buf[160];
const char *fs_current_user(void);
void fs_set_user(const char *name);
int fs_add_user(const char *name);
int fs_del_user(const char *name);
int fs_user_count(void);
const char *fs_user_at(int i);

/* net.c */
int net_fetch(const char *url, u8 **out, u32 *outlen); /* 1 = ok, body must be kfree'd */
int net_init(void);                                     /* start the NIC if needed */
const char *net_mac_text(void);                         /* current MAC as text */
int net_mac_set(const char *spec);                      /* "default", "random" or aa:bb:cc:dd:ee:ff */

/* sound.c: AC'97 WAV playback */
int sound_play_file(const char *path);
int sound_play_wav(const u8 *data, u32 len);
void sound_stop(void);
int sound_playing(void);
void sound_poll(void);

/* video.c: uncompressed AVI playback */
struct VideoFrame { u32 off, len; };
struct Video {
    u8 *data; u32 len;
    int w, h, bits, topdown, stride, nframes, valid, has_strf;
    u32 us_per_frame, comp;
    struct VideoFrame fr[1024];
};
int video_open(struct Video *v, const char *path);
void video_close(struct Video *v);
int video_play(const char *path);

/* usb.c: UHCI host controller and USB Bluetooth (HCI) adapter */
int usb_init(void);
int bt_hw_present(void);
const char *bt_hw_addr(void);
const char *bt_hw_name(void);
void bt_hw_poll(void);

/* doom (os/doom): real id Software Doom 1.10 */
int doom_run(void);

/* python.c */
int python_run(const char *src, void (*out)(const char *text), char *err, int errcap);

/* script.c (native RealScript runtime) */
struct ScriptApp;
struct ScriptApp *script_open(const char *src, const char *path, char *err, int errcap);
void script_start(struct ScriptApp *a);
void script_frame(struct ScriptApp *a);
void script_close(struct ScriptApp *a);
void script_set_window(struct ScriptApp *a, int x, int y, int w, int h); /* client origin/size */
void script_set_active(struct ScriptApp *a, int active);
void script_set_arg(struct ScriptApp *a, const char *arg);
int script_exit_req(struct ScriptApp *a);
void script_set_title(struct ScriptApp *a, const char *t);
void script_info(struct ScriptApp *a, const char **title, int *w, int *h, int *is_gui);
int script_title(const char *src, char *out, int cap, int *w, int *h, int *is_gui);
const char *script_out(struct ScriptApp *a, int *len);
int script_done(struct ScriptApp *a);
void script_wants_exit(struct ScriptApp *a);

/* terminal.c */
enum { TERM_FULL = 0, TERM_WINDOW = 1 };
void term_reset(void);
void term_draw(int mode, int x, int y, int w, int h, int active);
void term_key(int ch);
void term_key_special(const char *name);
void term_exec(const char *line);
void term_print(const char *s);
void term_print_col(const char *s, u32 color);
void term_printf(const char *fmt, ...);
void term_prompt(void);

/* desktop.c */
extern int g_desktop;
extern volatile int g_quit;
extern volatile int g_reboot;
int boot_menu(void);            /* returns 0 = live, 1 = install */
void run_installer(void);
void desktop_start(void);
void desktop_iteration(void);
void desktop_shutdown(void);
int app_open(const char *name_or_path);
int app_launch(const char *app, const char *arg);
void app_close_all(void);
int app_is_open(void);
void app_tick_all(int dt_ms);
void wm_draw(void);
int wm_handle_input(void);
int wm_active_click_flag(void);
extern struct ScriptApp *g_apps[8];
extern int g_app_count;
void boot_splash(void);
void installer_request(void);
extern int g_installer_wanted;

/* settings / simulated radios */
int wifi_current_idx(void);
const char *wifi_ssid_at(int i);
int wifi_count(void);
void wifi_connect(int i);
void wifi_set_enabled(int on);
int wifi_enabled(void);
int bt_enabled(void);
void bt_set_enabled(int on);
const char *bt_device_at(int i);
int bt_count(void);
int bt_pair(int i);
int bt_paired(int i);
int setting_toggle(const char *key, int def);
int setting_get_int(const char *key, int def);
void setting_set_int(const char *key, int v);

/* util */
double ksin(double x), kcos(double x), ksqrt(double x), kpow(double a, double b), kfloor(double x), kfabs(double x);
u32 rtc_read(void);             /* packed YYYYMMDDHHMMSS */
void rtc_parts(int *year, int *month, int *day, int *hour, int *min, int *sec);
u32 random_u32(void);
double script_random(double lo, double hi);
void shutdown_machine(void);
void reboot_machine(void);

/* ---- ROS (RealOS) 1.0.0 additions ---- */
#include "rosver.h"
extern int g_appmode;
extern int g_drive;
extern char fat_cwd[160];
extern volatile u32 g_loop_count;
extern volatile int g_cpu_pct;
int term_exec_capture(const char *line, char *out, int cap);
int term_read_line(const char *prompt, char *out, int cap, int mask);
void term_full_redraw(void);
int ros_run_file(const char *path);
void ros_app_iteration(void);
void editor_open(const char *path);
int browser_open(const char *arg);
int desktop_running(void);
/* net additions */
int net_dhcp(void);
u32 net_my_ip(void);
const char *net_ip_text(void);
const char *net_link_text(void);
const char *net_nic_name(void);
int tcp_listen(int port);
void tcp_unlisten(int port);
int tcp_accept(int port);
int tcp_conn_state(int c);
int tcp_avail(int c);
int tcp_read(int c, void *buf, int max);
int tcp_write(int c, const void *data, int len);
void tcp_close(int c);
int tcp_connect(u32 ip, u16 port);
u32 net_resolve(const char *host);
int net_http_get(const char *url, u8 **out, u32 *len);
void net_poll(void);
/* ssh */
int ssh_enabled(void);
int ssh_start(void);
void ssh_stop(void);
void ssh_poll(void);
/* ftp */
int ftp_running(void);
int ftp_start(const char *user, const char *pass);
void ftp_stop(void);
void ftp_poll(void);
/* usb storage + fat */
int usb_msc_present(void);
const char *usb_msc_name(void);
u32 usb_msc_sectors(void);
int usb_msc_read(u32 lba, void *buf, u32 count);
int usb_poll_hotplug(void);
int fat_mounted(void);
const char *fat_label(void);
int fat_type(void);
u32 fat_capacity_mb(void);
int fat_count_files(void);
int fat_list(const char *path, struct FsEntry *out, int max);
int fat_exists(const char *path);
int fat_isdir(const char *path);
int fat_chdir(const char *path);
int fat_read(const char *path, u8 **out, u32 *len);
/* hardware event toast */
void toast_usb(const char *drive, const char *name, const char *label, u32 mb, int ftype, int files);
int toast_active(void);
void toast_draw(void);
void toast_tick(void);
int toast_click(int mx, int my);
void toast_dismiss(void);
/* dos runner */
int dos_run(const char *path);
/* sound */
int sound_play_tone(void);
int fat_mount(void);
void ros_toast_action(int a);
const char *net_gw_text(void);
const char *net_dns_text(void);
/* cleared by main loop on app close */
int script_close_app_hook(void);
/* UI cursor (Ctrl+Alt+G enables it) */
int ui_cursor_enabled(void);
void ui_cursor_enable(void);
void ui_hotkey_poll(void);
void ui_cursor_draw(void);
int ui_mouse_moved(void);
/* Wi-Fi manager */
void wifi_init(void);
int wifi_manager(void);
const char *wifi_status_line(void);
const char *wifi_short_status(void);
const char *wifi_hw_name(void);
int wifi_hw_present(void);
const char *wifi_connected_ssid(void);
int wifi_is_connected(void);
void wifi_cli_status(void);
void wifi_cli_list(void);
void wifi_cli_off(void);

/* Intel Wi-Fi driver core: PCI probe only, no firmware load and no connection */
void intel_wifi_probe(void);
int intel_wifi_present(void);
int intel_wifi_probe_ok(void);
const char *intel_wifi_name(void);
const char *intel_wifi_hw_line(void);
const char *intel_wifi_status(void);
const char *intel_wifi_firmware_name(void);

/* Realtek Wi-Fi driver core: PCI probe only, no firmware load and no connection */
void realtek_wifi_probe(void);
int realtek_wifi_present(void);
int realtek_wifi_probe_ok(void);
const char *realtek_wifi_name(void);
const char *realtek_wifi_hw_line(void);
const char *realtek_wifi_status(void);
const char *realtek_wifi_firmware_name(void);

/* Qualcomm Atheros Wi-Fi driver core: PCI probe only, no firmware load and no connection */
void atheros_wifi_probe(void);
int atheros_wifi_present(void);
int atheros_wifi_probe_ok(void);
const char *atheros_wifi_name(void);
const char *atheros_wifi_hw_line(void);
const char *atheros_wifi_status(void);
const char *atheros_wifi_firmware_name(void);

/* MediaTek Wi-Fi driver core: PCI probe only, no firmware load and no connection */
void mediatek_wifi_probe(void);
int mediatek_wifi_present(void);
int mediatek_wifi_probe_ok(void);
const char *mediatek_wifi_name(void);
const char *mediatek_wifi_hw_line(void);
const char *mediatek_wifi_status(void);
const char *mediatek_wifi_firmware_name(void);

/* Broadcom Wi-Fi driver core: PCI probe only, no firmware load and no connection */
void broadcom_wifi_probe(void);
int broadcom_wifi_present(void);
int broadcom_wifi_probe_ok(void);
const char *broadcom_wifi_name(void);
const char *broadcom_wifi_hw_line(void);
const char *broadcom_wifi_status(void);
const char *broadcom_wifi_firmware_name(void);

/* Ralink Wi-Fi driver core: PCI probe only, no firmware load and no connection */
void ralink_wifi_probe(void);
int ralink_wifi_present(void);
int ralink_wifi_probe_ok(void);
const char *ralink_wifi_name(void);
const char *ralink_wifi_hw_line(void);
const char *ralink_wifi_status(void);
const char *ralink_wifi_firmware_name(void);

/* Marvell Wi-Fi driver core: PCI probe only, no firmware load and no connection */
void marvell_wifi_probe(void);
int marvell_wifi_present(void);
int marvell_wifi_probe_ok(void);
const char *marvell_wifi_name(void);
const char *marvell_wifi_hw_line(void);
const char *marvell_wifi_status(void);
const char *marvell_wifi_firmware_name(void);

/* Wi-Fi firmware staging: reads a firmware file into RAM, no card upload yet */
void wifi_fw_reset(void);
void wifi_fw_unload(void);
int wifi_fw_stage(const char *path);
int wifi_fw_stage_rel(const char *rel);
int wifi_fw_check_file(const char *path, char *out, int cap);
int wifi_fw_staged(void);
int wifi_fw_failed(void);
u32 wifi_fw_size(void);
const char *wifi_fw_path_name(void);
const char *wifi_fw_info_line(void);
void wifi_cli_firmware(void);

#endif

