/* ROS (RealOS) 1.0.0 terminal and shell. */
#include "os.h"

#define T_LINES 400
#define T_COLS 122
static char tline[T_LINES][T_COLS + 1];
static u32 tcolor[T_LINES];
static int tcount;
static char tinput[240];
static int tinlen;
static char history[24][200];
static int hcount, hpos;
static u32 tcur_col = 0xDDEFF2;
static int cap_on;
static char capbuf[16384];
static int cap_len;

static const u32 C_BG = 0x07131A;
static const u32 C_BAR = 0x0A1A22;
static const u32 C_TEXT = 0xDDEFF2;
static const u32 C_DIM = 0x7FA3AD;
static const u32 C_CYAN = 0x7FE6EA;
static const u32 C_GREEN = 0x6EE7A0;
static const u32 C_YELLOW = 0xF2CF6B;
static const u32 C_RED = 0xFF7B72;
static const u32 C_BLUE = 0x7FB8FF;

/* ---------------- output capture ---------------- */
static void term_out_raw(const char *s) {
    if (cap_on) {
        int l = (int)strlen(s);
        if (cap_len + l < (int)sizeof(capbuf) - 2) { memcpy(capbuf + cap_len, s, (unsigned int)l); cap_len += l; capbuf[cap_len] = '\n'; capbuf[cap_len + 1] = 0; cap_len++; }
        return;
    }
    while (*s) {
        char line[T_COLS + 1];
        int n = 0, last_space = -1;
        while (*s && *s != '\n' && n < T_COLS) {
            if (*s == '\t') { int k; for (k = 0; k < 4 && n < T_COLS; k++) line[n++] = ' '; s++; continue; }
            line[n++] = *s;
            if (*s == ' ') last_space = n;
            s++;
        }
        if (*s && *s != '\n' && n >= T_COLS && last_space > T_COLS / 2) {
            int back = n - last_space;
            s -= back;
            n = last_space;
        }
        line[n] = 0;
        if (tcount >= T_LINES) {
            memmove(tline[0], tline[1], (T_LINES - 1) * (T_COLS + 1));
            memmove(tcolor, tcolor + 1, (T_LINES - 1) * sizeof(u32));
            tcount = T_LINES - 1;
        }
        memcpy(tline[tcount], line, (unsigned int)n + 1);
        tcolor[tcount] = tcur_col;
        tcount++;
        if (*s == '\n') s++;
    }
}
void term_print(const char *s) { term_out_raw(s ? s : ""); }
void term_print_col(const char *s, u32 color) { u32 old = tcur_col; tcur_col = color; term_out_raw(s); tcur_col = old; }
void term_printf(const char *fmt, ...) {
    char b[1024];
    __builtin_va_list ap;
    __builtin_va_start(ap, fmt);
    kvsnprintf(b, sizeof(b), fmt, ap);
    __builtin_va_end(ap);
    term_out_raw(b);
}
static void prompt_text(char *out, int cap) {
    if (g_drive == 1) {
        if (fat_cwd[0]) ksnprintf(out, cap, "ros@%s:D:\\%s>", ROS_HOST, fat_cwd);
        else ksnprintf(out, cap, "ros@%s:D:\\>", ROS_HOST);
        return;
    }
    if (streq(fs_cwd, "/home/user")) ksnprintf(out, cap, "ros@%s:~$", ROS_HOST);
    else if (streq(fs_cwd, "/home/user/")) ksnprintf(out, cap, "ros@%s:~$", ROS_HOST);
    else ksnprintf(out, cap, "ros@%s:%s$", ROS_HOST, fs_cwd);
}
void term_reset(void) {
    tcount = 0; tinlen = 0; tinput[0] = 0; hcount = 0; hpos = 0; tcur_col = C_TEXT;
    cap_on = 0; cap_len = 0;
}

/* ---------------- drawing ---------------- */
static void draw_line(int x, int y, const char *s, int maxch, u32 col) {
    int i;
    for (i = 0; i < maxch && s[i]; i++) gfx_text_clip(x + i * 8, y, s + i, 1, col, 1);
}
static int prompt_len(void) {
    char p[80];
    prompt_text(p, sizeof(p));
    return (int)strlen(p);
}
static void term_draw_window(int x, int y, int w, int h, int active) {
    int pad = 12, rows, i, first, base;
    char prompt[120], full[400];
    gfx_fill(x, y, w, h, C_BG);
    rows = (h - 14 - 34) / 20;
    if (rows < 2) rows = 2;
    first = tcount > rows ? tcount - rows : 0;
    base = y + 10;
    for (i = first; i < tcount; i++) {
        int cols = (w - pad * 2) / 8;
        draw_line(x + pad, base, tline[i], cols, tcolor[i]);
        base += 20;
    }
    {
        int iy = y + h - 28, cols, start = 0, total, prefix;
        gfx_fill(x, iy - 6, w, 34, 0x0A1A22);
        gfx_fill(x, iy - 6, w, 1, 0x17333D);
        prompt_text(prompt, sizeof(prompt));
        ksnprintf(full, sizeof(full), "%s %s", prompt, tinput);
        cols = (w - 24) / 8;
        total = (int)strlen(full);
        prefix = prompt_len() + 1;
        /* keep the prompt visible, cut the input text on the left when long */
        if (total > cols) {
            if (total - prefix > cols - prefix) start = total - cols + prefix;
        }
        draw_line(x + 12, iy, full, prefix, C_GREEN);
        draw_line(x + 12 + prefix * 8, iy, full + prefix + start, cols - prefix, C_TEXT);
        if (active) {
            int cx = x + 12 + (prefix + (total - prefix - start)) * 8 + 1;
            gfx_fill(cx, iy + 1, 7, 15, C_CYAN);
        }
    }
}

