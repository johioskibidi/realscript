/* ROS (RealOS) browser: text-mode RealScript Browser UI with the ROS network portal,
   local HTML pages and real http:// pages over the network stack. */
#include "os.h"

#define BR_TEXT 20000
#define BR_COLS 96
#define BR_X0 128
#define BR_X1 896
#define BR_BG 0x242A2F
#define BR_TXT 0xD2D8DC
#define BR_DIM 0xA6AEB3
#define BR_BRIGHT 0xEEF2F4
#define BR_LINE 0x8F989D
#define BR_DIV 0xAAB2B7

static char br_url[200];
static char br_page[BR_TEXT + 1];
static int br_len, br_scroll;
static int br_kind;              /* 0 = portal, 1 = text page, 2 = loading */
static int br_status;            /* 0 = ok/idle, 1 = loading, 2 = loaded, -1 = error */
static char br_err[200];
static int br_edit;              /* 0 none, 1 URL, 2 search */
static char br_input[200];
static int br_inlen;
static char br_hist[16][200];
static int br_hcount, br_hpos;

static const char *dir_names[6] = { "OS Documentation", "Software Store", "Network Swarm", "RealScript API", "Developer Forums", "System News" };
static const char *dir_desc[6] = { "Manuals, terminal guides, and kernel tutorials", "Package manager repositories and community apps",
    "Real-time status of nodes, latency, and mesh topology", "Reference documentation for RealScript v4.2",
    "Discussion boards and operator assistance", "ROS announcements and release bulletins" };
static const char *dir_url[6] = { "/docs/guide.html", "realscript://packages", "realscript://weather", "realscript://wiki", "realscript://forum", "realscript://news" };
static const char *pop_links[5] = { "realscript://wiki", "realscript://news", "realscript://packages", "realscript://forum", "realscript://weather" };

/* ---------- text helpers ---------- */
static void btext(int x, int y, const char *s, u32 c) { gfx_text(x, y, s, 1, c); }
static void bbold(int x, int y, const char *s, u32 c) { gfx_text(x, y, s, 1, c); gfx_text(x + 1, y, s, 1, c); }
static void bcenter(int y, const char *s, u32 c, int bold) {
    int x = (gfx_w - (int)strlen(s) * 8) / 2;
    if (bold) bbold(x, y, s, c); else btext(x, y, s, c);
}
static void hline(int x1, int x2, int y, u32 c) { gfx_fill(x1, y, x2 - x1, 2, c); }
static void bvline(int x, int y1, int y2, u32 c) { gfx_fill(x, y1, 2, y2 - y1, c); }
static void btext_adv(int x, int y, const char *s, u32 c, int adv) {
    int i;
    for (i = 0; s[i]; i++) gfx_text_clip(x + i * adv, y, s + i, 1, c, 1);
}
static int b_has_ci(const char *hay, const char *needle) {
    int i, j;
    if (!needle[0]) return 1;
    for (i = 0; hay[i]; i++) {
        for (j = 0; needle[j]; j++) {
            char a = hay[i + j], b = needle[j];
            if (!a) return 0;
            if (a >= 'A' && a <= 'Z') a = (char)(a + 32);
            if (b >= 'A' && b <= 'Z') b = (char)(b + 32);
            if (a != b) break;
        }
        if (!needle[j]) return 1;
    }
    return 0;
}
static void br_set_text(const char *s) {
    int n = (int)strlen(s);
    if (n > BR_TEXT) n = BR_TEXT;
    memcpy(br_page, s, (u32)n);
    br_page[n] = 0;
    br_len = n;
}

