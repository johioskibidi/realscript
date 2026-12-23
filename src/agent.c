/* RealScript Agent - a friendly AI helper app for RealScript.
   This program is a small local web server. It serves the Agent page
   (engine/agent.html) in an app window and gives the page these powers:
     - talk to OpenAI-compatible and Anthropic-compatible AI APIs
     - fetch the model list from the API
     - read, write and list files in the project folder
     - run terminal commands and show the output
     - search the web
     - connect to MCP servers (stdio command or web link)
     - save chat history and chat names
   It only listens on 127.0.0.1 (this computer). Nothing is sent to any other
   server except the AI API, web searches and MCP servers that you set up. */

#define _WIN32_WINNT 0x0601
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <winhttp.h>
#include <shellapi.h>
#include <direct.h>
#include <process.h>
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <dirent.h>
#include <signal.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#define AGENT_VERSION "1.13.1"
#define AGENT_PORT 48765

/* ============================ small helpers ============================ */
static size_t slen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
static int seq(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return (int)(unsigned char)*a - (int)(unsigned char)*b; }
static int seqn(const char *a, const char *b, size_t n) { size_t i; for (i = 0; i < n; i++) if (a[i] != b[i]) return (int)(unsigned char)a[i] - (int)(unsigned char)b[i]; return 0; }
static int seqic(const char *a, const char *b, size_t n) { size_t i; for (i = 0; i < n; i++) { int ca = tolower((unsigned char)a[i]), cb = tolower((unsigned char)b[i]); if (ca != cb) return ca - cb; } return 0; }
static int s_startswith(const char *s, const char *p) { while (*p) { if (*s != *p) return 0; s++; p++; } return 1; }
static int s_ends(const char *s, const char *p) { size_t a = slen(s), b = slen(p); return b <= a && seq(s + a - b, p) == 0; }
static char *sdup(const char *s) { size_t n = slen(s) + 1; char *r = (char *)malloc(n); memcpy(r, s, n); return r; }
static char *sdup_n(const char *s, size_t n) { char *r = (char *)malloc(n + 1); memcpy(r, s, n); r[n] = 0; return r; }

typedef struct { char *s; size_t n, cap; } SB;
static void sb_init(SB *b) { b->cap = 128; b->n = 0; b->s = (char *)malloc(b->cap); b->s[0] = 0; }
static void sb_addn(SB *b, const char *s, size_t n) {
    if (b->n + n + 1 > b->cap) { while (b->cap < b->n + n + 1) b->cap *= 2; b->s = (char *)realloc(b->s, b->cap); }
    memcpy(b->s + b->n, s, n); b->n += n; b->s[b->n] = 0;
}
static void sb_add(SB *b, const char *s) { sb_addn(b, s, slen(s)); }
static void sb_ch(SB *b, char c) { sb_addn(b, &c, 1); }
static void sb_num(SB *b, long long v) { char t[32]; snprintf(t, sizeof(t), "%lld", v); sb_add(b, t); }
static char *sb_take(SB *b) { return b->s; }

static void json_esc(SB *b, const char *s) {
    sb_ch(b, '"');
    for (; s && *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '"') sb_add(b, "\\\"");
        else if (c == '\\') sb_add(b, "\\\\");
        else if (c == '\n') sb_add(b, "\\n");
        else if (c == '\r') sb_add(b, "\\r");
        else if (c == '\t') sb_add(b, "\\t");
        else if (c < 0x20) { char t[8]; snprintf(t, sizeof(t), "\\u%04x", c); sb_add(b, t); }
        else sb_ch(b, (char)c);
    }
    sb_ch(b, '"');
}

static int hexv(int c) { if (c >= '0' && c <= '9') return c - '0'; if (c >= 'a' && c <= 'f') return c - 'a' + 10; if (c >= 'A' && c <= 'F') return c - 'A' + 10; return -1; }
static void url_decode(const char *in, char *out, size_t cap) {
    size_t o = 0;
    while (*in && o + 2 < cap) {
        if (*in == '%' && hexv((unsigned char)in[1]) >= 0 && hexv((unsigned char)in[2]) >= 0) {
            out[o++] = (char)(hexv((unsigned char)in[1]) * 16 + hexv((unsigned char)in[2])); in += 3;
        } else if (*in == '+') { out[o++] = ' '; in++; }
        else out[o++] = *in++;
    }
    out[o] = 0;
}
static void url_encode(const char *in, SB *out) {
    static const char *hex = "0123456789ABCDEF";
    for (; *in; in++) {
        unsigned char c = (unsigned char)*in;
        if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') sb_ch(out, (char)c);
        else { sb_ch(out, '%'); sb_ch(out, hex[c >> 4]); sb_ch(out, hex[c & 15]); }
    }
}

/* ---------------------------- tiny JSON get ---------------------------- */
static const char *skip_ws(const char *p) { while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++; return p; }
/* Find the value after "key": in a flat JSON object. */
static const char *json_val(const char *json, const char *key) {
    size_t kl = slen(key);
    const char *p = json;
    int depth = 0;
    int in_str = 0;
    for (; *p; p++) {
        if (in_str) {
            if (*p == '\\' && p[1]) { p++; continue; }
            if (*p == '"') in_str = 0;
            continue;
        }
        if (*p == '"') {
            if (depth == 1 && seqn(p + 1, key, kl) == 0 && p[1 + kl] == '"') {
                const char *q = skip_ws(p + 2 + kl);
                if (*q == ':') return skip_ws(q + 1);
            }
            in_str = 1;
        } else if (*p == '{') depth++;
        else if (*p == '}') depth--;
    }
    return 0;
}
static int json_str(const char *json, const char *key, char *out, size_t cap) {
    const char *p = json_val(json, key);
    size_t o = 0;
    if (!p || *p != '"') return 0;
    p++;
    while (*p && *p != '"') {
        char c = *p++;
        if (c == '\\') {
            char e = *p++;
            if (e == 'n') c = '\n';
            else if (e == 'r') c = '\r';
            else if (e == 't') c = '\t';
            else if (e == 'b') c = '\b';
            else if (e == 'f') c = '\f';
            else if (e == 'u') {
                int h1 = hexv((unsigned char)p[0]), h2 = hexv((unsigned char)p[1]), h3 = hexv((unsigned char)p[2]), h4 = hexv((unsigned char)p[3]);
                int v = (h1 < 0 || h2 < 0 || h3 < 0 || h4 < 0) ? '?' : (h1 * 4096 + h2 * 256 + h3 * 16 + h4);
                p += 4;
                c = (v > 0 && v < 128) ? (char)v : '?';
            } else c = e;
        }
        if (o + 1 < cap) out[o++] = c;
    }
    out[o] = 0;
    return 1;
}
static int json_num(const char *json, const char *key, double *out) {
    const char *p = json_val(json, key);
    char *endp;
    double v;
    if (!p) return 0;
    v = strtod(p, &endp);
    if (endp == p) return 0;
    *out = v;
    return 1;
}
static int json_bool(const char *json, const char *key, int def) {
    const char *p = json_val(json, key);
    if (!p) return def;
    if (s_startswith(p, "true")) return 1;
    if (s_startswith(p, "false")) return 0;
    return def;
}

/* ============================ small file helpers ============================ */
static char *read_all(const char *path, size_t *out_n) {
    FILE *f = fopen(path, "rb");
    long n;
    char *b;
    if (!f) return 0;
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
    if (n < 0) { fclose(f); return 0; }
    b = (char *)malloc((size_t)n + 1);
    if (!b) { fclose(f); return 0; }
    if (n > 0 && fread(b, 1, (size_t)n, f) != (size_t)n) { free(b); fclose(f); return 0; }
    fclose(f);
    b[n] = 0;
    if (out_n) *out_n = (size_t)n;
    return b;
}
static int write_all(const char *path, const char *data, size_t n) {
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    if (n && fwrite(data, 1, n, f) != n) { fclose(f); return 0; }
    fclose(f);
    return 1;
}
static void path_dir_of(const char *path, char *out, size_t cap) {
    size_t n = slen(path), i, cut = 0;
    int found = 0;
    for (i = 0; i < n; i++) if (path[i] == '/' || path[i] == '\\') { cut = i; found = 1; }
    if (!found) { if (cap > 1) { out[0] = '.'; out[1] = 0; } return; }
    if (cut == 0) cut = 1;
    if (cut >= cap) cut = cap - 1;
    memcpy(out, path, cut); out[cut] = 0;
}
static void path_join_of(const char *a, const char *b, char *out, size_t cap) {
    size_t la = slen(a);
    if (la && (a[la - 1] == '/' || a[la - 1] == '\\')) snprintf(out, cap, "%s%s", a, b);
    else snprintf(out, cap, "%s/%s", a, b);
}
static void mkdir_p(const char *dir) {
    char tmp[1200];
    size_t i, n = slen(dir);
    if (n == 0 || n >= sizeof(tmp)) return;
    memcpy(tmp, dir, n + 1);
    for (i = 1; i < n; i++) {
        if (tmp[i] == '/' || tmp[i] == '\\') {
            if (i == 2 && tmp[1] == ':') continue;
            tmp[i] = 0;
#ifdef _WIN32
            CreateDirectoryA(tmp, 0);
#else
            mkdir(tmp, 0755);
#endif
            tmp[i] = dir[i];
        }
    }
#ifdef _WIN32
    CreateDirectoryA(tmp, 0);
#else
    mkdir(tmp, 0755);
#endif
}
static void home_dir(char *out, size_t cap) {
#ifdef _WIN32
    const char *p = getenv("USERPROFILE");
    if (!p) p = getenv("LOCALAPPDATA");
    if (!p) p = ".";
    snprintf(out, cap, "%s", p);
#else
    const char *p = getenv("HOME");
    if (!p) p = ".";
    snprintf(out, cap, "%s", p);
#endif
}
static long long now_ms(void) {
#ifdef _WIN32
    return (long long)GetTickCount();
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
#endif
}
static void sleep_ms(int ms) {
#ifdef _WIN32
    Sleep((DWORD)ms);
#else
    usleep((useconds_t)ms * 1000);
#endif
}