/* Full-screen terminal: status bar like the ROS design. */
void term_draw(int mode, int x, int y, int w, int h, int active) {
    if (mode != TERM_FULL) { term_draw_window(x, y, w, h, active); return; }
    {
        int pad = 18, top = 62, bottom = 46, area_y, rows, i, first, base;
        int y2, mo, d, hh, mm, ss;
        u32 used = 0, total = 0;
        char l1[200], l2[200];
        gfx_target_screen();
        gfx_noclip();
        gfx_grad_v(0, 0, gfx_w, gfx_h, 0x06121A, 0x0A1B22);
        /* status bar */
        gfx_fill(0, 0, gfx_w, 54, C_BAR);
        gfx_fill(0, 54, gfx_w, 1, 0x1B3A44);
        ksnprintf(l1, sizeof(l1), "ROS (RealOS) // TERMINAL CORE v%s   |  HOST: %s  |  KERNEL: %s  |  NODES: 24,192 [OK]  |  SYNC: 99.998%%", ROS_VERSION, ROS_HOST, ROS_KERNEL);
        gfx_text_clip(16, 8, l1, 1, C_CYAN, (gfx_w - 32) / 8);
        heap_stats(&used, &total);
        rtc_parts(&y2, &mo, &d, &hh, &mm, &ss);
        {
            char bar[16], seg[90], rest[200];
            int fill = g_cpu_pct / 10, k, pos;
            if (fill < 0) fill = 0;
            if (fill > 12) fill = 12;
            for (k = 0; k < 12; k++) bar[k] = k < fill ? '#' : '.';
            bar[12] = 0;
            ksnprintf(seg, sizeof(seg), "[ CPU: [%s] %d%% ]", bar, g_cpu_pct);
            gfx_text(16, 29, seg, 1, C_CYAN);
            pos = 16 + (int)strlen(seg) * 8 + 10;
            ksnprintf(rest, sizeof(rest), "[ MEM: %u.%u MB / %u MB ]  [ NET: %s %s ]  [ LATENCY: <0.01ms ]  [ %02d:%02d:%02d ]",
                      used / (1024 * 1024), (used / (1024 * 1024)) % 10, total / (1024 * 1024),
                      net_link_text(), net_ip_text(), hh, mm, ss);
            gfx_text_limit(pos, 29, rest, 1, 0xA9D6DC, gfx_w - 10);
        }
        pad = 18; top = 62; bottom = 46;
        area_y = top + 10;
        rows = (h - top - bottom - 16) / 20;
        if (rows < 2) rows = 2;
        first = tcount > rows ? tcount - rows : 0;
        base = area_y;
        for (i = first; i < tcount; i++) {
            int cols = (gfx_w - pad * 2) / 8;
            draw_line(pad, base, tline[i], cols, tcolor[i]);
            base += 20;
        }
        /* input line */
        {
            char prompt[120], full[400];
            int iy = gfx_h - 38, cols, start = 0, total, prefix;
            gfx_fill(0, iy - 6, gfx_w, 44, C_BAR);
            gfx_fill(0, iy - 6, gfx_w, 1, 0x1B3A44);
            prompt_text(prompt, sizeof(prompt));
            ksnprintf(full, sizeof(full), "%s %s", prompt, tinput);
            cols = (gfx_w - 36) / 8;
            total = (int)strlen(full);
            prefix = prompt_len() + 1;
            if (total > cols && total - prefix > cols - prefix) start = total - cols + prefix;
            draw_line(18, iy, full, prefix, C_GREEN);
            draw_line(18 + prefix * 8, iy, full + prefix + start, cols - prefix, C_TEXT);
            if (active) {
                int cx = 18 + (prefix + (total - prefix - start)) * 8 + 1;
                gfx_fill(cx, iy + 1, 7, 15, C_CYAN);
            }
        }
    }
}
void term_full_redraw(void) {
    gfx_target_screen();
    gfx_noclip();
    term_draw(TERM_FULL, 0, 0, gfx_w, gfx_h, 1);
    if (toast_active()) toast_draw();
    gfx_present();
}

/* ---------------- history / keys ---------------- */
static void hist_add(const char *s) {
    if (!s || !*s) return;
    if (hcount > 0 && streq(history[hcount - 1], s)) { hpos = hcount; return; }
    if (hcount < 24) strncpy(history[hcount++], s, 199);
    else {
        memmove(history[0], history[1], 23 * 200);
        strncpy(history[23], s, 199);
    }
    hpos = hcount;
}
void term_key(int ch) {
    if (ch == '\n') {
        term_print("");
        term_exec(tinput);
        tinlen = 0; tinput[0] = 0;
    } else if (ch == '\b') {
        if (tinlen > 0) tinput[--tinlen] = 0;
    } else if (ch == 27) {
        tinlen = 0; tinput[0] = 0;
    } else if (ch == '\t') {
        if (tinlen < 230) { tinput[tinlen++] = ' '; tinput[tinlen++] = ' '; tinput[tinlen] = 0; }
    } else if (ch >= 32 && ch < 127) {
        if (tinlen < 230) { tinput[tinlen++] = (char)ch; tinput[tinlen] = 0; }
    } else if (ch == KM_UP) {
        if (hpos > 0) { hpos--; strncpy(tinput, history[hpos], 239); tinlen = (int)strlen(tinput); }
    } else if (ch == KM_DOWN) {
        if (hpos < hcount - 1) { hpos++; strncpy(tinput, history[hpos], 239); tinlen = (int)strlen(tinput); }
        else { hpos = hcount; tinlen = 0; tinput[0] = 0; }
    } else if (ch == KM_DELETE) {
        tinlen = 0; tinput[0] = 0;
    }
}