/* ---------- small pixel icons for the toolbar ---------- */
static void icon_left(int ix, int iy, u32 c) {
    int r, d;
    for (r = 0; r < 9; r++) { d = r < 4 ? 4 - r : r - 4; gfx_fill(ix + d, iy + r, 6 - d, 1, c); }
}
static void icon_right(int ix, int iy, u32 c) {
    int r, d;
    for (r = 0; r < 9; r++) { d = r < 4 ? 4 - r : r - 4; gfx_fill(ix, iy + r, 6 - d, 1, c); }
}
static void icon_reload(int ix, int iy, u32 c) {
    /* ring with a gap and an arrow head in the top-right corner */
    gfx_circle(ix + 3, iy + 5, 3, c);
    gfx_fill(ix + 4, iy + 1, 3, 3, BR_BG);
    gfx_fill(ix + 5, iy + 1, 1, 3, c);
    gfx_fill(ix + 4, iy + 3, 3, 1, c);
    gfx_fill(ix + 3, iy + 4, 3, 3, BR_BG);
}
static void icon_home(int ix, int iy, u32 c) {
    gfx_fill(ix + 3, iy, 1, 1, c);
    gfx_fill(ix + 2, iy + 1, 3, 1, c);
    gfx_fill(ix + 1, iy + 2, 5, 1, c);
    gfx_fill(ix, iy + 3, 7, 1, c);
    gfx_fill(ix + 1, iy + 4, 1, 4, c); gfx_fill(ix + 5, iy + 4, 1, 4, c);
    gfx_fill(ix + 1, iy + 7, 5, 1, c);
    gfx_fill(ix + 3, iy + 5, 1, 3, c);
}

/* ---------- page content that is not the portal ---------- */
static void br_builtin(const char *which, const char *extra) {
    char b[1600];
    if (streq(which, "wiki"))
        ksnprintf(b, sizeof(b), "REALSCRIPT WIKI\n\nROS (RealOS) 1.0.0 reference pages.\n\n* Terminal commands: type help\n* RealScript examples: cd /examples, then realscript snake.rs run\n* Networking: netinfo, wifi, sshenable, startfileserver\n* Drives: drives, switchdrive D, switchdrive R\n* Files: ctfile, ctfolder, dlfile, dlfolder, edit\n");
    else if (streq(which, "news"))
        ksnprintf(b, sizeof(b), "SYSTEM NEWS\n\n* ROS (RealOS) 1.0.0 released [2026-12-25]\n  Boot manager with LiveCD and Installer, terminal, real network, SSH and FTP.\n\n* RealScript 1.15.4\n  All RealScript examples are included in /examples on the ROS ISO.\n\n* USB storage\n  Connect a USB drive, listen to the tone and open drive D:.\n");
    else if (streq(which, "packages"))
        ksnprintf(b, sizeof(b), "SOFTWARE STORE\n\n* RealScript examples (cd /examples)\n* Text editor: edit <file>\n* Web browser: startbrowser\n* DOS runner: dos start example.exe\n* Settings: startdesktop then Settings\n");
    else if (streq(which, "forum"))
        ksnprintf(b, sizeof(b), "DEVELOPER FORUMS\n\n* ROS (RealOS) terminal, network and RealScript topics.\n* Type help in the terminal for the full command list.\n* Type netinfo to see the real Ethernet card and DHCP address.\n* Wi-Fi: type wifi to see the card and Intel/Realtek/Atheros/MediaTek/Broadcom/Ralink/Marvell probe. Type wifi firmware to list firmware files. No card upload or connection yet.\n* Type sshenable to allow SSH logins from the same network.\n");
    else if (streq(which, "weather")) {
        char n[160];
        ksnprintf(n, sizeof(n), "NETWORK STATUS\n\n* Network card: %s\n* Link: %s\n* IP address: %s (DHCP)\n* Gateway: %s\n* DNS server: %s\n* Wi-Fi: %s\n", net_nic_name(), net_link_text(), net_ip_text(), net_gw_text(), net_dns_text(), wifi_status_line());
        ksnprintf(b, sizeof(b), "%s", n);
    } else if (streq(which, "help"))
        ksnprintf(b, sizeof(b), "BROWSER HELP\n\n[G] Go to URL or realscript:// page\n[S] Search the directory\n[B] Bookmarks\n[H] Help\n[Q] Quit the browser (Esc also works)\n[C] Reload    Left/Right arrows: Back / Forward    Home: portal\nUp/Down/PageUp/PageDown: scroll a text page\n\nReal web pages: type http://example.com/ (http only, no HTTPS)\nLocal pages: /system/web/home.html or /docs/guide.html\n");
    else if (streq(which, "bookmarks"))
        ksnprintf(b, sizeof(b), "BOOKMARKS\n\nrealscript://welcome.ros   - ROS network portal\nrealscript://wiki          - RealScript wiki\nrealscript://news          - System news\nrealscript://packages      - Software store\nrealscript://forum         - Developer forums\nrealscript://weather       - Network status\n/system/web/home.html      - Local ROS web page\n/docs/guide.html           - ROS guide\n");
    else {
        int i;
        int n = ksnprintf(b, sizeof(b), "SEARCH RESULTS for \"%s\"\n\n", extra ? extra : "");
        for (i = 0; i < 6 && n < 1400; i++) {
            if (b_has_ci(dir_names[i], extra ? extra : "") || b_has_ci(dir_desc[i], extra ? extra : ""))
                n += ksnprintf(b + n, sizeof(b) - n, "* [%d] %s\n  %s\n  %s\n\n", i + 1, dir_names[i], dir_desc[i], dir_url[i]);
        }
        if (n < 120) ksnprintf(b + n, sizeof(b) - n, "No directory entry matched. Try wiki, news, packages, forum or weather.");
    }
    br_set_text(b);
    br_kind = 1;
    br_status = 2;
    br_scroll = 0;
    br_err[0] = 0;
}