/* ============================ settings and app folders ============================ */
static char g_root[1024];     /* folder with agent.html and agent-knowledge.md */
static char g_data[1024];     /* app data folder */
static char g_cwd[1024];      /* folder where the agent started */
static char g_open_project[1024];
static char *g_settings = 0;
static char g_logpath[1200];

#ifdef _WIN32
static CRITICAL_SECTION g_cs;
#define LOCK() EnterCriticalSection(&g_cs)
#define UNLOCK() LeaveCriticalSection(&g_cs)
typedef void *ThreadHandle;
static void thread_start(void (*fn)(void *), void *arg) {
    uintptr_t h = _beginthread(fn, 0, arg);
    (void)h;
}
#else
static pthread_mutex_t g_cs = PTHREAD_MUTEX_INITIALIZER;
#define LOCK() pthread_mutex_lock(&g_cs)
#define UNLOCK() pthread_mutex_unlock(&g_cs)
static void thread_start(void (*fn)(void *), void *arg) {
    pthread_t t;
    if (pthread_create(&t, 0, (void *(*)(void *))fn, arg) == 0) pthread_detach(t);
}
#endif

static void agent_log(const char *msg) {
    FILE *f;
    if (!g_logpath[0]) return;
    f = fopen(g_logpath, "ab");
    if (!f) return;
    fprintf(f, "%s\n", msg);
    fclose(f);
}
static void agent_logf(const char *fmt, const char *a, const char *b) {
    char buf[1400];
    snprintf(buf, sizeof(buf), fmt, a ? a : "", b ? b : "");
    agent_log(buf);
}

static const char *default_settings(void) {
    return "{\"provider\":\"openai\",\"baseUrl\":\"https://api.openai.com/v1\",\"apiKey\":\"\",\"model\":\"\","
           "\"search\":true,\"mode\":\"chat\",\"permission\":\"auto\",\"project\":\"\"}";
}
static char *settings_snapshot(void) {
    char *r;
    LOCK();
    r = sdup(g_settings ? g_settings : default_settings());
    UNLOCK();
    return r;
}
static void cfg_str(const char *cfg, const char *key, const char *def, char *out, size_t cap) {
    if (!json_str(cfg, key, out, cap)) snprintf(out, cap, "%s", def ? def : "");
}
static int cfg_bool(const char *cfg, const char *key, int def) { return json_bool(cfg, key, def); }

static void load_settings(void) {
    char path[1200];
    char *raw;
    path_join_of(g_data, "settings.json", path, sizeof(path));
    raw = read_all(path, 0);
    LOCK();
    free(g_settings);
    g_settings = raw ? raw : sdup(default_settings());
    UNLOCK();
}
static void save_settings(const char *body) {
    char path[1200];
    path_join_of(g_data, "settings.json", path, sizeof(path));
    write_all(path, body, slen(body));
    LOCK();
    free(g_settings);
    g_settings = sdup(body);
    UNLOCK();
}

/* Resolve a path from the page: absolute, ~, or relative to the project folder. */
static void resolve_path(const char *in, char *out, size_t cap) {
    char base[1200], cfg[4096], project[1200];
    if (!in) in = "";
    if (in[0] == '~' && (in[1] == '/' || in[1] == '\\')) {
        char home[1024];
        home_dir(home, sizeof(home));
        snprintf(out, cap, "%s/%s", home, in + 2);
        goto clean;
    }
    if (in[0] == '/' || in[0] == '\\' || (isalpha((unsigned char)in[0]) && in[1] == ':')) {
        snprintf(out, cap, "%s", in);
        goto clean;
    }
    {
        char *cfg2 = settings_snapshot();
        cfg_str(cfg2, "project", "", project, sizeof(project));
        free(cfg2);
        (void)cfg;
    }
    if (project[0]) snprintf(base, sizeof(base), "%s", project);
    else snprintf(base, sizeof(base), "%s", g_cwd);
    if (!in[0]) { snprintf(out, cap, "%s", base); goto clean; }
    path_join_of(base, in, out, cap);
clean:
#ifdef _WIN32
    { char *p; for (p = out; *p; p++) if (*p == '\\') *p = '/'; }
#endif
}
static void base_project_dir(char *out, size_t cap) {
    char *cfg = settings_snapshot();
    char project[1200];
    cfg_str(cfg, "project", "", project, sizeof(project));
    free(cfg);
    if (project[0]) { resolve_path(project, out, cap); }
    else snprintf(out, cap, "%s", g_cwd);
}

/* ============================ web client ============================ */
/* Returns malloced body (NUL ended), sets *status and *out_len. 0 on transport error. */
#ifdef _WIN32
static char *http_req(const char *method, const char *url, const char *headers, const char *body, size_t body_len, size_t *out_len, int *status) {
    const char *u, *slash, *colon, *p, *path;
    int https = 0, port = 80, ok = 0;
    char host[256], pathbuf[2200], hdrbuf[4096];
    wchar_t whost[256], wpath[2200], wmethod[16], whdr[4096];
    HINTERNET ses = 0, con = 0, req = 0;
    DWORD st = 0, sz = sizeof(st), got = 0;
    SB out;
    if (status) *status = 0;
    if (s_startswith(url, "https://")) { https = 1; port = 443; u = url + 8; }
    else if (s_startswith(url, "http://")) { u = url + 7; }
    else return 0;
    slash = u; while (*slash && *slash != '/' && *slash != '?' && *slash != '#') slash++;
    colon = 0; for (p = u; p < slash; p++) if (*p == ':') colon = p;
    if (!colon) colon = slash;
    if (colon == u || (size_t)(colon - u) >= sizeof(host)) return 0;
    memcpy(host, u, (size_t)(colon - u)); host[colon - u] = 0;
    if (colon < slash) { port = 0; for (p = colon + 1; p < slash && *p >= '0' && *p <= '9'; p++) port = port * 10 + (*p - '0'); if (port <= 0) port = https ? 443 : 80; }
    if (*slash == '?') snprintf(pathbuf, sizeof(pathbuf), "/%s", slash);
    else snprintf(pathbuf, sizeof(pathbuf), "%s", *slash ? slash : "/");
    MultiByteToWideChar(CP_UTF8, 0, host, -1, whost, 256);
    MultiByteToWideChar(CP_UTF8, 0, pathbuf, -1, wpath, 2200);
    MultiByteToWideChar(CP_UTF8, 0, method, -1, wmethod, 16);
    ses = WinHttpOpen(L"RealScriptAgent/1.10", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!ses) return 0;
    WinHttpSetTimeouts(ses, 20000, 20000, 120000, 120000);
    con = WinHttpConnect(ses, whost, (INTERNET_PORT)port, 0);
    if (!con) goto done;
    req = WinHttpOpenRequest(con, wmethod, wpath, 0, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, https ? WINHTTP_FLAG_SECURE : 0);
    if (!req) goto done;
    { DWORD pol = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS; WinHttpSetOption(req, WINHTTP_OPTION_REDIRECT_POLICY, &pol, sizeof(pol)); }
    snprintf(hdrbuf, sizeof(hdrbuf), "%sUser-Agent: RealScriptAgent/1.10\r\n", headers ? headers : "");
    if (hdrbuf[0]) {
        MultiByteToWideChar(CP_UTF8, 0, hdrbuf, -1, whdr, 4096);
        WinHttpAddRequestHeaders(req, whdr, (DWORD)-1, WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE);
    }
    if (!WinHttpSendRequest(req, WINHTTP_NO_ADDITIONAL_HEADERS, 0, body ? (LPVOID)body : WINHTTP_NO_REQUEST_DATA, (DWORD)body_len, (DWORD)body_len, 0)) goto done;
    if (!WinHttpReceiveResponse(req, 0)) goto done;
    WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &st, &sz, WINHTTP_NO_HEADER_INDEX);
    sb_init(&out);
    for (;;) {
        char buf[16384];
        if (!WinHttpReadData(req, buf, sizeof(buf) - 1, &got)) { free(out.s); out.s = 0; goto done; }
        if (got == 0) break;
        sb_addn(&out, buf, got);
        if (out.n > 40u * 1024u * 1024u) break;
    }
    ok = 1;
