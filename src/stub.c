/* RealScript app host. This is the start of every compiled RealScript app
   for Windows. The compiler appends the app source (or page) to the end of
   this program. Games run in their own real window with the RealScript
   engine inside this file. No browser is needed.
   The same stub is also the installer when the payload kind is 'I'. */
#define RS_APP 1
#include "realscript.c"

typedef struct {
    char kind;
    char name[64];
    unsigned char *body;
    unsigned bodylen;
    unsigned short w, h;
    unsigned char *engine;
    unsigned engine_len;
} Payload;

static const char MAGIC[8] = { 'R','S','A','P','P','1', 0, 0 };

static void join(char *out, size_t cap, const char *a, const char *b) {
    size_t la = strlen(a);
    if (la > 0 && (a[la - 1] == '\\' || a[la - 1] == '/')) snprintf(out, cap, "%s%s", a, b);
    else snprintf(out, cap, "%s\\%s", a, b);
}

static unsigned rd32(const unsigned char *p) {
    return (unsigned)p[0] | ((unsigned)p[1] << 8) | ((unsigned)p[2] << 16) | ((unsigned)p[3] << 24);
}
static void wr32(unsigned char *p, unsigned v) {
    p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24);
}

static int read_self(const char *exe, unsigned char **out, size_t *out_n) {
    FILE *f = fopen(exe, "rb");
    long n;
    unsigned char *b;
    if (!f) return 0;
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
    if (n < 32) { fclose(f); return 0; }
    b = (unsigned char *)malloc((size_t)n);
    if (!b) { fclose(f); return 0; }
    if (fread(b, 1, (size_t)n, f) != (size_t)n) { free(b); fclose(f); return 0; }
    fclose(f);
    *out = b; *out_n = (size_t)n;
    return 1;
}

static int cut_payload(unsigned char *buf, size_t size, Payload *p) {
    unsigned paylen;
    unsigned char *start;
    unsigned nl, hl, o;
    if (size < 64) return 0;
    if (memcmp(buf + size - 8, MAGIC, 8) != 0) return 0;
    paylen = rd32(buf + size - 16);
    if (paylen != rd32(buf + size - 12)) return 0;
    if ((size_t)paylen + 16 > size) return 0;
    start = buf + size - 16 - paylen;
    if (memcmp(start, MAGIC, 8) != 0) return 0;
    p->engine = buf; p->engine_len = (unsigned)(start - buf);
    p->kind = (char)start[8];
    nl = start[9];
    hl = rd32(start + 10);
    p->w = (unsigned short)(start[14] | (start[15] << 8));
    p->h = (unsigned short)(start[16] | (start[17] << 8));
    o = 18;
    if (nl >= sizeof(p->name) || o + nl + hl > paylen) return 0;
    memcpy(p->name, start + o, nl); p->name[nl] = 0;
    o += nl;
    p->body = start + o; p->bodylen = hl;
    return 1;
}

static char *body_text(const unsigned char *body, unsigned len) {
    char *s = (char *)malloc((size_t)len + 1);
    if (!s) return 0;
    if (len) memcpy(s, body, len);
    s[len] = 0;
    return s;
}

static void make_url(const char *file, char *out, size_t cap) {
    size_t o = 0, i;
    const char *pre = "file:///";
    for (i = 0; pre[i] && o + 4 < cap; i++) out[o++] = pre[i];
    for (i = 0; file[i] && o + 4 < cap; i++) {
        unsigned char c = (unsigned char)file[i];
        if (c == '\\') out[o++] = '/';
        else if (c == ' ') { out[o++] = '%'; out[o++] = '2'; out[o++] = '0'; }
        else out[o++] = (char)c;
    }
    out[o] = 0;
}

static int write_html_file(const char *name, const unsigned char *html, unsigned len, char *file, size_t cap) {
    char tmp[MAX_PATH], dir1[MAX_PATH], dir2[MAX_PATH];
    FILE *f;
    GetTempPathA(MAX_PATH, tmp);
    join(dir1, sizeof(dir1), tmp, "RealScriptApps");
    CreateDirectoryA(dir1, 0);
    join(dir2, sizeof(dir2), dir1, name);
    CreateDirectoryA(dir2, 0);
    join(file, cap, dir2, "index.html");
    f = fopen(file, "wb");
    if (!f) return 0;
    if (len && fwrite(html, 1, len, f) != len) { fclose(f); return 0; }
    fclose(f);
    return 1;
}