/* ---------- HTML to text (local and http pages) ---------- */
static void br_strip_html(const char *src, int n) {
    int i = 0, pos = 0, skip = 0;
    br_len = 0;
    #define PUTC(ch) do { if (pos < BR_TEXT - 1) br_page[pos++] = (char)(ch); } while (0)
    while (i < n) {
        if (src[i] == '<') {
            int j = i + 1;
            while (j < n && src[j] != '>' && j - i < 200) j++;
            if (j >= n) break;
            {
                char tag[24]; int k = 0, t = i + 1;
                if (t < n && src[t] == '/') t++;
                while (t < j && k < 20 && ((src[t] >= 'a' && src[t] <= 'z') || (src[t] >= 'A' && src[t] <= 'Z'))) {
                    char c = src[t]; if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
                    tag[k++] = c; t++;
                }
                tag[k] = 0;
                if (streq(tag, "script") || streq(tag, "style")) {
                    if (src[i + 1] != '/') skip = 1;
                } else if (streq(tag, "br") || streq(tag, "p") || streq(tag, "div") || streq(tag, "li") ||
                           streq(tag, "tr") || streq(tag, "h1") || streq(tag, "h2") || streq(tag, "h3") ||
                           streq(tag, "h4") || streq(tag, "ul") || streq(tag, "table") || streq(tag, "section")) PUTC('\n');
                if (streq(tag, "li") && src[i + 1] != '/') { PUTC('*'); PUTC(' '); }
                if ((streq(tag, "script") || streq(tag, "style")) && src[i + 1] == '/') skip = 0;
            }
            i = j + 1;
            continue;
        }
        if (!skip) {
            if (src[i] == '&') {
                if (i + 5 < n && memcmp(src + i, "&amp;", 5) == 0) { PUTC('&'); i += 5; continue; }
                if (i + 4 < n && memcmp(src + i, "&lt;", 4) == 0) { PUTC('<'); i += 4; continue; }
                if (i + 4 < n && memcmp(src + i, "&gt;", 4) == 0) { PUTC('>'); i += 4; continue; }
                if (i + 6 < n && memcmp(src + i, "&nbsp;", 6) == 0) { PUTC(' '); i += 6; continue; }
                if (i + 6 < n && memcmp(src + i, "&quot;", 6) == 0) { PUTC('"'); i += 6; continue; }
            }
            {
                char ch = src[i];
                if (ch == '\r' || ch == '\t' || ch == '\n') ch = ' ';
                if (ch == ' ' && pos > 0 && (br_page[pos - 1] == '\n' || br_page[pos - 1] == ' ')) { i++; continue; }
                PUTC(ch);
            }
        }
        i++;
    }
    if (pos > 0 && br_page[pos - 1] != '\n') PUTC('\n');
    #undef PUTC
    br_page[pos] = 0;
    br_len = pos;
}