done:
    if (status) *status = (int)st;
    if (req) WinHttpCloseHandle(req);
    if (con) WinHttpCloseHandle(con);
    if (ses) WinHttpCloseHandle(ses);
    if (!ok) return 0;
    if (out_len) *out_len = out.n;
    return out.s;
}
#else
/* Linux and macOS: use the system curl for web requests. */
static char *http_req(const char *method, const char *url, const char *headers, const char *body, size_t body_len, size_t *out_len, int *status) {
    SB cmd, out;
    FILE *p;
    char buf[8192], hf[512] = "", bf[512] = "", of[512];
    char qurl[1600];
    size_t got, i, o = 0;
    char *res = 0;
    if (status) *status = 200;
    for (i = 0; url[i] && o + 8 < sizeof(qurl); i++) {
        if (url[i] == '\'') { qurl[o++] = '\''; qurl[o++] = '\\'; qurl[o++] = '\''; qurl[o++] = '\''; }
        else qurl[o++] = url[i];
    }
    qurl[o] = 0;
    if (headers && headers[0]) {
        snprintf(hf, sizeof(hf), "/tmp/rsagent_h_%d.txt", (int)getpid());
        { FILE *f = fopen(hf, "wb"); if (f) { fputs(headers, f); fclose(f); } }
    }
    if (body && body_len) {
        snprintf(bf, sizeof(bf), "/tmp/rsagent_b_%d.txt", (int)getpid());
        write_all(bf, body, body_len);
    }
    snprintf(of, sizeof(of), "/tmp/rsagent_o_%d.txt", (int)getpid());
    sb_init(&cmd);
    sb_add(&cmd, "curl -sS -L --max-time 120 -o '"); sb_add(&cmd, of);
    sb_add(&cmd, "' -w '%{http_code}' -X "); sb_add(&cmd, method);
    if (hf[0]) { sb_add(&cmd, " -H @'"); sb_add(&cmd, hf); sb_add(&cmd, "'"); }
    if (bf[0]) { sb_add(&cmd, " --data-binary @'"); sb_add(&cmd, bf); sb_add(&cmd, "'"); }
    sb_add(&cmd, " '"); sb_add(&cmd, qurl); sb_add(&cmd, "'");
    p = popen(cmd.s, "r");
    free(cmd.s);
    if (!p) return 0;
    if (fgets(buf, sizeof(buf), p)) { if (status) *status = atoi(buf); }
    pclose(p);
    if (hf[0]) remove(hf);
    if (bf[0]) remove(bf);
    res = read_all(of, &got);
    remove(of);
    if (!res) return 0;
    if (out_len) *out_len = got;
    return res;
}
#endif
static char *http_get_text(const char *url, const char *headers, int *status, size_t *len) {
    return http_req("GET", url, headers, 0, 0, len, status);
}

/* ============================ run a command ============================ */
#ifdef _WIN32
static int run_capture(const char *cmd, const char *cwd, char **out, int *code, int timeout_ms) {
    SECURITY_ATTRIBUTES sa;
    HANDLE rd = 0, wr = 0, nul = INVALID_HANDLE_VALUE, hp = 0, ht = 0;
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    char *full;
    SB o;
    DWORD st = 0, start;
    sa.nLength = sizeof(sa); sa.lpSecurityDescriptor = 0; sa.bInheritHandle = TRUE;
    if (!CreatePipe(&rd, &wr, &sa, 0)) return 0;
    SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);
    nul = CreateFileA("NUL", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, 0);
    full = (char *)malloc(slen(cmd) + 32);
    sprintf(full, "cmd.exe /d /s /c \"%s\"", cmd);
    ZeroMemory(&si, sizeof(si)); si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW; si.wShowWindow = SW_HIDE;
    si.hStdInput = nul; si.hStdOutput = wr; si.hStdError = wr;
    ZeroMemory(&pi, sizeof(pi));
    if (!CreateProcessA(0, full, 0, 0, TRUE, CREATE_NO_WINDOW, 0, (cwd && cwd[0]) ? cwd : 0, &si, &pi)) {
        free(full); CloseHandle(rd); CloseHandle(wr); if (nul != INVALID_HANDLE_VALUE) CloseHandle(nul);
        return 0;
    }
    free(full);
    CloseHandle(wr);
    if (nul != INVALID_HANDLE_VALUE) CloseHandle(nul);
    sb_init(&o);
    start = GetTickCount();
    for (;;) {
        DWORD avail = 0, got = 0;
        char buf[4096];
        int done = 0;
        if (PeekNamedPipe(rd, 0, 0, 0, &avail, 0) && avail > 0) {
            if (ReadFile(rd, buf, (DWORD)(avail < sizeof(buf) ? avail : sizeof(buf)), &got, 0) && got > 0) {
                if (o.n < 400000) sb_addn(&o, buf, got);
                continue;
            }
        }
        if (WaitForSingleObject(pi.hProcess, 20) == WAIT_OBJECT_0) {
            done = 1;
            if (PeekNamedPipe(rd, 0, 0, 0, &avail, 0) && avail > 0) done = 0;
        }
        if (done) break;
        if ((DWORD)(GetTickCount() - start) > (DWORD)timeout_ms) { TerminateProcess(pi.hProcess, 1); break; }
    }
    GetExitCodeProcess(pi.hProcess, &st);
    CloseHandle(rd);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    *out = sb_take(&o);
    if (code) *code = (int)st;
    return 1;
}
#else
static int run_capture(const char *cmd, const char *cwd, char **out, int *code, int timeout_ms) {
    SB full, o;
    FILE *p;
    char buf[8192];
    size_t got;
    int rc;
    (void)timeout_ms;
    sb_init(&full);
    if (cwd && cwd[0]) { sb_add(&full, "cd '"); sb_add(&full, cwd); sb_add(&full, "' && ("); sb_add(&full, cmd); sb_add(&full, ") 2>&1"); }
    else { sb_add(&full, cmd); sb_add(&full, " 2>&1"); }
    p = popen(full.s, "r");
    free(full.s);
    if (!p) return 0;
    sb_init(&o);
    while ((got = fread(buf, 1, sizeof(buf), p)) > 0) { if (o.n < 400000) sb_addn(&o, buf, got); }
    rc = pclose(p);
    *out = sb_take(&o);
    if (code) *code = (rc >= 0 && WIFEXITED(rc)) ? WEXITSTATUS(rc) : -1;
    return 1;
}
#endif

/* ============================ MCP server processes ============================ */
typedef struct {
    int used;
    int id;
#ifdef _WIN32
    HANDLE hp, hin, hout;
#else
    FILE *fp;
    int hin, hout;
    pid_t pid;
#endif
} McpProc;
static McpProc g_mcp[16];
static int g_mcp_next_id = 1;

