/* ROS (RealOS) web browser: real HTTP over the e1000 network stack. */
#include "os.h"

#define BR_TEXT 24000
static char br_url[200];
static char br_title[80];
static char br_page[BR_TEXT + 1];
static int br_len, br_scroll;
static int br_input;          /* 1 = typing a URL */
static int br_status;         /* 0 = ready, 1 = loading, 2 = loaded, -1 = error */
static char br_err[120];

static void br_strip_html(const char *src, int n) {
    int i = 0, pos = 0, skip = 0;
    char title[80]; int tl = 0;
    br_len = 0; br_title[0] = 0;
    #define PUTC(ch) do { if (pos < BR_TEXT - 1) br_page[pos++] = (char)(ch); } while (0)
    while (i < n) {
        if (src[i] == '<') {
            int j = i + 1;
            while (j < n && src[j] != '>' && j - i < 200) j++;
            if (j >= n) break;
            /* tag name */
            {
                char tag[24]; int k = 0, t = i + 1;
                if (t < n && src[t] == '/') t++;
                while (t < j && k < 20 && ((src[t] >= 'a' && src[t] <= 'z') || (src[t] >= 'A' && src[t] <= 'Z'))) {
                    char c = src[t]; if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
                    tag[k++] = c; t++;
                }
                tag[k] = 0;
                if (streq(tag, "script") || streq(tag, "style")) {
                    if (src[i + 1] != '/') skip = streq(tag, "script") ? 1 : 2;
                } else if (streq(tag, "title") && src[i + 1] != '/') skip = 0;
                else if (streq(tag, "br") || streq(tag, "p") || streq(tag, "div") || streq(tag, "li") ||
                         streq(tag, "tr") || streq(tag, "h1") || streq(tag, "h2") || streq(tag, "h3") ||
                         streq(tag, "h4") || streq(tag, "ul") || streq(tag, "table") || streq(tag, "section")) PUTC('\n');
                if (streq(tag, "li") && src[i + 1] != '/') { PUTC('-'); PUTC(' '); }
                if (streq(tag, "title") && src[i + 1] == '/' && tl > 0) { title[tl] = 0; strncpy(br_title, title, 79); br_title[79] = 0; }
                if (streq(tag, "script") && src[i + 1] == '/') skip = 0;
                if (streq(tag, "style") && src[i + 1] == '/') skip = 0;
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
                if (ch == '\r' || ch == '\t') ch = ' ';
                if (ch == '\n') ch = ' ';
                if (skip == 0 && br_len < 70 && tl < 76 && i > 0 && src[i - 1] == '>' && src[i] != '<') title[tl++] = ch;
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
static void br_wrap_draw(int y0, int rows, int cols) {
    int i = 0, line = 0, col, cy = y0;
    while (i < br_len && line < br_scroll) {
        int l = 0;
        while (i + l < br_len && br_page[i + l] != '\n' && l < cols) l++;
        i += l;
        if (i < br_len && br_page[i] == '\n') i++;
        line++;
    }
    for (cy = y0; cy + 18 <= y0 + rows * 18 && i < br_len; cy += 18) {
        int l = 0, k;
        while (i + l < br_len && br_page[i + l] != '\n' && l < cols) l++;
        /* word wrap for long lines */
        if (l == cols && i + l < br_len && br_page[i + l] != '\n') {
            int sp = l;
            while (sp > 0 && br_page[i + sp - 1] != ' ') sp--;
            if (sp > cols / 2) l = sp;
        }
        for (k = 0; k < l; k++) gfx_text_clip(16 + k * 8, cy, br_page + i + k, 1, 0xDDEFF2, 1);
        i += l;
        if (i < br_len && br_page[i] == '\n') i++;
        line++;
    }
    (void)col;
}
static void br_draw(void) {
    int cols = (gfx_w - 32) / 8;
    int rows = (gfx_h - 148) / 18;
    char line[220];
    gfx_target_screen(); gfx_noclip();
    gfx_fill(0, 0, gfx_w, gfx_h, 0x07131A);
    gfx_fill(0, 0, gfx_w, 30, 0x0A1A22);
    gfx_fill(0, 30, gfx_w, 1, 0x1B3A44);
    ksnprintf(line, sizeof(line), "ROS (RealOS) // WEB BROWSER   %s", br_title[0] ? br_title : "New tab");
    gfx_text(12, 7, line, 1, 0x7FE6EA);
    /* address bar */
    gfx_fill(10, 40, gfx_w - 20, 26, 0x0E2630);
    gfx_fill(10, 40, gfx_w - 20, 1, br_input ? 0x7FE6EA : 0x1E4A52);
    gfx_fill(10, 65, gfx_w - 20, 1, br_input ? 0x7FE6EA : 0x1E4A52);
    ksnprintf(line, sizeof(line), "Go: %s", br_input ? br_url : (br_url[0] ? br_url : "type a URL and press Enter"));
    gfx_text_limit(18, 45, line, 1, br_input ? 0xDDEFF2 : 0x9FC2C8, gfx_w - 36);
    if (br_input) { int cx = 18 + (int)strlen(line) * 8; gfx_fill(cx + 1, 46, 7, 15, 0x7FE6EA); }
    /* status */
    if (br_status == 1) { strcpy(line, "Loading ..."); gfx_text(16, 78, line, 1, 0xF2CF6B); }
    else if (br_status == -1) { gfx_text_limit(16, 78, br_err, 1, 0xFF7B72, cols); }
    else if (br_status == 2) { ksnprintf(line, sizeof(line), "Loaded %d characters from %s", br_len, br_url); gfx_text_limit(16, 78, line, 1, 0x6EE7A0, cols); }
    gfx_fill(0, 106, gfx_w, 1, 0x1B3A44);
    if (br_len > 0) br_wrap_draw(116, rows, cols);
    else if (br_status != 1) {
        gfx_text(16, 124, "ROS Browser - real HTTP over the e1000 Ethernet card.", 1, 0x7FA3AD);
        gfx_text(16, 146, "Type a URL such as http://example.com/ and press Enter.", 1, 0x7FA3AD);
        gfx_text(16, 168, "Enter: type a URL    Up/Down/PageUp/PageDown: scroll    Esc: close", 1, 0x7FA3AD);
    }
    gfx_fill(0, gfx_h - 30, gfx_w, 30, 0x0A1A22);
    gfx_fill(0, gfx_h - 30, gfx_w, 1, 0x1B3A44);
    gfx_text(12, gfx_h - 22, "Enter: type URL    Up/Down/PgUp/PgDn: scroll    Esc: close browser", 1, 0x9FC2C8);
    if (toast_active()) toast_draw();
    gfx_present();
}
static void br_load(const char *target) {
    u8 *body = NULL; u32 len = 0;
    char line[220];
    br_status = 1; br_scroll = 0; br_len = 0; br_page[0] = 0; br_title[0] = 0;
    ksnprintf(line, sizeof(line), "Loading %s ...", target);
    strcpy(br_err, line);
    br_draw();
    if (target[0] == '/' || (target[0] != 'h' && strstr(target, ".html"))) {
        if (fs_read(target, &body, &len)) {
            if (len > BR_TEXT) len = BR_TEXT;
            body[len] = 0;
            br_strip_html((const char *)body, (int)len);
            kfree(body);
            br_status = 2;
        } else { br_status = -1; ksnprintf(br_err, sizeof(br_err), "I cannot open the local page: %s", target); }
        br_draw();
        return;
    }
    {
        char url[200];
        if (strncmp(target, "http://", 7) == 0) ksnprintf(url, sizeof(url), "%s", target);
        else ksnprintf(url, sizeof(url), "http://%s", target);
        ksnprintf(br_url, sizeof(br_url), "%s", url);
        if (net_http_get(url, &body, &len)) {
            br_strip_html((const char *)body, (int)len);
            kfree(body);
            br_status = 2;
        } else {
            br_status = -1;
            ksnprintf(br_err, sizeof(br_err), "Could not load %s. Check netinfo (network card and IP).", url);
        }
    }
    br_draw();
}
int browser_open(const char *arg) {
    int done = 0;
    if (arg && arg[0]) {
        ksnprintf(br_url, sizeof(br_url), "%s", arg);
        br_input = 0;
        br_status = -1; br_len = 0; strcpy(br_err, "Press Enter or type a new URL to load a page.");
        if (strncmp(arg, "http://", 7) == 0 || arg[0] == '/' || strstr(arg, ".html")) br_load(arg);
    } else {
        br_url[0] = 0; br_input = 1; br_status = 0; br_len = 0;
    }
    gfx_target_screen(); gfx_noclip();
    while (!done) {
        int ev, dirty = 0;
        while ((ev = key_pop_event())) {
            dirty = 1;
            if (br_input) {
                int n = (int)strlen(br_url);
                if (ev == 27) { done = 1; break; }
                if (ev == '\n') {
                    if (br_url[0]) { br_input = 0; br_draw(); br_load(br_url); }
                } else if (ev == '\b') { if (n > 0) br_url[n - 1] = 0; }
                else if (ev >= 32 && ev < 127 && n < 190) { br_url[n] = (char)ev; br_url[n + 1] = 0; }
            } else {
                if (ev == 27) { done = 1; break; }
                if (ev == '\n') { br_input = 1; br_url[0] = 0; br_scroll = 0; }
                else if (ev == KM_DOWN) br_scroll++;
                else if (ev == KM_UP) { if (br_scroll > 0) br_scroll--; }
                else if (ev == KM_PAGEDOWN) br_scroll += (gfx_h - 148) / 18 - 2;
                else if (ev == KM_PAGEUP) { br_scroll -= (gfx_h - 148) / 18 - 2; if (br_scroll < 0) br_scroll = 0; }
            }
        }
        if (br_scroll < 0) br_scroll = 0;
        if (dirty) br_draw();
        input_frame_end();
        if (!done) hlt();
    }
    return 1;
}