/* ---------- drawing ---------- */
static void br_draw_wrapped(int top, int bottom) {
    /* word wrap br_page into BR_COLS columns and draw lines starting at top */
    int i = 0, line = 0, y;
    int first_skip = br_scroll;
    while (i < br_len) {
        int l = 0, sp = -1;
        while (i + l < br_len && br_page[i + l] != '\n' && l < BR_COLS) {
            if (br_page[i + l] == ' ') sp = l;
            l++;
        }
        if (l == BR_COLS && i + l < br_len && br_page[i + l] != '\n' && sp > BR_COLS / 2) l = sp;
        if (line >= first_skip) {
            y = top + (line - first_skip) * 17;
            if (y + 16 > bottom) break;
            if (l > 0) gfx_text_clip(BR_X0, y, br_page + i, 1, BR_TXT, l);
            else { /* empty line */ }
        }
        i += l;
        if (i < br_len && br_page[i] == ' ') i++;
        else if (i < br_len && br_page[i] == '\n') i++;
        line++;
        if (y + 16 > bottom && line > first_skip) break;
    }
}

static int br_page_lines(void) {
    int i = 0, lines = 0;
    while (i < br_len) {
        int l = 0;
        while (i + l < br_len && br_page[i + l] != '\n' && l < BR_COLS) l++;
        i += l;
        if (i < br_len && (br_page[i] == ' ' || br_page[i] == '\n')) i++;
        lines++;
    }
    return lines;
}