static int mcp_start(const char *cmd, const char *cwd, char *err, size_t errcap) {
    int slot = -1, i, id = 0;
#ifdef _WIN32
    SECURITY_ATTRIBUTES sa;
    HANDLE inR = 0, inW = 0, outR = 0, outW = 0, nul = INVALID_HANDLE_VALUE, hp = 0, ht = 0;
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    char *full;
    sa.nLength = sizeof(sa); sa.lpSecurityDescriptor = 0; sa.bInheritHandle = TRUE;
    if (!CreatePipe(&inR, &inW, &sa, 0)) { snprintf(err, errcap, "Could not make input pipe."); return 0; }
    if (!CreatePipe(&outR, &outW, &sa, 0)) { CloseHandle(inR); CloseHandle(inW); snprintf(err, errcap, "Could not make output pipe."); return 0; }
    SetHandleInformation(inW, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(outR, HANDLE_FLAG_INHERIT, 0);
    nul = CreateFileA("NUL", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, 0);
    full = (char *)malloc(slen(cmd) + 32);
    sprintf(full, "cmd.exe /d /s /c \"%s\"", cmd);
    ZeroMemory(&si, sizeof(si)); si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW; si.wShowWindow = SW_HIDE;
    si.hStdInput = inR; si.hStdOutput = outW; si.hStdError = nul;
    ZeroMemory(&pi, sizeof(pi));
    if (!CreateProcessA(0, full, 0, 0, TRUE, CREATE_NO_WINDOW, 0, (cwd && cwd[0]) ? cwd : 0, &si, &pi)) {
        free(full); CloseHandle(inR); CloseHandle(inW); CloseHandle(outR); CloseHandle(outW);
        if (nul != INVALID_HANDLE_VALUE) CloseHandle(nul);
        snprintf(err, errcap, "Could not start that MCP server command.");
        return 0;
    }
    free(full);
    CloseHandle(inR); CloseHandle(outW); if (nul != INVALID_HANDLE_VALUE) CloseHandle(nul);
    CloseHandle(pi.hThread);
    hp = pi.hProcess;
    LOCK();
    for (i = 0; i < 16; i++) if (!g_mcp[i].used) { slot = i; break; }
    if (slot >= 0) {
        id = g_mcp_next_id++;
        g_mcp[slot].used = 1; g_mcp[slot].id = id;
        g_mcp[slot].hp = hp; g_mcp[slot].hin = inW; g_mcp[slot].hout = outR;
    }
    UNLOCK();
    if (slot < 0) { TerminateProcess(hp, 1); CloseHandle(hp); CloseHandle(inW); CloseHandle(outR); snprintf(err, errcap, "Too many MCP servers are open."); return 0; }
    return id;
#else
    int inpipe[2], outpipe[2];
    pid_t pid;
    if (pipe(inpipe) != 0) return 0;
    if (pipe(outpipe) != 0) { close(inpipe[0]); close(inpipe[1]); return 0; }
    pid = fork();
    if (pid == 0) {
        char dirbuf[1200];
        if (cwd && cwd[0]) { snprintf(dirbuf, sizeof(dirbuf), "%s", cwd); chdir(dirbuf); }
        dup2(inpipe[0], 0); dup2(outpipe[1], 1);
        close(inpipe[0]); close(inpipe[1]); close(outpipe[0]); close(outpipe[1]);
        execl("/bin/sh", "sh", "-c", cmd, (char *)0);
        _exit(127);
    }
    if (pid < 0) { close(inpipe[0]); close(inpipe[1]); close(outpipe[0]); close(outpipe[1]); snprintf(err, errcap, "Could not start that MCP server command."); return 0; }
    close(inpipe[0]); close(outpipe[1]);
    LOCK();
    for (i = 0; i < 16; i++) if (!g_mcp[i].used) { slot = i; break; }
    if (slot >= 0) {
        id = g_mcp_next_id++;
        g_mcp[slot].used = 1; g_mcp[slot].id = id;
        g_mcp[slot].fp = fdopen(inpipe[1], "w"); g_mcp[slot].hin = inpipe[1]; g_mcp[slot].hout = outpipe[0]; g_mcp[slot].pid = pid;
    }
    UNLOCK();
    if (slot < 0) { kill(pid, SIGKILL); close(inpipe[1]); close(outpipe[0]); return 0; }
    return id;
#endif
}
static int buf_has_id(const char *buf, long long id) {
    const char *p = buf;
    char want[32];
    snprintf(want, sizeof(want), "%lld", id);
    while ((p = strstr(p, "\"id\"")) != 0) {
        const char *q = skip_ws(p + 4);
        if (*q == ':') {
            q = skip_ws(q + 1);
            if (strncmp(q, want, slen(want)) == 0) return 1;
        }
        p += 4;
    }
    return 0;
}
/* Send one JSON-RPC line and read response lines. Returns malloced text lines. */
static char *mcp_send(int id, const char *line) {
    SB out;
    long long want_id = -1;
    const char *pv;
    sb_init(&out);
    {
        double d;
        if (json_num(line, "id", &d)) want_id = (long long)d;
        else {
            /* string id */
            const char *v = json_val(line, "id");
            if (v && *v == '"') want_id = -2;
        }
    }
    (void)pv;
#ifdef _WIN32
    {
        HANDLE hin = 0, hout = 0, hp = 0;
        int found = 0, alive = 1, i;
        LOCK();
        for (i = 0; i < 16; i++) if (g_mcp[i].used && g_mcp[i].id == id) { hin = g_mcp[i].hin; hout = g_mcp[i].hout; hp = g_mcp[i].hp; break; }
        UNLOCK();
        if (!hin || !hout) return sb_take(&out);
        {
            DWORD written = 0;
            char *full = (char *)malloc(slen(line) + 2);
            sprintf(full, "%s\n", line);
            if (!WriteFile(hin, full, (DWORD)slen(full), &written, 0)) alive = 0;
            free(full);
        }
        if (!alive) { sb_add(&out, "\n{\"error\":\"MCP server is not running.\"}\n"); return sb_take(&out); }
        if (want_id == -1 && !json_val(line, "id")) return sb_take(&out); /* notification */
        {
            long long start = now_ms();
            char buf[16384];
            for (;;) {
                DWORD avail = 0, got = 0;
                if (PeekNamedPipe(hout, 0, 0, 0, &avail, 0) && avail > 0) {
                    if (ReadFile(hout, buf, (DWORD)(avail < sizeof(buf) ? avail : sizeof(buf)), &got, 0) && got > 0) {
                        sb_addn(&out, buf, got);
                        if (want_id > 0 && buf_has_id(out.s, want_id)) { found = 1; break; }
                        continue;
                    }
                }
                if (WaitForSingleObject(hp, 10) == WAIT_OBJECT_0) {
                    DWORD av2 = 0;
                    if (!PeekNamedPipe(hout, 0, 0, 0, &av2, 0) || av2 == 0) break;
                }
                if (now_ms() - start > 30000) break;
            }
            (void)found;
        }
    }
#else
    {
        int hin = -1, hout = -1;
        int i, found = 0;
        LOCK();
        for (i = 0; i < 16; i++) if (g_mcp[i].used && g_mcp[i].id == id) { hin = g_mcp[i].hin; hout = g_mcp[i].hout; break; }
        UNLOCK();
        if (hin < 0 || hout < 0) return sb_take(&out);
        { SB w; sb_init(&w); sb_add(&w, line); sb_ch(&w, '\n'); if (write(hin, w.s, w.n) < 0) { } free(w.s); }
        if (!json_val(line, "id")) return sb_take(&out);
        {
            long long start = now_ms();
            char buf[16384];
            while (now_ms() - start < 30000 && !found) {
                fd_set fds; struct timeval tv;
                FD_ZERO(&fds); FD_SET(hout, &fds); tv.tv_sec = 0; tv.tv_usec = 100000;
                if (select(hout + 1, &fds, 0, 0, &tv) > 0) {
                    ssize_t got = read(hout, buf, sizeof(buf));
                    if (got > 0) { sb_addn(&out, buf, (size_t)got); if (want_id > 0 && buf_has_id(out.s, want_id)) found = 1; }
                    else break;
                }
            }
        }
    }
#endif
    return sb_take(&out);
}
static void mcp_stop(int id) {
    int i;
    LOCK();
    for (i = 0; i < 16; i++) if (g_mcp[i].used && g_mcp[i].id == id) {
#ifdef _WIN32
        CloseHandle(g_mcp[i].hin); CloseHandle(g_mcp[i].hout);
        TerminateProcess(g_mcp[i].hp, 1); CloseHandle(g_mcp[i].hp);
#else
        close(g_mcp[i].hin); close(g_mcp[i].hout); kill(g_mcp[i].pid, SIGKILL);
#endif
        g_mcp[i].used = 0;
        break;
    }
    UNLOCK();
}

/* ============================ HTTP server helpers ============================ */
#ifdef _WIN32
typedef SOCKET RsSock;
#define RS_INVALID_SOCK INVALID_SOCKET
#define rs_closesock closesocket
#else
typedef int RsSock;
#define RS_INVALID_SOCK (-1)
#define rs_closesock close
#endif

static void send_all(RsSock c, const char *data, size_t n) {
    size_t sent = 0;
    while (sent < n) {
        int r = send(c, data + sent, (int)(n - sent), 0);
        if (r <= 0) break;
        sent += (size_t)r;
    }
}
static const char *status_text(int code) {
    if (code == 200) return "OK";
    if (code == 204) return "No Content";
    if (code == 400) return "Bad Request";
    if (code == 403) return "Forbidden";
    if (code == 404) return "Not Found";
    if (code == 500) return "Server Error";
    return "OK";
}
static void send_response(RsSock c, int code, const char *ctype, const char *body, size_t n) {
    char head[512];
    int hl = snprintf(head, sizeof(head), "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %lu\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n",
        code, status_text(code), ctype ? ctype : "text/plain; charset=utf-8", (unsigned long)n);
    send_all(c, head, (size_t)hl);
    if (n && body) send_all(c, body, n);
}
static void send_text(RsSock c, const char *s) { send_response(c, 200, "text/plain; charset=utf-8", s, slen(s)); }
static void send_json(RsSock c, const char *s) { send_response(c, 200, "application/json; charset=utf-8", s, slen(s)); }
static void send_error(RsSock c, const char *msg) {
    SB b;
    sb_init(&b);
    sb_add(&b, "{\"error\":");
    json_esc(&b, msg);
    sb_ch(&b, '}');
    send_json(c, b.s);
    free(b.s);
}
static const char *ctype_for(const char *path) {
    if (s_ends(path, ".html") || s_ends(path, ".htm")) return "text/html; charset=utf-8";
    if (s_ends(path, ".css")) return "text/css; charset=utf-8";
    if (s_ends(path, ".js") || s_ends(path, ".mjs")) return "application/javascript; charset=utf-8";
    if (s_ends(path, ".json")) return "application/json; charset=utf-8";
    if (s_ends(path, ".png")) return "image/png";
    if (s_ends(path, ".jpg") || s_ends(path, ".jpeg")) return "image/jpeg";
    if (s_ends(path, ".gif")) return "image/gif";
    if (s_ends(path, ".webp")) return "image/webp";
    if (s_ends(path, ".svg")) return "image/svg+xml";
    if (s_ends(path, ".ico")) return "image/x-icon";
    if (s_ends(path, ".mp3")) return "audio/mpeg";
    if (s_ends(path, ".wav")) return "audio/wav";
    if (s_ends(path, ".mp4")) return "video/mp4";
    if (s_ends(path, ".pdf")) return "application/pdf";
    if (s_ends(path, ".wasm")) return "application/wasm";
    return "text/plain; charset=utf-8";
}

/* Serve a file from the project folder (for the preview pane and downloads). */
static void serve_preview(RsSock c, const char *rel) {
    char base[1200], full[2400], decoded[1400];
    size_t n = 0;
    char *data;
    url_decode(rel, decoded, sizeof(decoded));
    if (strstr(decoded, "..")) { send_response(c, 403, "text/plain", "No.", 3); return; }
    if (!decoded[0]) snprintf(decoded, sizeof(decoded), "index.html");
    base_project_dir(base, sizeof(base));
    path_join_of(base, decoded, full, sizeof(full));
    data = read_all(full, &n);
    if (!data) { send_response(c, 404, "text/plain; charset=utf-8", "File not found.", 15); return; }
    send_response(c, 200, ctype_for(full), data, n);
    free(data);
}

/* ============================ API handlers ============================ */
/* ---- file tools ---- */
static void api_fs_read(RsSock c, const char *body) {
    char path[1200], full[1400];
    char *data, *raw;
    size_t n = 0;
    json_str(body, "path", path, sizeof(path));
    if (s_startswith(path, "http://") || s_startswith(path, "https://")) {
        int status = 0;
        size_t len = 0;
        char *web = http_get_text(path, "Accept: text/html, text/plain, */*\r\n", &status, &len);
        SB b;
        if (!web) { send_error(c, "Could not open that link."); return; }
        if (status >= 400) { free(web); send_error(c, "That link gave an error."); return; }
        if (len > 200000) len = 200000;
        sb_init(&b); sb_add(&b, "{\"content\":"); json_esc(&b, sdup_n(web, len)); sb_add(&b, "}");
        free(web); send_json(c, b.s); free(b.s);
        return;
    }
    resolve_path(path, full, sizeof(full));
    raw = read_all(full, &n);
    if (!raw) { send_error(c, "Could not read that file."); return; }
    {
        size_t i, lim = n < 200000 ? n : 200000;
        for (i = 0; i < lim && i < 2048; i++) if (raw[i] == 0) { free(raw); send_error(c, "That file is not text."); return; }
        { SB b; sb_init(&b); sb_add(&b, "{\"path\":"); json_esc(&b, full); sb_add(&b, ",\"content\":"); json_esc(&b, sdup_n(raw, lim)); sb_add(&b, "}"); free(raw); send_json(c, b.s); free(b.s); }
    }
    (void)data;
}
static void api_fs_write(RsSock c, const char *body) {
    char path[1200], full[1400], par[1400];
    char *content;
    const char *v = json_val(body, "content");
    size_t n;
    if (!json_str(body, "path", path, sizeof(path)) || !path[0]) { send_error(c, "Where should I save the file?"); return; }
    if (!v || *v != '"') { send_error(c, "The file content is missing."); return; }
    content = sdup("");
    {
        /* decode the JSON string value directly from the body */
        size_t cap = slen(v) + 1, o = 0;
        const char *p = v + 1;
        char *buf = (char *)malloc(cap);
        while (*p && *p != '"') {
            char ch = *p++;
            if (ch == '\\') {
                char e = *p++;
                if (e == 'n') ch = '\n';
                else if (e == 'r') ch = '\r';
                else if (e == 't') ch = '\t';
                else if (e == 'b') ch = '\b';
                else if (e == 'f') ch = '\f';
                else if (e == 'u') {
                    int h1 = hexv((unsigned char)p[0]), h2 = hexv((unsigned char)p[1]), h3 = hexv((unsigned char)p[2]), h4 = hexv((unsigned char)p[3]);
                    int cv = (h1 < 0 || h2 < 0 || h3 < 0 || h4 < 0) ? '?' : (h1 * 4096 + h2 * 256 + h3 * 16 + h4);
                    p += 4;
                    ch = (cv > 0 && cv < 128) ? (char)cv : '?';
                } else ch = e;
            }
            buf[o++] = ch;
        }
        buf[o] = 0;
        free(content);
        content = buf;
    }
    resolve_path(path, full, sizeof(full));
    path_dir_of(full, par, sizeof(par));
    if (par[0] && seq(par, ".") != 0) mkdir_p(par);
    n = slen(content);
    if (!write_all(full, content, n)) { free(content); send_error(c, "Could not write that file. Check the folder name."); return; }
    {
        SB b;
        sb_init(&b);
        sb_add(&b, "{\"ok\":true,\"bytes\":"); sb_num(&b, (long long)n);
        sb_add(&b, ",\"path\":"); json_esc(&b, full); sb_add(&b, "}");
        free(content);
        send_json(c, b.s);
        free(b.s);
    }
}
static void api_fs_list(RsSock c, const char *body) {
    char path[1200], full[1400];
    SB b;
    int count = 0;
    json_str(body, "path", path, sizeof(path));
    resolve_path(path, full, sizeof(full));
    if (slen(full) > 2 && s_ends(full, "/")) full[slen(full) - 1] = 0;
    sb_init(&b);
    sb_add(&b, "{\"path\":");
    json_esc(&b, full);
    sb_add(&b, ",\"entries\":[");
#ifdef _WIN32
    {
        WIN32_FIND_DATAA fd;
        char pat[1500];
        HANDLE h;
        snprintf(pat, sizeof(pat), "%s/*", full);
        h = FindFirstFileA(pat, &fd);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                if (seq(fd.cFileName, ".") == 0 || seq(fd.cFileName, "..") == 0) continue;
                if (count++) sb_ch(&b, ',');
                sb_add(&b, "{\"name\":"); json_esc(&b, fd.cFileName);
                sb_add(&b, ",\"dir\":"); sb_add(&b, (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? "true" : "false");
                sb_add(&b, "}");
            } while (FindNextFileA(h, &fd) && count < 1000);
            FindClose(h);
        }
    }
#else
    {
        DIR *d = opendir(full);
        struct dirent *de;
        /* folder missing: return an empty list */
        if (d) {
            while ((de = readdir(d)) != 0 && count < 1000) {
                char fp[2000];
                struct stat stt;
                int isdir;
                if (seq(de->d_name, ".") == 0 || seq(de->d_name, "..") == 0) continue;
                snprintf(fp, sizeof(fp), "%s/%s", full, de->d_name);
                isdir = stat(fp, &stt) == 0 && S_ISDIR(stt.st_mode);
                if (count++) sb_ch(&b, ',');
                sb_add(&b, "{\"name\":"); json_esc(&b, de->d_name);
                sb_add(&b, ",\"dir\":"); sb_add(&b, isdir ? "true" : "false");
                sb_add(&b, "}");
            }
            closedir(d);
        }
    }
#endif
    sb_add(&b, "]}");
    send_json(c, b.s);
    free(b.s);
}
static void api_fs_mkdir(RsSock c, const char *body) {
    char path[1200], full[1400];
    json_str(body, "path", path, sizeof(path));
    resolve_path(path, full, sizeof(full));
    mkdir_p(full);
    { SB b; sb_init(&b); sb_add(&b, "{\"ok\":true,\"path\":"); json_esc(&b, full); sb_add(&b, "}"); send_json(c, b.s); free(b.s); }
}
static void api_run(RsSock c, const char *body) {
    char cmd[8000], cwd[1200], full[1400];
    char *out = 0;
    int code = -1, ok;
    if (!json_str(body, "command", cmd, sizeof(cmd)) || !cmd[0]) { send_error(c, "What command should I run?"); return; }
    if (json_str(body, "cwd", cwd, sizeof(cwd)) && cwd[0]) resolve_path(cwd, full, sizeof(full));
    else base_project_dir(full, sizeof(full));
    ok = run_capture(cmd, full, &out, &code, 120000);
    if (!ok) { send_error(c, "I could not start that command."); return; }
    {
        SB b;
        size_t lim = slen(out) < 100000 ? slen(out) : 100000;
        sb_init(&b);
        sb_add(&b, "{\"code\":"); sb_num(&b, code);
        sb_add(&b, ",\"output\":"); json_esc(&b, sdup_n(out, lim));
        sb_add(&b, ",\"cwd\":"); json_esc(&b, full); sb_add(&b, "}");
        send_json(c, b.s);
        free(b.s);
        free(out);
    }
}