/* Run a command and capture its text output (used by SSH and FTP helpers). */
int term_exec_capture(const char *line, char *out, int cap) {
    int old_on = cap_on, old_len = cap_len;
    char *save = (char *)kmalloc((u32)old_len + 1);
    if (save && old_len) memcpy(save, capbuf, (u32)old_len);
    cap_on = 1;
    cap_len = 0; capbuf[0] = 0;
    term_exec(line);
    cap_on = old_on;
    {
        int n = cap_len;
        if (n > cap - 1) n = cap - 1;
        if (n > 0) memcpy(out, capbuf, (u32)n);
        out[n] = 0;
        cap_len = old_len;
        if (save) { if (old_len) memcpy(capbuf, save, (u32)old_len); kfree(save); }
        capbuf[old_len] = 0;
    }
    return 1;
}

/* Read one line at the terminal input row. mask != 0 hides the typed text. */
int term_read_line(const char *prompt, char *out, int cap, int mask) {
    char buf[200];
    char shown[240];
    int n = 0;
    for (;;) {
        int ev;
        while ((ev = key_pop_event())) {
            if (ev == '\n') { out[n < cap ? n : cap - 1] = 0; return 1; }
            if (ev == '\b') { if (n > 0) n--; }
            if (ev == 27) { out[0] = 0; return 0; }
            if (ev >= 32 && ev < 127 && n < cap - 1 && n < 190) buf[n++] = (char)ev;
        }
        buf[n] = 0;
        gfx_target_screen(); gfx_noclip();
        {
            int iy = gfx_h - 38;
            int cols = (gfx_w - 36) / 8, i, k;
            char line[400];
            if (mask) { for (i = 0; i < n; i++) shown[i] = '*'; shown[n] = 0; }
            else strncpy(shown, buf, 199), shown[199] = 0;
            ksnprintf(line, sizeof(line), "%s%s", prompt, shown);
            gfx_fill(0, iy - 6, gfx_w, 44, C_BAR);
            gfx_fill(0, iy - 6, gfx_w, 1, 0x1B3A44);
            for (i = 0, k = 0; line[i] && k < cols; i++, k++) gfx_text_clip(18 + k * 8, iy, line + i, 1, i < (int)strlen(prompt) ? C_GREEN : C_TEXT, 1);
            gfx_fill(18 + (i < cols ? i : cols) * 8 + 1, iy + 1, 7, 15, C_CYAN);
            if (toast_active()) toast_draw();
            gfx_present();
        }
        input_frame_end();
        hlt();
    }
}