static void br_draw(void) {
    char b[260];
    int x, y, i;
    gfx_backbuffer(); gfx_noclip();
    gfx_fill(0, 0, gfx_w, gfx_h, BR_BG);
    /* ----- top chrome box ----- */
    gfx_fill(8, 8, gfx_w - 16, 2, BR_LINE);
    gfx_fill(8, 59, gfx_w - 16, 2, BR_LINE);
    gfx_fill(8, 8, 2, 53, BR_LINE);
    gfx_fill(gfx_w - 10, 8, 2, 53, BR_LINE);
    /* title embedded in the top border */
    gfx_fill(18, 0, 44 * 8 + 8, 18, BR_BG);
    btext(22, 1, "[ RealScript Browser v2.1 // ROS (RealOS) ]", BR_BRIGHT);
    gfx_fill(gfx_w - 46, 0, 38, 18, BR_BG);
    btext(gfx_w - 42, 1, "[X]", BR_BRIGHT);
    /* toolbar row */
    x = 18; y = 19;
    btext(x, y, "[", BR_TXT); x += 8;
    icon_left(x + 1, y + 4, BR_TXT); x += 10;
    btext(x, y, " Back]", BR_TXT); x += 48;
    x += 12;
    btext(x, y, "[", BR_TXT); x += 8;
    icon_right(x + 1, y + 4, BR_TXT); x += 10;
    btext(x, y, " Forward]", BR_TXT); x += 72;
    x += 12;
    btext(x, y, "[", BR_TXT); x += 8;
    icon_reload(x, y + 3, BR_TXT); x += 10;
    btext(x, y, " Reload]", BR_TXT); x += 64;
    x += 12;
    btext(x, y, "[", BR_TXT); x += 8;
    icon_home(x, y + 3, BR_TXT); x += 10;
    btext(x, y, " Home]", BR_TXT); x += 48;
    x += 6;
    btext(x, y, "| URL: ", BR_DIM); x += 56;
    btext(x, y, br_url[0] ? br_url : "realscript://welcome.ros", BR_TXT);
    /* tabs row */
    btext(18, 38, "Tabs: [ Welcome to ROS ]  [ Search ]  [+]", BR_TXT);

    /* ----- page content ----- */
    if (br_kind == 0) {
        /* portal page: layout from the ROS Browser reference design */
        bcenter(100, "WELCOME TO THE REALOS NETWORK PORTAL", BR_BRIGHT, 1);
        bcenter(121, "The Open Web of RealScript OS Nodes", 0xC2C9CE, 0);
        hline(gfx_w / 2 - 105, gfx_w / 2 + 105, 146, BR_DIV);
        /* search / URL box */
        bbold(BR_X0, 178, "[ SEARCH THE NETWORK ]", BR_BRIGHT);
        gfx_fill(BR_X0, 202, 640, 2, BR_LINE);
        gfx_fill(BR_X0 + 648, 202, BR_X1 - (BR_X0 + 648), 2, BR_LINE);
        gfx_fill(BR_X0, 236, BR_X1 - BR_X0, 2, BR_LINE);
        gfx_fill(BR_X0, 202, 2, 36, BR_LINE);
        gfx_fill(BR_X1 - 2, 202, 2, 36, BR_LINE);
        gfx_fill(BR_X1 - 92, 193, 96, 18, BR_BG);
        btext(BR_X1 - 90, 194, "[ SEARCH ]", BR_BRIGHT);
        if (br_edit) {
            btext(BR_X0 + 10, 211, br_input, BR_BRIGHT);
            gfx_fill(BR_X0 + 10 + br_inlen * 8 + 1, 213, 7, 15, BR_BRIGHT);
        } else {
            btext(BR_X0 + 10, 211, "Enter search query or realscript:// URL...", BR_DIM);
        }
        hline(BR_X0, BR_X1, 262, BR_DIV);
        bbold(BR_X0, 279, "[ WEB DIRECTORY ]", BR_BRIGHT);
        for (i = 0; i < 6; i++) {
            int n, pad;
            y = 308 + i * 17;
            n = ksnprintf(b, sizeof(b), "[%d] %s", i + 1, dir_names[i]);
            pad = 21 - (int)strlen(dir_names[i]);
            while (pad-- > 0 && n < (int)sizeof(b) - 3) b[n++] = ' ';
            b[n] = 0;
            ksnprintf(b + n, sizeof(b) - (unsigned int)n, "- %s", dir_desc[i]);
            btext(BR_X0 + 16, y, b, BR_TXT);
        }
        hline(BR_X0, BR_X1, 425, BR_DIV);
        bbold(BR_X0, 446, "[ NEWS & UPDATES ]", BR_BRIGHT);
        {
            static const char *nb[3] = {
                "ROS (RealOS) v14.8.2 LTS Released [2146-10-24]",
                "RealScript 4.2 Specification Finalized [2146-09-18]",
                "Global Node Count Surpasses 1,000,000 Active Nodes [2146-08-30]"
            };
            static const char *nd[3] = {
                "- Quantum-Neural kernel optimization and improved swarm mesh stability.",
                "- Secure sandboxing and asynchronous node messaging.",
                "- Decentralized mesh network expands to 1.2M verified nodes."
            };
            for (i = 0; i < 3; i++) {
                y = 478 + i * 45;
                gfx_fill(BR_X0 + 16, y + 6, 4, 4, BR_BRIGHT);
                btext(BR_X0 + 32, y, nb[i], BR_TXT);
                btext(BR_X0 + 32, y + 18, nd[i], BR_DIM);
            }
        }
        hline(BR_X0, BR_X1, 625, BR_DIV);
        bbold(BR_X0, 641, "[ POPULAR LINKS ]", BR_BRIGHT);
        x = BR_X0;
        for (i = 0; i < 5; i++) {
            int len = (int)strlen(pop_links[i]);
            btext_adv(x, 659, pop_links[i], BR_TXT, 7);
            x += len * 7;
            if (i < 4) {
                x += 8;
                gfx_fill(x, 666, 4, 4, BR_TXT);
                x += 10;
            }
        }
    } else {
        int bottom = 700;
        if (br_status == 1) {
            bcenter(120, "Loading ...", 0xE6D08A, 1);
            ksnprintf(b, sizeof(b), "%s", br_url);
            bcenter(142, b, BR_DIM, 0);
        } else if (br_status == -1) {
            bcenter(120, "PAGE NOT AVAILABLE", 0xF0B0A8, 1);
            ksnprintf(b, sizeof(b), "%s", br_err[0] ? br_err : "Could not load this page.");
            bcenter(142, b, BR_DIM, 0);
        } else {
            br_draw_wrapped(96, bottom);
        }
    }

    /* ----- bottom status bar ----- */
    gfx_fill(8, 716, gfx_w - 16, 2, BR_LINE);
    gfx_fill(8, 749, gfx_w - 16, 2, BR_LINE);
    gfx_fill(8, 716, 2, 35, BR_LINE);
    gfx_fill(gfx_w - 10, 716,2, 35, BR_LINE);
    ksnprintf(b, sizeof(b), "[G] Go to URL  |  [S] Search  |  [B] Bookmarks  |  [H] Help  |  [Q] Quit  |  ");
    x = 18;
    btext(x, 725, b, BR_TXT); x += (int)strlen(b) * 8;
    if (br_status == 1) { ksnprintf(b, sizeof(b), "Loading: %s", br_url); btext(x, 725, b, 0xE6D08A); }
    else if (br_status == -1) { btext(x, 725, "Not connected", 0xF0B0A8); }
    else { ksnprintf(b, sizeof(b), "Connected: %s", br_url[0] ? br_url : "realscript://welcome.ros"); btext(x, 725, b, 0xBFE6C8); }
    ui_hotkey_poll();
    ui_cursor_draw();
    gfx_present();
    gfx_target_screen();
}