/* ---- AI API proxy ---- */
static void build_api_url(const char *kind, char *out, size_t cap) {
    char *cfg = settings_snapshot();
    char provider[32], base[700], key[700];
    cfg_str(cfg, "provider", "openai", provider, sizeof(provider));
    cfg_str(cfg, "baseUrl", "", base, sizeof(base));
    cfg_str(cfg, "apiKey", "", key, sizeof(key));
    free(cfg);
    if (!base[0]) snprintf(base, sizeof(base), seq(provider, "anthropic") == 0 ? "https://api.anthropic.com/v1" : "https://api.openai.com/v1");
    while (slen(base) > 1 && s_ends(base, "/")) base[slen(base) - 1] = 0;
    if (seq(kind, "models") == 0) {
        if (s_ends(base, "/models")) snprintf(out, cap, "%s", base);
        else if (s_ends(base, "/v1")) snprintf(out, cap, "%s/models", base);
        else if (s_ends(base, "/chat/completions") || s_ends(base, "/messages")) {
            char tmp[700];
            snprintf(tmp, sizeof(tmp), "%s", base);
            { char *s = strrchr(tmp, '/'); if (s) *s = 0; }
            { char *s = strrchr(tmp, '/'); if (s) *s = 0; }
            snprintf(out, cap, "%s/models", tmp);
        }
        else snprintf(out, cap, "%s/v1/models", base);
    } else {
        if (s_ends(base, "/chat/completions") || s_ends(base, "/messages")) snprintf(out, cap, "%s", base);
        else if (s_ends(base, "/v1")) snprintf(out, cap, "%s/%s", base, seq(provider, "anthropic") == 0 ? "messages" : "chat/completions");
        else snprintf(out, cap, "%s/v1/%s", base, seq(provider, "anthropic") == 0 ? "messages" : "chat/completions");
    }
}
static void api_models(RsSock c) {
    char url[1500], *cfg, provider[32], key[700], headers[1400], *res;
    size_t len = 0;
    int status = 0;
    build_api_url("models", url, sizeof(url));
    cfg = settings_snapshot();
    cfg_str(cfg, "provider", "openai", provider, sizeof(provider));
    cfg_str(cfg, "apiKey", "", key, sizeof(key));
    free(cfg);
    if (seq(provider, "anthropic") == 0) {
        if (key[0]) snprintf(headers, sizeof(headers), "x-api-key: %s\r\nanthropic-version: 2023-06-01\r\nAccept: application/json\r\n", key);
        else snprintf(headers, sizeof(headers), "anthropic-version: 2023-06-01\r\nAccept: application/json\r\n");
    } else {
        if (key[0]) snprintf(headers, sizeof(headers), "Authorization: Bearer %s\r\nAccept: application/json\r\n", key);
        else snprintf(headers, sizeof(headers), "Accept: application/json\r\n");
    }
    res = http_get_text(url, headers, &status, &len);
    if (!res) {
        SB b; sb_init(&b); sb_add(&b, "{\"error\":{\"message\":\"I could not reach the model list. Check the Base URL and your internet.\"}}"); send_json(c, b.s); free(b.s); return;
    }
    send_json(c, res);
    free(res);
}
static void api_llm(RsSock c, const char *query, const char *body, size_t blen) {
    char enc[2400], url[2400];
    char *cfg, provider[32], key[700], headers[1400], *res;
    size_t len = 0;
    int status = 0;
    const char *v = strstr(query, "url=");
    if (!v) { send_error(c, "Missing API link."); return; }
    v += 4;
    { size_t i = 0; while (v[i] && v[i] != '&' && i + 1 < sizeof(enc)) { enc[i] = v[i]; i++; } enc[i] = 0; }
    url_decode(enc, url, sizeof(url));
    if (!s_startswith(url, "http://") && !s_startswith(url, "https://")) { send_error(c, "The API link must start with http:// or https://."); return; }
    cfg = settings_snapshot();
    cfg_str(cfg, "provider", "openai", provider, sizeof(provider));
    cfg_str(cfg, "apiKey", "", key, sizeof(key));
    free(cfg);
    if (seq(provider, "anthropic") == 0) {
        snprintf(headers, sizeof(headers), "Content-Type: application/json\r\nx-api-key: %s\r\nanthropic-version: 2023-06-01\r\n", key);
    } else {
        snprintf(headers, sizeof(headers), "Content-Type: application/json\r\nAuthorization: Bearer %s\r\n", key);
    }
    res = http_req("POST", url, headers, body, blen, &len, &status);
    if (!res) {
        SB b; sb_init(&b); sb_add(&b, "{\"error\":{\"message\":\"I could not reach the AI API. Check the Base URL, API key and your internet.\"}}"); send_json(c, b.s); free(b.s); return;
    }
    send_json(c, res);
    free(res);
}