/* ---------------- command helpers ---------------- */
static void print_help(void) {
    term_print_col("ROS (RealOS) Terminal - command list", C_CYAN);
    term_print_col("Files and folders (R: RealOS drive)", C_BLUE);
    term_print("  ls [path]        list files             cd <path>       change folder");
    term_print("  pwd              show current folder   drives          list drives");
    term_print("  ctfile <file>    create a file         dlfile <file>   delete a file");
    term_print("  ctfolder <dir>   create a folder       dlfolder <dir>  delete a folder");
    term_print("  mkdir, rmdir, rm, touch, cat, cp, mv   also work");
    term_print("  edit <file>      edit a file in the text editor (full screen)");
    term_print("  echo <text> > <file>                    write a file (>> adds to the end)");
    term_print_col("Drives and USB", C_BLUE);
    term_print("  switchdrive D    use the USB drive      switchdrive R   back to RealOS drive");
    term_print("  drives           show R: and D:         usb             show USB storage");
    term_print_col("Programs, apps and games", C_BLUE);
    term_print("  realscript <file.rs> run    run a RealScript app (UI apps open full screen)");
    term_print("  run <file.rs>    same as realscript <file.rs> run");
    term_print("  startbrowser [url]          open the ROS web browser");
    term_print("  dos start <file.exe>        run a DOS program or game from this folder");
    term_print("  python <file.py> [run]      run a Python script");
    term_print("  files, settings, chess, pong, snake, tictactoe, calc, games, guide");
    term_print("  startdesktop     start the window desktop   startdesktopauto  desktop on boot");
    term_print_col("Network", C_BLUE);
    term_print("  netinfo / ip     show the real network card (e1000, rtl8139, virtio-net), IP and gateway");
    term_print("  wifi             scan 2.4/5 GHz networks, select with arrows, connect and save");
    term_print("  mac              show the MAC address   netmac [default|random|aa:bb:..]");
    term_print("  sshenable        start the SSH server (port 22) and accept logins");
    term_print("  sshdisable       stop the SSH server    sshstatus       show SSH state");
    term_print("  startfileserver  start the FTP server on port 21 (asks user and password)");
    term_print("  stopfileserver   stop the FTP server    ftpstatus       show FTP state");
    term_print_col("System", C_BLUE);
    term_print("  help  clear  history  version  date  time  whoami  users  adduser  deluser  su");
    term_print("  sysinfo | neofetch | free | df | apps | uname | wifi | bluetooth");
    term_print("  play <file.wav>  stopsound  playvideo <file.avi>");
    term_print("  install (live CD)   shutdown   reboot");
}
static void cmd_ls(const char *path) {
    struct FsEntry ents[96];
    int n, i;
    if (g_drive == 1) {
        n = fat_list(path, ents, 96);
        if (n == -1) { term_printf("I cannot find '%s' on D:.", path); return; }
        if (n == -2) { term_printf("'%s' is not a folder.", path); return; }
        if (n == 0) { term_print_col("  (empty folder)", C_DIM); return; }
        for (i = 0; i < n; i++) {
            char line[120];
            if (ents[i].isdir) { ksnprintf(line, sizeof(line), "  %s/", ents[i].name); term_print_col(line, C_CYAN); }
            else {
                int nl = ksnprintf(line, sizeof(line), "  %s", ents[i].name);
                while (nl < 28 && nl < 100) line[nl++] = ' ';
                ksnprintf(line + nl, sizeof(line) - (u32)nl, "%u bytes", ents[i].size);
                term_print(line);
            }
        }
        return;
    }
    n = fs_list(path, ents, 96);
    if (n == -1) { term_printf("I cannot find '%s'.", path); return; }
    if (n == -2) { term_printf("'%s' is not a folder.", path); return; }
    if (n == 0) { term_print_col("  (empty folder)", C_DIM); return; }
    for (i = 0; i < n; i++) {
        char line[120];
        if (ents[i].isdir) {
            ksnprintf(line, sizeof(line), "  %s/", ents[i].name);
            term_print_col(line, C_CYAN);
        } else {
            int nl = ksnprintf(line, sizeof(line), "  %s", ents[i].name);
            while (nl < 28 && nl < 100) line[nl++] = ' ';
            ksnprintf(line + nl, sizeof(line) - (u32)nl, "%u bytes", ents[i].size);
            term_print(line);
        }
    }
}
static void cmd_cat(const char *path) {
    u8 *buf = NULL; u32 len = 0;
    if (g_drive == 1) { if (!fat_read(path, &buf, &len)) { term_printf("I cannot read '%s' on D:.", path); return; } }
    else if (!fs_read(path, &buf, &len)) { term_printf("I cannot read '%s'.", path); return; }
    {
        u32 i, start = 0;
        for (i = 0; i <= len; i++) {
            if (i == len || buf[i] == '\n') {
                char tmp[600];
                u32 n = i - start;
                if (n > sizeof(tmp) - 1) n = sizeof(tmp) - 1;
                memcpy(tmp, buf + start, n); tmp[n] = 0;
                if (n && tmp[n - 1] == '\r') tmp[n - 1] = 0;
                term_print(tmp);
                start = i + 1;
            }
        }
        if (len > 0 && buf[len - 1] != '\n') term_print("");
    }
    kfree(buf);
}
static const char *ip_str(u32 ip) {
    static char b[20];
    ksnprintf(b, sizeof(b), "%u.%u.%u.%u", (ip >> 24) & 255, (ip >> 16) & 255, (ip >> 8) & 255, ip & 255);
    return b;
}
static void cmd_netinfo(void) {
    int ok = net_init();
    term_print_col("ROS (RealOS) network", C_CYAN);
    if (!ok) {
        term_print("  Network card: none found. Supported: Intel e1000/e1000e, Realtek RTL8139, virtio-net.");
        term_print("  Add one in QEMU with: -nic user,model=e1000 (or model=rtl8139, or model=virtio-net-pci)");
        term_print("  Wi-Fi: no Wi-Fi radio is available on this network card.");
        return;
    }
    term_printf("  Ethernet    %s (real PCI driver)", net_nic_name());
    term_printf("  MAC address %s", net_mac_text());
    term_printf("  Link        %s", net_link_text());
    term_printf("  IP address  %s   (DHCP)", net_ip_text());
    term_printf("  Gateway     %s", net_gw_text());
    term_printf("  DNS server  %s", net_dns_text());
    term_printf("  Wi-Fi       %s", wifi_status_line());
}
static void cmd_users(void) {
    int i, n = fs_user_count();
    term_printf("Users on ROS (RealOS) (%d):", n);
    for (i = 0; i < n; i++) {
        char line[64];
        ksnprintf(line, sizeof(line), "  %s%s", fs_user_at(i), streq(fs_user_at(i), fs_current_user()) ? "  (current)" : "");
        term_print_col(line, streq(fs_user_at(i), fs_current_user()) ? C_GREEN : C_TEXT);
    }
}
static void cmd_drives(void) {
    term_print_col("Drives", C_CYAN);
    term_printf("  R:  RealOS drive (RealFS, %d files, %u bytes) %s", fs_total_files(), fs_used_bytes(), g_drive == 0 ? "*" : "");
    if (fat_mounted()) {
        char fl[80];
        ksnprintf(fl, sizeof(fl), "%s", fat_label()[0] ? fat_label() : "NO NAME");
        term_printf("  D:  USB storage \"%s\" (%u MB, FAT%d, %d files) %s", usb_msc_name(), fat_capacity_mb(), fat_type(), fat_count_files(), g_drive == 1 ? "*" : "");
    } else {
        term_print_col("  D:  no USB storage mounted", C_DIM);
    }
}
static void cmd_sysinfo(void) {
    u32 used, total;
    heap_stats(&used, &total);
    term_print_col("ROS (RealOS) system information", C_CYAN);
    term_printf("  System      %s %s (32-bit x86, native kernel)", ROS_NAME, ROS_VERSION);
    term_printf("  Boot mode   %s", fs_installed ? "installed on hard disk" : "live CD (RAM disk)");
    term_printf("  User        %s@%s", fs_current_user(), ROS_HOST);
    term_printf("  Display     %dx%d 32-bit linear framebuffer", gfx_w, gfx_h);
    term_printf("  Memory      %u KB used / %u KB heap", used / 1024, total / 1024);
    term_printf("  Disk        %s", ata_present() ? ata_model() : "no ATA disk found");
    if (ata_present()) term_printf("  Disk size   %u sectors (%u MB)", ata_sectors(), (ata_sectors() / 2048));
    term_printf("  Filesystem  RealFS, %d files, %u bytes used", fs_total_files(), fs_used_bytes());
    term_printf("  Network     %s  %s", net_link_text(), net_ip_text());
    term_printf("  USB storage %s", usb_msc_present() ? usb_msc_name() : "none");
    term_printf("  RealScript  runtime in ROM, examples in /examples (%s)", cfg_get("rsver", "1.15.4"));
    term_printf("  Uptime      %u seconds", g_ticks_100 / 100);
}
static void cmd_neofetch(void) {
    u32 used, total;
    heap_stats(&used, &total);
    term_print_col("   ____   ___  ____  ", C_CYAN);
    term_print_col("  |  _ \\ / _ \\/ ___| ", C_CYAN);
    term_print_col("  | |_) | | | \\___ \\ ", C_CYAN);
    term_print_col("  |  _ <| |_| |___) |", C_BLUE);
    term_print_col("  |_| \\_\\\\___/|____/ ", C_BLUE);
    term_printf("  ROS (RealOS) %s", ROS_VERSION);
    term_printf("  Host      %s@%s", fs_current_user(), ROS_HOST);
    term_printf("  Kernel    %s", ROS_KERNEL);
    term_printf("  Mode      %s", fs_installed ? "installed on disk" : "live CD (RAM disk)");
    term_printf("  Memory    %u KB used of %u KB", used / 1024, total / 1024);
    term_printf("  Network   %s %s", net_link_text(), net_ip_text());
    term_printf("  Drive     %s", g_drive == 1 ? "D: USB storage" : "R: RealOS drive");
    term_printf("  Shell     rsh, RealScript apps: /system/apps");
}
static void cmd_ssh(const char *arg) {
    if (streq(arg, "off") || streq(arg, "disable") || streq(arg, "stop")) {
        ssh_stop();
        term_print("SSH server is off.");
        return;
    }
    if (streq(arg, "status")) {
        if (ssh_enabled()) term_printf("SSH server: ON, port 22. Try: ssh ros@%s", net_ip_text());
        else term_print("SSH server: OFF. Type sshenable to start it.");
        return;
    }
    if (ssh_start()) {
        term_print_col("SSH server is ON (port 22).", C_GREEN);
        term_printf("From a computer on the same Wi-Fi/Ethernet: ssh ros@%s", net_ip_text());
        term_print("Log in with any user name and press Enter for the password.");
        term_print("Type sshdisable to stop the server.");
    } else {
        term_print_col("I could not start SSH. Check the network card with: netinfo", C_RED);
    }
}
static void cmd_ftp(void) {
    char user[64], pass[64], use[64], pr[64];
    term_print("Start the ROS file server (FTP on port 21).");
    term_print("Press Enter on both lines to allow no user name and no password.");
    term_read_line("User name: ", user, sizeof(user), 0);
    term_read_line("Password:  ", pass, sizeof(pass), 1);
    if (!user[0] && pass[0]) {
        strcpy(use, "user");
        term_print("The user name was empty, so I set the user name to: user");
    } else strcpy(use, user);
    strcpy(pr, pass);
    if (ftp_start(use, pr)) {
        if (!use[0] && !pr[0]) {
            term_print_col("FTP server is ON (port 21). No user name and no password (anonymous).", C_GREEN);
        } else {
            term_printf("FTP server is ON (port 21). User: %s", use[0] ? use : "(empty)");
            term_print(pr[0] ? "Password: (the password you entered)" : "Password: (empty)");
        }
        term_printf("Connect from the same network: ftp %s", net_ip_text());
        term_print("Type stopfileserver to stop the server.");
    } else {
        term_print_col("I could not start the FTP server. Check the network card with: netinfo", C_RED);
    }
}