/* ---------- navigation ---------- */
static void hist_push(const char *u) {
    if (br_hpos >= 0 && br_hpos < br_hcount && streq(br_hist[br_hpos], u)) return;
    if (br_hpos + 1 < br_hcount) br_hcount = br_hpos + 1;
    if (br_hcount >= 16) { memmove(br_hist[0], br_hist[1], 15 * 200); br_hcount = 15; br_hpos = 14; }
    strncpy(br_hist[br_hcount], u, 199);
    br_hpos = br_hcount;
    br_hcount++;
}

static void br_go(const char *target_in, int push) {
    char target[200], url[200];
    int i = 0;
    while (*target_in == ' ') target_in++;
    strncpy(target, target_in, 195);
    target[195] = 0;
    /* trim trailing spaces */
    i = (int)strlen(target);
    while (i > 0 && target[i - 1] == ' ') target[--i] = 0;
    if (!target[0]) strcpy(target, "realscript://welcome.ros");
    br_scroll = 0; br_err[0] = 0; br_page[0] = 0; br_len = 0;
    if (streq(target, "realscript://welcome.ros") || streq(target, "realscript://")) {
        br_kind = 0; br_status = 2; br_edit = 0;
        strcpy(br_url, "realscript://welcome.ros");
    } else if (starts_with(target, "realscript://")) {
        br_edit = 0;
        strncpy(br_url, target, 199); br_url[199] = 0;
        br_builtin(target + 13, "");
    } else if (starts_with(target, "https://")) {
        br_edit = 0;
        strncpy(br_url, target, 199); br_url[199] = 0;
        br_kind = 1; br_status = -1;
        ksnprintf(br_err, sizeof(br_err), "HTTPS is not supported in ROS Browser. Use http:// instead.");
    } else if (target[0] == '/' || strstr(target, ".html")) {
        u8 *body = NULL; u32 len = 0;
        if (!starts_with(target, "/")) { /* relative html file in the current folder or /system/web */
            if (fs_read(target, &body, &len)) { /* ok */ }
            else if (fs_read((ksnprintf(url, sizeof(url), "/system/web/%s", target), url), &body, &len)) { strncpy(target, url, 195); target[195] = 0; }
        } else fs_read(target, &body, &len);
        strncpy(br_url, target, 199); br_url[199] = 0;
        br_kind = 1;
        if (body) {
            if (len > BR_TEXT) len = BR_TEXT;
            body[len] = 0;
            br_strip_html((const char *)body, (int)len);
            kfree(body);
            br_status = 2;
        } else {
            br_status = -1;
            ksnprintf(br_err, sizeof(br_err), "I cannot open the local page: %s", target);
        }
    } else {
        u8 *body = NULL; u32 len = 0;
        if (starts_with(target, "http://")) ksnprintf(url, sizeof(url), "%s", target);
        else ksnprintf(url, sizeof(url), "http://%s", target);
        strncpy(br_url, url, 199); br_url[199] = 0;
        br_kind = 2; br_status = 1; br_edit = 0;
        br_draw();
        if (net_http_get(url, &body, &len)) {
            br_kind = 1;
            if (len > BR_TEXT) len = BR_TEXT;
            if (body) body[len] = 0;
            br_strip_html((const char *)body, (int)len);
            if (body) kfree(body);
            br_status = 2;
        } else {
            br_kind = 1; br_status = -1;
            ksnprintf(br_err, sizeof(br_err), "Could not load %s. Check netinfo (network card and IP).", url);
        }
    }
    br_edit = 0;
    if (push) hist_push(br_url);
}

static void br_back(void) { if (br_hpos > 0) { br_hpos--; br_go(br_hist[br_hpos], 0); } }
static void br_forward(void) { if (br_hpos + 1 < br_hcount) { br_hpos++; br_go(br_hist[br_hpos], 0); } }