/* ---- web search (Bing RSS) ---- */
static void xml_unescape(const char *s, size_t n, SB *out) {
    size_t i = 0;
    while (i < n) {
        if (s[i] == '<') {
            size_t j = i + 1;
            int tag = 0;
            while (j < n && s[j] != '>' && j - i < 60) j++;
            if (j < n) {
                if (seqn(s + i + 1, "/", 1) == 0) tag = 1;
                if (tag) { i = j + 1; continue; }
            }
        }
        if (s[i] == '&') {
            if (i + 4 < n && seqn(s + i, "&amp;", 5) == 0) { sb_ch(out, '&'); i += 5; continue; }
            if (i + 3 < n && seqn(s + i, "&lt;", 4) == 0) { sb_ch(out, '<'); i += 4; continue; }
            if (i + 3 < n && seqn(s + i, "&gt;", 4) == 0) { sb_ch(out, '>'); i += 4; continue; }
            if (i + 5 < n && seqn(s + i, "&quot;", 6) == 0) { sb_ch(out, '"'); i += 6; continue; }
            if (i + 4 < n && seqn(s + i, "&#39;", 5) == 0) { sb_ch(out, '\''); i += 5; continue; }
            if (i + 5 < n && seqn(s + i, "&apos;", 6) == 0) { sb_ch(out, '\''); i += 6; continue; }
        }
        if (s[i] == '<') {
            while (i < n && s[i] != '>') i++;
            if (i < n) i++;
            continue;
        }
        sb_ch(out, s[i++]);
    }
}
static void strip_tags(const char *s, size_t n, SB *out) {
    SB tmp;
    size_t i;
    sb_init(&tmp);
    xml_unescape(s, n, &tmp);
    {
        const char *p = tmp.s;
        int in_tag = 0;
        for (i = 0; p[i]; i++) {
            if (p[i] == '<') { in_tag = 1; continue; }
            if (p[i] == '>' && in_tag) { in_tag = 0; continue; }
            if (!in_tag) sb_ch(out, p[i]);
        }
    }
    free(tmp.s);
}
static int tag_text(const char *it, const char *itend, const char *tag, SB *out) {
    char open[32], close[32];
    const char *a, *b, *e;
    size_t tl = slen(tag);
    sb_init(out);
    if (tl + 3 >= sizeof(open)) return 0;
    open[0] = '<'; memcpy(open + 1, tag, tl); open[tl + 1] = '>'; open[tl + 2] = 0;
    close[0] = '<'; close[1] = '/'; memcpy(close + 2, tag, tl); close[tl + 2] = '>'; close[tl + 3] = 0;
    a = strstr(it, open);
    if (!a || a > itend) return 0;
    a += tl + 2;
    e = strstr(a, close);
    if (!e || e > itend) return 0;
    b = a;
    if (seqn(a, "<![CDATA[", 9) == 0) { a += 9; e = strstr(a, "]]>"); if (!e || e > itend) e = itend; }
    for (; a < e; a++) sb_ch(out, *a);
    (void)b;
    return 1;
}
static void api_websearch(RsSock c, const char *body) {
    char q[700], enc[2100], url[2600], *res;
    size_t len = 0;
    int status = 0, count = 0;
    SB b;
    if (!json_str(body, "q", q, sizeof(q)) || !q[0]) { send_error(c, "What should I search for?"); return; }
    sb_init(&b);
    url_encode(q, &b);
    snprintf(enc, sizeof(enc), "%s", b.s);
    free(b.s);
    snprintf(url, sizeof(url), "https://www.bing.com/search?q=%s&format=rss&count=8&setlang=en&cc=US", enc);
    res = http_get_text(url, "Accept: application/rss+xml, application/xml, text/xml\r\n", &status, &len);
    sb_init(&b);
    sb_add(&b, "{\"results\":[");
    if (res && status < 400) {
        const char *p = res;
        while ((p = strstr(p, "<item>")) != 0 && count < 8) {
            const char *end = strstr(p, "</item>");
            if (!end) break;
            {
                SB t, l, d, clean, ut, ul;
                int ht = tag_text(p, end, "title", &t);
                int hl = tag_text(p, end, "link", &l);
                int hd = tag_text(p, end, "description", &d);
                sb_init(&clean); sb_init(&ut); sb_init(&ul);
                if (hd) strip_tags(d.s, slen(d.s), &clean);
                if (ht) xml_unescape(t.s, slen(t.s), &ut);
                if (hl) xml_unescape(l.s, slen(l.s), &ul);
                if (ht && hl) {
                    if (count++) sb_ch(&b, ',');
                    sb_add(&b, "{\"title\":"); json_esc(&b, ut.s);
                    sb_add(&b, ",\"url\":"); json_esc(&b, ul.s);
                    sb_add(&b, ",\"snippet\":"); json_esc(&b, clean.s);
                    sb_add(&b, "}");
                }
                free(t.s); free(l.s); free(d.s); free(clean.s); free(ut.s); free(ul.s);
            }
            p = end + 7;
        }
    }
    sb_add(&b, "]}");
    send_json(c, b.s);
    free(b.s);
    free(res);
}

/* ---- chat history ---- */
static void chat_list(RsSock c) {
    char dir[1200];
    SB b;
    int first = 1;
    path_join_of(g_data, "chats", dir, sizeof(dir));
    mkdir_p(dir);
    sb_init(&b);
    sb_add(&b, "[");
#ifdef _WIN32
    {
        WIN32_FIND_DATAA fd;
        char pat[1400];
        HANDLE h;
        snprintf(pat, sizeof(pat), "%s/*.json", dir);
        h = FindFirstFileA(pat, &fd);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                char full[1800], id[160];
                char *raw;
                size_t n = slen(fd.cFileName);
                if (n < 6) continue;
                memcpy(id, fd.cFileName, n - 5); id[n - 5] = 0;
                path_join_of(dir, fd.cFileName, full, sizeof(full));
                raw = read_all(full, 0);
                if (!raw) continue;
                {
                    char name[300]; double upd = 0;
                    cfg_str(raw, "name", "Chat", name, sizeof(name));
                    json_num(raw, "updated", &upd);
                    if (!first) sb_ch(&b, ',');
                    first = 0;
                    sb_add(&b, "{\"id\":"); json_esc(&b, id);
                    sb_add(&b, ",\"name\":"); json_esc(&b, name);
                    sb_add(&b, ",\"updated\":"); sb_num(&b, (long long)upd);
                    sb_add(&b, "}");
                }
                free(raw);
            } while (FindNextFileA(h, &fd));
            FindClose(h);
        }
    }
#else
    {
        DIR *d = opendir(dir);
        struct dirent *de;
        if (d) {
            while ((de = readdir(d)) != 0) {
                char full[1800], id[160];
                size_t n = slen(de->d_name);
                char *raw;
                if (n < 6 || !s_ends(de->d_name, ".json")) continue;
                memcpy(id, de->d_name, n - 5); id[n - 5] = 0;
                path_join_of(dir, de->d_name, full, sizeof(full));
                raw = read_all(full, 0);
                if (!raw) continue;
                {
                    char name[300]; double upd = 0;
                    cfg_str(raw, "name", "Chat", name, sizeof(name));
                    json_num(raw, "updated", &upd);
                    if (!first) sb_ch(&b, ',');
                    first = 0;
                    sb_add(&b, "{\"id\":"); json_esc(&b, id);
                    sb_add(&b, ",\"name\":"); json_esc(&b, name);
                    sb_add(&b, ",\"updated\":"); sb_num(&b, (long long)upd);
                    sb_add(&b, "}");
                }
                free(raw);
            }
            closedir(d);
        }
    }
#endif
    sb_add(&b, "]");
    send_json(c, b.s);
    free(b.s);
}
static int safe_id(const char *id) {
    size_t i;
    if (!id || !id[0] || slen(id) > 120) return 0;
    for (i = 0; id[i]; i++) if (!isalnum((unsigned char)id[i]) && id[i] != '-' && id[i] != '_') return 0;
    return 1;
}
static void chat_save(RsSock c, const char *body) {
    char id[160], path[1200], dir[1200];
    const char *v = json_val(body, "id");
    if (!json_str(body, "id", id, sizeof(id)) || !safe_id(id)) {
        /* make an id from the current time */
        snprintf(id, sizeof(id), "c%lld", (long long)time(0));
    }
    (void)v;
    path_join_of(g_data, "chats", dir, sizeof(dir));
    mkdir_p(dir);
    {
        char file[200];
        snprintf(file, sizeof(file), "%s.json", id);
        path_join_of(dir, file, path, sizeof(path));
        if (!write_all(path, body, slen(body))) { send_error(c, "Could not save the chat."); return; }
    }
    { SB b; sb_init(&b); sb_add(&b, "{\"ok\":true,\"id\":"); json_esc(&b, id); sb_add(&b, "}"); send_json(c, b.s); free(b.s); }
}
static void chat_get(RsSock c, const char *query) {
    char id[200], path[1400], dir[1200];
    const char *v = strstr(query, "id=");
    char *raw;
    if (!v) { send_error(c, "Which chat?"); return; }
    url_decode(v + 3, id, sizeof(id));
    { char *amp = strchr(id, '&'); if (amp) *amp = 0; }
    if (!safe_id(id)) { send_error(c, "That chat name is not allowed."); return; }
    path_join_of(g_data, "chats", dir, sizeof(dir));
    { char file[220]; snprintf(file, sizeof(file), "%s.json", id); path_join_of(dir, file, path, sizeof(path)); }
    raw = read_all(path, 0);
    if (!raw) { send_error(c, "Chat not found."); return; }
    send_json(c, raw);
    free(raw);
}
static void chat_delete(RsSock c, const char *body) {
    char id[200], path[1400], dir[1200], file[220];
    if (!json_str(body, "id", id, sizeof(id)) || !safe_id(id)) { send_error(c, "Which chat?"); return; }
    path_join_of(g_data, "chats", dir, sizeof(dir));
    snprintf(file, sizeof(file), "%s.json", id);
    path_join_of(dir, file, path, sizeof(path));
#ifdef _WIN32
    DeleteFileA(path);
#else
    remove(path);
#endif
    { SB b; sb_init(&b); sb_add(&b, "{\"ok\":true}"); send_json(c, b.s); free(b.s); }
}