/* Only used for old page apps (gui = enabled). Games never call this. */
static void launch_browser(const char *file, unsigned short w, unsigned short h) {
    char url[MAX_PATH * 3], args[MAX_PATH * 4];
    HINSTANCE r;
    make_url(file, url, sizeof(url));
    snprintf(args, sizeof(args), "--app=\"%s\" --window-size=%u,%u", url, (unsigned)w, (unsigned)h);
    r = ShellExecuteA(0, "open", "msedge.exe", args, 0, SW_SHOWNORMAL);
    if ((INT_PTR)r <= 32) r = ShellExecuteA(0, "open", "chrome.exe", args, 0, SW_SHOWNORMAL);
    if ((INT_PTR)r <= 32) ShellExecuteA(0, "open", file, 0, 0, SW_SHOWNORMAL);
}

static void show_error(void) {
    MessageBoxA(0, rs_cap_buf[0] ? rs_cap_buf : "The app stopped.", "RealScript", MB_ICONERROR);
}

static void run_page_app(const Payload *p) {
    char file[MAX_PATH];
    if (!write_html_file(p->name, p->body, p->bodylen, file, sizeof(file))) {
        MessageBoxA(0, "I could not write the app page to the temp folder.", "RealScript", MB_ICONERROR);
        return;
    }
    if (getenv("REALSCRIPT_NO_OPEN")) return;
    launch_browser(file, p->w, p->h);
}

static void run_app(Payload *p) {
    char *text;
    Node *prog;
    if (p->kind == 'A') { run_page_app(p); return; }
    text = body_text(p->body, p->bodylen);
    if (!text) { MessageBoxA(0, "Not enough memory.", "RealScript", MB_ICONERROR); return; }
    rs_cap_on = 1; rs_cap_len = 0; rs_cap_buf[0] = 0;
    reset_run();
    {
        char exe[MAX_PATH];
        GetModuleFileNameA(0, exe, MAX_PATH);
        load_all_extensions(exe);
    }
    reset_run();
    if (s_startswith(text, "RealScriptProject")) {
        char *code = rsp_to_code(text);
        if (code) text = code;
    }
    had_error = 0;
    prog = compile_text(text);
    if (!had_error && prog) run_program(prog);
    if (had_error) { show_error(); return; }
    if (g_game && (g_live || g_nmovie > 0)) {
        if (!native_run_game()) {
            MessageBoxA(0, "I could not open the app window.", "RealScript", MB_ICONERROR);
        } else if (had_error) show_error();
        return;
    }
    if (g_gui) {
        char *html = build_page();
        char file[MAX_PATH];
        rs_cap_on = 0;
        if (html && write_html_file(p->name, (const unsigned char *)html, (unsigned)strlen(html), file, sizeof(file))) {
            if (!getenv("REALSCRIPT_NO_OPEN")) launch_browser(file, p->w, p->h);
        } else {
            MessageBoxA(0, "I could not write the app page to the temp folder.", "RealScript", MB_ICONERROR);
        }
        return;
    }
    MessageBoxA(0, "This app has no game or page. Add 'game = enabled' and run 'realscript compile' again.", "RealScript", MB_ICONERROR);
}

static unsigned char *make_app_payload(const Payload *p, char kind, unsigned *out_n) {
    unsigned nl = (unsigned)strlen(p->name);
    unsigned bl = p->bodylen;
    unsigned paylen = 18 + nl + bl;
    unsigned char *b = (unsigned char *)malloc(paylen + 16);
    if (!b) return 0;
    memcpy(b, MAGIC, 8);
    b[8] = (unsigned char)kind; b[9] = (unsigned char)nl;
    wr32(b + 10, bl);
    b[14] = (unsigned char)(p->w & 255); b[15] = (unsigned char)(p->w >> 8);
    b[16] = (unsigned char)(p->h & 255); b[17] = (unsigned char)(p->h >> 8);
    memcpy(b + 18, p->name, nl);
    memcpy(b + 18 + nl, p->body, bl);
    wr32(b + paylen, paylen); wr32(b + paylen + 4, paylen);
    memcpy(b + paylen + 8, MAGIC, 8);
    *out_n = paylen + 16;
    return b;
}

