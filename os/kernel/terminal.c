/* RealOS terminal and shell commands. */
#include "os.h"

#define T_LINES 500
#define T_COLS 116
static char tline[T_LINES][T_COLS + 1];
static u32 tcolor[T_LINES];
static int tcount;
static char tinput[240];
static int tinlen;
static char history[24][200];
static int hcount, hpos;
static u32 tcur_col = 0x00D7E1F2;
static int cap_on;
static char capbuf[8192];
static int cap_len;
static int term_started;

static const u32 C_BG = 0x0B1120;
static const u32 C_BAR = 0x0F1A2E;
static const u32 C_TEXT = 0xD7E1F2;
static const u32 C_DIM = 0x7C8BA5;
static const u32 C_CYAN = 0x67E8F9;
static const u32 C_GREEN = 0x4ADE80;
static const u32 C_YELLOW = 0xFDE047;
static const u32 C_RED = 0xF87171;
static const u32 C_BLUE = 0x60A5FA;
static const u32 C_ACC = 0x8B5CF6;

static void term_out_raw(const char *s) {
    if (cap_on) {
        int l = (int)strlen(s);
        if (cap_len + l < (int)sizeof(capbuf) - 1) { memcpy(capbuf + cap_len, s, (unsigned int)l); cap_len += l; capbuf[cap_len] = 0; }
        return;
    }
    while (*s) {
        char line[T_COLS + 1];
        int n = 0, last_space = -1;
        while (*s && *s != '\n' && n < T_COLS) {
            if (*s == '\t') { int k; for (k = 0; k < 4 && n < T_COLS; k++) { if (*s == '\t' && *s) {} line[n++] = ' '; } s++; continue; }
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
void term_prompt_line(const char *cmd) {
    char p[220], tail[300];
    ksnprintf(p, sizeof(p), "%s@realscript:%s$", fs_current_user(), fs_cwd);
    ksnprintf(tail, sizeof(tail), "%s %s", p, cmd);
    term_print_col(tail, C_GREEN);
    tcur_col = C_BLUE;
    term_out_raw(tail); /* not reached */
}
static void prompt_text(char *out, int cap) {
    ksnprintf(out, cap, "%s@realscript:%s$", fs_current_user(), fs_cwd);
}

void term_reset(void) {
    tcount = 0; tinlen = 0; tinput[0] = 0; hcount = 0; hpos = 0; tcur_col = C_TEXT;
    cap_on = 0; cap_len = 0;
    term_started = 1;
}

/* ---------------- drawing ---------------- */
static void draw_line(int x, int y, const char *s, int maxch, u32 col) {
    int i;
    for (i = 0; i < maxch && s[i]; i++) gfx_text_clip(x + i * 8, y, s + i, 1, col, 1);
}
void term_draw(int mode, int x, int y, int w, int h, int active) {
    int pad = 14;
    int top = 0, bottom = 38;
    int area_y, rows, i, first, base;
    char prompt[220], full[300];
    if (mode == TERM_FULL) {
        gfx_target_screen();
        gfx_noclip();
        gfx_grad_v(0, 0, gfx_w, gfx_h, 0x070C18, 0x0C1428);
        gfx_fill(0, 0, gfx_w, 38, C_BAR);
        gfx_fill(0, 38, gfx_w, 1, 0x1E2B47);
        /* logo mark */
        gfx_round(16, 7, 24, 24, 6, C_ACC);
        gfx_text(22, 11, ">", 1, 0xFFFFFF);
        gfx_text(52, 11, "RealOS Terminal", 1, C_TEXT);
        ksnprintf(full, sizeof(full), "%s@realscript   %s", fs_current_user(), fs_installed ? "installed" : "live CD");
        gfx_text(gfx_w - 20 - gfx_text_w(full, 1), 11, full, 1, C_DIM);
        top = 38;
        bottom = 46;
        pad = 18;
        area_y = top + 12;
        rows = (h - top - bottom - 16) / 20;
    } else {
        gfx_fill(x, y, w, h, C_BG);
        area_y = y + 10;
        rows = (h - 10 - bottom) / 20;
    }
    if (rows < 2) rows = 2;
    first = tcount > rows ? tcount - rows : 0;
    base = area_y;
    for (i = first; i < tcount; i++) {
        int cols = (w - pad * 2) / 8;
        draw_line(x + pad, base, tline[i], cols, tcolor[i]);
        base += 20;
    }
    /* input line */
    {
        int iy;
        if (mode == TERM_FULL) {
            iy = gfx_h - 40;
            gfx_fill(0, iy - 2, gfx_w, 42, C_BAR);
            gfx_fill(0, iy - 2, gfx_w, 1, 0x1E2B47);
        } else {
            iy = y + h - 28;
            gfx_fill(x, iy - 6, w, 34, 0x0E172A);
            gfx_fill(x, iy - 6, w, 1, 0x1E2B47);
        }
        prompt_text(prompt, sizeof(prompt));
        ksnprintf(full, sizeof(full), "%s %s", prompt, tinput);
        {
            int cols = (w - (mode == TERM_FULL ? 36 : 24)) / 8;
            int start = 0;
            int total = (int)strlen(full);
            if (total > cols) start = total - cols;
            draw_line(x + (mode == TERM_FULL ? 18 : 12), iy, full + start, cols, C_TEXT);
            if (active) {
                int cx = x + (mode == TERM_FULL ? 18 : 12) + (total - start) * 8 + 1;
                gfx_fill(cx, iy + 1, 7, 15, C_CYAN);
            }
        }
    }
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
        /* simple: insert 2 spaces */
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

/* ---------------- command helpers ---------------- */
static void print_help(void) {
    term_print_col("RealOS Terminal - command list", C_CYAN);
    term_print_col("Files and folders", C_ACC);
    term_print("  ls [path]        list files (dir, dirs end with /)");
    term_print("  cd <path>        change folder        pwd       show current folder");
    term_print("  mkdir <name>     make a folder       ddir <name>   delete a folder (rmdir also works)");
    term_print("  rm <file>        delete a file       touch <file>  make an empty file");
    term_print("  cat <file>       show a file         cp <a> <b>    copy a file");
    term_print("  mv <a> <b>       rename a file       edit [file]   open the text editor");
    term_print("  echo <text> > <file>    write a file (>> adds to the end)");
    term_print_col("Programs and apps", C_ACC);
    term_print("  realscript <file.rs> run   open the desktop and run a RealScript app");
    term_print("  run <file.rs>    same as realscript <file.rs> run");
    term_print("  python <file.py> run a Python script (RealOS Python subset)");
    term_print("  browser [page]   open the HTML browser     edit [file]  open the editor");
    term_print("  files            file explorer   settings  Wi-Fi, Bluetooth, users");
    term_print("  chess  pong  snake  tictactoe  calc  games and tools");
    term_print("  doom             play Doom (needs doom1.wad in the current folder)");
    term_print("  startdesktop     start the RealOS desktop  startdesktopauto  desktop on boot");
    term_print_col("System", C_ACC);
    term_print("  help  clear  history  version  date  time  whoami  users");
    term_print("  adduser <name>   deluser <name>   su <name>   switch user");
    term_print("  wifi [list|on|off|connect <name>|status]");
    term_print("  bluetooth [list|on|off|pair <name>|status|info]");
    term_print("Sound and video");
    term_print("  play <file.wav>  play a WAV sound file (needs an AC97 sound card)");
    term_print("  stopsound        stop the sound       playvideo <file.avi>  play a raw AVI video");
    term_print("Network card");
    term_print("  mac              show the MAC address");
    term_print("  netmac [default|random|aa:bb:cc:dd:ee:ff]   choose the MAC address");
    term_print("  sysinfo | neofetch | free | df | apps");
    term_print("  install          install RealOS to the hard disk (live CD)");
    term_print("  shutdown | reboot");
}
static void cmd_ls(const char *path) {
    struct FsEntry ents[96];
    int n, i;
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
            {
                int nl = 0;
                nl += ksnprintf(line + nl, (int)sizeof(line) - nl, "  %s", ents[i].name);
                while (nl < 28 && nl < (int)sizeof(line) - 12) line[nl++] = ' ';
                ksnprintf(line + nl, (int)sizeof(line) - nl, "%u bytes", ents[i].size);
            }
            term_print(line);
        }
    }
}
static void cmd_cat(const char *path) {
    u8 *buf; u32 len;
    if (!fs_read(path, &buf, &len)) { term_printf("I cannot read '%s'.", path); return; }
    {
        u32 i, start = 0;
        for (i = 0; i <= len; i++) {
            if (i == len || buf[i] == '\n') {
                char tmp[600];
                u32 n = i - start;
                if (n > sizeof(tmp) - 1) n = sizeof(tmp) - 1;
                memcpy(tmp, buf + start, n); tmp[n] = 0;
                term_print(tmp);
                start = i + 1;
            }
        }
        if (len > 0 && buf[len - 1] != '\n') term_print("");
    }
    kfree(buf);
}
static void cmd_neofetch(void) {
    int y, mo, d, hh, mm, ss;
    u32 used, total;
    rtc_parts(&y, &mo, &d, &hh, &mm, &ss);
    heap_stats(&used, &total);
    term_print_col("   ____            _    ___  ____", C_ACC);
    term_print_col("  |  _ \\ ___  __ _| |  / _ \\/ ___|", C_ACC);
    term_print_col("  | |_) / _ \\/ _` | | | | | \\___ \\", C_CYAN);
    term_print_col("  |  _ <  __/ (_| | | | |_| |___) |", C_CYAN);
    term_print_col("  |_| \\_\\___|\\__,_|_|  \\___/|____/", C_BLUE);
    term_print("");
    term_printf("  OS        RealOS 1.0 (native, no Linux)");
    term_printf("  User      %s@realscript", fs_current_user());
    term_printf("  Mode      %s", fs_installed ? "installed on disk" : "live CD (RAM disk)");
    term_printf("  Display   %dx%d 32-bit", gfx_w, gfx_h);
    term_printf("  Kernel    RealOS kernel, %u KB", (unsigned)((u32)(25 * 1024)));
    term_printf("  Memory    %u KB used of %u KB", used / 1024, total / 1024);
    term_printf("  Disk      %s", ata_present() ? ata_model() : "no ATA disk");
    term_printf("  Files     %d files, %u bytes", fs_total_files(), fs_used_bytes());
    term_printf("  Time      %04d-%02d-%02d %02d:%02d:%02d", y, mo, d, hh, mm, ss);
    term_printf("  Uptime    %u seconds", g_ticks_100 / 100);
    term_printf("  Shell     rsh (RealScript apps: /system/apps)");
}
static void cmd_wifi(int argc, char **argv) {
    int i, n = wifi_count();
    if (argc < 2 || streq(argv[1], "status") || streq(argv[1], "list")) {
        int cur = wifi_current_idx();
        term_printf("Wi-Fi: %s", wifi_enabled() ? "on" : "off");
        if (!wifi_enabled()) return;
        for (i = 0; i < n; i++) {
            char line[100];
            ksnprintf(line, sizeof(line), "  %s %s %s", i == cur ? "*" : " ", wifi_ssid_at(i), i == cur ? "(connected)" : "");
            term_print_col(line, i == cur ? C_GREEN : C_TEXT);
        }
        if (cur < 0) term_print_col("  Not connected. Use: wifi connect <name>", C_DIM);
        return;
    }
    if (streq(argv[1], "on")) { wifi_set_enabled(1); term_print("Wi-Fi is on."); return; }
    if (streq(argv[1], "off")) { wifi_set_enabled(0); term_print("Wi-Fi is off."); return; }
    if (streq(argv[1], "connect") && argc >= 3) {
        for (i = 0; i < n; i++) if (streq(wifi_ssid_at(i), argv[2])) break;
        if (i >= n) { term_printf("I cannot find the network '%s'. Type: wifi list", argv[2]); return; }
        wifi_connect(i);
        term_printf("Connected to %s (simulated radio).", argv[2]);
        return;
    }
    term_print("Use: wifi [list|on|off|connect <name>|status]");
}
static void cmd_bt(int argc, char **argv) {
    int i, n = bt_count();
    if (argc < 2 || streq(argv[1], "status") || streq(argv[1], "list")) {
        term_printf("Bluetooth: %s", bt_enabled() ? "on" : "off");
        if (bt_hw_present()) {
            term_printf("  Adapter: %s  %s  (USB Bluetooth adapter)", bt_hw_addr(), bt_hw_name());
        } else {
            term_print_col("  No USB Bluetooth adapter found. The list below is simulated.", C_DIM);
        }
        if (!bt_enabled()) return;
        for (i = 0; i < n; i++) {
            char line[100];
            ksnprintf(line, sizeof(line), "  %s - %s", bt_device_at(i), bt_paired(i) ? "paired" : "not paired");
            term_print_col(line, bt_paired(i) ? C_GREEN : C_TEXT);
        }
        return;
    }
    if (streq(argv[1], "info")) {
        if (bt_hw_present()) {
            term_printf("USB Bluetooth adapter: %s", bt_hw_addr());
            term_printf("  %s", bt_hw_name());
            term_print("The adapter is on and set to discoverable (inquiry and page scan on).");
        } else {
            term_print("No USB Bluetooth adapter found. Plug in a USB Bluetooth dongle; in QEMU pass it with -device usb-host.");
        }
        return;
    }
    if (streq(argv[1], "on")) { bt_set_enabled(1); term_print("Bluetooth is on."); return; }
    if (streq(argv[1], "off")) { bt_set_enabled(0); term_print("Bluetooth is off."); return; }
    if ((streq(argv[1], "pair") || streq(argv[1], "unpair")) && argc >= 3) {
        for (i = 0; i < n; i++) if (streq(bt_device_at(i), argv[2])) break;
        if (i >= n) { term_printf("I cannot find the device '%s'. Type: bluetooth list", argv[2]); return; }
        if (streq(argv[1], "pair") == bt_paired(i) && streq(argv[1], "pair")) { term_printf("%s is already paired.", argv[2]); return; }
        bt_pair(i);
        term_printf("%s %s (simulated radio).", argv[2], bt_paired(i) ? "paired" : "unpaired");
        return;
    }
    term_print("Use: bluetooth [list|on|off|pair <name>|status|info]");
}
static void cmd_users(void) {
    int i, n = fs_user_count();
    term_printf("Users on RealOS (%d):", n);
    for (i = 0; i < n; i++) {
        char line[64];
        ksnprintf(line, sizeof(line), "  %s%s", fs_user_at(i), streq(fs_user_at(i), fs_current_user()) ? "  (current)" : "");
        term_print_col(line, streq(fs_user_at(i), fs_current_user()) ? C_GREEN : C_TEXT);
    }
}
static void cmd_sysinfo(void) {
    u32 used, total;
    heap_stats(&used, &total);
    term_print_col("RealOS system information", C_CYAN);
    term_printf("  System      RealOS 1.0 (32-bit x86, native kernel)");
    term_printf("  Boot mode   %s", fs_installed ? "installed on hard disk" : "live CD (RAM disk)");
    term_printf("  User        %s", fs_current_user());
    term_printf("  Display     %dx%d 32-bit linear framebuffer", gfx_w, gfx_h);
    term_printf("  Memory      %u KB used / %u KB heap", used / 1024, total / 1024);
    term_printf("  Disk        %s%s", ata_present() ? ata_model() : "no ATA disk found", ata_present() ? "" : "");
    if (ata_present()) term_printf("  Disk size   %u sectors (%u MB)", ata_sectors(), (ata_sectors() / 2048));
    term_printf("  Filesystem  RealFS, %d files, %u bytes used", fs_total_files(), fs_used_bytes());
    term_printf("  Auto desktop on boot: %s", setting_get_int("autostart", 0) ? "ON" : "OFF");
    term_printf("  Apps        %d RealScript apps in /system/apps", 0);
    term_printf("  Uptime      %u seconds", g_ticks_100 / 100);
}

/* ---------------- command execution ---------------- */
static char cap_tmp[8192];
void term_exec(const char *linein) {
    char line[240], argbuf[240], *argv[16];
    int argc = 0, i;
    char prompt[220];
    char redir = 0, *redirfile = NULL;
    const char *p;
    if (!linein) return;
    strncpy(line, linein, 238); line[238] = 0;
    /* trim */
    p = line;
    while (*p == ' ' || *p == '\t') p++;
    if (!*p) return;
    strcpy(line, p);
    hist_add(line);
    prompt_text(prompt, sizeof(prompt));
    if (!cap_on) {
        char tr[300];
        ksnprintf(tr, sizeof(tr), "%s %s", prompt, line);
        tcur_col = C_GREEN;
        term_out_raw(tr);
        tcur_col = C_TEXT;
    }
    strncpy(argbuf, line, 239); argbuf[239] = 0;
    /* tokenize with quotes */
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
    /* redirection: ">" or ">>" token */
    for (i = 0; i < argc; i++) {
        if (streq(argv[i], ">") || streq(argv[i], ">>")) {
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
            if (argc < 2) term_print(fs_home());
            else if (!fs_chdir(argv[1])) term_printf("I cannot go to '%s'.", argv[1]);
        }
        else if (streq(c, "pwd")) term_print(fs_cwd);
        else if (streq(c, "mkdir")) {
            if (argc < 2) term_print("Use: mkdir <folder>");
            else if (fs_mkdir(argv[1])) term_printf("Made folder %s.", argv[1]);
            else term_printf("I could not make the folder '%s'. It may already exist.", argv[1]);
        }
        else if (streq(c, "rmdir") || streq(c, "ddir") || streq(c, "rdir")) {
            if (argc < 2) term_print("Use: ddir <folder>");
            else if (fs_rmdir(argv[1])) term_printf("Removed folder %s.", argv[1]);
            else term_printf("I could not remove the folder '%s'. It may not exist or may not be empty.", argv[1]);
        }
        else if (streq(c, "rm") || streq(c, "del") || streq(c, "delete")) {
            if (argc < 2) term_print("Use: rm <file>");
            else if (fs_remove(argv[1])) term_printf("Removed file %s.", argv[1]);
            else term_printf("I could not remove '%s'.", argv[1]);
        }
        else if (streq(c, "touch")) {
            if (argc < 2) term_print("Use: touch <file>");
            else if (fs_exists(argv[1])) term_printf("%s already exists.", argv[1]);
            else if (fs_write_text(argv[1], "")) term_printf("Made file %s.", argv[1]);
            else term_printf("I could not make '%s'.", argv[1]);
        }
        else if (streq(c, "cat") || streq(c, "type")) {
            if (argc < 2) term_print("Use: cat <file>");
            else cmd_cat(argv[1]);
        }
        else if (streq(c, "echo")) {
            const char *rest = line + 5;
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
            else if (!fs_read(argv[1], &buf, &len)) term_printf("I cannot read '%s'.", argv[1]);
            else { if (fs_write(argv[2], buf, len, 0)) term_printf("Copied %s to %s.", argv[1], argv[2]); else term_printf("I could not write '%s'.", argv[2]); kfree(buf); }
        }
        else if (streq(c, "mv") || streq(c, "rename")) {
            if (argc < 3) term_print("Use: mv <file> <newname>");
            else if (fs_rename(argv[1], argv[2])) term_printf("Renamed %s to %s.", argv[1], argv[2]);
            else term_printf("I could not rename '%s'.", argv[1]);
        }
        else if (streq(c, "edit")) {
            const char *f = argc >= 2 ? argv[1] : "untitled.rs";
            if (!fs_exists(f) && !fs_write_text(f, "")) { term_printf("I could not make '%s'.", f); }
            else app_launch("editor", f);
        }
        else if (streq(c, "startdesktop")) {
            if (!g_desktop) desktop_start();
            else term_print("The desktop is already open.");
        }
        else if (streq(c, "startdesktopauto")) {
            int on = setting_toggle("autostart", 0);
            term_printf("Auto-start desktop on boot: %s", on ? "ON" : "OFF");
            if (!fs_installed) term_print_col("Live CD mode: install RealOS to keep this setting.", C_YELLOW);
            else term_print("RealOS will start the desktop automatically on the next boot.");
        }
        else if (streq(c, "install")) {
            if (fs_installed) term_print("RealOS is already installed. Boot the live CD to install again.");
            else run_installer();
        }
        else if (streq(c, "browser") || streq(c, "web") || streq(c, "html")) {
            app_launch("browser", argc >= 2 ? argv[1] : "/system/web/home.html");
        }
        else if (streq(c, "files") || streq(c, "explorer")) app_launch("files", argc >= 2 ? argv[1] : "/home/user");
        else if (streq(c, "editor") || streq(c, "pad") || streq(c, "writer")) {
            const char *f = argc >= 2 ? argv[1] : "untitled.rs";
            if (!fs_exists(f) && !fs_write_text(f, "")) { term_printf("I could not make '%s'.", f); }
            else app_launch("editor", f);
        }
        else if (streq(c, "settings") || streq(c, "control")) app_launch("settings", "");
        else if (streq(c, "chess")) app_launch("chess", "");
        else if (streq(c, "pong")) app_launch("pong", "");
        else if (streq(c, "snake")) app_launch("snake", "");
        else if (streq(c, "tictactoe") || streq(c, "ttt")) app_launch("tictactoe", "");
        else if (streq(c, "calc") || streq(c, "calculator")) app_launch("calc", "");
        else if (streq(c, "guide")) app_launch("browser", "/docs/guide.html");
        else if (streq(c, "games")) {
            term_print_col("Games included with RealOS:", C_CYAN);
            term_print("  chess      Play chess against a simple computer player");
            term_print("  pong       Pong: W/S or Up/Down keys, mouse for the right paddle");
            term_print("  snake      Snake: arrow keys or W/A/S/D");
            term_print("  tictactoe  Tic-Tac-Toe against the computer");
            term_print("  Type a name to start it, for example: chess");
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
        else if (streq(c, "realscript") || streq(c, "run")) {
            const char *f = NULL;
            if (streq(c, "realscript")) {
                if (argc >= 3 && streq(argv[2], "run")) f = argv[1];
                else if (argc >= 2 && streq(argv[1], "help")) {
                    term_print("realscript <file.rs> run   start the desktop and run your app");
                    term_print("realscript <file.py> run   run Python code in the terminal");
                }
                else if (argc >= 2) f = argv[1];
            } else if (argc >= 2) f = argv[1];
            if (!f) term_print("Which file? Type: realscript mygame.rs run");
            else if (ends_with(f, ".py")) {
                char cmd[200];
                ksnprintf(cmd, sizeof(cmd), "python %s", f);
                term_exec(cmd);
            } else if (!fs_exists(f)) term_printf("I cannot find '%s'.", f);
            else if (ends_with(f, ".rsp")) term_print("RealOS runs .rs apps. Studio .rsp projects run with the RealScript engine on Windows/Linux.");
            else app_launch("", f);
        }
        else if (streq(c, "mac")) term_printf("MAC address: %s", net_mac_text());
        else if (streq(c, "netmac")) {
            if (argc < 2) term_printf("MAC setting: %s. Current MAC: %s", cfg_get("netmac", "default"), net_mac_text());
            else if (net_mac_set(argv[1])) term_printf("MAC setting saved: %s. Current MAC: %s", cfg_get("netmac", "default"), net_mac_text());
            else term_print("Use: netmac default | random | aa:bb:cc:dd:ee:ff (unicast address)");
        }
        else if (streq(c, "play")) {
            if (argc < 2) term_print("Use: play <file.wav>");
            else if (sound_play_file(argv[1])) term_print("Playing the WAV file.");
            else term_print("I could not play that file. Use a WAV file (PCM) and an AC97 sound card.");
        }
        else if (streq(c, "stopsound") || streq(c, "stopaudio")) { sound_stop(); term_print("Sound stopped."); }
        else if (streq(c, "doom")) {
            term_print("Starting Doom. It needs doom1.wad in the current folder.");
            doom_run();
            gfx_target_screen();
            gfx_noclip();
            gfx_fill(0, 0, gfx_w, gfx_h, 0);
            key_flush_chars();
            term_print("Doom stopped.");
        }
        else if (streq(c, "playvideo")) {
            if (argc < 2) term_print("Use: playvideo <file.avi>");
            else if (!video_play(argv[1])) term_print("I could not open that video. Use an uncompressed AVI file.");
        }
        else if (streq(c, "wifi")) cmd_wifi(argc, argv);
        else if (streq(c, "bluetooth") || streq(c, "bt")) cmd_bt(argc, argv);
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
            else if (fs_exists("/home/") ) {} 
            {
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
        else if (streq(c, "uname")) term_print("RealOS 1.0 i686 native");
        else if (streq(c, "version")) term_print("RealOS 1.0 (RealScript runtime 1.0, Python subset 1.0)");
        else if (streq(c, "sysinfo")) cmd_sysinfo();
        else if (streq(c, "neofetch")) cmd_neofetch();
        else if (streq(c, "free") || streq(c, "mem")) {
            u32 used, total;
            heap_stats(&used, &total);
            term_printf("Heap: %u KB used of %u KB, %u KB free", used / 1024, total / 1024, (total - used) / 1024);
        }
        else if (streq(c, "df")) {
            term_printf("RealFS: %d files, %u bytes used", fs_total_files(), fs_used_bytes());
            if (ata_present()) term_printf("Disk: %s, %u sectors", ata_model(), ata_sectors());
            else term_print("Disk: none (live CD uses RAM only)");
        }
        else if (streq(c, "history")) {
            for (i = 0; i < hcount; i++) term_printf("  %d  %s", i + 1, history[i]);
        }
        else if (streq(c, "apps")) {
            int j, limit = g_app_count;
            (void)limit;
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
            if (fs_exists(c)) app_launch("", c);
            else term_printf("I cannot find '%s'.", c);
        }
        else if (ends_with(c, ".html") || ends_with(c, ".htm")) {
            if (fs_exists(c)) app_launch("browser", c);
            else term_printf("I cannot find '%s'.", c);
        }
        else if (ends_with(c, ".py")) {
            char cmd[200];
            if (fs_exists(c)) { ksnprintf(cmd, sizeof(cmd), "python %s", c); term_exec(cmd); }
            else term_printf("I cannot find '%s'.", c);
        }
        else if (argc == 1 && streq(c, "desktop")) { if (!g_desktop) desktop_start(); }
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