/* ---------------- command execution ---------------- */
static char cap_tmp[16384];
void term_exec(const char *linein) {
    char line[240], argbuf[240], *argv[16];
    int argc = 0, i;
    char prompt[120];
    char redir = 0, *redirfile = NULL;
    const char *p;
    if (!linein) return;
    strncpy(line, linein, 238); line[238] = 0;
    p = line;
    while (*p == ' ' || *p == '\t') p++;
    if (!*p) return;
    strcpy(line, p);
    hist_add(line);
    prompt_text(prompt, sizeof(prompt));
    if (!cap_on) {
        char tr[400];
        ksnprintf(tr, sizeof(tr), "%s %s", prompt, line);
        tcur_col = C_GREEN;
        term_out_raw(tr);
        tcur_col = C_TEXT;
    }
    strncpy(argbuf, line, 239); argbuf[239] = 0;
    {
        char *q = argbuf;
        while (*q && argc < 16) {
            while (*q == ' ' || *q == '\t') q++;
            if (!*q) break;
            if (*q == '"') {
                q++;
                argv[argc++] = q;
                while (*q && *q != '"') q++;
                if (*q) *q++ = 0;
            } else {
                argv[argc++] = q;
                while (*q && *q != ' ' && *q != '\t') q++;
                if (*q) *q++ = 0;
            }
        }
    }
    if (argc == 0) return;
    for (i = 0; i < argc; i++) {
        if (streq(argv[i], ">") || streq(argv[i], ">>")) {
            if (g_drive == 1) { term_print("The D: drive is read-only. Switch to R: first."); return; }
            redir = streq(argv[i], ">>") ? 2 : 1;
            if (i + 1 < argc) redirfile = argv[i + 1];
            argc = i;
            break;
        }
    }
    cap_len = 0; capbuf[0] = 0;
    if (redir && redirfile) { cap_on = 1; }
    {
        const char *c = argv[0];
        if (streq(c, "help") || streq(c, "?")) print_help();
        else if (streq(c, "clear") || streq(c, "cls")) { tcount = 0; }
        else if (streq(c, "ls") || streq(c, "dir")) cmd_ls(argc >= 2 ? argv[1] : ".");
        else if (streq(c, "cd")) {
            if (argc < 2) { if (g_drive == 1) term_print("D:\\"); else term_print(fs_home()); }
            else if (g_drive == 1) { if (!fat_chdir(argv[1])) term_printf("I cannot go to '%s' on D:.", argv[1]); }
            else if (!fs_chdir(argv[1])) term_printf("I cannot go to '%s'.", argv[1]);
        }
        else if (streq(c, "pwd")) {
            if (g_drive == 1) term_printf("D:\\%s", fat_cwd);
            else term_print(fs_cwd);
        }
        else if (streq(c, "ctfile") || streq(c, "touch")) {
            if (argc < 2) term_print("Use: ctfile <file>");
            else if (g_drive == 1) term_print("The D: drive is read-only. Switch to R: first.");
            else if (fs_exists(argv[1])) term_printf("%s already exists.", argv[1]);
            else if (fs_write_text(argv[1], "")) term_printf("Created file %s.", argv[1]);
            else term_printf("I could not make '%s'.", argv[1]);
        }
        else if (streq(c, "ctfolder") || streq(c, "mkdir")) {
            if (argc < 2) term_print("Use: ctfolder <folder>");
            else if (g_drive == 1) term_print("The D: drive is read-only. Switch to R: first.");
            else if (fs_mkdir(argv[1])) term_printf("Created folder %s.", argv[1]);
            else term_printf("I could not make the folder '%s'. It may already exist.", argv[1]);
        }
        else if (streq(c, "dlfile") || streq(c, "rm") || streq(c, "del") || streq(c, "delete")) {
            if (argc < 2) term_print("Use: dlfile <file>");
            else if (g_drive == 1) term_print("The D: drive is read-only. Switch to R: first.");
            else if (fs_remove(argv[1])) term_printf("Deleted file %s.", argv[1]);
            else term_printf("I could not delete '%s'.", argv[1]);
        }
        else if (streq(c, "dlfolder") || streq(c, "rmdir") || streq(c, "ddir") || streq(c, "rdir")) {
            if (argc < 2) term_print("Use: dlfolder <folder>");
            else if (g_drive == 1) term_print("The D: drive is read-only. Switch to R: first.");
            else if (fs_rmdir(argv[1])) term_printf("Deleted folder %s.", argv[1]);
            else term_printf("I could not delete the folder '%s'. It may not exist or is not empty.", argv[1]);
        }
        else if (streq(c, "cat") || streq(c, "type")) {
            if (argc < 2) term_print("Use: cat <file>");
            else cmd_cat(argv[1]);
        }
        else if (streq(c, "echo")) {
            const char *rest = line + 4;
            while (*rest == ' ') rest++;
            term_print(rest);
        }
        else if (streq(c, "write")) {
            if (argc >= 3) term_print(argv[2]);
            else term_print("Use: write <file> <text>   or: echo <text> > <file>");
        }
        else if (streq(c, "cp")) {
            u8 *buf; u32 len;
            if (argc < 3) term_print("Use: cp <file> <newfile>");
            else if (g_drive == 1) {
                if (!fat_read(argv[1], &buf, &len)) term_printf("I cannot read '%s' on D:.", argv[1]);
                else { if (fs_write(argv[2], buf, len, 0)) term_printf("Copied %s to %s.", argv[1], argv[2]); else term_printf("I could not write '%s'.", argv[2]); kfree(buf); }
            }
            else if (!fs_read(argv[1], &buf, &len)) term_printf("I cannot read '%s'.", argv[1]);
            else { if (fs_write(argv[2], buf, len, 0)) term_printf("Copied %s to %s.", argv[1], argv[2]); else term_printf("I could not write '%s'.", argv[2]); kfree(buf); }
        }
        else if (streq(c, "mv") || streq(c, "rename")) {
            if (argc < 3) term_print("Use: mv <file> <newname>");
            else if (g_drive == 1) term_print("The D: drive is read-only. Switch to R: first.");
            else if (fs_rename(argv[1], argv[2])) term_printf("Renamed %s to %s.", argv[1], argv[2]);
            else term_printf("I could not rename '%s'.", argv[1]);
        }
        else if (streq(c, "edit") || streq(c, "editor")) {
            const char *f = argc >= 2 ? argv[1] : "";
            if (g_drive == 1 || !f[0]) {
                if (g_drive == 1) term_print("You can read D: files. Switch to R: to edit, or copy the file: cp name.rs edit.rs");
                else term_print("Use: edit <file>");
            } else {
                if (!fs_exists(f)) fs_write_text(f, "");
                term_print("Opening the ROS text editor. Ctrl+S saves, Esc saves and closes.");
                term_full_redraw();
                editor_open(f);
                term_full_redraw();
            }
        }
        else if (streq(c, "drives")) cmd_drives();
        else if (streq(c, "switchdrive")) {
            if (argc < 2) term_print("Use: switchdrive R   or   switchdrive D");
            else {
                char d = argv[1][0];
                if (d >= 'a' && d <= 'z') d = (char)(d - 32);
                if (d == 'R') { g_drive = 0; term_print("Now on drive R: (RealOS drive)."); }
                else if (d == 'D') {
                    if (!fat_mounted()) term_print("Drive D: is not ready. Connect a USB storage device first.");
                    else { g_drive = 1; term_print("Now on drive D: (USB storage)."); }
                } else term_print("Use: switchdrive R   or   switchdrive D");
            }
        }
        else if (streq(c, "startbrowser") || streq(c, "browser") || streq(c, "web")) {
            const char *a = argc >= 2 ? argv[1] : "";
            term_full_redraw();
            browser_open(a);
            term_full_redraw();
        }
        else if (streq(c, "sshenable")) cmd_ssh("on");
        else if (streq(c, "sshdisable")) cmd_ssh("off");
        else if (streq(c, "sshstatus")) cmd_ssh("status");
        else if (streq(c, "startfileserver")) cmd_ftp();
        else if (streq(c, "stopfileserver")) { ftp_stop(); term_print("FTP server is off."); }
        else if (streq(c, "ftpstatus")) {
            if (ftp_running()) term_printf("FTP server: ON, port 21. Try: ftp %s", net_ip_text());
            else term_print("FTP server: OFF. Type startfileserver to start it.");
        }
        else if (streq(c, "netinfo") || streq(c, "ip") || streq(c, "ifconfig")) cmd_netinfo();
        else if (streq(c, "wifi")) {
            if (argc >= 2 && streq(argv[1], "status")) wifi_cli_status();
            else if (argc >= 2 && streq(argv[1], "scan") || argc >= 2 && streq(argv[1], "list")) wifi_cli_list();
            else if (argc >= 2 && streq(argv[1], "off") || argc >= 2 && streq(argv[1], "disable")) wifi_cli_off();
            else if (argc >= 2 && streq(argv[1], "help")) {
                term_print("Use: wifi                open the Wi-Fi manager (scan 2.4/5 GHz, arrows, password)");
                term_print("     wifi scan           list the detected networks");
                term_print("     wifi status         show the saved network and state");
                term_print("     wifi off            disconnect and remove the saved network");
            } else if (cap_on) {
                wifi_cli_status();
            } else {
                wifi_init();
                term_full_redraw();
                wifi_manager();
                term_full_redraw();
                if (wifi_is_connected()) {
                    char wl[160];
                    term_print_col("Wi-Fi is ON.", C_GREEN);
                    ksnprintf(wl, sizeof(wl), "Connected to \"%s\".", wifi_connected_ssid());
                    term_print(wl);
                    term_print_col("The network and password are saved in /system/config.cfg and /home/user/wifi.txt.", C_TEXT);
                    term_printf("IP address %s (DHCP). Type sshenable to allow SSH logins.", net_ip_text());
                } else term_print("Wi-Fi is not connected. Type wifi to scan again.");
            }
        }
        else if (streq(c, "usb")) {
            term_print_col("USB storage", C_CYAN);
            if (usb_msc_present()) {
                term_printf("  Drive D:  %s", usb_msc_name());
                term_printf("  Size      %u MB (%u sectors)", usb_msc_sectors() / 2048, usb_msc_sectors());
                term_printf("  Label     %s", fat_label()[0] ? fat_label() : "(none)");
                term_printf("  Files     %d", fat_count_files());
            } else term_print("  No USB storage device found.");
        }
        else if (streq(c, "bluetooth") || streq(c, "bt")) {
            if (bt_hw_present()) term_printf("USB Bluetooth adapter: %s  %s", bt_hw_addr(), bt_hw_name());
            else term_print("Bluetooth: no USB Bluetooth adapter found.");
        }
        else if (streq(c, "startdesktop")) {
            if (!g_desktop) desktop_start();
            else term_print("The desktop is already open.");
        }
        else if (streq(c, "startdesktopauto")) {
            int on = setting_toggle("autostart", 0);
            term_printf("Auto-start desktop on boot: %s", on ? "ON" : "OFF");
            if (!fs_installed) term_print_col("Live CD mode: install ROS to keep this setting.", C_YELLOW);
            else term_print("ROS will start the desktop automatically on the next boot.");
        }
        else if (streq(c, "install")) {
            if (fs_installed) term_print("ROS is already installed. Boot the live CD to install again.");
            else run_installer();
        }
        else if (streq(c, "files") || streq(c, "explorer")) app_launch("files", argc >= 2 ? argv[1] : "/home/user");
        else if (streq(c, "settings") || streq(c, "control")) app_launch("settings", "");
        else if (streq(c, "chess")) app_launch("chess", "");
        else if (streq(c, "pong")) app_launch("pong", "");
        else if (streq(c, "snake")) app_launch("snake", "");
        else if (streq(c, "tictactoe") || streq(c, "ttt")) app_launch("tictactoe", "");
        else if (streq(c, "calc") || streq(c, "calculator")) app_launch("calc", "");
        else if (streq(c, "guide")) app_launch("browser", "/docs/guide.html");
        else if (streq(c, "games")) {
            term_print_col("Games and apps included with ROS:", C_CYAN);
            term_print("  chess  pong  snake  tictactoe  calc");
            term_print("  realscript examples/games/snake.rs run   more examples: ls /examples");
            term_print("  dos start example.exe                     run a DOS program");
            term_print("  Type a name to start it.");
        }
        else if (streq(c, "python") || streq(c, "py")) {
            if (argc < 2) term_print("Use: python <file.py>");
            else {
                u8 *src; u32 len;
                if (!fs_read(argv[1], &src, &len)) term_printf("I cannot read '%s'.", argv[1]);
                else {
                    char perr[160];
                    char *text = (char *)kmalloc(len + 1);
                    if (text) {
                        memcpy(text, src, len); text[len] = 0;
                        memset(perr, 0, sizeof(perr));
                        if (python_run(text, term_print, perr, sizeof(perr)) != 0 && perr[0]) term_print_col(perr, C_RED);
                        kfree(text);
                    }
                    kfree(src);
                }
            }
        }
        else if (streq(c, "dos")) {
            if (argc >= 3 && streq(argv[1], "start")) {
                if (dos_run(argv[2])) term_print_col("The DOS program ended.", C_GREEN);
                term_full_redraw();
            } else if (argc >= 2 && streq(argv[1], "help")) {
                term_print("dos start <file.exe|file.com>   run a DOS program from the current folder");
                term_print("Put the DOS files in a folder, go there with cd, then type: dos start example.exe");
            } else {
                term_print("Use: dos start <file.exe>   (first go to the folder with the DOS files)");
            }
        }
        else if (streq(c, "realscript") || streq(c, "run")) {
            const char *f = NULL;
            if (streq(c, "realscript")) {
                if (argc >= 3 && streq(argv[2], "run")) f = argv[1];
                else if (argc >= 2 && streq(argv[1], "help")) {
                    term_print("realscript <file.rs> run   run a RealScript app");
                    term_print("UI apps open full screen and close the terminal while they run.");
                }
                else if (argc >= 2) f = argv[1];
            } else if (argc >= 2) f = argv[1];
            if (!f) term_print("Which file? Type: realscript hello.rs run");
            else if (ends_with(f, ".py")) {
                char cmd[200];
                ksnprintf(cmd, sizeof(cmd), "python %s", f);
                term_exec(cmd);
            } else if (g_drive == 0 && !fs_exists(f)) term_printf("I cannot find '%s'.", f);
            else if (ends_with(f, ".rsp")) term_print("ROS runs .rs apps. Studio .rsp projects run with the RealScript engine on Windows/Linux.");
            else {
                term_full_redraw();
                ros_run_file(f);
                if (!g_appmode) term_full_redraw();
            }
        }
        else if (streq(c, "mac")) term_printf("MAC address: %s", net_mac_text());
        else if (streq(c, "netmac")) {
            if (argc < 2) term_printf("MAC setting: %s. Current MAC: %s", cfg_get("netmac", "default"), net_mac_text());
            else if (net_mac_set(argv[1])) { net_init(); term_printf("MAC setting saved: %s. Current MAC: %s", cfg_get("netmac", "default"), net_mac_text()); }
            else term_print("Use: netmac default | random | aa:bb:cc:dd:ee:ff (unicast address)");
        }
        else if (streq(c, "play")) {
            if (argc < 2) term_print("Use: play <file.wav>");
            else if (sound_play_file(argv[1])) term_print("Playing the WAV file.");
            else term_print("I could not play that file. Use a WAV file (PCM) and an AC97 sound card.");
        }
        else if (streq(c, "stopsound") || streq(c, "stopaudio")) { sound_stop(); term_print("Sound stopped."); }
        else if (streq(c, "playvideo")) {
            if (argc < 2) term_print("Use: playvideo <file.avi>");
            else if (!video_play(argv[1])) term_print("I could not open that video. Use an uncompressed AVI file.");
        }
        else if (streq(c, "users")) cmd_users();
        else if (streq(c, "whoami")) term_print(fs_current_user());
        else if (streq(c, "adduser")) {
            if (argc < 2) term_print("Use: adduser <name>");
            else if (fs_add_user(argv[1])) term_printf("Added user %s with home folder /home/%s.", argv[1], argv[1]);
            else term_printf("I could not add the user '%s'.", argv[1]);
        }
        else if (streq(c, "deluser")) {
            if (argc < 2) term_print("Use: deluser <name>");
            else if (fs_del_user(argv[1])) term_printf("Removed user %s.", argv[1]);
            else term_printf("I could not remove '%s'. (The current user and 'user' cannot be removed.)", argv[1]);
        }
        else if (streq(c, "su")) {
            if (argc < 2) term_print("Use: su <name>");
            else {
                int found = 0, j;
                for (j = 0; j < fs_user_count(); j++) if (streq(fs_user_at(j), argv[1])) found = 1;
                if (!found) term_printf("I cannot find the user '%s'.", argv[1]);
                else { fs_set_user(argv[1]); cfg_set("user", argv[1]); term_printf("Now you are %s. Home: %s", argv[1], fs_home()); }
            }
        }
        else if (streq(c, "date")) {
            int y, mo, d, hh, mm, ss;
            rtc_parts(&y, &mo, &d, &hh, &mm, &ss);
            term_printf("%04d-%02d-%02d %02d:%02d:%02d", y, mo, d, hh, mm, ss);
        }
        else if (streq(c, "time")) {
            int y, mo, d, hh, mm, ss;
            rtc_parts(&y, &mo, &d, &hh, &mm, &ss);
            term_printf("%02d:%02d:%02d", hh, mm, ss);
        }
        else if (streq(c, "uname")) term_printf("%s %s i686 native (%s)", ROS_NAME, ROS_VERSION, ROS_KERNEL);
        else if (streq(c, "version")) term_printf("%s %s (RealScript runtime in ROM, Python subset 1.0)", ROS_NAME, ROS_VERSION);
        else if (streq(c, "sysinfo")) cmd_sysinfo();
        else if (streq(c, "neofetch")) cmd_neofetch();
        else if (streq(c, "free") || streq(c, "mem")) {
            u32 used, total;
            heap_stats(&used, &total);
            term_printf("Heap: %u KB used of %u KB, %u KB free", used / 1024, total / 1024, (total - used) / 1024);
        }
        else if (streq(c, "df")) {
            term_printf("R: RealFS: %d files, %u bytes used", fs_total_files(), fs_used_bytes());
            if (ata_present()) term_printf("Disk: %s, %u sectors", ata_model(), ata_sectors());
            else term_print("Disk: none (live CD uses RAM only)");
            if (fat_mounted()) term_printf("D: USB: %u MB, FAT%d, %d files", fat_capacity_mb(), fat_type(), fat_count_files());
        }
        else if (streq(c, "history")) {
            for (i = 0; i < hcount; i++) term_printf("  %d  %s", i + 1, history[i]);
        }
        else if (streq(c, "apps")) {
            int j;
            for (j = 0; j < 8; j++) if (g_apps[j]) {
                const char *t; int w, h;
                script_info(g_apps[j], &t, &w, &h, NULL);
                term_printf("  open: %s", t);
            }
        }
        else if (streq(c, "shutdown") || streq(c, "poweroff")) { g_quit = 1; }
        else if (streq(c, "reboot") || streq(c, "restart")) { g_reboot = 1; }
        else if (streq(c, "exit") || streq(c, "logout")) term_print("Type startdesktop for the desktop, or shutdown to power off.");
        else if (ends_with(c, ".rs")) {
            if (g_drive == 1 || fs_exists(c)) { term_full_redraw(); ros_run_file(c); term_full_redraw(); }
            else term_printf("I cannot find '%s'.", c);
        }
        else if (ends_with(c, ".html") || ends_with(c, ".htm")) {
            if (g_drive == 0 && fs_exists(c)) { term_full_redraw(); browser_open(c); term_full_redraw(); }
            else term_printf("I cannot find '%s'.", c);
        }
        else if (ends_with(c, ".py")) {
            char cmd[200];
            if (g_drive == 0 && fs_exists(c)) { ksnprintf(cmd, sizeof(cmd), "python %s", c); term_exec(cmd); }
            else term_printf("I cannot find '%s'.", c);
        }
        else term_printf("I do not know '%s'. Type help to see the commands.", c);
    }
    if (redir && redirfile) {
        cap_on = 0;
        strcpy(cap_tmp, capbuf);
        if (fs_write(redirfile, cap_tmp, (u32)strlen(cap_tmp), redir == 2)) term_printf("Saved %u bytes to %s.", (unsigned)strlen(cap_tmp), redirfile);
        else term_printf("I could not write '%s'.", redirfile);
        cap_len = 0; capbuf[0] = 0;
    }
}