static void run_installer(Payload *p) {
    char lad[MAX_PATH], dir[MAX_PATH], exe[MAX_PATH], ps[MAX_PATH * 6], tmp[MAX_PATH], psfile[MAX_PATH];
    const char *e = getenv("LOCALAPPDATA");
    FILE *f;
    unsigned char *ap;
    unsigned apn = 0, total;
    char *all;
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    char cmd[MAX_PATH * 7];
    char nested = (p->bodylen >= 9 && memcmp(p->body, "<!DOCTYPE", 9) == 0) ? 'A' : 'N';
    if (!e || !e[0]) e = getenv("USERPROFILE");
    if (!e || !e[0]) { MessageBoxA(0, "I can not find your user folder.", "RealScript", MB_ICONERROR); return; }
    ap = make_app_payload(p, nested, &apn);
    if (!ap) { MessageBoxA(0, "Not enough memory.", "RealScript", MB_ICONERROR); return; }
    snprintf(lad, sizeof(lad), "%s", e);
    join(dir, sizeof(dir), lad, "Programs");
    CreateDirectoryA(dir, 0);
    {
        char d1[MAX_PATH], d2[MAX_PATH];
        join(d1, sizeof(d1), lad, "Programs");
        join(d2, sizeof(d2), d1, p->name);
        CreateDirectoryA(d2, 0);
        join(exe, sizeof(exe), d2, p->name);
        strncat(exe, ".exe", sizeof(exe) - strlen(exe) - 1);
    }
    total = p->engine_len + apn;
    all = (char *)malloc(total);
    if (!all) { free(ap); MessageBoxA(0, "Not enough memory.", "RealScript", MB_ICONERROR); return; }
    memcpy(all, p->engine, p->engine_len);
    memcpy(all + p->engine_len, ap, apn);
    f = fopen(exe, "wb");
    if (!f || fwrite(all, 1, total, f) != total) {
        if (f) fclose(f);
        free(all); free(ap);
        MessageBoxA(0, "I could not write the app. Is it running already?", "RealScript", MB_ICONERROR);
        return;
    }
    fclose(f);
    free(all); free(ap);

    /* Desktop and Start Menu shortcuts through the built-in PowerShell. */
    snprintf(ps, sizeof(ps),
        "$w=New-Object -ComObject WScript.Shell;"
        "$p='%s';"
        "$d=Join-Path ([Environment]::GetFolderPath('Desktop')) '%s.lnk';"
        "$s=$w.CreateShortcut($d);$s.TargetPath=$p;$s.Save();"
        "$m=Join-Path ([Environment]::GetFolderPath('Programs')) '%s.lnk';"
        "$s=$w.CreateShortcut($m);$s.TargetPath=$p;$s.Save()", exe, p->name, p->name);
    GetTempPathA(MAX_PATH, tmp);
    join(psfile, sizeof(psfile), tmp, "realscript_setup.ps1");
    f = fopen(psfile, "wb");
    if (f) { fwrite(ps, 1, strlen(ps), f); fclose(f); }
    snprintf(cmd, sizeof(cmd), "powershell.exe -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File \"%s\"", psfile);
    ZeroMemory(&si, sizeof(si)); si.cb = sizeof(si);
    if (CreateProcessA(0, cmd, 0, 0, FALSE, CREATE_NO_WINDOW, 0, 0, &si, &pi)) {
        WaitForSingleObject(pi.hProcess, 30000);
        CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    }
    DeleteFileA(psfile);
    {
        char msg[MAX_PATH * 2];
        snprintf(msg, sizeof(msg), "Installed %s.\n\nLook on your Desktop and in the Start Menu.\n\nFile:\n%s", p->name, exe);
        MessageBoxA(0, msg, "RealScript Setup", MB_ICONINFORMATION);
    }
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE hp, LPSTR lp, int show) {
    char exe[MAX_PATH];
    unsigned char *buf = 0;
    size_t n = 0;
    Payload p;
    (void)hi; (void)hp; (void)lp; (void)show;
    GetModuleFileNameA(0, exe, MAX_PATH);
    if (!read_self(exe, &buf, &n) || !cut_payload(buf, n, &p)) {
        MessageBoxA(0, "This is a RealScript app, but its program is missing.", "RealScript", MB_ICONERROR);
        return 1;
    }
    if (p.kind == 'I') run_installer(&p);
    else run_app(&p);
    return 0;
}