/* ---- MCP endpoints ---- */
static void api_mcp(RsSock c, const char *route, const char *query, const char *body) {
    if (seq(route, "/api/mcp/start") == 0) {
        char cmd[2000], cwd[1300], base[1200], err[300] = "";
        int id;
        if (!json_str(body, "cmd", cmd, sizeof(cmd)) || !cmd[0]) { send_error(c, "What command starts the MCP server?"); return; }
        base_project_dir(base, sizeof(base));
        if (json_str(body, "cwd", cwd, sizeof(cwd)) && cwd[0]) resolve_path(cwd, base, sizeof(base));
        id = mcp_start(cmd, base, err, sizeof(err));
        if (!id) { send_error(c, err[0] ? err : "Could not start the MCP server."); return; }
        { SB b; sb_init(&b); sb_add(&b, "{\"ok\":true,\"id\":"); sb_num(&b, id); sb_add(&b, "}"); send_json(c, b.s); free(b.s); }
        return;
    }
    if (seq(route, "/api/mcp/send") == 0) {
        char line[16000];
        double idv = 0;
        char *lines;
        if (!json_num(body, "id", &idv)) { send_error(c, "Missing MCP server id."); return; }
        if (!json_str(body, "line", line, sizeof(line))) { send_error(c, "Missing MCP message."); return; }
        lines = mcp_send((int)idv, line);
        { SB b; sb_init(&b); sb_add(&b, "{\"lines\":"); json_esc(&b, lines); sb_add(&b, "}"); send_json(c, b.s); free(b.s); free(lines); }
        return;
    }
    if (seq(route, "/api/mcp/stop") == 0) {
        double idv = 0;
        if (json_num(body, "id", &idv)) mcp_stop((int)idv);
        { SB b; sb_init(&b); sb_add(&b, "{\"ok\":true}"); send_json(c, b.s); free(b.s); }
        return;
    }
    if (seq(route, "/api/mcp/http") == 0) {
        char enc[2000], url[2000], tok[1200], headers[1600], *res;
        const char *v = strstr(query, "url=");
        size_t len = 0;
        int status = 0;
        if (!v) { send_error(c, "Missing MCP server URL."); return; }
        { const char *e = strchr(v + 4, '&'); size_t n = e ? (size_t)(e - (v + 4)) : slen(v + 4); if (n >= sizeof(enc)) n = sizeof(enc) - 1; memcpy(enc, v + 4, n); enc[n] = 0; }
        url_decode(enc, url, sizeof(url));
        tok[0] = 0;
        { const char *t = strstr(query, "token="); if (t) { const char *e = strchr(t + 6, '&'); size_t n = e ? (size_t)(e - (t + 6)) : slen(t + 6); if (n >= sizeof(enc)) n = sizeof(enc) - 1; memcpy(enc, t + 6, n); enc[n] = 0; url_decode(enc, tok, sizeof(tok)); } }
        if (tok[0]) snprintf(headers, sizeof(headers), "Content-Type: application/json\r\nAccept: application/json, text/event-stream\r\nAuthorization: Bearer %s\r\n", tok);
        else snprintf(headers, sizeof(headers), "Content-Type: application/json\r\nAccept: application/json, text/event-stream\r\n");
        res = http_req("POST", url, headers, body, slen(body), &len, &status);
        if (!res) { send_error(c, "Could not reach that MCP server link."); return; }
        send_json(c, res);
        free(res);
        return;
    }
    send_error(c, "Unknown MCP action.");
}

static void api_meta(RsSock c) {
    SB b;
    sb_init(&b);
    sb_add(&b, "{\"version\":\"" AGENT_VERSION "\",\"cwd\":");
    json_esc(&b, g_cwd);
    sb_add(&b, ",\"dataDir\":"); json_esc(&b, g_data);
    sb_add(&b, ",\"openProject\":"); json_esc(&b, g_open_project);
#ifdef _WIN32
    sb_add(&b, ",\"os\":\"windows\"");
#else
    sb_add(&b, ",\"os\":\"unix\"");
#endif
    sb_add(&b, "}");
    send_json(c, b.s);
    free(b.s);
}
static void api_knowledge(RsSock c) {
    char path[1400];
    char *raw;
    path_join_of(g_root, "agent-knowledge.md", path, sizeof(path));
    raw = read_all(path, 0);
    if (!raw) { send_text(c, "RealScript Agent knowledge file is missing."); return; }
    send_response(c, 200, "text/markdown; charset=utf-8", raw, slen(raw));
    free(raw);
}
static void api_settings(RsSock c, const char *method, const char *body) {
    if (seq(method, "POST") == 0) {
        if (!body || body[0] != '{') { send_error(c, "Bad settings."); return; }
        save_settings(body);
        send_json(c, "{\"ok\":true}");
        return;
    }
    { char *cfg = settings_snapshot(); send_json(c, cfg); free(cfg); }
}

/* ============================ request handling ============================ */
static void handle_conn(void *arg) {
    RsSock c = (RsSock)(intptr_t)arg;
    SB raw;
    char *hdr_end = 0;
    char method[16] = "", target[2400] = "", path[1200] = "", query[1600] = "";
    char *body = 0;
    size_t content_len = 0, header_len = 0;
    sb_init(&raw);
    {
        char buf[8192];
        int n;
        for (;;) {
            n = recv(c, buf, sizeof(buf), 0);
            if (n <= 0) break;
            sb_addn(&raw, buf, (size_t)n);
            hdr_end = strstr(raw.s, "\r\n\r\n");
            if (hdr_end) break;
            if (raw.n > 100000) break;
        }
    }
    if (!hdr_end) { rs_closesock(c); free(raw.s); return; }
    header_len = (size_t)(hdr_end - raw.s) + 4;
    {
        char *line_end = strstr(raw.s, "\r\n");
        if (line_end) {
            char *sp = (char *)memchr(raw.s, ' ', (size_t)(line_end - raw.s));
            if (sp) {
                size_t ml = (size_t)(sp - raw.s);
                char *t = sp + 1;
                char *sp2 = (char *)memchr(t, ' ', (size_t)(line_end - t));
                size_t tl;
                if (ml >= sizeof(method)) ml = sizeof(method) - 1;
                memcpy(method, raw.s, ml); method[ml] = 0;
                if (!sp2) sp2 = line_end;
                tl = (size_t)(sp2 - t);
                if (tl >= sizeof(target)) tl = sizeof(target) - 1;
                memcpy(target, t, tl); target[tl] = 0;
            }
        }
        /* Content-Length */
        {
            char *p = raw.s;
            char *le = strstr(p, "\r\n");
            if (le) p = le + 2;
            while (p < hdr_end) {
                char *next = strstr(p, "\r\n");
                size_t ll = next ? (size_t)(next - p) : (size_t)(hdr_end - p);
                if (ll >= 15 && seqic(p, "content-length:", 15) == 0) {
                    content_len = (size_t)strtoul(p + 15, 0, 10);
                    break;
                }
                if (!next || next >= hdr_end) break;
                p = next + 2;
            }
        }
        if (content_len > 64u * 1024u * 1024u) content_len = 64u * 1024u * 1024u;
        body = (char *)malloc(content_len + 1);
        {
            size_t have = raw.n > header_len ? raw.n - header_len : 0;
            if (have > content_len) have = content_len;
            if (have) memcpy(body, raw.s + header_len, have);
            while (have < content_len) {
                int n = recv(c, body + have, (int)(content_len - have), 0);
                if (n <= 0) break;
                have += (size_t)n;
            }
            body[have] = 0;
            content_len = have;
        }
    }
    {
        char *q = strchr(target, '?');
        if (q) { *q = 0; snprintf(query, sizeof(query), "%s", q + 1); }
        if (target[0] == '/') snprintf(path, sizeof(path), "%s", target);
        else snprintf(path, sizeof(path), "/%s", target);
    }
    if (seq(method, "GET") == 0) {
        if (seq(path, "/") == 0 || seq(path, "/index.html") == 0) {
            char hp[1400];
            char *html;
            path_join_of(g_root, "agent.html", hp, sizeof(hp));
            html = read_all(hp, 0);
            if (!html) send_response(c, 500, "text/html; charset=utf-8", "<h1>RealScript Agent</h1><p>engine/agent.html is missing. Install RealScript again.</p>", 0);
            else { send_response(c, 200, "text/html; charset=utf-8", html, slen(html)); free(html); }
        }
        else if (s_startswith(path, "/preview/")) serve_preview(c, path + 9);
        else if (seq(path, "/preview") == 0) serve_preview(c, "");
        else if (seq(path, "/favicon.ico") == 0) send_response(c, 204, "text/plain", "", 0);
        else if (seq(path, "/api/settings") == 0) api_settings(c, "GET", body);
        else if (seq(path, "/api/meta") == 0) api_meta(c);
        else if (seq(path, "/api/knowledge") == 0) api_knowledge(c);
        else if (seq(path, "/api/models") == 0) api_models(c);
        else if (seq(path, "/api/chats") == 0) chat_list(c);
        else if (seq(path, "/api/chat") == 0) chat_get(c, query);
        else send_response(c, 404, "text/plain", "Not found.", 10);
    } else if (seq(method, "POST") == 0) {
        if (seq(path, "/api/settings") == 0) api_settings(c, "POST", body);
        else if (seq(path, "/api/llm") == 0) api_llm(c, query, body, content_len);
        else if (seq(path, "/api/fs/read") == 0) api_fs_read(c, body);
        else if (seq(path, "/api/fs/write") == 0) api_fs_write(c, body);
        else if (seq(path, "/api/fs/list") == 0) api_fs_list(c, body);
        else if (seq(path, "/api/fs/mkdir") == 0) api_fs_mkdir(c, body);
        else if (seq(path, "/api/run") == 0) api_run(c, body);
        else if (seq(path, "/api/websearch") == 0) api_websearch(c, body);
        else if (seq(path, "/api/chat") == 0) chat_save(c, body);
        else if (seq(path, "/api/chat/delete") == 0) chat_delete(c, body);
        else if (s_startswith(path, "/api/mcp/")) api_mcp(c, path, query, body);
        else send_response(c, 404, "text/plain", "Not found.", 10);
    } else {
        send_response(c, 400, "text/plain", "Bad request.", 12);
    }
    free(body);
    free(raw.s);
    rs_closesock(c);
}