int browser_open(const char *arg) {
    int done = 0;
    br_hcount = 0; br_hpos = -1;
    br_edit = 0; br_input[0] = 0; br_inlen = 0;
    br_kind = 0; br_status = 2; br_scroll = 0; br_err[0] = 0;
    strcpy(br_url, "realscript://welcome.ros");
    hist_push(br_url);
    if (arg && arg[0]) br_go(arg, 1);
    gfx_target_screen(); gfx_noclip();
    {
        int drawn = 0;
        while (!done) {
            int ev, dirty = 0;
            while ((ev = key_pop_event())) {
                dirty = 1;
                if (br_edit) {
                    if (ev == 27) { br_edit = 0; br_inlen = 0; br_input[0] = 0; }
                    else if (ev == '\n' || ev == KM_ENTER) {
                        int mode = br_edit;
                        br_edit = 0;
                        br_input[br_inlen] = 0;
                        if (mode == 2 && !strstr(br_input, "://") && !strstr(br_input, ".html") && br_input[0] != '/') {
                            br_builtin("search", br_input);
                            strcpy(br_url, "realscript://search");
                            hist_push(br_url);
                        } else if (br_input[0]) br_go(br_input, 1);
                        br_inlen = 0; br_input[0] = 0;
                    } else if (ev == '\b' || ev == KM_BACKSPACE) { if (br_inlen > 0) br_input[--br_inlen] = 0; }
                    else if (ev >= 32 && ev < 127 && br_inlen < 180) { br_input[br_inlen++] = (char)ev; br_input[br_inlen] = 0; }
                } else {
                    if (ev == 27 || ev == 'q' || ev == 'Q') { done = 1; break; }
                    else if (ev == 'g' || ev == 'G') { br_edit = 1; br_inlen = 0; br_input[0] = 0; }
                    else if (ev == 's' || ev == 'S') { br_edit = 2; br_inlen = 0; br_input[0] = 0; }
                    else if (ev == 'b' || ev == 'B') { strcpy(br_url, "realscript://bookmarks"); br_builtin("bookmarks", ""); hist_push(br_url); }
                    else if (ev == 'h' || ev == 'H') { strcpy(br_url, "realscript://help"); br_builtin("help", ""); hist_push(br_url); }
                    else if (ev == 'c' || ev == 'C') { br_go(br_url, 0); }
                    else if (ev == KM_LEFT) br_back();
                    else if (ev == KM_RIGHT) br_forward();
                    else if (ev == KM_HOME) br_go("realscript://welcome.ros", 1);
                    else if (ev == KM_UP) { if (br_scroll > 0) br_scroll--; }
                    else if (ev == KM_DOWN) br_scroll++;
                    else if (ev == KM_PAGEDOWN) br_scroll += 20;
                    else if (ev == KM_PAGEUP) { br_scroll -= 20; if (br_scroll < 0) br_scroll = 0; }
                }
            }
            if (!br_edit && mouse_clicked(0)) {
                int mx = mouse_x(), my = mouse_y();
                dirty = 1;
                if (my < 62) {
                    if (mx >= gfx_w - 46 && mx < gfx_w - 8) { done = 1; break; }
                    else if (mx >= 18 && mx < 92) br_back();
                    else if (mx >= 100 && mx < 190) br_forward();
                    else if (mx >= 202 && mx < 285) br_go(br_url, 0);
                    else if (mx >= 296 && mx < 350) br_go("realscript://welcome.ros", 1);
                } else if (br_kind == 0 && my >= 300 && my < 300 + 6 * 17 && mx >= BR_X0 && mx < BR_X1) {
                    int row = (my - 308 + 8) / 17;
                    if (my >= 304 && row >= 0 && row < 6) br_go(dir_url[row], 1);
                } else if (br_kind == 0 && my >= 193 && my < 238 && mx >= BR_X1 - 92 && mx <= BR_X1) {
                    br_edit = 2; br_inlen = 0; br_input[0] = 0;
                }
            }
            ui_hotkey_poll();
            if (ui_mouse_moved()) dirty = 1;
            if (br_scroll > 0 && br_kind == 1) {
                int maxs = br_page_lines() - 20;
                if (maxs < 0) maxs = 0;
                if (br_scroll > maxs) br_scroll = maxs;
            } else if (br_kind == 0) br_scroll = 0;
            if (dirty || !drawn) { br_draw(); drawn = 1; }
            input_frame_end();
            if (!done) hlt();
        }
    }
    return 1;
}