/* ============================ startup ============================ */
static const char *find_engine_file(const char *rel, char *out, size_t cap) {
    const char *env = getenv("REALSCRIPT_ENGINE");
    char exedir[1024], home[1024];
    if (env && env[0]) {
        path_join_of(env, rel, out, cap);
        if (read_all(out, 0)) return out;
    }
    {
        char exe[1200] = "";
#ifdef _WIN32
        GetModuleFileNameA(0, exe, sizeof(exe));
#else
        {
            ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
            if (n > 0) exe[n] = 0;
        }
#endif
        if (exe[0]) {
            path_dir_of(exe, exedir, sizeof(exedir));
            path_join_of(exedir, "engine", out, cap); { size_t l = slen(out); snprintf(out + l, cap - l, "/%s", rel); if (read_all(out, 0)) return out; }
            path_join_of(exedir, "../engine", out, cap); { size_t l = slen(out); snprintf(out + l, cap - l, "/%s", rel); if (read_all(out, 0)) return out; }
            path_join_of(exedir, rel, out, cap); if (read_all(out, 0)) return out;
        }
    }
    home_dir(home, sizeof(home));
    snprintf(out, cap, "%s/RealScript/engine/%s", home, rel);
    if (read_all(out, 0)) return out;
#ifdef _WIN32
    { const char *lad = getenv("LOCALAPPDATA"); if (lad) { snprintf(out, cap, "%s/RealScript/engine/%s", lad, rel); if (read_all(out, 0)) return out; } }
#else
    snprintf(out, cap, "%s/.realscript/engine/%s", home, rel);
    if (read_all(out, 0)) return out;
#endif
    snprintf(out, cap, "engine/%s", rel);
    if (read_all(out, 0)) return out;
    return 0;
}
static void open_app_window(const char *url) {
    if (getenv("REALSCRIPT_NO_OPEN")) return;
#ifdef _WIN32
    char args[800];
    HINSTANCE r;
    snprintf(args, sizeof(args), "--app=\"%s\" --window-size=1440,940", url);
    r = ShellExecuteA(0, "open", "msedge.exe", args, 0, SW_SHOWNORMAL);
    if ((INT_PTR)r <= 32) r = ShellExecuteA(0, "open", "chrome.exe", args, 0, SW_SHOWNORMAL);
    if ((INT_PTR)r <= 32) ShellExecuteA(0, "open", url, 0, 0, SW_SHOWNORMAL);
#else
    char cmd[1400];
    snprintf(cmd, sizeof(cmd),
        "(chromium --app=\"%s\" --window-size=1440,940 || chromium-browser --app=\"%s\" --window-size=1440,940 || google-chrome --app=\"%s\" --window-size=1440,940 || xdg-open \"%s\") >/dev/null 2>&1 &",
        url, url, url, url);
    if (system(cmd) != 0) { }
#endif
}

static int parse_cmdline(char *line, char **argv, int max) {
    int n = 0;
    char *p = line;
    while (*p && n < max) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;
        if (*p == '"') {
            char *s = ++p;
            while (*p && *p != '"') p++;
            if (*p) *p++ = 0;
            argv[n++] = s;
        } else {
            char *s = p;
            while (*p && *p != ' ' && *p != '\t') p++;
            if (*p) *p++ = 0;
            argv[n++] = s;
        }
    }
    return n;
}

static int agent_main(int argc, char **argv) {
    int port = AGENT_PORT, i, tries;
    char cmdline[4096];
    char *args[16];
    int nargs;
    char cfgpath[1200];

#ifdef _WIN32
    InitializeCriticalSection(&g_cs);
#define RS_CMDLINE GetCommandLineA()
#else
    signal(SIGPIPE, SIG_IGN);
#define RS_CMDLINE ""
#endif
    snprintf(cmdline, sizeof(cmdline), "%s", RS_CMDLINE);
    nargs = parse_cmdline(cmdline, args, 16);
    g_open_project[0] = 0;
    for (i = 1; i < nargs; i++) {
        if (seq(args[i], "--port") == 0 && i + 1 < nargs) { port = atoi(args[++i]); if (port < 1024 || port > 65000) port = AGENT_PORT; }
        else if (seq(args[i], "--no-open") == 0) { /* ignore */ }
        else if (args[i][0] != '-') snprintf(g_open_project, sizeof(g_open_project), "%s", args[i]);
    }
    if (argc >= 2 && !g_open_project[0] && argv[1] && argv[1][0] != '-') snprintf(g_open_project, sizeof(g_open_project), "%s", argv[1]);
#ifdef _WIN32
    {
        HWND cw = GetConsoleWindow();
        if (cw && !getenv("RS_AGENT_DEBUG")) ShowWindow(cw, SW_HIDE);
    }
#endif

    /* data folder */
    {
        char base[1024];
#ifdef _WIN32
        const char *ad = getenv("APPDATA");
        if (!ad || !ad[0]) ad = getenv("USERPROFILE");
        if (!ad || !ad[0]) ad = ".";
        snprintf(base, sizeof(base), "%s/RealScriptAgent", ad);
        for (i = 0; base[i]; i++) if (base[i] == '\\') base[i] = '/';
#else
        char home[1024];
        home_dir(home, sizeof(home));
        snprintf(base, sizeof(base), "%s/.realscript-agent", home);
#endif
        snprintf(g_data, sizeof(g_data), "%s", base);
        mkdir_p(g_data);
        path_join_of(g_data, "chats", cfgpath, sizeof(cfgpath));
        mkdir_p(cfgpath);
    }
    path_join_of(g_data, "agent.log", g_logpath, sizeof(g_logpath));
    agent_log("--- RealScript Agent " AGENT_VERSION " starting ---");

    {
        char cwd[1024] = "";
#ifdef _WIN32
        GetCurrentDirectoryA(sizeof(cwd), cwd);
#else
        if (!getcwd(cwd, sizeof(cwd))) snprintf(cwd, sizeof(cwd), ".");
#endif
        snprintf(g_cwd, sizeof(g_cwd), "%s", cwd);
        for (i = 0; g_cwd[i]; i++) if (g_cwd[i] == '\\') g_cwd[i] = '/';
    }
    load_settings();
    {
        char hp[1400];
        if (find_engine_file("agent.html", hp, sizeof(hp))) {
            path_dir_of(hp, g_root, sizeof(g_root));
        } else {
            snprintf(g_root, sizeof(g_root), "engine");
            agent_log("engine/agent.html was not found. The page will be missing.");
        }
    }

#ifdef _WIN32
    { WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa); }
#endif
    {
        RsSock srv = socket(AF_INET, SOCK_STREAM, 0);
        struct sockaddr_in addr;
        int bound = 0, one = 1;
        if (srv == RS_INVALID_SOCK) { agent_log("Could not open a network socket."); return 1; }
        setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, (const char *)&one, sizeof(one));
        memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        for (tries = 0; tries < 30; tries++) {
            addr.sin_port = htons((unsigned short)(port + tries));
            if (bind(srv, (struct sockaddr *)&addr, sizeof(addr)) == 0) { bound = 1; port = port + tries; break; }
        }
        if (!bound || listen(srv, 32) != 0) { agent_log("Could not start the local server."); return 1; }
        {
            char url[160], msg[300];
            snprintf(url, sizeof(url), "http://127.0.0.1:%d/", port);
            snprintf(msg, sizeof(msg), "Listening on %s (project: %s)", url, g_open_project[0] ? g_open_project : "(none)");
            agent_log(msg);
            open_app_window(url);
        }
        for (;;) {
            RsSock c = accept(srv, 0, 0);
            if (c == RS_INVALID_SOCK) { sleep_ms(10); continue; }
            thread_start(handle_conn, (void *)(intptr_t)c);
        }
    }
    return 0;
}

#ifdef _WIN32
int WINAPI WinMain(HINSTANCE hi, HINSTANCE hp, LPSTR lp, int show) {
    (void)hi; (void)hp; (void)lp; (void)show;
    return agent_main(0, 0);
}
#else
int main(int argc, char **argv) { return agent_main(argc, argv); }
#endif
