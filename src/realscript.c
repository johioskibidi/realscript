/* RealScript - a small, simple programming language with a terminal tool.
   Written in C. No other language engine is used to run scripts. */
#ifdef RS_WASM
typedef __SIZE_TYPE__ size_t;
void *malloc(size_t);
void free(void *);
void *realloc(void *, size_t);
#define RS_NO_FILES 1
#else
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <direct.h>
#include <windows.h>
#include <winhttp.h>
#define RS_MKDIR(p) _mkdir(p)
#else
#include <dirent.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#define RS_MKDIR(p) mkdir((p), 0755)
#define closesocket close
#endif
#endif

/* ============================ tiny string helpers ============================ */
static size_t slen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
static int seq(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return (int)(unsigned char)*a - (int)(unsigned char)*b; }
static int s_startswith(const char *s, const char *p) { while (*p) { if (*s != *p) return 0; s++; p++; } return 1; }
static int s_endswith(const char *s, const char *p) { size_t a = slen(s), b = slen(p); if (b > a) return 0; return seq(s + a - b, p) == 0; }
static char *sdup(const char *s) { size_t n = slen(s) + 1; char *r = (char *)malloc(n); size_t i; for (i = 0; i < n; i++) r[i] = s[i]; return r; }
static char *scat(const char *a, const char *b) { size_t la = slen(a), lb = slen(b), i; char *r = (char *)malloc(la + lb + 1); for (i = 0; i < la; i++) r[i] = a[i]; for (i = 0; i < lb; i++) r[la + i] = b[i]; r[la + lb] = 0; return r; }
static char *sdup_n(const char *s, size_t n) { char *r = (char *)malloc(n + 1); size_t i; for (i = 0; i < n; i++) r[i] = s[i]; r[n] = 0; return r; }

typedef struct { char *s; size_t n, cap; } SB;
static void sb_init(SB *b) { b->cap = 64; b->n = 0; b->s = (char *)malloc(b->cap); b->s[0] = 0; }
static void sb_addn(SB *b, const char *s, size_t n) {
    size_t i;
    if (b->n + n + 1 > b->cap) { while (b->cap < b->n + n + 1) b->cap *= 2; b->s = (char *)realloc(b->s, b->cap); }
    for (i = 0; i < n; i++) b->s[b->n + i] = s[i];
    b->n += n; b->s[b->n] = 0;
}
static void sb_add(SB *b, const char *s) { sb_addn(b, s, slen(s)); }
static void sb_ch(SB *b, char c) { sb_addn(b, &c, 1); }
static char *sb_take(SB *b) { return b->s; }

static void num_to_buf(double v, char *out) {
    /* writes a number as short text, at most ~40 chars */
    char tmp[32];
    int t = 0, i;
    long long ip, fr;
    double frac;
    if (v != v) { out[0] = 'n'; out[1] = 'a'; out[2] = 'n'; out[3] = 0; return; }
    if (v > 9.0e18 || v < -9.0e18) { out[0] = 'b'; out[1] = 'i'; out[2] = 'g'; out[3] = 0; return; }
    if (v < 0) { *out++ = '-'; v = -v; }
    ip = (long long)v;
    frac = v - (double)ip;
    fr = (long long)(frac * 1000000.0 + 0.5);
    if (fr >= 1000000) { ip++; fr -= 1000000; }
    if (ip == 0) tmp[t++] = '0';
    while (ip > 0) { tmp[t++] = (char)('0' + (int)(ip % 10)); ip /= 10; }
    for (i = t - 1; i >= 0; i--) *out++ = tmp[i];
    if (fr > 0) {
        int d[6], k;
        for (k = 5; k >= 0; k--) { d[k] = (int)(fr % 10); fr /= 10; }
        k = 5;
        while (k >= 0 && d[k] == 0) k--;
        if (k >= 0) { *out++ = '.'; for (i = 0; i <= k; i++) *out++ = (char)('0' + d[i]); }
    }
    *out = 0;
}
static void sb_num(SB *b, double v) { char t[48]; num_to_buf(v, t); sb_add(b, t); }

/* ============================ output and input ============================ */
#ifdef RS_WASM
static char *out_buf = 0;
static size_t out_n = 0, out_cap = 0;
static void emit(const char *s) {
    size_t l = slen(s), i;
    if (out_n + l + 1 > out_cap) { out_cap = (out_n + l + 1) * 2 + 64; out_buf = (char *)realloc(out_buf, out_cap); }
    for (i = 0; i < l; i++) out_buf[out_n + i] = s[i];
    out_n += l; out_buf[out_n] = 0;
}
char *rs_out_ptr(void) { return out_buf ? out_buf : ""; }
int rs_out_len(void) { return (int)out_n; }
void rs_out_reset(void) { out_n = 0; if (out_buf) out_buf[0] = 0; }
static char *input_line(void) { return sdup(""); }
#else
static char rs_cap_buf[32768];
static int rs_cap_len = 0, rs_cap_on = 0;
static void emit(const char *s) {
    if (rs_cap_on) {
        size_t l = slen(s);
        if (rs_cap_len + (int)l < (int)sizeof(rs_cap_buf)) {
            memcpy(rs_cap_buf + rs_cap_len, s, l);
            rs_cap_len += (int)l;
            rs_cap_buf[rs_cap_len] = 0;
        }
        return;
    }
    fputs(s, stdout);
    fflush(stdout);
}
static char *input_line(void) {
    char buf[4096];
    size_t n;
    if (!fgets(buf, sizeof(buf), stdin)) return sdup("");
    n = slen(buf);
    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) buf[--n] = 0;
    return sdup(buf);
}
#endif

/* ============================ errors ============================ */
static int had_error = 0;
static void fail_at(int line, const char *msg) {
    SB b;
    if (had_error) return;
    had_error = 1;
    sb_init(&b);
    sb_add(&b, "Error on line ");
    sb_num(&b, (double)line);
    sb_add(&b, ": ");
    sb_add(&b, msg);
    sb_ch(&b, '\n');
    emit(b.s);
}
static void fail_msg(int line, const char *a, const char *b, const char *c) {
    SB s; sb_init(&s); sb_add(&s, a); sb_add(&s, b); sb_add(&s, c); fail_at(line, s.s);
}

/* ============================ lexer ============================ */
enum { T_EOF, T_NL, T_NUM, T_STR, T_ID, T_OP, T_RAW };
typedef struct { int kind; double num; char *str; int line; size_t start, end; } Tok;
static Tok *toks = 0;
static int ntoks = 0;
static const char *src = "";
static int tp = 0;

static int is_digit(int c) { return c >= '0' && c <= '9'; }
static int is_alpha(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
static int is_alnum(int c) { return is_alpha(c) || is_digit(c); }

static void lex_all(const char *text) {
    int cap = 256, n = 0, line = 1;
    int line_start = 1, gui_armed = 0, gui_depth = 0;
    size_t i = 0, len;
    src = text; len = slen(text);
    toks = (Tok *)malloc((size_t)cap * sizeof(Tok));
#define PUSH(t) do { if (n >= cap) { cap *= 2; toks = (Tok *)realloc(toks, (size_t)cap * sizeof(Tok)); } toks[n] = (t); n++; } while (0)
    while (i < len && !had_error) {
        char c = text[i];
        Tok tk;
        if (c == ' ' || c == '\t' || c == '\r') { i++; continue; }
        if (c == '\n') { tk.kind = T_NL; tk.num = 0; tk.str = 0; tk.line = line; tk.start = i; tk.end = i + 1; PUSH(tk); line++; i++; line_start = 1; gui_armed = 0; gui_depth = 0; continue; }
        if (c == '#' || (c == '/' && text[i + 1] == '/')) { while (i < len && text[i] != '\n') i++; continue; }
        if (c == '"') {
            SB b; size_t st = i;
            sb_init(&b); i++;
            while (i < len && text[i] != '"' && text[i] != '\n') {
                if (text[i] == '\\' && i + 1 < len) {
                    char e = text[i + 1];
                    if (e == 'n') { sb_ch(&b, '\n'); i += 2; continue; }
                    if (e == 't') { sb_ch(&b, '\t'); i += 2; continue; }
                    sb_ch(&b, e); i += 2; continue;
                }
                sb_ch(&b, text[i]); i++;
            }
            if (i >= len || text[i] != '"') { fail_at(line, "I opened a quote but never closed it."); break; }
            i++;
            tk.kind = T_STR; tk.num = 0; tk.str = sb_take(&b); tk.line = line; tk.start = st; tk.end = i; PUSH(tk); continue;
        }
        if (is_digit((unsigned char)c) || (c == '.' && is_digit((unsigned char)text[i + 1]))) {
            double v = 0; size_t st = i;
            while (i < len && is_digit((unsigned char)text[i])) { v = v * 10 + (text[i] - '0'); i++; }
            if (i < len && text[i] == '.') { double p = 0.1; i++; while (i < len && is_digit((unsigned char)text[i])) { v += (text[i] - '0') * p; p *= 0.1; i++; } }
            tk.kind = T_NUM; tk.num = v; tk.str = 0; tk.line = line; tk.start = st; tk.end = i; PUSH(tk); continue;
        }
        if (is_alpha((unsigned char)c)) {
            size_t st = i;
            while (i < len && is_alnum((unsigned char)text[i])) i++;
            tk.kind = T_ID; tk.num = 0; tk.str = sdup_n(text + st, i - st); tk.line = line; tk.start = st; tk.end = i; PUSH(tk);
            if (line_start) {
                int is_gui = seq(tk.str, "text") == 0 || seq(tk.str, "fetchimage") == 0;
                size_t j = i;
                while (j < len && (text[j] == ' ' || text[j] == '\t')) j++;
                if (!is_gui && seq(tk.str, "fetchvideo") == 0 && j < len && text[j] == '(') {
                    size_t k2 = j + 1;
                    while (k2 < len && (text[k2] == ' ' || text[k2] == '\t')) k2++;
                    if (k2 < len && is_digit((unsigned char)text[k2])) is_gui = 1;
                }
                if (is_gui && j < len && text[j] == '(') gui_armed = 1;
            }
            line_start = 0;
            continue;
        }
        {
            const char *two[] = { "==", "!=", "<=", ">=", "+=", "-=", "*=", "/=", 0 };
            const char *one = "+-*/%^()[]{},<>;=:!";
            int k, found = 0;
            size_t st = i;
            for (k = 0; two[k]; k++) {
                if (text[i] == two[k][0] && text[i + 1] == two[k][1]) {
                    tk.kind = T_OP; tk.num = 0; tk.str = sdup(two[k]); tk.line = line; tk.start = st; tk.end = i + 2; PUSH(tk); i += 2; found = 1; line_start = 0; break;
                }
            }
            if (found) continue;
            if (c && *one) {
                const char *p;
                for (p = one; *p; p++) {
                    if (*p == c) {
                        char b[2]; b[0] = c; b[1] = 0;
                        tk.kind = T_OP; tk.num = 0; tk.str = sdup(b); tk.line = line; tk.start = st; tk.end = i + 1; PUSH(tk); i++; found = 1; break;
                    }
                }
            }
            if (!found) { fail_at(line, "I do not understand this symbol. RealScript uses + - * / and ( )."); break; }
            {
                char oc = text[st];
                if (oc == ';') line_start = 1;
                else {
                    line_start = 0;
                    if (gui_armed && oc == '(') { gui_armed = 0; gui_depth = 1; }
                    else if (gui_depth > 0 && oc == '(') gui_depth++;
                    else if (gui_depth > 0 && oc == ')') {
                        gui_depth--;
                        if (gui_depth == 0) {
                            size_t j = i;
                            while (j < len && (text[j] == ' ' || text[j] == '\t' || text[j] == '\r')) j++;
                            if (!(j < len && text[j] == ',')) {
                                size_t rs = j, re = j, ee;
                                while (re < len && text[re] != '\n' && text[re] != '#' && text[re] != ';') re++;
                                ee = re;
                                while (ee > rs && (text[ee - 1] == ' ' || text[ee - 1] == '\t' || text[ee - 1] == '\r')) ee--;
                                tk.kind = T_RAW; tk.num = 0; tk.str = sdup_n(text + rs, ee - rs); tk.line = line; tk.start = rs; tk.end = ee; PUSH(tk);
                                i = re;
                            }
                        }
                    }
                }
            }
        }
    }
    { Tok tk; tk.kind = T_EOF; tk.num = 0; tk.str = 0; tk.line = line; tk.start = len; tk.end = len; PUSH(tk); }
#undef PUSH
    ntoks = n; tp = 0;
}

/* ============================ AST and parser ============================ */
enum {
    N_NUM, N_STR, N_BOOL, N_VAR, N_LIST, N_BIN, N_NOT, N_NEG, N_CALL, N_INDEX,
    N_BLOCK, N_SET, N_SAY, N_IF, N_REPEAT, N_WHILE, N_FOREVER, N_FOR, N_FORIN,
    N_CMD, N_RETURN, N_BREAK, N_CONTINUE, N_FINISH, N_EXPR, N_GUIITEM,
    N_START, N_FRAME, N_EXTNAME
};
typedef struct Node Node;
struct Node { int kind; int line; double num; char *str; Node *a, *b, *c, *d; Node **v; int nv; int cst; void *p; };

static Node *nn(int kind, int line) {
    Node *n = (Node *)malloc(sizeof(Node));
    n->kind = kind; n->line = line; n->num = 0; n->str = 0; n->a = n->b = n->c = n->d = 0; n->v = 0; n->nv = 0; n->cst = 0; n->p = 0;
    return n;
}
static void nadd(Node *parent, Node *child) {
    parent->v = (Node **)realloc(parent->v, (size_t)(parent->nv + 1) * sizeof(Node *));
    parent->v[parent->nv++] = child;
}
static Tok *T(void) { return &toks[tp]; }
static Tok *Tat(int k) { int i = tp + k; if (i >= ntoks) i = ntoks - 1; return &toks[i]; }
static int tk(int k) { return Tat(k)->kind; }
static int at_id(const char *s) { return T()->kind == T_ID && seq(T()->str, s) == 0; }
static int at_op(const char *s) { return T()->kind == T_OP && seq(T()->str, s) == 0; }
static int eat_id(const char *s) { if (at_id(s)) { tp++; return 1; } return 0; }
static int eat_op(const char *s) { if (at_op(s)) { tp++; return 1; } return 0; }
static void skip_nl(void) { while (tk(0) == T_NL || at_op(";")) tp++; }

static Node *parse_stmt(void);
static Node *parse_expr(void);
static Node *parse_or(void);

static void expect_end(int line, const char *what) {
    skip_nl();
    if (!eat_id("end")) fail_msg(line, "I need the word 'end' to close this '", what, "'.");
}
static char *expect_id(const char *what) {
    if (T()->kind == T_ID) { char *s = sdup(T()->str); tp++; return s; }
    fail_msg(T()->line, "I need a name after '", what, "'.");
    return sdup("?");
}

static Node *parse_block(void) {
    Node *blk = nn(N_BLOCK, T()->line);
    for (;;) {
        skip_nl();
        if (had_error) break;
        if (tk(0) == T_EOF) break;
        if (at_id("end") || at_id("else")) break;
        { Node *s = parse_stmt(); if (!s || had_error) break; nadd(blk, s); }
    }
    return blk;
}

static Node *parse_if(void) {
    int line = T()->line;
    Node *n = nn(N_IF, line);
    int inline_form = 0, had_then;
    tp++; /* if */
    n->a = parse_or();
    had_then = eat_id("then");
    if (had_then && tk(0) != T_NL && tk(0) != T_EOF) inline_form = 1;
    if (inline_form) {
        Node *tb = nn(N_BLOCK, line);
        nadd(tb, parse_stmt());
        n->b = tb;
        if (eat_id("else")) { Node *eb = nn(N_BLOCK, line); nadd(eb, parse_stmt()); n->c = eb; }
        return n;
    }
    if (tk(0) == T_NL) tp++;
    n->b = parse_block();
    if (had_error) return n;
    if (at_id("else")) {
        tp++;
        if (at_id("if")) {
            Node *eb = nn(N_BLOCK, line);
            nadd(eb, parse_if());
            n->c = eb;
            return n;
        }
        n->c = parse_block();
        expect_end(line, "if");
        return n;
    }
    expect_end(line, "if");
    return n;
}

static Node *parse_guiitem(void) {
    int line = T()->line;
    int kind = at_id("text") ? 0 : (at_id("fetchimage") ? 1 : 2);
    Node *n = nn(N_GUIITEM, line);
    size_t from, to, len, s, e;
    char *raw;
    n->num = (double)kind;
    tp++;
    if (!eat_op("(")) { fail_at(line, "Put a number in ( ) after 'text', 'fetchimage' or 'fetchvideo'."); return n; }
    n->a = parse_expr();
    if (at_op(",")) {
        nadd(n, n->a);
        while (eat_op(",")) nadd(n, parse_expr());
        if (!eat_op(")")) fail_at(line, "I need a ')' here.");
        if (tk(0) == T_RAW) tp++;
        return n;
    }
    if (!eat_op(")")) { fail_at(line, "I need a ')' here."); return n; }
    (void)from; (void)to; (void)len; (void)s; (void)e; (void)raw;
    if (tk(0) == T_RAW) { n->str = sdup(T()->str); tp++; }
    else n->str = sdup("");
    return n;
}

static int bin_code(const char *op) {
    if (op[1] == 0) {
        switch (op[0]) {
        case '+': return 1;
        case '-': return 2;
        case '*': return 3;
        case '/': return 4;
        case '%': return 5;
        case '^': return 6;
        case '<': return 11;
        case '>': return 12;
        default: break;
        }
    } else if (op[0] == '=' && op[1] == '=') return 9;
    else if (op[0] == '!' && op[1] == '=') return 10;
    else if (op[0] == '<' && op[1] == '=') return 13;
    else if (op[0] == '>' && op[1] == '=') return 14;
    else if (seq(op, "and") == 0) return 7;
    else if (seq(op, "or") == 0) return 8;
    return 0;
}
static Node *mkbin(const char *op, Node *a, Node *b, int line) {
    Node *n = nn(N_BIN, line);
    n->str = sdup(op); n->num = (double)bin_code(op); n->a = a; n->b = b;
    return n;
}

static Node *parse_stmt(void) {
    int line = T()->line;
    if (at_id("say")) { Node *n = nn(N_SAY, line); tp++; n->a = parse_or(); return n; }
    if (at_id("if")) return parse_if();
    if (at_id("repeat")) {
        Node *n;
        tp++;
        if (eat_id("while")) { n = nn(N_WHILE, line); n->a = parse_or(); }
        else if (eat_id("forever")) { n = nn(N_FOREVER, line); }
        else { n = nn(N_REPEAT, line); n->a = parse_or(); eat_id("times"); }
        skip_nl();
        n->d = parse_block();
        expect_end(line, "repeat");
        return n;
    }
    if (at_id("for")) {
        char *vn; Node *n;
        tp++;
        vn = expect_id("for");
        if (eat_id("in")) {
            n = nn(N_FORIN, line); n->str = vn; n->a = parse_or();
            skip_nl(); n->d = parse_block(); expect_end(line, "for"); return n;
        }
        n = nn(N_FOR, line); n->str = vn;
        if (!eat_id("from")) fail_at(T()->line, "Write 'for i from 1 to 10'.");
        n->a = parse_or();
        if (!eat_id("to")) fail_at(T()->line, "I need the word 'to' here. Example: for i from 1 to 10");
        n->b = parse_or();
        if (eat_id("step")) n->c = parse_or();
        skip_nl(); n->d = parse_block(); expect_end(line, "for"); return n;
    }
    if (at_id("command")) {
        Node *n = nn(N_CMD, line);
        tp++;
        n->str = expect_id("command");
        if (eat_op("(")) {
            if (!at_op(")")) {
                for (;;) {
                    Node *p = nn(N_VAR, T()->line);
                    p->str = expect_id("(");
                    nadd(n, p);
                    if (!eat_op(",")) break;
                }
            }
            if (!eat_op(")")) fail_at(T()->line, "I need a ')' after the command inputs.");
        }
        skip_nl();
        n->d = parse_block();
        expect_end(line, "command");
        return n;
    }
    if (at_id("when")) {
        Node *n = nn(N_START, line);
        tp++;
        if (!eat_id("game")) fail_at(line, "Write 'when game starts'.");
        if (!eat_id("starts")) fail_at(line, "Write 'when game starts'.");
        skip_nl(); n->d = parse_block(); expect_end(line, "when game starts"); return n;
    }
    if (at_id("every")) {
        Node *n = nn(N_FRAME, line);
        tp++;
        if (!eat_id("frame")) fail_at(line, "Write 'every frame'.");
        skip_nl(); n->d = parse_block(); expect_end(line, "every frame"); return n;
    }
    if (at_id("extension")) {
        Node *n = nn(N_EXTNAME, line);
        tp++;
        if (T()->kind == T_STR) { n->str = sdup(T()->str); tp++; } else n->str = expect_id("extension");
        return n;
    }
    if (at_id("return")) {
        Node *n = nn(N_RETURN, line);
        tp++;
        if (!(tk(0) == T_NL || tk(0) == T_EOF || at_op(";") || at_id("end") || at_id("else"))) n->a = parse_or();
        return n;
    }
    if (at_id("stop")) { tp++; return nn(N_BREAK, line); }
    if (at_id("skip")) { tp++; return nn(N_CONTINUE, line); }
    if (at_id("finish")) { tp++; return nn(N_FINISH, line); }
    if (at_id("do")) { Node *n = nn(N_EXPR, line); tp++; n->a = parse_or(); return n; }
    if (at_id("text") || at_id("fetchimage")) return parse_guiitem();
    if (at_id("fetchvideo") && Tat(1)->kind == T_OP && seq(Tat(1)->str, "(") == 0 && Tat(2)->kind == T_NUM) return parse_guiitem();
    if (T()->kind == T_ID && Tat(1)->kind == T_OP &&
        (seq(Tat(1)->str, "=") == 0 || seq(Tat(1)->str, "+=") == 0 || seq(Tat(1)->str, "-=") == 0 ||
         seq(Tat(1)->str, "*=") == 0 || seq(Tat(1)->str, "/=") == 0)) {
        Node *n = nn(N_SET, line);
        char *name = sdup(T()->str);
        char *op = Tat(1)->str;
        tp += 2;
        if (seq(op, "=") == 0) { n->str = name; n->a = parse_or(); return n; }
        {
            Node *lv = nn(N_VAR, line); lv->str = name;
            {
                Node *rhs = parse_or();
                const char *bop = seq(op, "+=") == 0 ? "+" : seq(op, "-=") == 0 ? "-" : seq(op, "*=") == 0 ? "*" : "/";
                n->str = name; n->a = mkbin(bop, lv, rhs, line);
            }
            return n;
        }
    }
    { Node *n = nn(N_EXPR, line); n->a = parse_or(); return n; }
}

static Node *parse_primary(void) {
    int line = T()->line;
    Node *n;
    if (T()->kind == T_NUM) { n = nn(N_NUM, line); n->num = T()->num; tp++; }
    else if (T()->kind == T_STR) { n = nn(N_STR, line); n->str = sdup(T()->str); tp++; }
    else if (at_op("(")) {
        tp++;
        n = parse_or();
        if (!eat_op(")")) fail_at(line, "I need a ')' here.");
    } else if (at_op("[")) {
        tp++;
        n = nn(N_LIST, line);
        if (!at_op("]")) {
            for (;;) {
                nadd(n, parse_or());
                if (!eat_op(",")) break;
            }
        }
        if (!eat_op("]")) fail_at(line, "I need a ']' here to close the list.");
    } else if (T()->kind == T_ID) {
        char *name = sdup(T()->str);
        tp++;
        if (seq(name, "true") == 0) { n = nn(N_BOOL, line); n->num = 1; }
        else if (seq(name, "false") == 0) { n = nn(N_BOOL, line); n->num = 0; }
        else if (at_op("(")) {
            tp++;
            n = nn(N_CALL, line); n->str = name;
            if (!at_op(")")) {
                for (;;) {
                    nadd(n, parse_or());
                    if (!eat_op(",")) break;
                }
            }
            if (!eat_op(")")) fail_at(line, "I need a ')' here.");
        } else {
            n = nn(N_VAR, line); n->str = name;
        }
    } else {
        fail_at(line, "I expected a value here: a number, some text in quotes, or a name.");
        n = nn(N_NUM, line);
        n->num = 0;
        if (tk(0) != T_EOF && tk(0) != T_NL) tp++;
        return n;
    }
    while (at_op("[")) {
        Node *ix = nn(N_INDEX, line);
        tp++;
        ix->a = n; ix->b = parse_or();
        if (!eat_op("]")) fail_at(line, "I need a ']' here.");
        n = ix;
    }
    return n;
}

static Node *parse_un(void) {
    int line = T()->line;
    if (at_op("-")) { Node *n = nn(N_NEG, line); tp++; n->a = parse_un(); return n; }
    if (at_op("+")) { tp++; return parse_un(); }
    if (at_op("!")) { Node *n = nn(N_NOT, line); tp++; n->a = parse_un(); return n; }
    { Node *l = parse_primary();
      if (at_op("^")) { tp++; return mkbin("^", l, parse_un(), line); }
      return l; }
}
static Node *parse_mul(void) {
    Node *l = parse_un();
    while (at_op("*") || at_op("/") || at_op("%")) { char *op = sdup(T()->str); int line = T()->line; tp++; l = mkbin(op, l, parse_un(), line); }
    return l;
}
static Node *parse_add(void) {
    Node *l = parse_mul();
    while (at_op("+") || at_op("-")) { char *op = sdup(T()->str); int line = T()->line; tp++; l = mkbin(op, l, parse_mul(), line); }
    return l;
}
static Node *parse_cmp(void) {
    Node *l = parse_add();
    while (at_op("==") || at_op("!=") || at_op("<") || at_op(">") || at_op("<=") || at_op(">=")) {
        char *op = sdup(T()->str); int line = T()->line; tp++; l = mkbin(op, l, parse_add(), line);
    }
    return l;
}
static Node *parse_not(void) {
    int line = T()->line;
    if (at_id("not")) { Node *n = nn(N_NOT, line); tp++; n->a = parse_not(); return n; }
    return parse_cmp();
}
static Node *parse_and(void) {
    Node *l = parse_not(); int line = T()->line;
    while (eat_id("and")) l = mkbin("and", l, parse_not(), line);
    return l;
}
static Node *parse_or(void) {
    Node *l = parse_and(); int line = T()->line;
    while (eat_id("or")) l = mkbin("or", l, parse_and(), line);
    return l;
}
static Node *parse_expr(void) { return parse_or(); }
static Node *parse_program(void) {
    Node *blk = parse_block();
    skip_nl();
    if (!had_error && tk(0) != T_EOF) {
        if (at_id("end") || at_id("else")) fail_at(T()->line, "This 'end' or 'else' has no matching 'if', 'repeat', 'for' or 'command'.");
        else fail_at(T()->line, "I do not understand this part.");
    }
    return blk;
}

/* ============================ values and scopes ============================ */
enum { V_NUM, V_STR, V_BOOL, V_LIST, V_NULL };
typedef struct Value Value;
typedef struct List List;
struct List { int n, cap; Value *it; };
struct Value { int type; double num; char *str; List *list; };

/* Garbage list for text and lists made by running code. The native game
   window frees everything that a frame no longer uses, so long games keep
   a steady memory size. */
typedef struct { void *p; int kind; int mark; } GcEnt;
static GcEnt *gc_ent = 0;
static int gc_n = 0, gc_cap = 0;
static int *gc_hash = 0, gc_hash_cap = 0;
static void gc_rehash(void) {
    int cap = 1024, i;
    while (cap < gc_n * 3 + 16) cap *= 2;
    free(gc_hash);
    gc_hash = (int *)calloc((size_t)cap, sizeof(int));
    gc_hash_cap = cap;
    for (i = 0; i < gc_n; i++) {
        unsigned h = (unsigned)((((size_t)gc_ent[i].p) >> 4) * 2654435761u) & (unsigned)(cap - 1);
        while (gc_hash[h]) h = (h + 1) & (unsigned)(cap - 1);
        gc_hash[h] = i + 1;
    }
}
static void gc_register(void *p, int kind) {
    int idx;
    if (!p) return;
    if (gc_n >= gc_cap) {
        gc_cap = gc_cap ? gc_cap * 2 : 4096;
        gc_ent = (GcEnt *)realloc(gc_ent, (size_t)gc_cap * sizeof(GcEnt));
    }
    idx = gc_n++;
    gc_ent[idx].p = p; gc_ent[idx].kind = kind; gc_ent[idx].mark = 0;
    if (!gc_hash || gc_hash_cap < gc_n * 3 + 16) gc_rehash();
    else {
        unsigned h = (unsigned)((((size_t)p) >> 4) * 2654435761u) & (unsigned)(gc_hash_cap - 1);
        while (gc_hash[h]) h = (h + 1) & (unsigned)(gc_hash_cap - 1);
        gc_hash[h] = idx + 1;
    }
}
static int gc_find(void *p) {
    unsigned h;
    int tries = 0;
    if (!gc_hash || !gc_hash_cap) return -1;
    h = (unsigned)((((size_t)p) >> 4) * 2654435761u) & (unsigned)(gc_hash_cap - 1);
    while (gc_hash[h] && tries < gc_hash_cap) {
        int idx = gc_hash[h] - 1;
        if (idx < gc_n && gc_ent[idx].p == p) return idx;
        h = (h + 1) & (unsigned)(gc_hash_cap - 1);
        tries++;
    }
    return -1;
}
static char *gc_sdup(const char *s) { char *r = sdup(s); gc_register(r, 0); return r; }

static Value v_null(void) { Value v; v.type = V_NULL; v.num = 0; v.str = 0; v.list = 0; return v; }
static Value v_num(double x) { Value v = v_null(); v.type = V_NUM; v.num = x; return v; }
static Value v_bool(int b) { Value v = v_null(); v.type = V_BOOL; v.num = b ? 1 : 0; return v; }
static Value v_str(const char *s) { Value v = v_null(); v.type = V_STR; v.str = sdup(s); gc_register(v.str, 0); return v; }
static Value v_list(List *l) { Value v = v_null(); v.type = V_LIST; v.list = l; gc_register(l, 1); return v; }
static void list_push(List *l, Value v) {
    if (l->n >= l->cap) { l->cap = l->cap ? l->cap * 2 : 4; l->it = (Value *)realloc(l->it, (size_t)l->cap * sizeof(Value)); }
    l->it[l->n++] = v;
}
static int truthy(Value v) {
    switch (v.type) {
        case V_BOOL: case V_NUM: return v.num != 0;
        case V_STR: return slen(v.str) > 0;
        case V_LIST: return v.list->n > 0;
        default: return 0;
    }
}
static char *val_str(Value v) {
    switch (v.type) {
        case V_NUM: { char buf[48]; num_to_buf(v.num, buf); return gc_sdup(buf); }
        case V_STR: return v.str;
        case V_BOOL: return gc_sdup(v.num != 0 ? "true" : "false");
        case V_LIST: {
            SB b; char *r; int i; sb_init(&b); sb_ch(&b, '[');
            for (i = 0; i < v.list->n; i++) { char *s; if (i) sb_add(&b, ", "); s = val_str(v.list->it[i]); sb_add(&b, s); }
            sb_ch(&b, ']'); r = sb_take(&b); gc_register(r, 0); return r;
        }
        default: return gc_sdup("nothing");
    }
}
static int val_equal(Value a, Value b) {
    if ((a.type == V_NUM || a.type == V_BOOL) && (b.type == V_NUM || b.type == V_BOOL)) return a.num == b.num;
    if (a.type == V_STR && b.type == V_STR) return seq(a.str, b.str) == 0;
    if (a.type == V_NULL && b.type == V_NULL) return 1;
    if (a.type == V_LIST && b.type == V_LIST) {
        int i; if (a.list->n != b.list->n) return 0;
        for (i = 0; i < a.list->n; i++) if (!val_equal(a.list->it[i], b.list->it[i])) return 0;
        return 1;
    }
    return 0;
}

typedef struct Var { char *name; unsigned hash; Value v; struct Var *next; struct Var *hnext; } Var;
typedef struct Env { Var *vars; Var **tab; int tabcap, count; struct Env *parent; } Env;
static Env *genv = 0;
static unsigned name_hash(const char *s) {
    unsigned h = 2166136261u;
    while (*s) { h ^= (unsigned char)*s++; h *= 16777619u; }
    return h;
}
static Env *env_new(Env *parent) { Env *e = (Env *)malloc(sizeof(Env)); e->vars = 0; e->tab = 0; e->tabcap = 0; e->count = 0; e->parent = parent; return e; }
static void env_make_tab(Env *e, int cap) {
    Var *v;
    free(e->tab);
    e->tab = (Var **)calloc((size_t)cap, sizeof(Var *));
    e->tabcap = cap;
    for (v = e->vars; v; v = v->next) {
        unsigned b = v->hash & (unsigned)(cap - 1);
        v->hnext = e->tab[b]; e->tab[b] = v;
    }
}
static Var *env_find(Env *e, const char *name) {
    unsigned h = name_hash(name);
    for (; e; e = e->parent) {
        Var *v;
        if (e->tab) {
            for (v = e->tab[h & (unsigned)(e->tabcap - 1)]; v; v = v->hnext) if (v->hash == h && seq(v->name, name) == 0) return v;
        } else {
            for (v = e->vars; v; v = v->next) if (v->hash == h && seq(v->name, name) == 0) return v;
        }
    }
    return 0;
}
static Value *env_ref(Env *e, const char *name) {
    Var *v = env_find(e, name);
    if (v) return &v->v;
    v = (Var *)malloc(sizeof(Var)); v->name = sdup(name); v->hash = name_hash(name); v->v = v_null(); v->hnext = 0; v->next = e->vars; e->vars = v;
    if (e->tab) { unsigned b = v->hash & (unsigned)(e->tabcap - 1); v->hnext = e->tab[b]; e->tab[b] = v; }
    e->count++;
    if (!e->tab && e->count >= 16) env_make_tab(e, 128);
    return &v->v;
}
static void env_set(Env *e, const char *name, Value val) {
    /* Set the name in this scope only. A command gets its own variables and
       does not change a global with the same name (same as the game page). */
    Var *v;
    if (e->tab) {
        unsigned h = name_hash(name), b;
        for (v = e->tab[h & (unsigned)(e->tabcap - 1)]; v; v = v->hnext) if (v->hash == h && seq(v->name, name) == 0) { v->v = val; return; }
        v = (Var *)malloc(sizeof(Var)); v->name = sdup(name); v->hash = h; v->v = val; v->next = e->vars; e->vars = v;
        b = h & (unsigned)(e->tabcap - 1); v->hnext = e->tab[b]; e->tab[b] = v;
        e->count++;
        if (e->count > e->tabcap * 2) env_make_tab(e, e->tabcap * 2);
        return;
    }
    for (v = e->vars; v; v = v->next) if (seq(v->name, name) == 0) { v->v = val; return; }
    v = (Var *)malloc(sizeof(Var)); v->name = sdup(name); v->hash = name_hash(name); v->v = val; v->next = e->vars; v->hnext = 0; e->vars = v;
    e->count++;
    if (e->count >= 16) env_make_tab(e, 128);
}
static void env_free(Env *e) {
    Var *v = e->vars;
    while (v) { Var *nx = v->next; free(v->name); free(v); v = nx; }
    free(e->tab);
    free(e);
}

/* ============================ runtime state ============================ */
typedef struct { int kind; double num; char *s; } GItem;      /* kind 0 = text, 1 = image, 2 = video */
typedef struct { char *kind; double n[12]; char *s; char *s2; } GOp;
typedef struct { GOp *ops; int n; } GFrame;
static int g_gui = 0, g_game = 0, g_loop = 1, g_set_frames = 240, g_fps = 60, g_renderfps = 0, g_width = 800, g_height = 600;
static char *g_title = 0, *g_theme = 0, *g_bg = 0, *g_color = 0, *g_skytop = 0, *g_skyhor = 0;
static int g_fullapp = 0; /* 1 = show only the app canvas, with no page heading or badge */
static int g_mobctl = 0; /* 1 = on-screen touch controls on Android (joystick, jump, shoot) */
/* 3D scene and models from a RealScript Studio project (.rsp) */
typedef struct { int kind; char *name; double n[7]; char *color; } SceneObj; /* kind 0 cube, 1 sphere, 2 model */
typedef struct { char *name; double *verts; int nverts; int *faces; int nfaces; } ModelDef; /* verts: x,y,z flat; faces: 0-based triangle indices */
static SceneObj *g_scene = 0; static int g_nscene = 0;
static ModelDef *g_models = 0; static int g_nmodels = 0;
static int g_mode3d = 0;
static GItem *g_items = 0; static int g_nitems = 0;
static GFrame *g_movie = 0; static int g_nmovie = 0;
static GOp *cur_ops = 0; static int cur_nops = 0, cur_cap = 0;
static int g_finished = 0;
static int g_live = 0; /* 1 = game uses live keyboard/mouse input; code runs in the page */
static int g_native = 0; /* 1 = live game runs in its own native window, no browser */
static void make_dirs_for(const char *dir);
static void path_dir(const char *path, char *out, size_t cap);
static Node *g_start = 0, *g_frame = 0, *g_prog = 0;
#if defined(_WIN32) && !defined(RS_WASM)
static int native_run_game(void);
static int native_key(const char *name, int pressed);
static double native_mousex(void);
static double native_mousey(void);
static int native_mousedown(void);
static int native_clicked(void);
static int native_rightclicked(void);
static int native_rightdown(void);
static double native_wheel(void);
static void native_lockmouse(void);
static void native_unlockmouse(void);
static int native_locked(void);
static double native_movedx(void);
static double native_movedy(void);
static int native_savefile(const char *name, const char *text);
static char *native_asktext(const char *msg, const char *def);
static int native_openfile(void);
static int native_filedone(void);
static char *native_filetext(void);
static char *native_filename(void);
static int native_clipcopy(const char *text);
static char *native_pasted(void);
static int native_playsound(const char *src);
static void native_stopsound(void);
static int native_webview(const char *src, double x, double y, double w, double h);
static void native_webviewclose(void);
#endif

typedef struct Cmd { char *name; char **params; int nparams; Node *body; struct Cmd *next; } Cmd;
static Cmd *cmds = 0;
static Cmd *find_cmd(const char *name) { Cmd *c; for (c = cmds; c; c = c->next) if (seq(c->name, name) == 0) return c; return 0; }

#ifdef RS_WASM
static unsigned rs_rng = 123456789u;
static double rand01(void) { rs_rng = rs_rng * 1664525u + 1013904223u; return (double)((rs_rng >> 8) & 0xFFFFFFu) / (double)0x1000000u; }
#else
static double rand01(void) { return (double)rand() / ((double)RAND_MAX + 1.0); }
#endif

static void op_push(GOp o) {
    if (cur_nops >= cur_cap) {
        cur_cap = cur_cap ? cur_cap * 2 : 512;
        cur_ops = (GOp *)realloc(cur_ops, (size_t)cur_cap * sizeof(GOp));
    }
    cur_ops[cur_nops++] = o;
}
static void op_add(const char *kind, double a, double b, double c, double d, const char *s1, const char *s2) {
    GOp o;
    if (cur_nops >= 20000) return;
    o.kind = (char *)kind; o.n[0] = a; o.n[1] = b; o.n[2] = c; o.n[3] = d; o.n[4] = 0; o.n[5] = 0; o.n[6] = 0;
    o.s = s1 ? sdup(s1) : 0; o.s2 = s2 ? sdup(s2) : 0;
    op_push(o);
}
static void op6(const char *kind, double a, double b, double c, double d, double e, double f, const char *s1, const char *s2) {
    GOp o;
    if (cur_nops >= 20000) return;
    o.kind = (char *)kind; o.n[0] = a; o.n[1] = b; o.n[2] = c; o.n[3] = d; o.n[4] = e; o.n[5] = f; o.n[6] = 0;
    o.s = s1 ? sdup(s1) : 0; o.s2 = s2 ? sdup(s2) : 0;
    op_push(o);
}

static const char *color_names[][2] = {
    {"red", "#e5484d"}, {"green", "#30a46c"}, {"blue", "#3b82f6"}, {"white", "#ffffff"}, {"black", "#000000"},
    {"yellow", "#f5d90a"}, {"orange", "#f76b15"}, {"purple", "#8e4ec6"}, {"pink", "#e93d82"}, {"gray", "#8b8d98"},
    {"grey", "#8b8d98"}, {"cyan", "#00b8d9"}, {"brown", "#8b5e34"}, {"lime", "#84cc16"}, {"navy", "#1e3a8a"},
    {"gold", "#ffc83d"}, {"skyblue", "#56b6f7"}, {"teal", "#0d9488"}, {"violet", "#a855f7"}, {"silver", "#c0c4cc"},
    {"maroon", "#7f1d1d"}, {"olive", "#6b7a1e"}, {"aqua", "#22d3ee"}, {"magenta", "#d946ef"}, {"dark", "#0e1116"},
    {"light", "#f4f6fb"}, {0, 0}
};
static const char *color_norm(const char *c) {
    int i;
    if (!c || !c[0]) return g_color ? g_color : "#e8edf4";
    if (c[0] == '#') return c;
    for (i = 0; color_names[i][0]; i++) if (seq(color_names[i][0], c) == 0) return color_names[i][1];
    return c;
}
static char *color_of(Value v) { return val_str(v); }

static int v_const(const char *name, Value *out) {
    int i;
    if (seq(name, "enabled") == 0 || seq(name, "on") == 0) { *out = v_bool(1); return 1; }
    if (seq(name, "disabled") == 0 || seq(name, "off") == 0) { *out = v_bool(0); return 1; }
    if (seq(name, "pi") == 0) { *out = v_num(3.141592653589793); return 1; }
    for (i = 0; color_names[i][0]; i++) {
        if (seq(color_names[i][0], name) == 0) { *out = v_str(color_names[i][0]); return 1; }
    }
    return 0;
}

static void apply_setting(const char *name, Value v) {
    if (seq(name, "gui") == 0) g_gui = truthy(v);
    else if (seq(name, "game") == 0) g_game = truthy(v);
    else if (seq(name, "title") == 0) g_title = sdup(val_str(v));
    else if (seq(name, "theme") == 0) g_theme = sdup(val_str(v));
    else if (seq(name, "background") == 0) g_bg = sdup(val_str(v));
    else if (seq(name, "skytop") == 0) g_skytop = sdup(val_str(v));
    else if (seq(name, "skyhorizon") == 0) g_skyhor = sdup(val_str(v));
    else if (seq(name, "color") == 0) g_color = sdup(val_str(v));
    else if (seq(name, "loop") == 0) g_loop = truthy(v);
    else if (seq(name, "width") == 0) { double x = v.num; if (x < 100) x = 100; if (x > 2000) x = 2000; g_width = (int)x; }
    else if (seq(name, "height") == 0) { double x = v.num; if (x < 100) x = 100; if (x > 2000) x = 2000; g_height = (int)x; }
    else if (seq(name, "frames") == 0) { double x = v.num; if (x < 1) x = 1; if (x > 3600) x = 3600; g_set_frames = (int)x; }
    else if (seq(name, "fps") == 0) { double x = v.num; if (x < 1) x = 1; if (x > 500) x = 500; g_fps = (int)x; }
    else if (seq(name, "renderfps") == 0) { double x = v.num; if (x < 1) x = 1; if (x > 500) x = 500; g_renderfps = (int)x; }
    else if (seq(name, "fullapp") == 0) g_fullapp = truthy(v);
    else if (seq(name, "mobilecontrols") == 0) g_mobctl = truthy(v);
    else if (seq(name, "mode") == 0) {
        if (v.type == V_STR) g_mode3d = (seq(v.str, "3d") == 0 || seq(v.str, "3D") == 0 || seq(v.str, "3") == 0);
        else g_mode3d = (v.num >= 2.5);
    }
}

static void reset_run(void) {
    int i;
    genv = env_new(0);
    g_gui = 0; g_game = 0; g_loop = 1; g_set_frames = 240; g_fps = 60; g_renderfps = 0; g_width = 800; g_height = 600;
    g_title = 0; g_theme = 0; g_bg = 0; g_color = 0; g_fullapp = 0; g_mobctl = 0; g_skytop = 0; g_skyhor = 0;
    g_nscene = 0; g_nmodels = 0; g_mode3d = 0;
    g_nitems = 0; g_nmovie = 0; cur_nops = 0; g_finished = 0; g_live = 0;
    g_start = 0; g_frame = 0; g_prog = 0; had_error = 0; g_native = 0;
    (void)i;
}

/* ============================ built-in functions ============================ */
static int anum(Value v, double *out) { if (v.type == V_NUM || v.type == V_BOOL) { *out = v.num; return 1; } return 0; }
static int need_args(const char *name, int got, int want, int line) {
    if (got == want) return 1;
    { SB b; sb_init(&b); sb_add(&b, "The command '"); sb_add(&b, name); sb_add(&b, "' wants "); sb_num(&b, (double)want); sb_add(&b, " input(s), but got "); sb_num(&b, (double)got); sb_add(&b, "."); fail_at(line, b.s); }
    return 0;
}
static char *image_url_for(double num) {
    int i;
    for (i = g_nitems - 1; i >= 0; i--) if (g_items[i].kind == 1 && g_items[i].num == num) return g_items[i].s;
    return "";
}
static int parse_number_text(const char *s, double *out) {
    double v = 0, sign = 1; int any = 0, frac = 0; double p = 0.1;
    while (*s == ' ') s++;
    if (*s == '-') { sign = -1; s++; } else if (*s == '+') s++;
    while (*s) {
        if (*s >= '0' && *s <= '9') { if (!frac) v = v * 10 + (*s - '0'); else { v += (*s - '0') * p; p *= 0.1; } any = 1; }
        else if (*s == '.' && !frac) frac = 1;
        else break;
        s++;
    }
    if (!any) return 0;
    *out = sign * v; return 1;
}

#ifndef RS_WASM
/* ============================ HTTP download ============================ */
static unsigned char *http_get(const char *url, size_t *out_len) {
    const char *u = url, *slash, *colon, *path;
    char host[200], portstr[12], req[1024];
    int port = 80, fd, ok = 0, chunked = 0;
    long long content_len = -1;
    struct addrinfo hints, *res = 0, *ai;
    unsigned char *buf = 0, *body;
    size_t len = 0, cap = 0, hlen = 0, i;
    char *hend;
    if (!s_startswith(u, "http://")) return 0;
    u += 7;
    slash = u;
    while (*slash && *slash != '/' && *slash != '?') slash++;
    colon = 0;
    { const char *p; for (p = u; p < slash; p++) if (*p == ':') colon = p; }
    if (!colon) colon = slash;
    if (colon == u || (size_t)(colon - u) >= sizeof(host)) return 0;
    memcpy(host, u, (size_t)(colon - u));
    host[colon - u] = 0;
    if (colon < slash) {
        const char *p = colon + 1;
        port = 0;
        while (p < slash && *p >= '0' && *p <= '9') port = port * 10 + (*p++ - '0');
        if (port <= 0 || port > 65535) return 0;
    }
    path = *slash ? slash : "/";
    {
        char pathbuf[512];
        size_t pl = slen(path);
        if (pl >= sizeof(pathbuf)) return 0;
        memcpy(pathbuf, path, pl + 1);
        snprintf(req, sizeof(req), "GET %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: RealScript/1.2\r\nConnection: close\r\n\r\n", pathbuf, host);
    }
    snprintf(portstr, sizeof(portstr), "%d", port);
#ifdef _WIN32
    { WSADATA wsa; static int wsa_ok = 0; if (!wsa_ok) { wsa_ok = (WSAStartup(MAKEWORD(2, 2), &wsa) == 0) ? 1 : 2; } if (wsa_ok != 1) return 0; }
#endif
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, portstr, &hints, &res) != 0) return 0;
    fd = -1;
    for (ai = res; ai; ai = ai->ai_next) {
        fd = (int)socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (fd < 0) continue;
        if (connect(fd, ai->ai_addr, (int)ai->ai_addrlen) == 0) { ok = 1; break; }
        closesocket(fd);
        fd = -1;
    }
    freeaddrinfo(res);
    if (!ok) return 0;
    if (send(fd, req, (int)slen(req), 0) != (int)slen(req)) { closesocket(fd); return 0; }
    for (;;) {
        unsigned char tmp[4096];
        int got = (int)recv(fd, (char *)tmp, sizeof(tmp), 0);
        if (got <= 0) break;
        if (len + (size_t)got + 1 > cap) {
            size_t ncap = (len + (size_t)got + 1) * 2 + 1024;
            unsigned char *nb = (unsigned char *)realloc(buf, ncap);
            if (!nb) { free(buf); closesocket(fd); return 0; }
            buf = nb; cap = ncap;
        }
        memcpy(buf + len, tmp, (size_t)got);
        len += (size_t)got;
    }
    closesocket(fd);
    if (!buf || len < 12) { free(buf); return 0; }
    buf[len] = 0;
    if (memcmp(buf, "HTTP/1.", 7) != 0 || buf[9] != '2' || buf[10] != '0' || buf[11] != '0') { free(buf); return 0; }
    hend = strstr((char *)buf, "\r\n\r\n");
    if (!hend) { free(buf); return 0; }
    hlen = (size_t)(hend - (char *)buf) + 4;
    /* read Content-Length and Transfer-Encoding from the header */
    for (i = 0; i + 15 <= hlen; i++) {
        int m = 1; const char *cl = "content-length:"; int k;
        for (k = 0; k < 15 && m; k++) { char c = (char)buf[i + k]; if (c >= 'A' && c <= 'Z') c = (char)(c + 32); if (c != cl[k]) m = 0; }
        if (m) { size_t j = i + 15; long long v = 0; while (j < hlen && (buf[j] == ' ' || buf[j] == '\t')) j++; while (j < hlen && buf[j] >= '0' && buf[j] <= '9') { v = v * 10 + (buf[j] - '0'); j++; } content_len = v; break; }
    }
    for (i = 0; i + 18 <= hlen; i++) {
        int m = 1; const char *te = "transfer-encoding:"; int k;
        for (k = 0; k < 18 && m; k++) { char c = (char)buf[i + k]; if (c >= 'A' && c <= 'Z') c = (char)(c + 32); if (c != te[k]) m = 0; }
        if (m) { size_t j = i + 18; int k2; while (j + 7 <= hlen) { const char *ch = "chunked"; for (k2 = 0; k2 < 7 && m; k2++) { char c = (char)buf[j + k2]; if (c >= 'A' && c <= 'Z') c = (char)(c + 32); if (c != ch[k2]) m = 0; } if (m) { chunked = 1; break; } j++; m = 1; } break; }
    }
    body = buf + hlen;
    len -= hlen;
    if (chunked) {
        size_t rp = 0, wp = 0;
        for (;;) {
            size_t sz = 0; int any = 0, digits = 0;
            while (rp < len) {
                unsigned char c = body[rp];
                int d = -1;
                if (c >= '0' && c <= '9') d = c - '0';
                else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
                else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
                if (d < 0) break;
                sz = sz * 16 + (size_t)d; digits = 1; rp++; any = 1;
            }
            if (!any || !digits) { free(buf); return 0; }
            while (rp < len && body[rp] != '\n') rp++;
            if (rp < len) rp++;
            if (sz == 0) break;
            if (rp + sz > len) { free(buf); return 0; }
            memmove(body + wp, body + rp, sz);
            wp += sz; rp += sz;
            if (rp < len && body[rp] == '\r') rp++;
            if (rp < len && body[rp] == '\n') rp++;
        }
        len = wp;
    } else if (content_len >= 0) {
        if ((size_t)content_len < len) len = (size_t)content_len;
    }
    *out_len = len;
    return buf; /* body starts at buf + hlen */
}
static int rs_fetch_kind(const unsigned char *d, size_t n) {
    if (n >= 12 && !memcmp(d, "RIFF", 4) && !memcmp(d + 8, "WAVE", 4)) return 1;
    if (n >= 3 && !memcmp(d, "ID3", 3)) return 1;
    if (n >= 2 && d[0] == 0xFF && (d[1] & 0xE0) == 0xE0) return 1;
    if (n >= 4 && !memcmp(d, "OggS", 4)) return 1;
    if (n >= 4 && !memcmp(d, "fLaC", 4)) return 1;
    if (n >= 12 && !memcmp(d, "RIFF", 4) && !memcmp(d + 8, "AVI ", 4)) return 2;
    if (n >= 12 && !memcmp(d + 4, "ftyp", 4)) return 2;
    if (n >= 4 && d[0] == 0x1A && d[1] == 0x45 && d[2] == 0xDF && d[3] == 0xA3) return 2;
    if (n >= 3 && d[0] == 'F' && d[1] == 'L' && d[2] == 'V') return 2;
    if (n >= 4 && d[0] == 0 && d[1] == 0 && d[2] == 1 && (d[3] == 0xBA || d[3] == 0xB3)) return 2;
    return 0;
}
static void rs_fetch_default_name(const char *url, char *out, size_t cap) {
    const char *p = url, *last = 0, *q;
    size_t i = 0;
    if ((q = strstr(url, "://"))) p = q + 3;
    q = p;
    while (*q) { if (*q == '/') last = q; q++; }
    if (last && last[1]) {
        const char *s = last + 1;
        while (*s && *s != '?' && *s != '#' && i + 1 < cap) {
            char c = *s++;
            if (c == '\\' || c == ':') c = '_';
            out[i++] = c;
        }
    }
    out[i] = 0;
    if (!out[0]) { snprintf(out, cap, "download.bin"); }
}
#endif

#ifndef RS_WASM
#ifdef _WIN32
/* GET a http:// or https:// link with the built-in Windows web client. */
static char *rs_http_win_get(const char *url, size_t *out_len) {
    const char *u, *slash, *colon, *p, *path;
    int https = 0, port = 80, ok = 0;
    char host[256], *body = 0;
    wchar_t whost[256], wpath[2048];
    HINTERNET ses = 0, con = 0, req = 0;
    DWORD status = 0, sz = sizeof(status), got = 0;
    SB out;
    if (s_startswith(url, "https://")) { https = 1; port = 443; u = url + 8; }
    else if (s_startswith(url, "http://")) { u = url + 7; }
    else return 0;
    slash = u; while (*slash && *slash != '/' && *slash != '?' && *slash != '#') slash++;
    colon = 0; for (p = u; p < slash; p++) if (*p == ':') colon = p;
    if (!colon) colon = slash;
    if (colon == u || (size_t)(colon - u) >= sizeof(host)) return 0;
    memcpy(host, u, (size_t)(colon - u)); host[colon - u] = 0;
    if (colon < slash) { port = 0; for (p = colon + 1; p < slash && *p >= '0' && *p <= '9'; p++) port = port * 10 + (*p - '0'); if (port <= 0) port = https ? 443 : 80; }
    path = *slash ? slash : "/";
    if (slen(path) >= 2000) return 0;
    MultiByteToWideChar(CP_UTF8, 0, host, -1, whost, 256);
    MultiByteToWideChar(CP_UTF8, 0, path, -1, wpath, 2048);
    ses = WinHttpOpen(L"RealScript/1.11", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!ses) ses = WinHttpOpen(L"RealScript/1.11", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!ses) return 0;
    WinHttpSetTimeouts(ses, 15000, 15000, 60000, 120000);
    { DWORD pol = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS; WinHttpSetOption(ses, WINHTTP_OPTION_REDIRECT_POLICY, &pol, sizeof(pol)); }
    con = WinHttpConnect(ses, whost, (INTERNET_PORT)port, 0);
    if (!con) goto done;
    req = WinHttpOpenRequest(con, L"GET", wpath, 0, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, https ? WINHTTP_FLAG_SECURE : 0);
    if (!req) goto done;
    WinHttpAddRequestHeaders(req, L"User-Agent: RealScript/1.11\r\nAccept: */*\r\n", (DWORD)-1, WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE);
    if (!WinHttpSendRequest(req, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) goto done;
    if (!WinHttpReceiveResponse(req, 0)) goto done;
    WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &sz, WINHTTP_NO_HEADER_INDEX);
    if (status >= 400) goto done;
    sb_init(&out);
    for (;;) {
        char buf[8192];
        if (!WinHttpReadData(req, buf, sizeof(buf) - 1, &got)) { free(out.s); goto done; }
        if (got == 0) break;
        sb_addn(&out, buf, got);
        if (out.n > 16u * 1024u * 1024u) break;
    }
    body = sb_take(&out); ok = 1;
done:
    if (req) WinHttpCloseHandle(req);
    if (con) WinHttpCloseHandle(con);
    if (ses) WinHttpCloseHandle(ses);
    if (!ok) return 0;
    if (out_len) *out_len = slen(body);
    return body;
}
#else
/* On Linux and macOS the system curl program reads links. */
static char *rs_http_win_get(const char *url, size_t *out_len) {
    SB cmd, out;
    FILE *p;
    char buf[4096];
    size_t got, i, o = 0;
    char qurl[1400];
    for (i = 0; url[i] && o + 8 < sizeof(qurl); i++) {
        if (url[i] == '\'') { qurl[o++] = '\''; qurl[o++] = '\\'; qurl[o++] = '\''; qurl[o++] = '\''; }
        else qurl[o++] = url[i];
    }
    qurl[o] = 0;
    sb_init(&cmd);
    sb_add(&cmd, "curl -fsSL --max-time 60 -A 'RealScript/1.11' '");
    sb_add(&cmd, qurl);
    sb_add(&cmd, "' 2>/dev/null");
    p = popen(cmd.s, "r");
    free(cmd.s);
    if (!p) return 0;
    sb_init(&out);
    while ((got = fread(buf, 1, sizeof(buf), p)) > 0) sb_addn(&out, buf, got);
    if (pclose(p) != 0 && out.n == 0) { free(out.s); return 0; }
    if (out_len) *out_len = out.n;
    return sb_take(&out);
}
#endif
/* Read a text file from a path or a web link. Returns new text, or 0. */
static char *rs_read_all_text(const char *path, size_t *out_len) {
    if (s_startswith(path, "http://") || s_startswith(path, "https://")) return rs_http_win_get(path, out_len);
    {
        FILE *f = fopen(path, "rb");
        long n;
        char *b;
        if (!f) return 0;
        fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
        if (n < 0) { fclose(f); return 0; }
        if (n > 32L * 1024L * 1024L) n = 32L * 1024L * 1024L;
        b = (char *)malloc((size_t)n + 1);
        if (!b) { fclose(f); return 0; }
        if (n > 0 && fread(b, 1, (size_t)n, f) != (size_t)n) { fclose(f); free(b); return 0; }
        fclose(f);
        b[n] = 0;
        if (out_len) *out_len = (size_t)n;
        return b;
    }
}
#endif

static double rs_hash01(double x, double y, double z, double s) {
    unsigned int h = (unsigned int)(long long)floor(x) * 374761393u;
    h += (unsigned int)(long long)floor(y) * 668265263u;
    h += (unsigned int)(long long)floor(z) * 3266489917u;
    h += (unsigned int)(long long)floor(s) * 2246822519u;
    h ^= h >> 13; h *= 1274126177u; h ^= h >> 16;
    return (double)h / 4294967296.0;
}
static double rs_sm(double t) { return t * t * (3.0 - 2.0 * t); }
static double rs_noise2(double x, double z, double s) {
    double ix = floor(x), iz = floor(z), fx = x - ix, fz = z - iz;
    double u = rs_sm(fx), v = rs_sm(fz);
    double a = rs_hash01(ix, iz, 0, s), b = rs_hash01(ix + 1, iz, 0, s);
    double c = rs_hash01(ix, iz + 1, 0, s), d = rs_hash01(ix + 1, iz + 1, 0, s);
    double val = (a + (b - a) * u) * (1 - v) + (c + (d - c) * u) * v;
    return val * 2 - 1;
}
static double rs_noise3(double x, double y, double z, double s) {
    double ix = floor(x), iy = floor(y), iz = floor(z);
    double fx = x - ix, fy = y - iy, fz = z - iz;
    double u = rs_sm(fx), v = rs_sm(fy), w = rs_sm(fz);
    double c000 = rs_hash01(ix, iy, iz, s), c100 = rs_hash01(ix + 1, iy, iz, s);
    double c010 = rs_hash01(ix, iy + 1, iz, s), c110 = rs_hash01(ix + 1, iy + 1, iz, s);
    double c001 = rs_hash01(ix, iy, iz + 1, s), c101 = rs_hash01(ix + 1, iy, iz + 1, s);
    double c011 = rs_hash01(ix, iy + 1, iz + 1, s), c111 = rs_hash01(ix + 1, iy + 1, iz + 1, s);
    double x00 = c000 + (c100 - c000) * u, x10 = c010 + (c110 - c010) * u;
    double x01 = c001 + (c101 - c001) * u, x11 = c011 + (c111 - c011) * u;
    double y0 = x00 + (x10 - x00) * v, y1 = x01 + (x11 - x01) * v;
    return (y0 + (y1 - y0) * w) * 2 - 1;
}

static Value call_builtin(const char *name, Value *a, int n, int line) {
    Value nul = v_null();
    double x, y;
    if (seq(name, "readfile") == 0) {
#ifdef RS_WASM
        (void)a; (void)n;
        fail_at(line, "readfile works in the RealScript terminal program, not inside an app.");
        return nul;
#else
        char *data;
        if (!need_args(name, n, 1, line)) return nul;
        data = rs_read_all_text(val_str(a[0]), 0);
        if (!data) { emit("readfile could not read that file or link.\n"); return v_str(""); }
        { Value v = v_str(data); free(data); return v; }
#endif
    }
    if (seq(name, "writefile") == 0) {
#ifdef RS_WASM
        (void)a; (void)n;
        fail_at(line, "writefile works in the RealScript terminal program, not inside an app.");
        return nul;
#else
        const char *path, *text;
        char *mode = "wb";
        FILE *f;
        size_t len;
        if (n < 2) { fail_at(line, "Use: writefile(\"file.txt\", text)"); return nul; }
        path = val_str(a[0]);
        text = val_str(a[1]);
        if (n >= 3 && seq(val_str(a[2]), "append") == 0) mode = "ab";
        { char par[1024]; path_dir(path, par, sizeof(par)); if (par[0] && seq(par, ".") != 0) make_dirs_for(par); }
        f = fopen(path, mode);
        if (!f) { emit("writefile could not write that file.\n"); return v_num(-1); }
        len = slen(text);
        if (len && fwrite(text, 1, len, f) != len) { fclose(f); emit("writefile could not write that file.\n"); return v_num(-1); }
        fclose(f);
        return v_num((double)len);
#endif
    }
    if (seq(name, "run") == 0 || seq(name, "shell") == 0) {
#ifdef RS_WASM
        (void)a; (void)n;
        fail_at(line, "run works in the RealScript terminal program, not inside an app.");
        return nul;
#else
        SB full;
        char buf[4096];
        size_t got;
        FILE *p;
        const char *cmd, *dir;
        if (!need_args(name, n, 1, line)) return nul;
        cmd = val_str(a[0]);
        dir = n >= 2 ? val_str(a[1]) : "";
        sb_init(&full);
#ifdef _WIN32
        if (dir[0]) { sb_add(&full, "cd /d \""); sb_add(&full, dir); sb_add(&full, "\" && ("); sb_add(&full, cmd); sb_add(&full, ") 2>&1"); }
        else { sb_add(&full, cmd); sb_add(&full, " 2>&1"); }
        p = _popen(full.s, "rb");
#else
        if (dir[0]) { sb_add(&full, "cd \""); sb_add(&full, dir); sb_add(&full, "\" && ("); sb_add(&full, cmd); sb_add(&full, ") 2>&1"); }
        else { sb_add(&full, cmd); sb_add(&full, " 2>&1"); }
        p = popen(full.s, "r");
#endif
        free(full.s);
        if (!p) { emit("run could not start that command.\n"); return v_str(""); }
        { SB out; sb_init(&out); while ((got = fread(buf, 1, sizeof(buf), p)) > 0) { sb_addn(&out, buf, got); if (out.n > 2000000) break; } 
#ifdef _WIN32
          _pclose(p);
#else
          pclose(p);
#endif
          { Value v = v_str(out.s); free(out.s); return v; } }
#endif
    }
    if (seq(name, "fetchfile") == 0 || seq(name, "fetchaudio") == 0 || seq(name, "fetchvideo") == 0) {
        int want = seq(name, "fetchaudio") == 0 ? 1 : (seq(name, "fetchvideo") == 0 ? 2 : 0);
#ifdef RS_WASM
        (void)a; (void)n;
        fail_at(line, "fetchfile, fetchaudio and fetchvideo work in the RealScript terminal program, not inside an app.");
        return nul;
#else
        char urlbuf[700], defname[160];
        const char *url, *path;
        unsigned char *data, *body;
        size_t len = 0;
        FILE *f;
        if (n < 1) { fail_at(line, "Use: fetchfile(\"http://...\", \"file\")"); return nul; }
        url = val_str(a[0]);
        path = n >= 2 ? val_str(a[1]) : "";
        if (s_startswith(url, "https://")) {
            emit("Only http:// links work. There is no https.\n");
            return want ? v_bool(0) : v_num(-1);
        }
        if (!s_startswith(url, "http://")) {
            if (slen(url) + 8 >= sizeof(urlbuf)) { emit("That link is too long.\n"); return want ? v_bool(0) : v_num(-1); }
            snprintf(urlbuf, sizeof(urlbuf), "http://%s", url);
            url = urlbuf;
        }
        if (!path[0]) { rs_fetch_default_name(url, defname, sizeof(defname)); path = defname; }
        data = http_get(url, &len);
        if (!data) { emit("Download failed. Check the link and the internet connection.\n"); return want ? v_bool(0) : v_num(-1); }
        { char *hend = strstr((char *)data, "\r\n\r\n"); body = hend ? (unsigned char *)hend + 4 : data; }
        if (want && rs_fetch_kind(body, len) != want) {
            free(data);
            emit(want == 1 ? "That file is not an audio file.\n" : "That file is not a video file.\n");
            return v_bool(0);
        }
        f = fopen(path, "wb");
        if (!f || (len && fwrite(body, 1, len, f) != len)) {
            if (f) fclose(f);
            free(data);
            emit("I could not save the file.\n");
            return want ? v_bool(0) : v_num(-1);
        }
        fclose(f);
        free(data);
        if (want) return v_bool(1);
        return v_num((double)len);
#endif
    }
    if (seq(name, "random") == 0) {
        if (!need_args(name, n, 2, line)) return nul;
        if (!anum(a[0], &x) || !anum(a[1], &y)) { fail_at(line, "random needs two numbers, like random(1, 6)."); return nul; }
        if (y < x) { double t = x; x = y; y = t; }
        return v_num((double)(long long)(x + rand01() * (y - x + 1.0)));
    }
    if (seq(name, "ask") == 0) {
        char *ans;
#if defined(_WIN32) && !defined(RS_WASM)
        if (g_native) return v_str(native_asktext(n >= 1 ? val_str(a[0]) : "", ""));
#endif
        if (n >= 1) { char *q = val_str(a[0]); emit(q); emit(" "); }
        ans = input_line();
        return v_str(ans);
    }
    if (seq(name, "length") == 0) {
        if (!need_args(name, n, 1, line)) return nul;
        if (a[0].type == V_STR) return v_num((double)slen(a[0].str));
        if (a[0].type == V_LIST) return v_num((double)a[0].list->n);
        fail_at(line, "length works on text and on lists."); return nul;
    }
    if (seq(name, "upper") == 0 || seq(name, "lower") == 0) {
        char *s; int i; int up = seq(name, "upper") == 0;
        if (!need_args(name, n, 1, line)) return nul;
        s = sdup(val_str(a[0]));
        for (i = 0; s[i]; i++) {
            if (up && s[i] >= 'a' && s[i] <= 'z') s[i] = (char)(s[i] - 32);
            if (!up && s[i] >= 'A' && s[i] <= 'Z') s[i] = (char)(s[i] + 32);
        }
        return v_str(s);
    }
    if (seq(name, "join") == 0) {
        SB b; int i; char *sep = "";
        if (n < 1 || n > 2) { fail_at(line, "join needs a list, like join(my list, \", \")."); return nul; }
        if (n == 2) sep = val_str(a[1]);
        if (a[0].type != V_LIST) { fail_at(line, "join needs a list as its first input."); return nul; }
        sb_init(&b);
        for (i = 0; i < a[0].list->n; i++) { if (i) sb_add(&b, sep); sb_add(&b, val_str(a[0].list->it[i])); }
        return v_str(sb_take(&b));
    }
    if (seq(name, "split") == 0) {
        List *l = (List *)malloc(sizeof(List)); char *s; char *sep; size_t sl;
        l->n = 0; l->cap = 0; l->it = 0;
        if (!need_args(name, n, 2, line)) return nul;
        s = val_str(a[0]); sep = val_str(a[1]); sl = slen(sep);
        if (sl == 0) {
            size_t k, ln = slen(s);
            for (k = 0; k < ln; k++) list_push(l, v_str(sdup_n(s + k, 1)));
            return v_list(l);
        }
        {
            size_t plen = slen(s);
            for (;;) {
                char *p = s; size_t k = 0;
                while (k < plen && !(p[k] == sep[0] && k + sl <= plen && memcmp(p + k, sep, sl) == 0)) k++;
                if (k >= plen) { list_push(l, v_str(p)); break; }
                list_push(l, v_str(sdup_n(p, k)));
                s = p + k + sl; plen = plen - k - sl;
            }
        }
        return v_list(l);
    }
    if (seq(name, "put") == 0) {
        List *l; int i;
        if (!need_args(name, n, 2, line)) return nul;
        if (a[0].type != V_LIST) { fail_at(line, "put needs a list first, like put(my list, 5)."); return nul; }
        l = (List *)malloc(sizeof(List)); l->n = 0; l->cap = a[0].list->n + 1;
        l->it = (Value *)malloc((size_t)l->cap * sizeof(Value));
        for (i = 0; i < a[0].list->n; i++) l->it[l->n++] = a[0].list->it[i];
        l->it[l->n++] = a[1];
        return v_list(l);
    }
    if (seq(name, "contains") == 0) {
        int i;
        if (!need_args(name, n, 2, line)) return nul;
        if (a[0].type == V_LIST) { for (i = 0; i < a[0].list->n; i++) if (val_equal(a[0].list->it[i], a[1])) return v_bool(1); return v_bool(0); }
        if (a[0].type == V_STR) {
            char *h = val_str(a[0]), *nd = val_str(a[1]);
            size_t hl = slen(h), nl = slen(nd), k;
            if (nl == 0) return v_bool(1);
            for (k = 0; k + nl <= hl; k++) { size_t j; for (j = 0; j < nl; j++) if (h[k + j] != nd[j]) break; if (j == nl) return v_bool(1); }
            return v_bool(0);
        }
        return v_bool(0);
    }
    if (seq(name, "number") == 0) {
        double v;
        if (!need_args(name, n, 1, line)) return nul;
        if (a[0].type == V_NUM) return a[0];
        if (parse_number_text(val_str(a[0]), &v)) return v_num(v);
        fail_at(line, "I can not read that as a number."); return nul;
    }
    if (seq(name, "str") == 0) { if (!need_args(name, n, 1, line)) return nul; return v_str(val_str(a[0])); }
    if (seq(name, "idx") == 0) {
        double ix;
        if (!need_args(name, n, 2, line)) return nul;
        if (!anum(a[1], &ix)) { fail_at(line, "idx needs a position number."); return nul; }
        ix = (double)(long long)ix;
        if (a[0].type == V_STR) {
            size_t ln = slen(a[0].str);
            if (ix >= 1 && (size_t)ix <= ln) return v_str(sdup_n(a[0].str + (size_t)ix - 1, 1));
            return v_str("");
        }
        if (a[0].type == V_LIST) {
            if (ix >= 1 && (int)ix <= a[0].list->n) return a[0].list->it[(int)ix - 1];
            return nul;
        }
        return nul;
    }
    if (seq(name, "now") == 0) {
#ifdef RS_WASM
        return v_num(0);
#else
        return v_num((double)time(0));
#endif
    }
    if (seq(name, "sin") == 0 || seq(name, "cos") == 0) {
        double t, sum; int k;
        if (!need_args(name, n, 1, line)) return nul;
        if (!anum(a[0], &x)) { fail_at(line, "sin and cos need one number."); return nul; }
        { double twopi = 6.283185307179586; long long k2 = (long long)(x / twopi); x -= (double)k2 * twopi; }
        if (seq(name, "sin") == 0) {
            t = x; sum = x;
            for (k = 1; k < 20; k++) { t = -t * x * x / (double)((2 * k) * (2 * k + 1)); sum += t; }
            return v_num(sum);
        }
        t = 1; sum = 1;
        for (k = 1; k < 20; k++) { t = -t * x * x / (double)((2 * k - 1) * (2 * k)); sum += t; }
        return v_num(sum);
    }
    if (seq(name, "abs") == 0 || seq(name, "round") == 0 || seq(name, "floor") == 0 || seq(name, "ceil") == 0 || seq(name, "sqrt") == 0) {
        int isint = seq(name, "round") == 0 || seq(name, "floor") == 0 || seq(name, "ceil") == 0;
        if (!need_args(name, n, 1, line)) return nul;
        if (!anum(a[0], &x)) { fail_at(line, "This needs a number."); return nul; }
        if (seq(name, "abs") == 0) return v_num(x < 0 ? -x : x);
        if (seq(name, "round") == 0) return v_num(x >= 0 ? (double)(long long)(x + 0.5) : -(double)(long long)(-x + 0.5));
        if (seq(name, "sqrt") == 0) { if (x < 0) { fail_at(line, "I can not take the square root of a negative number."); return nul; } { double g = x > 0 ? x / 2 + 0.5 : 0; int k; for (k = 0; k < 60; k++) g = 0.5 * (g + x / g); return v_num(x == 0 ? 0 : g); } }
        if (isint) { double f = (double)(long long)x; if (seq(name, "floor") == 0) return v_num(x < 0 && f != x ? f - 1 : f); return v_num(x > 0 && f != x ? f + 1 : f); }
    }
    if (seq(name, "min") == 0 || seq(name, "max") == 0) {
        if (!need_args(name, n, 2, line)) return nul;
        if (!anum(a[0], &x) || !anum(a[1], &y)) { fail_at(line, "min and max need two numbers."); return nul; }
        return v_num(seq(name, "min") == 0 ? (x < y ? x : y) : (x > y ? x : y));
    }
    if (seq(name, "clamp") == 0) {
        double lo = 0, hi = 0;
        if (!need_args(name, n, 3, line)) return nul;
        if (!anum(a[0], &x) || !anum(a[1], &lo) || !anum(a[2], &hi)) { fail_at(line, "clamp needs three numbers: clamp(value, low, high)."); return nul; }
        return v_num(x < lo ? lo : (x > hi ? hi : x));
    }
    if (seq(name, "lerp") == 0) {
        double b2 = 0, t2 = 0;
        if (!need_args(name, n, 3, line)) return nul;
        if (!anum(a[0], &x) || !anum(a[1], &b2) || !anum(a[2], &t2)) { fail_at(line, "lerp needs three numbers: lerp(a, b, t)."); return nul; }
        return v_num(x + (b2 - x) * t2);
    }
    if (seq(name, "dist") == 0) {
        double p[6]; int k;
        if (n != 6) { fail_at(line, "dist needs six numbers: dist(x1, y1, z1, x2, y2, z2)."); return nul; }
        for (k = 0; k < 6; k++) if (!anum(a[k], &p[k])) { fail_at(line, "dist needs six numbers: dist(x1, y1, z1, x2, y2, z2)."); return nul; }
        { double dx = p[0] - p[3], dy = p[1] - p[4], dz = p[2] - p[5]; return v_num(sqrt(dx * dx + dy * dy + dz * dz)); }
    }
    if (seq(name, "hash") == 0) {
        double zz = 0;
        if (!need_args(name, n, 3, line)) return nul;
        if (!anum(a[0], &x) || !anum(a[1], &y) || !anum(a[2], &zz)) { fail_at(line, "hash needs three numbers: hash(x, y, seed)."); return nul; }
        return v_num(rs_hash01(x, y, 0, zz));
    }
    if (seq(name, "noise2") == 0) {
        double zz = 0;
        if (!need_args(name, n, 3, line)) return nul;
        if (!anum(a[0], &x) || !anum(a[1], &y) || !anum(a[2], &zz)) { fail_at(line, "noise2 needs three numbers: noise2(x, z, seed)."); return nul; }
        return v_num(rs_noise2(x, y, zz));
    }
    if (seq(name, "noise3") == 0) {
        double yy = 0, zz = 0, ss = 0;
        if (n != 4) { fail_at(line, "noise3 needs four numbers: noise3(x, y, z, seed)."); return nul; }
        if (!anum(a[0], &x) || !anum(a[1], &yy) || !anum(a[2], &zz) || !anum(a[3], &ss)) { fail_at(line, "noise3 needs four numbers: noise3(x, y, z, seed)."); return nul; }
        return v_num(rs_noise3(x, yy, zz, ss));
    }
    /* ---- live keyboard and mouse input (true/false when a page plays) ---- */
    if (seq(name, "key") == 0 || seq(name, "keypressed") == 0) {
        if (!need_args(name, n, 1, line)) return nul;
#if defined(_WIN32) && !defined(RS_WASM)
        if (g_native) return v_bool(native_key(val_str(a[0]), seq(name, "keypressed") == 0));
#endif
        return v_bool(0);
    }
    if (seq(name, "mousex") == 0 || seq(name, "mousey") == 0) {
        if (!need_args(name, n, 0, line)) return nul;
#if defined(_WIN32) && !defined(RS_WASM)
        if (g_native) return v_num(seq(name, "mousex") == 0 ? native_mousex() : native_mousey());
#endif
        return v_num(0);
    }
    if (seq(name, "mousedown") == 0 || seq(name, "clicked") == 0) {
        if (!need_args(name, n, 0, line)) return nul;
#if defined(_WIN32) && !defined(RS_WASM)
        if (g_native) return v_bool(seq(name, "mousedown") == 0 ? native_mousedown() : native_clicked());
#endif
        return v_bool(0);
    }
    if (seq(name, "rightclicked") == 0 || seq(name, "rightdown") == 0) {
        if (!need_args(name, n, 0, line)) return nul;
#if defined(_WIN32) && !defined(RS_WASM)
        if (g_native) return v_bool(seq(name, "rightclicked") == 0 ? native_rightclicked() : native_rightdown());
#endif
        return v_bool(0);
    }
    if (seq(name, "wheel") == 0) {
        if (!need_args(name, n, 0, line)) return nul;
#if defined(_WIN32) && !defined(RS_WASM)
        if (g_native) return v_num(native_wheel());
#endif
        return v_num(0);
    }
    if (seq(name, "screenwidth") == 0 || seq(name, "screenheight") == 0) {
        if (!need_args(name, n, 0, line)) return nul;
        return v_num((double)(seq(name, "screenwidth") == 0 ? g_width : g_height));
    }
    if (seq(name, "lockmouse") == 0 || seq(name, "unlockmouse") == 0) {
        if (!need_args(name, n, 0, line)) return nul;
#if defined(_WIN32) && !defined(RS_WASM)
        if (g_native) { if (seq(name, "lockmouse") == 0) native_lockmouse(); else native_unlockmouse(); }
#endif
        return nul;
    }
    if (seq(name, "locked") == 0) {
        if (!need_args(name, n, 0, line)) return nul;
#if defined(_WIN32) && !defined(RS_WASM)
        if (g_native) return v_bool(native_locked());
#endif
        return v_bool(0);
    }
    if (seq(name, "movedx") == 0 || seq(name, "movedy") == 0) {
        if (!need_args(name, n, 0, line)) return nul;
#if defined(_WIN32) && !defined(RS_WASM)
        if (g_native) return v_num(seq(name, "movedx") == 0 ? native_movedx() : native_movedy());
#endif
        return v_num(0);
    }
    /* ---- page file, clipboard and text box helpers (they run in the live page) ---- */
    if (seq(name, "savefile") == 0) {
        if (!need_args(name, n, 2, line)) return nul;
#if defined(_WIN32) && !defined(RS_WASM)
        if (g_native) return v_bool(native_savefile(val_str(a[0]), val_str(a[1])));
#endif
        return v_bool(0);
    }
    if (seq(name, "asktext") == 0) {
        char *ans;
        if (n < 1 || n > 2) { fail_at(line, "Use: asktext(\"Question\", \"start text\")"); return nul; }
#if defined(_WIN32) && !defined(RS_WASM)
        if (g_native) return v_str(native_asktext(val_str(a[0]), n >= 2 ? val_str(a[1]) : ""));
#endif
        { char *q = val_str(a[0]); emit(q); emit(" "); }
        ans = input_line();
        return v_str(ans);
    }
    if (seq(name, "openfile") == 0 || seq(name, "filedone") == 0 || seq(name, "pasted") == 0) {
        if (!need_args(name, n, 0, line)) return nul;
#if defined(_WIN32) && !defined(RS_WASM)
        if (g_native) {
            if (seq(name, "openfile") == 0) return v_bool(native_openfile());
            if (seq(name, "filedone") == 0) return v_bool(native_filedone());
            return v_str(native_pasted());
        }
#endif
        return v_bool(0);
    }
    if (seq(name, "filetext") == 0 || seq(name, "filename") == 0) {
        if (!need_args(name, n, 0, line)) return nul;
#if defined(_WIN32) && !defined(RS_WASM)
        if (g_native) return v_str(seq(name, "filetext") == 0 ? native_filetext() : native_filename());
#endif
        return v_str("");
    }
    if (seq(name, "clipcopy") == 0) {
        if (!need_args(name, n, 1, line)) return nul;
#if defined(_WIN32) && !defined(RS_WASM)
        if (g_native) return v_bool(native_clipcopy(val_str(a[0])));
#endif
        return v_bool(0);
    }
    if (seq(name, "playsound") == 0) {
#ifdef RS_WASM
        (void)a; (void)n;
        return v_bool(0);
#else
        if (!need_args(name, n, 1, line)) return nul;
#if defined(_WIN32)
        if (g_native) return v_bool(native_playsound(val_str(a[0])));
#endif
        return v_bool(0);
#endif
    }
    if (seq(name, "stopsound") == 0) {
        if (!need_args(name, n, 0, line)) return nul;
#if defined(_WIN32) && !defined(RS_WASM)
        if (g_native) native_stopsound();
#endif
        return v_bool(1);
    }
    if (seq(name, "webview") == 0) {
        double wx = 0, wy = 0, ww = g_width, wh = g_height;
        if (n != 1 && n != 5) { fail_at(line, "Use: webview(\"page.html\", x, y, width, height) or webview(\"page.html\")."); return nul; }
        if (n == 5) {
            if (!anum(a[1], &wx) || !anum(a[2], &wy) || !anum(a[3], &ww) || !anum(a[4], &wh)) { fail_at(line, "webview needs numbers: webview(url, x, y, width, height)."); return nul; }
        }
#if defined(_WIN32) && !defined(RS_WASM)
        if (g_native) return v_bool(native_webview(val_str(a[0]), wx, wy, ww, wh));
#endif
        return v_bool(0);
    }
    if (seq(name, "webviewclose") == 0) {
        if (!need_args(name, n, 0, line)) return nul;
#if defined(_WIN32) && !defined(RS_WASM)
        if (g_native) native_webviewclose();
#endif
        return v_bool(1);
    }
    if (seq(name, "mobilebutton") == 0) {
        double bx = 0, by = 0, bs = 0;
        if (n != 5) { fail_at(line, "Use: mobilebutton(\"label\", x, y, size, \"action\")."); return nul; }
        if (!anum(a[1], &bx) || !anum(a[2], &by) || !anum(a[3], &bs)) { fail_at(line, "mobilebutton needs numbers for x, y and size."); return nul; }
        (void)bx; (void)by; (void)bs;
        return nul;
    }
    if (seq(name, "mobile") == 0) {
        if (!need_args(name, n, 0, line)) return nul;
        return v_bool(0);
    }
    /* ---- game engine drawing ---- */
    if (seq(name, "rect") == 0) {
        if (!need_args(name, n, 5, line)) return nul;
        if (!anum(a[0], &x) || !anum(a[1], &y)) { fail_at(line, "rect needs numbers: rect(x, y, width, height, color)."); return nul; }
        { double w = 0, h = 0; char *c;
          if (!anum(a[2], &w) || !anum(a[3], &h)) { fail_at(line, "rect needs numbers: rect(x, y, width, height, color)."); return nul; }
          c = color_of(a[4]); op_add("rect", x, y, w, h, color_norm(c), 0); }
        return nul;
    }
    if (seq(name, "circle") == 0) {
        double r = 0; char *c;
        if (!need_args(name, n, 4, line)) return nul;
        if (!anum(a[0], &x) || !anum(a[1], &y) || !anum(a[2], &r)) { fail_at(line, "circle needs numbers: circle(x, y, radius, color)."); return nul; }
        c = color_of(a[3]); op_add("circle", x, y, r, 0, color_norm(c), 0);
        return nul;
    }
    if (seq(name, "line") == 0) {
        double x2 = 0, y2 = 0; char *c;
        if (n != 5 && n != 6) { fail_at(line, "line needs: line(x1, y1, x2, y2, color)."); return nul; }
        if (!anum(a[0], &x) || !anum(a[1], &y) || !anum(a[2], &x2) || !anum(a[3], &y2)) { fail_at(line, "line needs numbers: line(x1, y1, x2, y2, color)."); return nul; }
        c = color_of(a[4]); op_add("line", x, y, x2, y2, color_norm(c), 0);
        return nul;
    }
    if (seq(name, "pic") == 0) {
        double w = 0, h = 0, img = 0;
        if (!need_args(name, n, 5, line)) return nul;
        if (!anum(a[0], &img) || !anum(a[1], &x) || !anum(a[2], &y) || !anum(a[3], &w) || !anum(a[4], &h)) { fail_at(line, "pic needs: pic(image number, x, y, width, height)."); return nul; }
        op_add("pic", x, y, w, h, 0, image_url_for(img));
        return nul;
    }
    if (seq(name, "label") == 0) {
        char *txt; char *c;
        double size = 20;
        if (n != 4 && n != 5) { fail_at(line, "label needs: label(x, y, \"text\", size, color)."); return nul; }
        if (!anum(a[0], &x) || !anum(a[1], &y)) { fail_at(line, "label needs a number for x and y."); return nul; }
        txt = val_str(a[2]);
        if (!anum(a[3], &size)) { fail_at(line, "label needs a number for the text size."); return nul; }
        c = n == 5 ? color_of(a[4]) : "#ffffff";
        { GOp o; if (cur_nops >= 20000) return nul; o.kind = "label"; o.n[0] = x; o.n[1] = y; o.n[2] = 0; o.n[3] = 0; o.n[4] = size; o.n[5] = 0; o.s = sdup(txt); o.s2 = sdup(color_norm(c)); op_push(o); }
        return nul;
    }
    if (seq(name, "mono") == 0) {
        char *txt; char *c;
        double size = 20;
        if (n != 4 && n != 5) { fail_at(line, "mono needs: mono(x, y, \"text\", size, color)."); return nul; }
        if (!anum(a[0], &x) || !anum(a[1], &y)) { fail_at(line, "mono needs a number for x and y."); return nul; }
        txt = val_str(a[2]);
        if (!anum(a[3], &size)) { fail_at(line, "mono needs a number for the text size."); return nul; }
        c = n == 5 ? color_of(a[4]) : "#ffffff";
        { GOp o; if (cur_nops >= 20000) return nul; o.kind = "mono"; o.n[0] = x; o.n[1] = y; o.n[2] = 0; o.n[3] = 0; o.n[4] = size; o.n[5] = 0; o.s = sdup(txt); o.s2 = sdup(color_norm(c)); op_push(o); }
        return nul;
    }
    if (seq(name, "monowidth") == 0) {
        double size = 18;
        if (!need_args(name, n, 1, line)) return nul;
        if (!anum(a[0], &size)) { fail_at(line, "monowidth needs a text size number."); return nul; }
        return v_num(size * 0.6);
    }
    if (seq(name, "roundrect") == 0) {
        double w = 0, h = 0, r = 0; char *c;
        if (!need_args(name, n, 6, line)) return nul;
        if (!anum(a[0], &x) || !anum(a[1], &y) || !anum(a[2], &w) || !anum(a[3], &h) || !anum(a[4], &r)) { fail_at(line, "roundrect needs: roundrect(x, y, width, height, radius, color)."); return nul; }
        c = color_of(a[5]);
        op6("roundrect", x, y, w, h, r, 0, color_norm(c), 0);
        return nul;
    }
    if (seq(name, "clear") == 0) {
        char *c = n >= 1 ? color_of(a[0]) : (g_bg ? g_bg : "#000000");
        op_add("clear", 0, 0, 0, 0, color_norm(c), 0);
        return nul;
    }
    /* ---- 3D game engine drawing ---- */
    if (seq(name, "camera") == 0) {
        double v[6]; int k;
        if (!need_args(name, n, 6, line)) return nul;
        for (k = 0; k < 6; k++) if (!anum(a[k], &v[k])) { fail_at(line, "camera needs six numbers: camera(x, y, z, look x, look y, look z)."); return nul; }
        op6("camera", v[0], v[1], v[2], v[3], v[4], v[5], 0, 0);
        return nul;
    }
    if (seq(name, "box") == 0) {
        double v[6]; int k; char *c;
        if (!need_args(name, n, 7, line)) return nul;
        for (k = 0; k < 6; k++) if (!anum(a[k], &v[k])) { fail_at(line, "box needs numbers: box(x, y, z, width, height, depth, color)."); return nul; }
        c = color_of(a[6]); op6("box", v[0], v[1], v[2], v[3], v[4], v[5], color_norm(c), 0);
        return nul;
    }
    if (seq(name, "block") == 0) {
        double v[6]; int k; char *tc, *sc;
        if (!need_args(name, n, 8, line)) return nul;
        for (k = 0; k < 6; k++) if (!anum(a[k], &v[k])) { fail_at(line, "block needs numbers: block(x, y, z, width, height, depth, top color, side color)."); return nul; }
        tc = color_of(a[6]); sc = color_of(a[7]);
        op6("block", v[0], v[1], v[2], v[3], v[4], v[5], color_norm(tc), color_norm(sc));
        return nul;
    }
    if (seq(name, "rbox") == 0) {
        double v[7]; int k; char *c;
        if (!need_args(name, n, 8, line)) return nul;
        for (k = 0; k < 7; k++) if (!anum(a[k], &v[k])) { fail_at(line, "rbox needs: rbox(x, y, z, width, height, depth, turn, color)."); return nul; }
        c = color_of(a[7]);
        if (cur_nops < 20000) {
            GOp o;
            o.kind = "rbox";
            for (k = 0; k < 7; k++) o.n[k] = v[k];
            o.s = sdup(color_norm(c)); o.s2 = 0;
            op_push(o);
        }
        return nul;
    }
    if (seq(name, "ground") == 0) {
        double v[5]; int k; char *c;
        if (!need_args(name, n, 6, line)) return nul;
        for (k = 0; k < 5; k++) if (!anum(a[k], &v[k])) { fail_at(line, "ground needs: ground(x1, z1, x2, z2, y, color)."); return nul; }
        c = color_of(a[5]);
        op6("ground", v[0], v[1], v[2], v[3], v[4], 0, color_norm(c), 0);
        return nul;
    }
    if (seq(name, "sphere") == 0) {
        double v[4]; int k; char *c;
        if (!need_args(name, n, 5, line)) return nul;
        for (k = 0; k < 4; k++) if (!anum(a[k], &v[k])) { fail_at(line, "sphere needs numbers: sphere(x, y, z, radius, color)."); return nul; }
        c = color_of(a[4]); op6("sphere", v[0], v[1], v[2], v[3], 0, 0, color_norm(c), 0);
        return nul;
    }
    if (seq(name, "model") == 0) {
        double v[5]; int k; char *mn; char *c;
        if (!need_args(name, n, 7, line)) return nul;
        mn = val_str(a[0]);
        for (k = 0; k < 5; k++) if (!anum(a[k + 1], &v[k])) { fail_at(line, "model needs: model(\"name\", x, y, z, size, turn, color)."); return nul; }
        c = color_of(a[6]); op6("model", v[0], v[1], v[2], v[3], v[4], 0, mn, color_norm(c));
        return nul;
    }
    if (seq(name, "tri") == 0) {
        double v[9]; int k; char *c;
        if (!need_args(name, n, 10, line)) return nul;
        for (k = 0; k < 9; k++) if (!anum(a[k], &v[k])) { fail_at(line, "tri needs nine numbers and a color: tri(x1, y1, z1, x2, y2, z2, x3, y3, z3, color)."); return nul; }
        c = color_of(a[9]);
        if (cur_nops < 20000) {
            GOp o; int q;
            o.kind = "tri";
            for (q = 0; q < 9; q++) o.n[q] = v[q];
            for (q = 9; q < 12; q++) o.n[q] = 0;
            o.s = sdup(color_norm(c)); o.s2 = 0;
            op_push(o);
        }
        return nul;
    }
    if (seq(name, "quad") == 0) {
        double v[12]; int k; char *c;
        if (!need_args(name, n, 13, line)) return nul;
        for (k = 0; k < 12; k++) if (!anum(a[k], &v[k])) { fail_at(line, "quad needs twelve numbers and a color: quad(x1, y1, z1, x2, y2, z2, x3, y3, z3, x4, y4, z4, color)."); return nul; }
        c = color_of(a[12]);
        if (cur_nops < 20000) {
            GOp o; int q;
            o.kind = "quad";
            for (q = 0; q < 12; q++) o.n[q] = v[q];
            o.s = sdup(color_norm(c)); o.s2 = 0;
            op_push(o);
        }
        return nul;
    }
    { SB b; sb_init(&b); sb_add(&b, "I do not know the command '"); sb_add(&b, name); sb_add(&b, "'. Check the spelling, or type 'realscript help'."); fail_at(line, b.s); }
    return nul;
}

/* ============================ evaluator ============================ */
enum { FLOW_OK = 0, FLOW_RETURN = 1, FLOW_BREAK = 2, FLOW_CONTINUE = 3, FLOW_FINISH = 4, FLOW_ERR = 5 };
static Value ret_val;
static void gc_mark_val(Value v);
static void gc_mark_idx(int idx) {
    if (idx < 0 || idx >= gc_n || gc_ent[idx].mark) return;
    gc_ent[idx].mark = 1;
    if (gc_ent[idx].kind == 1) {
        List *l = (List *)gc_ent[idx].p;
        int i;
        for (i = 0; i < l->n; i++) gc_mark_val(l->it[i]);
    }
}
static void gc_mark_val(Value v) {
    int idx;
    if (v.type == V_STR && v.str) { idx = gc_find(v.str); if (idx >= 0) gc_mark_idx(idx); }
    else if (v.type == V_LIST && v.list) { idx = gc_find(v.list); if (idx >= 0) gc_mark_idx(idx); }
}
static void gc_collect(void) {
    int i, w = 0;
    Var *v;
    if (!gc_n) return;
    for (v = genv ? genv->vars : 0; v; v = v->next) gc_mark_val(v->v);
    gc_mark_val(ret_val);
    for (i = 0; i < gc_n; i++) {
        if (gc_ent[i].mark) { gc_ent[w] = gc_ent[i]; gc_ent[w].mark = 0; w++; }
        else if (gc_ent[i].kind == 0) free(gc_ent[i].p);
        else { List *l = (List *)gc_ent[i].p; free(l->it); free(l); }
    }
    gc_n = w;
    gc_rehash();
}
static int exec_stmt(Node *s, Env *env);
static int call_command(Cmd *c, Value *args, int argc, Value *out);
static int exec_block(Node *blk, Env *env);

static Value eval(Node *e, Env *env) {
    Value nul = v_null();
    if (!e) return nul;
    switch (e->kind) {
    case N_NUM: return v_num(e->num);
    case N_STR: return v_str(e->str);
    case N_BOOL: return v_bool(e->num != 0);
    case N_VAR: {
        Var *v;
        if (!e->cst) {
            Value c;
            /* Built-in words like pi and the color names win over variables,
               the same as in the game page. Check each name once. */
            if (v_const(e->str, &c)) {
                e->cst = 2;
                if (c.type == V_NUM) { e->kind = N_NUM; e->num = c.num; return c; }
                if (c.type == V_BOOL) { e->kind = N_BOOL; e->num = c.num; return c; }
                /* Keep a permanent copy. c.str is a GC string and must not be stored in the tree. */
                e->kind = N_STR; e->str = sdup(c.str); return c;
            }
            e->cst = 1;
        }
        if (env == genv) {
            v = (Var *)e->p;
            if (v) return v->v;
            v = env_find(env, e->str);
            if (v) { e->p = v; return v->v; }
        } else {
            v = env_find(env, e->str);
            if (v) return v->v;
        }
        fail_msg(e->line, "I do not know the name '", e->str, "'. Put text in quotes, like \"hello\".");
        return nul;
    }
    case N_LIST: {
        List *l = (List *)malloc(sizeof(List)); int i;
        l->n = 0; l->cap = e->nv > 0 ? e->nv : 1;
        l->it = (Value *)malloc((size_t)l->cap * sizeof(Value));
        for (i = 0; i < e->nv; i++) l->it[l->n++] = eval(e->v[i], env);
        return v_list(l);
    }
    case N_BIN: {
        Value a, b;
        int op = (int)e->num;
        if (op == 7) { a = eval(e->a, env); if (!truthy(a)) return v_bool(0); return v_bool(truthy(eval(e->b, env))); }
        if (op == 8) { a = eval(e->a, env); if (truthy(a)) return v_bool(1); return v_bool(truthy(eval(e->b, env))); }
        a = eval(e->a, env); b = eval(e->b, env);
        if (had_error) return nul;
        if (op == 1) {
            double x, y;
            if (a.type == V_NUM && b.type == V_NUM) return v_num(a.num + b.num);
            if (a.type == V_STR || b.type == V_STR) {
                char *r = scat(val_str(a), val_str(b));
                Value v = v_null(); gc_register(r, 0); v.type = V_STR; v.str = r; return v;
            }
            if (a.type == V_LIST && b.type == V_LIST) {
                List *l = (List *)malloc(sizeof(List)); int i, tn = a.list->n + b.list->n;
                l->n = 0; l->cap = tn > 0 ? tn : 1; l->it = (Value *)malloc((size_t)l->cap * sizeof(Value));
                for (i = 0; i < a.list->n; i++) l->it[l->n++] = a.list->it[i];
                for (i = 0; i < b.list->n; i++) l->it[l->n++] = b.list->it[i];
                return v_list(l);
            }
            if (anum(a, &x) && anum(b, &y)) return v_num(x + y);
            fail_at(e->line, "I can only add numbers, or join text with +.");
            return nul;
        }
        if (op == 9) return v_bool(val_equal(a, b));
        if (op == 10) return v_bool(!val_equal(a, b));
        if (op >= 11 && op <= 14) {
            int c;
            if (a.type == V_NUM && b.type == V_NUM) c = a.num < b.num ? -1 : (a.num > b.num ? 1 : 0);
            else if (a.type == V_STR && b.type == V_STR) c = seq(a.str, b.str) < 0 ? -1 : (seq(a.str, b.str) > 0 ? 1 : 0);
            else { double x, y; if (!anum(a, &x) || !anum(b, &y)) { fail_at(e->line, "I can only compare two numbers, or two pieces of text."); return nul; } c = x < y ? -1 : (x > y ? 1 : 0); }
            if (op == 11) return v_bool(c < 0);
            if (op == 12) return v_bool(c > 0);
            if (op == 13) return v_bool(c <= 0);
            return v_bool(c >= 0);
        }
        {
            double x, y, r = 0;
            if (a.type != V_NUM && a.type != V_BOOL) { fail_at(e->line, "I can only do math with numbers."); return nul; }
            if (b.type != V_NUM && b.type != V_BOOL) { fail_at(e->line, "I can only do math with numbers."); return nul; }
            x = a.num; y = b.num;
            if (op == 2) r = x - y;
            else if (op == 3) r = x * y;
            else if (op == 4) { if (y == 0) { fail_at(e->line, "I can not divide by zero."); return nul; } r = x / y; }
            else if (op == 5) { long long ix = (long long)x, iy = (long long)y; if (iy == 0) { fail_at(e->line, "I can not divide by zero."); return nul; } r = (double)(ix % iy); }
            else if (op == 6) {
                long long k, ex = (long long)y;
                if ((double)ex != y || ex < 0 || ex > 1000) { fail_at(e->line, "For ^ use a whole number from 0 to 1000."); return nul; }
                r = 1; for (k = 0; k < ex; k++) r *= x;
            }
            return v_num(r);
        }
    }
    case N_NOT: return v_bool(!truthy(eval(e->a, env)));
    case N_NEG: {
        Value a = eval(e->a, env); double x;
        if (anum(a, &x)) return v_num(-x);
        fail_at(e->line, "I can only put a minus in front of a number.");
        return nul;
    }
    case N_CALL: {
        Value out = nul;
        Value small[8];
        Value *args = e->nv <= 8 ? small : (Value *)malloc((size_t)e->nv * sizeof(Value));
        int i; Cmd *c = (Cmd *)e->p;
        for (i = 0; i < e->nv; i++) { args[i] = eval(e->v[i], env); if (had_error) { if (args != small) free(args); return nul; } }
        if (!c) {
            c = find_cmd(e->str);
            if (c) e->p = c;
        }
        if (c) {
            int st = call_command(c, args, e->nv, &out);
            if (args != small) free(args);
            if (st == FLOW_ERR) return nul;
            if (st == FLOW_FINISH) g_finished = 1;
            return out;
        }
        out = call_builtin(e->str, args, e->nv, e->line);
        if (args != small) free(args);
        return out;
    }
    case N_INDEX: {
        Value a = eval(e->a, env), b = eval(e->b, env); double ix;
        int k;
        if (had_error) return nul;
        if (!anum(b, &ix)) { fail_at(e->line, "The position inside [ ] must be a number."); return nul; }
        k = (int)ix;
        if (a.type == V_LIST) {
            if (k < 1 || k > a.list->n) { fail_at(e->line, "That position is not in the list. Lists start at 1."); return nul; }
            return a.list->it[k - 1];
        }
        if (a.type == V_STR) {
            if (k < 1 || k > (int)slen(a.str)) { fail_at(e->line, "That letter is not in the text. Text starts at 1."); return nul; }
            return v_str(sdup_n(a.str + k - 1, 1));
        }
        fail_at(e->line, "Only lists and text have positions with [ ].");
        return nul;
    }
    default: return nul;
    }
}

static int is_setting_name(const char *n) {
    return seq(n, "gui") == 0 || seq(n, "game") == 0 || seq(n, "title") == 0 || seq(n, "theme") == 0 ||
           seq(n, "background") == 0 || seq(n, "skytop") == 0 || seq(n, "skyhorizon") == 0 || seq(n, "color") == 0 || seq(n, "loop") == 0 || seq(n, "width") == 0 ||
           seq(n, "height") == 0 || seq(n, "frames") == 0 || seq(n, "fps") == 0 || seq(n, "renderfps") == 0 || seq(n, "mode") == 0 ||
           seq(n, "fullapp") == 0 || seq(n, "mobilecontrols") == 0;
}

static int call_command(Cmd *c, Value *args, int argc, Value *out) {
    Env *fe;
    int i, st;
    Value saved = ret_val;
    *out = v_null();
    if (argc != c->nparams) {
        SB b; sb_init(&b); sb_add(&b, "The command '"); sb_add(&b, c->name); sb_add(&b, "' wants "); sb_num(&b, (double)c->nparams); sb_add(&b, " input(s), but got "); sb_num(&b, (double)argc); sb_add(&b, ".");
        fail_at(0, b.s);
        return FLOW_ERR;
    }
    fe = env_new(genv);
    for (i = 0; i < argc; i++) env_set(fe, c->params[i], args[i]);
    ret_val = v_null();
    st = exec_block(c->body, fe);
    if (st == FLOW_RETURN) *out = ret_val;
    ret_val = saved;
    env_free(fe);
    if (st == FLOW_ERR) return FLOW_ERR;
    if (st == FLOW_FINISH) return FLOW_FINISH;
    return FLOW_OK;
}

static int exec_stmt(Node *s, Env *env) {
    if (!s) return FLOW_OK;
    if (had_error) return FLOW_ERR;
    switch (s->kind) {
    case N_BLOCK: return exec_block(s, env);
    case N_SET: {
        Value v = eval(s->a, env);
        if (had_error) return FLOW_ERR;
        if (env == genv) {
            Var *fv;
            if (is_setting_name(s->str)) { apply_setting(s->str, v); return FLOW_OK; }
            fv = (Var *)s->p;
            if (!fv) {
                fv = env_find(genv, s->str);
                if (!fv) { env_set(genv, s->str, v); s->p = env_find(genv, s->str); return FLOW_OK; }
                s->p = fv;
            }
            fv->v = v;
            return FLOW_OK;
        }
        env_set(env, s->str, v);
        return FLOW_OK;
    }
    case N_SAY: {
        Value v = eval(s->a, env);
        if (had_error) return FLOW_ERR;
        emit(val_str(v)); emit("\n");
        return FLOW_OK;
    }
    case N_IF: {
        Value c = eval(s->a, env);
        if (had_error) return FLOW_ERR;
        if (truthy(c)) return exec_block(s->b, env);
        if (s->c) return exec_block(s->c, env);
        return FLOW_OK;
    }
    case N_REPEAT: {
        Value c = eval(s->a, env); double cnt; long long i, total;
        if (had_error) return FLOW_ERR;
        if (!anum(c, &cnt)) { fail_at(s->line, "Write a number before 'times'."); return FLOW_ERR; }
        if (cnt < 0) cnt = 0;
        if (cnt > 10000000) { fail_at(s->line, "That repeat count is too big. Use 10000000 or less."); return FLOW_ERR; }
        total = (long long)cnt;
        for (i = 0; i < total; i++) {
            int st = exec_block(s->d, env);
            if (st == FLOW_BREAK) break;
            if (st == FLOW_CONTINUE) continue;
            if (st != FLOW_OK) return st;
        }
        return FLOW_OK;
    }
    case N_WHILE: case N_FOREVER: {
        long guard = 0;
        for (;;) {
            if (s->kind == N_WHILE) {
                Value c = eval(s->a, env);
                if (had_error) return FLOW_ERR;
                if (!truthy(c)) break;
            }
            if (++guard > 5000000) { fail_at(s->line, "This loop ran too long, so I stopped it. Check that it can end."); return FLOW_ERR; }
            { int st = exec_block(s->d, env);
              if (st == FLOW_BREAK) break;
              if (st == FLOW_CONTINUE) continue;
              if (st != FLOW_OK) return st; }
        }
        return FLOW_OK;
    }
    case N_FOR: {
        Value a = eval(s->a, env), b = eval(s->b, env); double from, to, step = 1, v; long guard = 0;
        if (had_error) return FLOW_ERR;
        if (!anum(a, &from) || !anum(b, &to)) { fail_at(s->line, "for needs numbers after 'from' and 'to'."); return FLOW_ERR; }
        if (s->c) { Value st = eval(s->c, env); if (!anum(st, &step)) { fail_at(s->line, "The step must be a number."); return FLOW_ERR; } }
        if (step == 0) { fail_at(s->line, "The step can not be 0."); return FLOW_ERR; }
        for (v = from; step > 0 ? v <= to + 1e-9 : v >= to - 1e-9; v += step) {
            int st;
            if (++guard > 10000000) { fail_at(s->line, "This loop ran too long, so I stopped it."); return FLOW_ERR; }
            env_set(env, s->str, v_num(v));
            st = exec_block(s->d, env);
            if (st == FLOW_BREAK) break;
            if (st == FLOW_CONTINUE) continue;
            if (st != FLOW_OK) return st;
        }
        return FLOW_OK;
    }
    case N_FORIN: {
        Value a = eval(s->a, env);
        if (had_error) return FLOW_ERR;
        if (a.type == V_LIST) {
            int i;
            for (i = 0; i < a.list->n; i++) {
                int st;
                env_set(env, s->str, a.list->it[i]);
                st = exec_block(s->d, env);
                if (st == FLOW_BREAK) break;
                if (st == FLOW_CONTINUE) continue;
                if (st != FLOW_OK) return st;
            }
            return FLOW_OK;
        }
        if (a.type == V_STR) {
            size_t i, ln = slen(a.str);
            for (i = 0; i < ln; i++) {
                int st;
                env_set(env, s->str, v_str(sdup_n(a.str + i, 1)));
                st = exec_block(s->d, env);
                if (st == FLOW_BREAK) break;
                if (st == FLOW_CONTINUE) continue;
                if (st != FLOW_OK) return st;
            }
            return FLOW_OK;
        }
        fail_at(s->line, "for ... in needs a list or some text.");
        return FLOW_ERR;
    }
    case N_CMD: {
        Cmd *c = (Cmd *)malloc(sizeof(Cmd)); int i;
        c->name = sdup(s->str); c->nparams = s->nv;
        c->params = s->nv ? (char **)malloc((size_t)s->nv * sizeof(char *)) : 0;
        for (i = 0; i < s->nv; i++) c->params[i] = sdup(s->v[i]->str);
        c->body = s->d; c->next = cmds; cmds = c;
        return FLOW_OK;
    }
    case N_RETURN:
        ret_val = s->a ? eval(s->a, env) : v_null();
        return had_error ? FLOW_ERR : FLOW_RETURN;
    case N_BREAK: return FLOW_BREAK;
    case N_CONTINUE: return FLOW_CONTINUE;
    case N_FINISH: return FLOW_FINISH;
    case N_EXPR: { Value v = eval(s->a, env); (void)v; return had_error ? FLOW_ERR : FLOW_OK; }
    case N_GUIITEM: {
        Value nv = eval(s->a, env); double num; int itkind = (int)s->num;
        char *txt;
        if (had_error) return FLOW_ERR;
        if (!anum(nv, &num)) { fail_at(s->line, "The number in ( ) must be a number from 1 to 100000."); return FLOW_ERR; }
        if (num < 1 || num > 100000) { fail_at(s->line, "Use a number from 1 to 100000 in ( )."); return FLOW_ERR; }
        if (s->str && s->str[0]) txt = sdup(s->str);
        else if (s->nv > 0) {
            SB b; int i; sb_init(&b);
            for (i = 1; i < s->nv; i++) { Value v = eval(s->v[i], env); if (had_error) return FLOW_ERR; sb_add(&b, val_str(v)); }
            txt = sb_take(&b);
        } else txt = sdup("");
        g_items = (GItem *)realloc(g_items, (size_t)(g_nitems + 1) * sizeof(GItem));
        g_items[g_nitems].kind = itkind; g_items[g_nitems].num = num; g_items[g_nitems].s = txt; g_nitems++;
        return FLOW_OK;
    }
    case N_START: g_start = s->d; return FLOW_OK;
    case N_FRAME: g_frame = s->d; return FLOW_OK;
    case N_EXTNAME: return FLOW_OK;
    default: return FLOW_OK;
    }
}

static int exec_block(Node *blk, Env *env) {
    int i;
    if (!blk) return FLOW_OK;
    for (i = 0; i < blk->nv; i++) {
        int st;
        if (had_error) return FLOW_ERR;
        if (g_finished) return FLOW_FINISH;
        st = exec_stmt(blk->v[i], env);
        if (st != FLOW_OK) return st;
    }
    return FLOW_OK;
}

#if defined(_WIN32) && !defined(RS_WASM)
#include "native.c"
#endif

static int name_is_input(const char *n) {
    return seq(n, "key") == 0 || seq(n, "keypressed") == 0 || seq(n, "mousex") == 0 ||
           seq(n, "mousey") == 0 || seq(n, "mousedown") == 0 || seq(n, "clicked") == 0 ||
           seq(n, "wheel") == 0 || seq(n, "rbox") == 0 || seq(n, "ground") == 0 ||
           seq(n, "lockmouse") == 0 || seq(n, "unlockmouse") == 0 || seq(n, "locked") == 0 ||
           seq(n, "movedx") == 0 || seq(n, "movedy") == 0 ||
           seq(n, "savefile") == 0 || seq(n, "asktext") == 0 || seq(n, "openfile") == 0 ||
           seq(n, "filedone") == 0 || seq(n, "filetext") == 0 || seq(n, "filename") == 0 ||
           seq(n, "clipcopy") == 0 || seq(n, "pasted") == 0 ||
           seq(n, "playsound") == 0 || seq(n, "stopsound") == 0 ||
           seq(n, "rightclicked") == 0 || seq(n, "rightdown") == 0 ||
           seq(n, "webview") == 0 || seq(n, "webviewclose") == 0;
}
static int node_uses_input(Node *n) {
    int i;
    if (!n) return 0;
    if (n->kind == N_CALL && name_is_input(n->str)) return 1;
    if (node_uses_input(n->a) || node_uses_input(n->b) || node_uses_input(n->c) || node_uses_input(n->d)) return 1;
    for (i = 0; i < n->nv; i++) if (node_uses_input(n->v[i])) return 1;
    return 0;
}
static int program_uses_input(Node *prog) {
    Cmd *c;
    if (node_uses_input(prog)) return 1;
    for (c = cmds; c; c = c->next) if (node_uses_input(c->body)) return 1;
    return 0;
}

static void run_program(Node *prog) {
    int live;
    g_prog = prog;
    exec_block(prog, genv);
    if (had_error || g_finished) return;
    live = program_uses_input(prog);
    if (g_game && g_frame) {
        int f;
        if (g_start) { exec_block(g_start, genv); if (had_error) return; }
        if (live) { g_live = 1; return; }
        for (f = 0; f < g_set_frames && !had_error && !g_finished; f++) {
            cur_nops = 0;
            exec_block(g_frame, genv);
            if (had_error) return;
            g_movie = (GFrame *)realloc(g_movie, (size_t)(g_nmovie + 1) * sizeof(GFrame));
            g_movie[g_nmovie].ops = cur_ops; g_movie[g_nmovie].n = cur_nops; g_nmovie++;
            cur_ops = 0; cur_nops = 0; cur_cap = 0;
        }
    }
}

/* ============================ compile source text ============================ */
static Node *compile_text(const char *text) {
    Node *prog;
    had_error = 0;
    lex_all(text);
    if (had_error) return 0;
    prog = parse_program();
    if (had_error) return 0;
    return prog;
}

#ifndef RS_WASM
/* ============================ files ============================ */
static int file_exists(const char *p) { FILE *f = fopen(p, "rb"); if (f) { fclose(f); return 1; } return 0; }
static char *read_file_text(const char *path) {
    FILE *f = fopen(path, "rb");
    char *buf; size_t got, len;
    if (!f) return 0;
    fseek(f, 0, SEEK_END); { long l = ftell(f); if (l < 0) { fclose(f); return 0; } len = (size_t)l; }
    fseek(f, 0, SEEK_SET);
    buf = (char *)malloc(len + 1);
    got = fread(buf, 1, len, f);
    buf[got] = 0;
    fclose(f);
    return buf;
}
static int write_file_text(const char *path, const char *data) {
    FILE *f = fopen(path, "wb");
    size_t len = slen(data);
    if (!f) return 0;
    if (len && fwrite(data, 1, len, f) != len) { fclose(f); return 0; }
    fclose(f);
    return 1;
}
static void path_dir(const char *path, char *out, size_t cap) {
    size_t n = slen(path), i, cut = 0;
    int found = 0;
    for (i = 0; i < n; i++) if (path[i] == '/' || path[i] == '\\') { cut = i; found = 1; }
    if (!found) { if (cap > 1) { out[0] = '.'; out[1] = 0; } return; }
    if (cut == 0) cut = 1;
    if (cut >= cap) cut = cap - 1;
    for (i = 0; i < cut; i++) out[i] = path[i];
    out[cut] = 0;
}
static char *path_join(const char *a, const char *b) {
    size_t la = slen(a);
    if (la == 0) return sdup(b);
    if (a[la - 1] == '/' || a[la - 1] == '\\') return scat(a, b);
    return scat(scat(a, "/"), b);
}

/* ============================ HTML page builder ============================ */
static void html_esc(SB *b, const char *s) {
    for (; *s; s++) {
        if (*s == '&') sb_add(b, "&amp;");
        else if (*s == '<') sb_add(b, "&lt;");
        else if (*s == '>') sb_add(b, "&gt;");
        else if (*s == '"') sb_add(b, "&quot;");
        else sb_ch(b, *s);
    }
}
static void js_esc(SB *b, const char *s) {
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') { sb_ch(b, '\\'); sb_ch(b, (char)c); }
        else if (c == '<') sb_add(b, "\\u003c");
        else if (c == '\n') sb_add(b, "\\n");
        else if (c == '\r') { }
        else if (c < 32) sb_ch(b, ' ');
        else sb_ch(b, (char)c);
    }
}
static void js_num_op(SB *b, double v) { char t[48]; num_to_buf(v, t); sb_add(b, t); }

/* Emit the scene and models from a RealScript Studio project (.rsp). */
static void emit_scene_js(SB *b) {
    int i, k;
    sb_add(b, "const SCENE=[");
    for (i = 0; i < g_nscene; i++) {
        SceneObj *o = &g_scene[i];
        if (i) sb_ch(b, ',');
        if (o->kind == 0) {
            sb_add(b, "[\"cube\"");
            for (k = 0; k < 7; k++) { sb_ch(b, ','); sb_num(b, o->n[k]); }
            sb_add(b, ",\""); js_esc(b, o->color ? o->color : "#888888"); sb_add(b, "\"]");
        } else if (o->kind == 1) {
            sb_add(b, "[\"sphere\"");
            for (k = 0; k < 4; k++) { sb_ch(b, ','); sb_num(b, o->n[k]); }
            sb_add(b, ",\""); js_esc(b, o->color ? o->color : "#888888"); sb_add(b, "\"]");
        } else {
            sb_add(b, "[\"model\"");
            for (k = 0; k < 5; k++) { sb_ch(b, ','); sb_num(b, o->n[k]); }
            sb_add(b, ",\""); js_esc(b, o->color ? o->color : "#888888"); sb_add(b, "\",\""); js_esc(b, o->name ? o->name : ""); sb_add(b, "\"]");
        }
    }
    sb_add(b, "];\nconst MODELS={");
    for (i = 0; i < g_nmodels; i++) {
        ModelDef *m = &g_models[i];
        if (i) sb_ch(b, ',');
        sb_ch(b, '"'); js_esc(b, m->name); sb_add(b, "\":{v:[");
        for (k = 0; k < m->nverts; k++) { if (k) sb_ch(b, ','); sb_num(b, m->verts[k]); }
        sb_add(b, "],f:[");
        for (k = 0; k < m->nfaces; k++) { if (k) sb_ch(b, ','); sb_num(b, (double)m->faces[k]); }
        sb_add(b, "]}");
    }
    sb_add(b, "};\n");
}

/* ============================ live game code (keyboard and mouse input) ============================
   When a game calls key, keypressed, mousex, mousey, mousedown or clicked, the C engine
   writes the game code into the page as JavaScript. The page then runs the code for
   each frame, so the game reads the keyboard and mouse while it plays. */
typedef struct { SB *b; int in_cmd; int tmp; } JSE;

static void js_ind(SB *b, int n) { int i; for (i = 0; i < n; i++) sb_add(b, "  "); }
static int js_is_color(const char *n) {
    int i;
    for (i = 0; color_names[i][0]; i++) if (seq(color_names[i][0], n) == 0) return 1;
    return 0;
}
static void js_add_name(char ***list, int *n, const char *s) {
    int i;
    if (!s || !s[0]) return;
    for (i = 0; i < *n; i++) if (seq((*list)[i], s) == 0) return;
    *list = (char **)realloc(*list, (size_t)(*n + 1) * sizeof(char *));
    (*list)[(*n)++] = sdup(s);
}
static void js_collect_vars(Node *x, char ***list, int *n, int keep_settings) {
    int i;
    if (!x) return;
    if (x->kind == N_SET || x->kind == N_FOR || x->kind == N_FORIN) {
        if (keep_settings || !is_setting_name(x->str)) js_add_name(list, n, x->str);
    }
    if (x->kind == N_CMD) return; /* commands keep their own local names */
    js_collect_vars(x->a, list, n, keep_settings);
    js_collect_vars(x->b, list, n, keep_settings);
    js_collect_vars(x->c, list, n, keep_settings);
    js_collect_vars(x->d, list, n, keep_settings);
    for (i = 0; i < x->nv; i++) js_collect_vars(x->v[i], list, n, keep_settings);
}
static int js_has_param(char **params, int nparams, const char *name) {
    int i;
    for (i = 0; i < nparams; i++) if (seq(params[i], name) == 0) return 1;
    return 0;
}
static void js_emit_expr(JSE *j, Node *e) {
    SB *b = j->b;
    int i;
    if (!e) { sb_add(b, "0"); return; }
    switch (e->kind) {
    case N_NUM: js_num_op(b, e->num); break;
    case N_STR: sb_ch(b, '"'); js_esc(b, e->str); sb_ch(b, '"'); break;
    case N_BOOL: sb_add(b, e->num ? "true" : "false"); break;
    case N_VAR:
        if (seq(e->str, "enabled") == 0 || seq(e->str, "on") == 0) sb_add(b, "true");
        else if (seq(e->str, "disabled") == 0 || seq(e->str, "off") == 0) sb_add(b, "false");
        else if (seq(e->str, "pi") == 0) sb_add(b, "Math.PI");
        else if (js_is_color(e->str)) { sb_ch(b, '"'); sb_add(b, e->str); sb_ch(b, '"'); }
        else { sb_add(b, "v_"); sb_add(b, e->str); }
        break;
    case N_LIST:
        sb_ch(b, '[');
        for (i = 0; i < e->nv; i++) { if (i) sb_ch(b, ','); js_emit_expr(j, e->v[i]); }
        sb_ch(b, ']');
        break;
    case N_BIN:
        if (seq(e->str, "and") == 0) { sb_add(b, "(T("); js_emit_expr(j, e->a); sb_add(b, ")&&T("); js_emit_expr(j, e->b); sb_add(b, "))"); break; }
        if (seq(e->str, "or") == 0) { sb_add(b, "(T("); js_emit_expr(j, e->a); sb_add(b, ")||T("); js_emit_expr(j, e->b); sb_add(b, "))"); break; }
        if (seq(e->str, "+") == 0) { sb_add(b, "add("); js_emit_expr(j, e->a); sb_ch(b, ','); js_emit_expr(j, e->b); sb_ch(b, ')'); break; }
        if (seq(e->str, "==") == 0) { sb_add(b, "eq("); js_emit_expr(j, e->a); sb_ch(b, ','); js_emit_expr(j, e->b); sb_ch(b, ')'); break; }
        if (seq(e->str, "!=") == 0) { sb_add(b, "!eq("); js_emit_expr(j, e->a); sb_ch(b, ','); js_emit_expr(j, e->b); sb_ch(b, ')'); break; }
        if (seq(e->str, "%") == 0) { sb_add(b, "rmod("); js_emit_expr(j, e->a); sb_ch(b, ','); js_emit_expr(j, e->b); sb_ch(b, ')'); break; }
        if (seq(e->str, "^") == 0) { sb_add(b, "Math.pow("); js_emit_expr(j, e->a); sb_ch(b, ','); js_emit_expr(j, e->b); sb_ch(b, ')'); break; }
        sb_ch(b, '('); js_emit_expr(j, e->a); sb_ch(b, ' '); sb_add(b, e->str); sb_ch(b, ' '); js_emit_expr(j, e->b); sb_ch(b, ')');
        break;
    case N_NOT: sb_add(b, "!T("); js_emit_expr(j, e->a); sb_ch(b, ')'); break;
    case N_NEG: sb_add(b, "(-"); js_emit_expr(j, e->a); sb_ch(b, ')'); break;
    case N_CALL: {
        Cmd *c = find_cmd(e->str);
        sb_add(b, c ? "C_" : "B_"); sb_add(b, e->str); sb_ch(b, '(');
        for (i = 0; i < e->nv; i++) { if (i) sb_ch(b, ','); js_emit_expr(j, e->v[i]); }
        sb_ch(b, ')');
        break;
    }
    case N_INDEX: sb_add(b, "idx("); js_emit_expr(j, e->a); sb_ch(b, ','); js_emit_expr(j, e->b); sb_ch(b, ')'); break;
    default: sb_add(b, "0"); break;
    }
}
static void js_emit_stmt(JSE *j, Node *s, int ind) {
    SB *b = j->b;
    int i;
    char id[24];
    if (!s) return;
    switch (s->kind) {
    case N_BLOCK:
        for (i = 0; i < s->nv; i++) js_emit_stmt(j, s->v[i], ind);
        break;
    case N_SET:
        if (!j->in_cmd && is_setting_name(s->str)) break;
        js_ind(b, ind); sb_add(b, "v_"); sb_add(b, s->str); sb_add(b, " = "); js_emit_expr(j, s->a); sb_add(b, ";\n");
        break;
    case N_SAY:
        js_ind(b, ind); sb_add(b, "console.log(S("); js_emit_expr(j, s->a); sb_add(b, "));\n");
        break;
    case N_IF:
        js_ind(b, ind); sb_add(b, "if(T("); js_emit_expr(j, s->a); sb_add(b, ")){\n");
        js_emit_stmt(j, s->b, ind + 1);
        js_ind(b, ind);
        if (s->c) { sb_add(b, "} else {\n"); js_emit_stmt(j, s->c, ind + 1); js_ind(b, ind); }
        sb_add(b, "}\n");
        break;
    case N_REPEAT:
        j->tmp++;
        js_ind(b, ind); sb_add(b, "for(var _i"); snprintf(id, sizeof(id), "%d", j->tmp); sb_add(b, id);
        sb_add(b, "=0,_r"); sb_add(b, id); sb_add(b, "=Math.max(0,Math.trunc("); js_emit_expr(j, s->a); sb_add(b, "));_i"); sb_add(b, id);
        sb_add(b, "<_r"); sb_add(b, id); sb_add(b, ";_i"); sb_add(b, id); sb_add(b, "++){\n");
        js_emit_stmt(j, s->d, ind + 1);
        js_ind(b, ind); sb_add(b, "}\n");
        break;
    case N_WHILE:
        js_ind(b, ind); sb_add(b, "while(T("); js_emit_expr(j, s->a); sb_add(b, ")){\n");
        js_emit_stmt(j, s->d, ind + 1);
        js_ind(b, ind); sb_add(b, "}\n");
        break;
    case N_FOREVER:
        js_ind(b, ind); sb_add(b, "for(;;){\n");
        js_emit_stmt(j, s->d, ind + 1);
        js_ind(b, ind); sb_add(b, "}\n");
        break;
    case N_FOR:
        j->tmp++;
        snprintf(id, sizeof(id), "%d", j->tmp);
        js_ind(b, ind); sb_add(b, "{ var _e"); sb_add(b, id); sb_add(b, "="); js_emit_expr(j, s->b);
        sb_add(b, ",_s"); sb_add(b, id); sb_add(b, "=");
        if (s->c) js_emit_expr(j, s->c); else sb_add(b, "1");
        sb_add(b, ";\n");
        js_ind(b, ind + 1); sb_add(b, "for(v_"); sb_add(b, s->str); sb_add(b, "="); js_emit_expr(j, s->a);
        sb_add(b, "; _s"); sb_add(b, id); sb_add(b, ">0 ? v_"); sb_add(b, s->str); sb_add(b, "<=_e"); sb_add(b, id); sb_add(b, "+1e-9 : v_"); sb_add(b, s->str);
        sb_add(b, ">=_e"); sb_add(b, id); sb_add(b, "-1e-9; v_"); sb_add(b, s->str); sb_add(b, "+=_s"); sb_add(b, id); sb_add(b, "){\n");
        js_emit_stmt(j, s->d, ind + 2);
        js_ind(b, ind + 1); sb_add(b, "}\n");
        js_ind(b, ind); sb_add(b, "}\n");
        break;
    case N_FORIN:
        j->tmp++;
        snprintf(id, sizeof(id), "%d", j->tmp);
        js_ind(b, ind); sb_add(b, "{ var _a"); sb_add(b, id); sb_add(b, "="); js_emit_expr(j, s->a); sb_add(b, ";\n");
        js_ind(b, ind + 1); sb_add(b, "for(var _k"); sb_add(b, id); sb_add(b, "=0;_k"); sb_add(b, id); sb_add(b, "<(_a"); sb_add(b, id); sb_add(b, "&&_a"); sb_add(b, id);
        sb_add(b, ".length||0);_k"); sb_add(b, id); sb_add(b, "++){ v_"); sb_add(b, s->str); sb_add(b, "=typeof _a"); sb_add(b, id); sb_add(b, "==='string'?_a"); sb_add(b, id);
        sb_add(b, ".charAt(_k"); sb_add(b, id); sb_add(b, "):_a"); sb_add(b, id); sb_add(b, "[_k"); sb_add(b, id); sb_add(b, "];\n");
        js_emit_stmt(j, s->d, ind + 2);
        js_ind(b, ind + 1); sb_add(b, "}\n");
        js_ind(b, ind); sb_add(b, "}\n");
        break;
    case N_RETURN:
        js_ind(b, ind); sb_add(b, "return");
        if (s->a) { sb_ch(b, ' '); js_emit_expr(j, s->a); }
        sb_add(b, ";\n");
        break;
    case N_BREAK: js_ind(b, ind); sb_add(b, "break;\n"); break;
    case N_CONTINUE: js_ind(b, ind); sb_add(b, "continue;\n"); break;
    case N_FINISH: js_ind(b, ind); sb_add(b, "throw 'RS_FINISH';\n"); break;
    case N_EXPR:
        js_ind(b, ind); js_emit_expr(j, s->a); sb_add(b, ";\n");
        break;
    default: break; /* commands, frame blocks and page items are emitted in their own places */
    }
}
static void js_emit_commands(JSE *j) {
    SB *b = j->b;
    Cmd *c;
    for (c = cmds; c; c = c->next) {
        char **locals = 0; int nl = 0, i, first = 1;
        js_collect_vars(c->body, &locals, &nl, 1);
        sb_add(b, "function C_"); sb_add(b, c->name); sb_ch(b, '(');
        for (i = 0; i < c->nparams; i++) { if (i) sb_ch(b, ','); sb_add(b, "v_"); sb_add(b, c->params[i]); }
        sb_add(b, "){\n");
        for (i = 0; i < nl; i++) {
            if (js_has_param(c->params, c->nparams, locals[i])) continue;
            if (first) { sb_add(b, "  var "); first = 0; } else sb_ch(b, ',');
            sb_add(b, "v_"); sb_add(b, locals[i]); sb_add(b, "=0");
        }
        if (!first) sb_add(b, ";\n");
        j->in_cmd = 1;
        js_emit_stmt(j, c->body, 1);
        j->in_cmd = 0;
        sb_add(b, "}\n");
        free(locals);
    }
}

static void emit_live3d_js(SB *b) {
    emit_scene_js(b);
    sb_add(b, "var RGBS={},SHC={},FOGC={},SGC={},FOG=[226,240,250];\n");
    sb_add(b, "function hexRGB(h){h=h||'#888888';if(h.charAt(0)!=='#')return[136,136,136];var v=RGBS[h];if(v)return v;if(h.length===4)h='#'+h[1]+h[1]+h[2]+h[2]+h[3]+h[3];var n=parseInt(h.slice(1),16);if(isNaN(n))n=0x888888;v=[(n>>16)&255,(n>>8)&255,n&255];RGBS[h]=v;return v;}\n");
    sb_add(b, "function shade(c,f){return 'rgb('+Math.min(255,c[0]*f+0.5|0)+','+Math.min(255,c[1]*f+0.5|0)+','+Math.min(255,c[2]*f+0.5|0)+')';}\n");
    sb_add(b, "function shadeFace(col,lam){var q=lam>1?50:lam<0?0:(lam*50+0.5|0);var k=col+'|'+q;var s=SHC[k];if(s)return s;s=shade(hexRGB(col),0.44+0.68*(q/50));SHC[k]=s;return s;}\n");
    sb_add(b, "function fogc(f,dep){var t=(dep-45)/280;if(t<=0)return f;if(t>0.72)t=0.72;var q=(t*40+0.5)|0;if(q<=0)return f;var k=f+'|'+q;var s=FOGC[k];if(s)return s;var m=f.slice(4,-1).split(',');t=q/40;s='rgb('+((+m[0])+(FOG[0]-(+m[0]))*t|0)+','+((+m[1])+(FOG[1]-(+m[1]))*t|0)+','+((+m[2])+(FOG[2]-(+m[2]))*t|0)+')';FOGC[k]=s;return s;}\n");
    sb_add(b, "function nrm(v){var l=Math.sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);if(l<1e-9)return null;return[v[0]/l,v[1]/l,v[2]/l];}\n");
    sb_add(b, "var LIGHT=nrm([-0.4,0.85,0.35]);\n");
    sb_add(b, "var VC=[0,0,0],VR=[1,0,0],VU=[0,1,0],VFW=[0,0,1],VW=0,VH=0,VHW=0,VHH=0,VF=0,BW=new Array(24);\n");
    sb_add(b, "var BXC=[[-1,-1,-1],[1,-1,-1],[1,1,-1],[-1,1,-1],[-1,-1,1],[1,-1,1],[1,1,1],[-1,1,1]];\n");
    sb_add(b, "var BXF=[[1,0,0,1,2,6,5],[-1,0,0,0,4,7,3],[0,1,0,3,7,6,2],[0,-1,0,0,1,5,4],[0,0,1,4,5,6,7],[0,0,-1,0,3,2,1]];\n");
    sb_add(b, "function addBoxLive(polys,x,y,z,sx,sy,sz,rot,col,colTop){var ca=1,sa=0;if(rot){var ra=rot*Math.PI/180;ca=Math.cos(ra);sa=Math.sin(ra);}var hx=sx/2,hy=sy/2,hz=sz/2,w=BW,k,k3;for(k=0;k<8;k++){var b=BXC[k],lx=b[0]*hx,lz=b[2]*hz;k3=k*3;w[k3]=lx*ca+lz*sa+x;w[k3+1]=b[1]*hy+y;w[k3+2]=-lx*sa+lz*ca+z;}var cam=VC;for(k=0;k<6;k++){var f=BXF[k],nx=f[0]*ca+f[2]*sa,ny=f[1],nz=-f[0]*sa+f[2]*ca,i0=f[3]*3;if(nx*(cam[0]-w[i0])+ny*(cam[1]-w[i0+1])+nz*(cam[2]-w[i0+2])<=0)continue;var i1=f[4]*3,i2=f[5]*3,i3=f[6]*3;var ax=w[i0],ay=w[i0+1],az=w[i0+2],bx=w[i1],by=w[i1+1],bz=w[i1+2],cx=w[i2],cy=w[i2+1],cz=w[i2+2],dx=w[i3],dy=w[i3+1],dz=w[i3+2];var lam=nx*LIGHT[0]+ny*LIGHT[1]+nz*LIGHT[2];if(lam<0)lam=0;var useCol=(k===2&&colTop)?colTop:col;var fx=(ax+bx+cx+dx)*0.25,fy=(ay+by+cy+dy)*0.25,fz=(az+bz+cz+dz)*0.25;var dep=(fx-cam[0])*VFW[0]+(fy-cam[1])*VFW[1]+(fz-cam[2])*VFW[2];polys.push({p:[ax,ay,az,bx,by,bz,cx,cy,cz,dx,dy,dz],f:shadeFace(useCol,lam),d:dep});}}\n");
    sb_add(b, "function addSphereLive(polys,x,y,z,r,col){var dx=x-VC[0],dy=y-VC[1],dz=z-VC[2];var cx=dx*VR[0]+dy*VR[1]+dz*VR[2],cy=dx*VU[0]+dy*VU[1]+dz*VU[2],cz=dx*VFW[0]+dy*VFW[1]+dz*VFW[2];if(cz<0.3)return;var px=VHW+cx/cz*VF,py=VHH-cy/cz*VF,rad=r*VF/cz;if(rad<0.4||px+rad<0||px-rad>VW||py+rad<0||py-rad>VH)return;var sc=SGC[col];if(!sc){var c=hexRGB(col);sc=[shade(c,1.32),shade(c,0.95),shade(c,0.56)];SGC[col]=sc;}polys.push({s:1,x:px,y:py,r:rad,d:cz,cl:sc[0],cm:sc[1],cd:sc[2]});}\n");
    sb_add(b, "function addModelLive(polys,name,x,y,z,size,rot,col){var m=MODELS[name];if(!m)return;var ca=Math.cos(rot*Math.PI/180),sa=Math.sin(rot*Math.PI/180),gv=m.v,gt=m.f,w=[],i;for(i=0;i<gv.length;i+=3){var lx=gv[i]*size,lz=gv[i+2]*size;w.push(lx*ca+lz*sa+x,gv[i+1]*size+y,-lx*sa+lz*ca+z);}for(i=0;i<gt.length;i+=3){var ia=gt[i]*3,ib=gt[i+1]*3,id=gt[i+2]*3;var ax=w[ia],ay=w[ia+1],az=w[ia+2],bx=w[ib],by=w[ib+1],bz=w[ib+2],dx=w[id],dy=w[id+1],dz=w[id+2];var ux=bx-ax,uy=by-ay,uz=bz-az,vx=dx-ax,vy=dy-ay,vz=dz-az;var nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx;var nl=Math.sqrt(nx*nx+ny*ny+nz*nz);if(nl<1e-9)continue;var lam=Math.abs((nx*LIGHT[0]+ny*LIGHT[1]+nz*LIGHT[2])/nl);var fx=(ax+bx+dx)/3,fy=(ay+by+dy)/3,fz=(az+bz+dz)/3;polys.push({p:[ax,ay,az,bx,by,bz,dx,dy,dz],f:shadeFace(col,lam),d:(fx-VC[0])*VFW[0]+(fy-VC[1])*VFW[1]+(fz-VC[2])*VFW[2]});}}\n");
    sb_add(b, "var SUNL=[0.4581,0.8144,0.3563];\n");
    sb_add(b, "function sunShade(col,lam){var f=0.62+0.48*lam;var c=hexRGB(col);return 'rgb('+Math.min(255,c[0]*f+0.5|0)+','+Math.min(255,c[1]*f+0.5|0)+','+Math.min(255,c[2]*f+0.5|0)+')';}\n");
    sb_add(b, "function addFaceLive(polys,o,n){var p=[],i,cx=0,cy=0,cz=0,ux,uy,uz,vx,vy,vz,nx,ny,nz,nl,lam;for(i=0;i<n*3;i++)p.push(o[i+1]);for(i=0;i<n*3;i+=3){cx+=p[i];cy+=p[i+1];cz+=p[i+2];}cx/=n;cy/=n;cz/=n;ux=p[3]-p[0];uy=p[4]-p[1];uz=p[5]-p[2];vx=p[6]-p[0];vy=p[7]-p[1];vz=p[8]-p[2];nx=uy*vz-uz*vy;ny=uz*vx-ux*vz;nz=ux*vy-uy*vx;nl=Math.sqrt(nx*nx+ny*ny+nz*nz);lam=nl<1e-9?0:Math.abs((nx*SUNL[0]+ny*SUNL[1]+nz*SUNL[2])/nl);polys.push({p:p,f:sunShade(o[n*3+1],lam),d:(cx-VC[0])*VFW[0]+(cy-VC[1])*VFW[1]+(cz-VC[2])*VFW[2]});}\n");
    sb_add(b, "function clipCam(cs){var cl=[],j;for(j=0;j<cs.length;j++){var A=cs[j],B=cs[(j+1)%cs.length];var inA=A[2]>=0.2,inB=B[2]>=0.2;if(inA)cl.push(A);if(inA!==inB){var t=(0.2-A[2])/(B[2]-A[2]);cl.push([A[0]+(B[0]-A[0])*t,A[1]+(B[1]-A[1])*t,0.2]);}}if(cl.length<3)return null;var pts=[],x0=1e9,x1=-1e9,y0=1e9,y1=-1e9;for(j=0;j<cl.length;j++){var c=cl[j],x=VHW+c[0]/c[2]*VF,y=VHH-c[1]/c[2]*VF;pts.push(x,y);if(x<x0)x0=x;if(x>x1)x1=x;if(y<y0)y0=y;if(y>y1)y1=y;}if(x1<0||x0>VW||y1<0||y0>VH)return null;return pts;}\n");
    sb_add(b, "function projPoly(p){var n=p.length/3,i,pts=[],behind=false,x0=1e9,x1=-1e9,y0=1e9,y1=-1e9;for(i=0;i<n;i++){var j=i*3,dx=p[j]-VC[0],dy=p[j+1]-VC[1],dz=p[j+2]-VC[2];var cx=dx*VR[0]+dy*VR[1]+dz*VR[2],cy=dx*VU[0]+dy*VU[1]+dz*VU[2],cz=dx*VFW[0]+dy*VFW[1]+dz*VFW[2];if(cz<0.2){behind=true;break;}var sx=VHW+cx/cz*VF,sy=VHH-cy/cz*VF;pts.push(sx,sy);if(sx<x0)x0=sx;if(sx>x1)x1=sx;if(sy<y0)y0=sy;if(sy>y1)y1=sy;}if(behind){var cs=[];for(i=0;i<n;i++){var k=i*3,dx2=p[k]-VC[0],dy2=p[k+1]-VC[1],dz2=p[k+2]-VC[2];cs.push([dx2*VR[0]+dy2*VR[1]+dz2*VR[2],dx2*VU[0]+dy2*VU[1]+dz2*VU[2],dx2*VFW[0]+dy2*VFW[1]+dz2*VFW[2]]);}return clipCam(cs);}if(x1<0||x0>VW||y1<0||y0>VH)return null;return pts;}\n");
    sb_add(b, "function projGround(x1,z1,x2,z2,gy){var ex=x2-x1,ez=z2-z1,dx1=x1-VC[0],dy1=gy-VC[1],dz1=z1-VC[2];var ax=dx1*VR[0]+dy1*VR[1]+dz1*VR[2],ay=dx1*VU[0]+dy1*VU[1]+dz1*VU[2],az=dx1*VFW[0]+dy1*VFW[1]+dz1*VFW[2];var szx=ez*VR[2],szy=ez*VU[2],szz=ez*VFW[2],sxx=ex*VR[0],sxy=ex*VU[0],sxz=ex*VFW[0];var bx=ax+szx,by=ay+szy,bz=az+szz,cx=bx+sxx,cy=by+sxy,cz=bz+sxz,dx=ax+sxx,dy=ay+sxy,dz=az+sxz;if(az<0.2||bz<0.2||cz<0.2||dz<0.2)return clipCam([[ax,ay,az],[bx,by,bz],[cx,cy,cz],[dx,dy,dz]]);var p0x=VHW+ax/az*VF,p0y=VHH-ay/az*VF,p1x=VHW+bx/bz*VF,p1y=VHH-by/bz*VF,p2x=VHW+cx/cz*VF,p2y=VHH-cy/cz*VF,p3x=VHW+dx/dz*VF,p3y=VHH-dy/dz*VF;var x0=p0x,x1s=p0x,y0=p0y,y1s=p0y;if(p1x<x0)x0=p1x;if(p1x>x1s)x1s=p1x;if(p2x<x0)x0=p2x;if(p2x>x1s)x1s=p2x;if(p3x<x0)x0=p3x;if(p3x>x1s)x1s=p3x;if(p1y<y0)y0=p1y;if(p1y>y1s)y1s=p1y;if(p2y<y0)y0=p2y;if(p2y>y1s)y1s=p2y;if(p3y<y0)y0=p3y;if(p3y>y1s)y1s=p3y;if(x1s<0||x0>VW||y1s<0||y0>VH)return null;return[p0x,p0y,p1x,p1y,p2x,p2y,p3x,p3y];}\n");
    sb_add(b, "function fillPoly(pts,f){ctx.fillStyle=f;ctx.beginPath();ctx.moveTo(pts[0],pts[1]);for(var j=2;j<pts.length;j+=2)ctx.lineTo(pts[j],pts[j+1]);ctx.closePath();ctx.fill();}\n");
    sb_add(b, "var CLOUDS=[[0.58,0.28,0.62,0.095,0.032],[-0.5,0.24,0.75,0.085,0.028],[-0.85,0.3,0.25,0.075,0.024],[-0.3,0.36,-0.8,0.09,0.03],[0.35,0.3,-0.75,0.085,0.028],[0.85,0.25,-0.3,0.075,0.024],[1.0,0.45,0.1,0.07,0.022],[0.1,0.5,0.9,0.1,0.032]];\n");
    sb_add(b, "function drawClouds(W,H,F,hy,fw,rt,up){ctx.save();ctx.beginPath();ctx.rect(0,0,W,Math.min(H,hy+1));ctx.clip();for(var i=0;i<CLOUDS.length;i++){var c=CLOUDS[i],v=nrm([c[0],c[1],c[2]]),z=v[0]*fw[0]+v[1]*fw[1]+v[2]*fw[2];if(z<0.08)continue;var sx=W/2+(v[0]*rt[0]+v[1]*rt[1]+v[2]*rt[2])/z*F,sy=H/2-(v[0]*up[0]+v[1]*up[1]+v[2]*up[2])/z*F,rx=c[3]*H,ry=c[4]*H;if(sx+rx*2<0||sx-rx*2>W||sy+ry*2<0||sy-ry*2>hy)continue;ctx.fillStyle='rgba(255,255,255,0.13)';ctx.beginPath();ctx.ellipse(sx,sy,rx,ry,0,0,Math.PI*2);ctx.fill();ctx.fillStyle='rgba(255,255,255,0.19)';ctx.beginPath();ctx.ellipse(sx+rx*0.34,sy-ry*0.32,rx*0.62,ry*0.82,0,0,Math.PI*2);ctx.fill();ctx.fillStyle='rgba(255,255,255,0.15)';ctx.beginPath();ctx.ellipse(sx-rx*0.46,sy+ry*0.08,rx*0.5,ry*0.65,0,0,Math.PI*2);ctx.fill();}ctx.restore();}\n");
    sb_add(b, "function drawBall(it){var g=ctx.createRadialGradient(it.x-it.r*0.32,it.y-it.r*0.36,it.r*0.08,it.x,it.y,it.r);g.addColorStop(0,it.cl);g.addColorStop(0.55,it.cm);g.addColorStop(1,it.cd);ctx.fillStyle=g;ctx.beginPath();ctx.arc(it.x,it.y,it.r,0,Math.PI*2);ctx.fill();}\n");
    sb_add(b, "function render3d(ops){var W=cv.width,H=cv.height,bgc=BG,polys=[],grounds=[],i,o,cam=VC;cam[0]=0;cam[1]=4;cam[2]=12;cam[3]=0;cam[4]=1;cam[5]=0;for(i=0;i<ops.length;i++){o=ops[i];if(o[0]==='camera'){for(var k=0;k<6;k++)cam[k]=o[k+1];}else if(o[0]==='clear'){bgc=o[1]||BG;}}VW=W;VH=H;VHW=W/2;VHH=H/2;VF=H*0.866;var F=VF,fw=nrm([cam[3]-cam[0],cam[4]-cam[1],cam[5]-cam[2]])||[0,0,1];var rt=nrm([-fw[2],0,fw[0]])||[1,0,0];var up=[rt[1]*fw[2]-rt[2]*fw[1],rt[2]*fw[0]-rt[0]*fw[2],rt[0]*fw[1]-rt[1]*fw[0]];VR=rt;VU=up;VFW=fw;var bcg=hexRGB(bgc);var topc=SKYTOP?hexRGB(SKYTOP):[bcg[0]*0.4|0,bcg[1]*0.55|0,bcg[2]*0.95|0];var hzc=SKYHOR?hexRGB(SKYHOR):[Math.min(255,bcg[0]*1.22+42)|0,Math.min(255,bcg[1]*1.12+28)|0,Math.min(255,bcg[2]*1.05+12)|0];FOG=[hzc[0],hzc[1],hzc[2]];var hfw=nrm([fw[0],0,fw[2]])||[0,0,1],hdz=hfw[0]*fw[0]+hfw[2]*fw[2],hdy=hfw[0]*up[0]+hfw[1]*up[1]+hfw[2]*up[2],hy=hdz>0.05?H/2-hdy/hdz*F:H*0.5;if(hy<H*0.1)hy=H*0.1;if(hy>H*0.98)hy=H*0.98;var hzcs='rgb('+hzc[0]+','+hzc[1]+','+hzc[2]+')';ctx.fillStyle=hzcs;ctx.fillRect(0,0,W,H);var grd=ctx.createLinearGradient(0,0,0,hy);grd.addColorStop(0,'rgb('+topc[0]+','+topc[1]+','+topc[2]+')');grd.addColorStop(0.58,'rgb('+((SKYTOP?((topc[0]+hzc[0])>>1):bcg[0]))+','+((SKYTOP?((topc[1]+hzc[1])>>1):bcg[1]))+','+((SKYTOP?((topc[2]+hzc[2])>>1):bcg[2]))+')');grd.addColorStop(1,hzcs);ctx.fillStyle=grd;ctx.fillRect(0,0,W,hy+1);drawClouds(W,H,F,hy,fw,rt,up);var SD=nrm([0.35,0.5,0.72]),sx2=SD[0]*rt[0]+SD[1]*rt[1]+SD[2]*rt[2],sy2=SD[0]*up[0]+SD[1]*up[1]+SD[2]*up[2],sz2=SD[0]*fw[0]+SD[1]*fw[1]+SD[2]*fw[2];if(sz2>0.05){var spx=W/2+sx2/sz2*F,spy=H/2-sy2/sz2*F,sr=H*0.42;var sg=ctx.createRadialGradient(spx,spy,0,spx,spy,sr);sg.addColorStop(0,'rgba(255,250,225,0.95)');sg.addColorStop(0.16,'rgba(255,245,205,0.7)');sg.addColorStop(0.45,'rgba(255,236,190,0.2)');sg.addColorStop(1,'rgba(255,236,190,0)');ctx.fillStyle=sg;ctx.beginPath();ctx.arc(spx,spy,sr,0,Math.PI*2);ctx.fill();ctx.fillStyle='#fffbe8';ctx.beginPath();ctx.arc(spx,spy,Math.max(6,H*0.028),0,Math.PI*2);ctx.fill();}\n");
    sb_add(b, "for(i=0;i<ops.length;i++){o=ops[i];var t=o[0];if(t==='ground')grounds.push(o);else if(t==='rbox')addBoxLive(polys,o[1],o[2],o[3],o[4],o[5],o[6],o[7],o[8]);else if(t==='box')addBoxLive(polys,o[1],o[2],o[3],o[4],o[5],o[6],0,o[8]||o[7]);else if(t==='block')addBoxLive(polys,o[1],o[2],o[3],o[4],o[5],o[6],0,o[8],o[7]);else if(t==='sphere')addSphereLive(polys,o[1],o[2],o[3],o[4],o[5]);else if(t==='model')addModelLive(polys,o[7],o[1],o[2],o[3],o[4],o[5],o[6]);else if(t==='tri')addFaceLive(polys,o,3);else if(t==='quad')addFaceLive(polys,o,4);}for(i=0;i<SCENE.length;i++){o=SCENE[i];if(o[0]==='cube')addBoxLive(polys,o[1],o[2],o[3],o[4],o[5],o[6],o[7],o[8]);else if(o[0]==='sphere')addSphereLive(polys,o[1],o[2],o[3],o[4],o[5]);else if(o[0]==='model')addModelLive(polys,o[7],o[1],o[2],o[3],o[4],o[5],o[6]);}\n");
    sb_add(b, "grounds.sort(function(a,b){return a[5]-b[5];});for(i=0;i<grounds.length;i++){var g=grounds[i],gp=projGround(g[1],g[2],g[3],g[4],g[5]);if(gp)fillPoly(gp,g[6]);}\n");
    sb_add(b, "var out=[];for(i=0;i<polys.length;i++){var po=polys[i];if(po.s){out.push({s:1,x:po.x,y:po.y,r:po.r,d:po.d,cl:fogc(po.cl,po.d),cm:fogc(po.cm,po.d),cd:fogc(po.cd,po.d)});continue;}var pts=projPoly(po.p);if(!pts)continue;out.push({pts:pts,f:fogc(po.f,po.d),d:po.d});}out.sort(function(a,b){return b.d-a.d;});for(i=0;i<out.length;i++){var it=out[i];if(it.s)drawBall(it);else fillPoly(it.pts,it.f);}}\n");
    sb_add(b, "function drawHud(ops){for(var i=0;i<ops.length;i++){var op=ops[i],k=op[0];if(k==='rect'){ctx.fillStyle=op[5];ctx.fillRect(op[1],op[2],op[3],op[4]);}else if(k==='circle'){ctx.fillStyle=op[4];ctx.beginPath();ctx.arc(op[1],op[2],Math.max(0,op[3]),0,Math.PI*2);ctx.fill();}else if(k==='line'){ctx.strokeStyle=op[5];ctx.lineWidth=2;ctx.beginPath();ctx.moveTo(op[1],op[2]);ctx.lineTo(op[3],op[4]);ctx.stroke();}else if(k==='label'){ctx.fillStyle=op[5];ctx.font=(op[4]||20)+'px system-ui,Arial';ctx.fillText(op[3],op[1],op[2]);}else if(k==='mono'){ctx.fillStyle=op[5];ctx.font=(op[4]||18)+'px Consolas,\"Courier New\",monospace';ctx.fillText(op[3],op[1],op[2]);}else if(k==='roundrect'){ctx.fillStyle=op[6];ctx.beginPath();var rr=Math.min(op[5],op[3]/2,op[4]/2);ctx.moveTo(op[1]+rr,op[2]);ctx.arcTo(op[1]+op[3],op[2],op[1]+op[3],op[2]+op[4],rr);ctx.arcTo(op[1]+op[3],op[2]+op[4],op[1],op[2]+op[4],rr);ctx.arcTo(op[1],op[2]+op[4],op[1],op[2],rr);ctx.arcTo(op[1],op[2],op[1]+op[3],op[2],rr);ctx.closePath();ctx.fill();}else if(k==='pic'){var im=imgs[op[5]];if(im&&im.complete&&im.naturalWidth){ctx.drawImage(im,op[1],op[2],op[3],op[4]);}}}}\n");
    sb_add(b, "function draw(){render3d(OPS);drawHud(OPS);}\n");
}

static void add_live_js(SB *b, int is3d, const char *bg) {
    char **gvars = 0; int ng = 0, i;
    const char *defc = color_norm(g_color ? g_color : "#e8edf4");
    JSE j;
    j.b = b; j.in_cmd = 0; j.tmp = 0;
    js_collect_vars(g_prog, &gvars, &ng, 0);
    sb_add(b, "(function(){\n'use strict';\n");
    sb_add(b, "var cv=document.getElementById('game'),ctx=cv.getContext('2d'),imgs={},OPS=[];\n");
    if (g_fullapp) {
        sb_add(b, "function fitCanvas(){try{var cw=Math.max(320,Math.round(cv.clientWidth||window.innerWidth||960)),ch=Math.max(240,Math.round(cv.clientHeight||window.innerHeight||640));if(cv.width!==cw)cv.width=cw;if(cv.height!==ch)cv.height=ch;}catch(e){}}\n");
        sb_add(b, "fitCanvas();window.addEventListener('resize',function(){fitCanvas();});\n");
    }
    sb_add(b, "var BG=\""); js_esc(b, bg); sb_add(b, "\",SKYTOP=\""); js_esc(b, g_skytop ? g_skytop : ""); sb_add(b, "\",SKYHOR=\""); js_esc(b, g_skyhor ? g_skyhor : ""); sb_add(b, "\",DEFC=\""); js_esc(b, defc); sb_add(b, "\",FPS="); sb_num(b, (double)g_fps); sb_add(b, ";\n");
    sb_add(b, "var COL={red:'#e5484d',green:'#30a46c',blue:'#3b82f6',white:'#ffffff',black:'#000000',yellow:'#f5d90a',orange:'#f76b15',purple:'#8e4ec6',pink:'#e93d82',gray:'#8b8d98',grey:'#8b8d98',cyan:'#00b8d9',brown:'#8b5e34',lime:'#84cc16',navy:'#1e3a8a',gold:'#ffc83d',skyblue:'#56b6f7',teal:'#0d9488',violet:'#a855f7',silver:'#c0c4cc',maroon:'#7f1d1d',olive:'#6b7a1e',aqua:'#22d3ee',magenta:'#d946ef',dark:'#0e1116',light:'#f4f6fb'};\n");
    sb_add(b, "function C(c){if(c===undefined||c===null||c==='')return DEFC;c=String(c);if(c.charAt(0)==='#')return c;return COL[c.toLowerCase()]||c;}\n");
    sb_add(b, "function S(x){if(typeof x==='number'){if(!isFinite(x))return 'nan';return String(Math.round(x*1e6)/1e6);}if(typeof x==='boolean')return x?'true':'false';if(Array.isArray(x))return '['+x.map(S).join(', ')+']';if(x===null||x===undefined)return 'nothing';return String(x);}\n");
    sb_add(b, "function T(x){return Array.isArray(x)?x.length>0:!!x;}\n");
    sb_add(b, "function add(a,b){if(typeof a==='string'||typeof b==='string')return S(a)+S(b);if(Array.isArray(a)&&Array.isArray(b))return a.concat(b);return a+b;}\n");
    sb_add(b, "function eq(a,b){if(Array.isArray(a)||Array.isArray(b)){if(!Array.isArray(a)||!Array.isArray(b)||a.length!==b.length)return false;for(var i=0;i<a.length;i++)if(!eq(a[i],b[i]))return false;return true;}if(typeof a==='string'||typeof b==='string')return typeof a==='string'&&typeof b==='string'&&a===b;if(a===null||a===undefined||b===null||b===undefined)return (a===null||a===undefined)&&(b===null||b===undefined);return Number(a)===Number(b);}\n");
    sb_add(b, "function rmod(a,b){return Math.trunc(a)%Math.trunc(b);}\n");
    sb_add(b, "function idx(a,i){i=Math.trunc(i);if(typeof a==='string')return a.charAt(i-1);return a?a[i-1]:undefined;}\n");
    sb_add(b, "function B_idx(a,i){return idx(a,i);}\n");
    sb_add(b, "var KEY={},PRESS={},MX=cv.width/2,MY=cv.height/2,MD=false,CLICK=false,RC=false,RCLICK=false,WH=0,MDX=0,MDY=0,LOCKW=false,last=0,acc=0,stopped=false;\n");
    sb_add(b, "function KN(k){k=String(k).toLowerCase();if(k===' '||k==='space'||k==='spacebar')return 'space';if(k==='arrowleft'||k==='leftarrow')return 'left';if(k==='arrowright'||k==='rightarrow')return 'right';if(k==='arrowup'||k==='uparrow')return 'up';if(k==='arrowdown'||k==='downarrow')return 'down';if(k==='esc')return 'escape';if(k==='return')return 'enter';if(k==='ctrl')return 'control';return k;}\n");
    sb_add(b, "function EK(e){var k=e.key;if(!k||k==='Unidentified'){k=e.code||'';if(k.indexOf('Key')===0)k=k.slice(3);else if(k.indexOf('Digit')===0)k=k.slice(5);}return KN(k);}\n");
    sb_add(b, "var KF=null;function ensureKeyFocus(){try{if(!KF){KF=document.createElement('textarea');KF.setAttribute('autocapitalize','off');KF.setAttribute('autocorrect','off');KF.setAttribute('autocomplete','off');KF.setAttribute('spellcheck','false');KF.setAttribute('aria-hidden','true');KF.style.cssText='position:fixed;left:0;top:0;width:2px;height:2px;opacity:0;border:0;padding:0;margin:0;resize:none;overflow:hidden;z-index:-1';KF.addEventListener('input',function(){KF.value='';});document.body.appendChild(KF);}KF.focus({preventScroll:true});}catch(e){try{if(KF)KF.focus();}catch(_){}}}\n");
    sb_add(b, "function onKey(e){var k=EK(e);if(!KEY[k])PRESS[k]=true;KEY[k]=true;if(k==='space'||k==='tab'||k==='backspace'||k==='left'||k==='right'||k==='up'||k==='down'||((e.ctrlKey||e.metaKey)&&k==='u'))e.preventDefault();}\n");
    sb_add(b, "window.addEventListener('keydown',onKey);document.addEventListener('keydown',onKey);\n");
    sb_add(b, "window.addEventListener('keyup',function(e){KEY[EK(e)]=false;});\n");
    sb_add(b, "window.addEventListener('blur',function(){KEY={};MD=false;RC=false;});\n");
    sb_add(b, "document.addEventListener('visibilitychange',function(){KEY={};MD=false;RC=false;});\n");
    sb_add(b, "window.addEventListener('error',function(ev){try{var d=document.getElementById('rserr');if(!d){d=document.createElement('div');d.id='rserr';d.style.cssText='position:fixed;left:8px;bottom:8px;z-index:9999;max-width:90vw;background:#3a0d12;color:#ffd7d7;font:12px monospace;padding:8px 12px;border-radius:8px;white-space:pre-wrap';document.body.appendChild(d);}d.textContent='RealScript error: '+(ev.message||'unknown');}catch(_){}});\n");
    sb_add(b, "function setm(e){var r=cv.getBoundingClientRect();MX=(e.clientX-r.left)*cv.width/(r.width||1);MY=(e.clientY-r.top)*cv.height/(r.height||1);}\n");
    sb_add(b, "cv.style.touchAction='none';cv.style.outline='none';\n");
    sb_add(b, "cv.addEventListener('contextmenu',function(e){if(e.preventDefault)e.preventDefault();});cv.addEventListener('pointerdown',function(e){setm(e);if(e.button===2){RC=true;RCLICK=true;}else{MD=true;CLICK=true;}if(e.preventDefault)e.preventDefault();ensureKeyFocus();if(LOCKW&&document.pointerLockElement!==cv){try{var pr=cv.requestPointerLock&&cv.requestPointerLock();if(pr&&pr.catch)pr.catch(function(){});}catch(_){}}});\n");
    sb_add(b, "window.addEventListener('mousemove',function(e){if(document.pointerLockElement===cv||MD){MDX+=e.movementX||0;MDY+=e.movementY||0;}});\n");
    sb_add(b, "window.addEventListener('pointermove',function(e){setm(e);});\n");
    sb_add(b, "window.addEventListener('pointerup',function(){MD=false;RC=false;});\n");
    sb_add(b, "window.addEventListener('pointercancel',function(){MD=false;RC=false;});\n");
    sb_add(b, "var TP={id:-1,x:0,y:0};cv.addEventListener('pointerdown',function(e){if(e.pointerType==='mouse')return;TP.id=e.pointerId;TP.x=e.clientX;TP.y=e.clientY;});\n");
    sb_add(b, "window.addEventListener('pointermove',function(e){if(e.pointerType==='mouse'||e.pointerId!==TP.id)return;var r=cv.getBoundingClientRect(),s=cv.width/(r.width||1);MDX+=(e.clientX-TP.x)*s;MDY+=(e.clientY-TP.y)*s;TP.x=e.clientX;TP.y=e.clientY;});\n");
    sb_add(b, "window.addEventListener('pointerup',function(e){if(e.pointerId===TP.id)TP.id=-1;});window.addEventListener('pointercancel',function(e){if(e.pointerId===TP.id)TP.id=-1;});\n");
    sb_add(b, "window.addEventListener('wheel',function(e){WH+=(e.deltaY||0);},{passive:true});\n");
    sb_add(b, "var IMGS={};\n");
    for (i = 0; i < g_nitems; i++) if (g_items[i].kind == 1) {
        sb_add(b, "IMGS["); sb_num(b, g_items[i].num); sb_add(b, "]=\""); js_esc(b, g_items[i].s); sb_add(b, "\";\n");
    }
    sb_add(b, "Object.keys(IMGS).forEach(function(k){var im=new Image();im.src=IMGS[k];imgs[IMGS[k]]=im;});\n");
    sb_add(b, "function B_key(k){return !!KEY[KN(k)];}\n");
    sb_add(b, "function B_keypressed(k){return !!PRESS[KN(k)];}\n");
    sb_add(b, "function B_mousex(){return MX;}\n");
    sb_add(b, "function B_mousey(){return MY;}\n");
    sb_add(b, "function B_mousedown(){return MD;}\n");
    sb_add(b, "function B_clicked(){return CLICK;}\n");
    sb_add(b, "function B_rightclicked(){return RCLICK;}\n");
    sb_add(b, "function B_rightdown(){return RC;}\n");
    sb_add(b, "function B_wheel(){return WH;}\n");
    sb_add(b, "function B_screenwidth(){return cv.width;}\n");
    sb_add(b, "function B_screenheight(){return cv.height;}\n");
    sb_add(b, "function B_lockmouse(){LOCKW=true;return null;}\n");
    sb_add(b, "function B_unlockmouse(){LOCKW=false;try{if(document.exitPointerLock)document.exitPointerLock();}catch(e){}return null;}\n");
    sb_add(b, "function B_locked(){return document.pointerLockElement===cv||(typeof MOBON!=='undefined'&&MOBON&&LOCKW&&!document.pointerLockElement);}\n");
    sb_add(b, "function B_movedx(){return MDX;}\n");
    sb_add(b, "function B_movedy(){return MDY;}\n");
    sb_add(b, "function B_mobile(){return /Android/i.test(navigator.userAgent)||!!window.RealScriptAndroid;}\n");
    if (g_mobctl) {
        sb_add(b, "var MOBON=(/Android/i.test(navigator.userAgent)||!!window.RealScriptAndroid);\n");
        sb_add(b, "var MOB=null,MOBJS=[],MOBJ={id:-1,l:0,r:0,u:0,d:0};\n");
        sb_add(b, "function mobKey(k,on){if(on){if(!KEY[k])PRESS[k]=true;KEY[k]=true;}else KEY[k]=false;}\n");
        sb_add(b, "function mobDir(k,on){if(k==='left'){mobKey('left',on);mobKey('a',on);}else if(k==='right'){mobKey('right',on);mobKey('d',on);}else if(k==='up'){mobKey('up',on);mobKey('w',on);}else{mobKey('down',on);mobKey('s',on);}}\n");
        sb_add(b, "function mobSet(k,on){if(on){if(!MOBJ[k]){MOBJ[k]=1;mobDir(k,true);}}else if(MOBJ[k]){MOBJ[k]=0;mobDir(k,false);}}\n");
        sb_add(b, "function mobLayout(){if(!MOB)return;var r=cv.getBoundingClientRect(),sx=r.width/(cv.width||1),sy=r.height/(cv.height||1),s=Math.min(sx,sy);MOB.style.left=r.left+'px';MOB.style.top=r.top+'px';MOB.style.width=r.width+'px';MOB.style.height=r.height+'px';for(var i=0;i<MOBJS.length;i++){var b=MOBJS[i],e=b.el,d=b.r*2*s;e.style.left=(b.x*sx)+'px';e.style.top=(b.y*sy)+'px';e.style.width=d+'px';e.style.height=d+'px';e.style.fontSize=Math.max(10,Math.round(d*0.30))+'px';if(b.thumb){b.thumb.style.width=(d*0.42)+'px';b.thumb.style.height=(d*0.42)+'px';}}}\n");
        sb_add(b, "function mobJoy(e,el,th){var r=el.getBoundingClientRect(),dx=(e.clientX-r.left-r.width/2)/(r.width/2||1),dy=(e.clientY-r.top-r.height/2)/(r.height/2||1);var l=Math.sqrt(dx*dx+dy*dy);if(l>1){dx/=l;dy/=l;}var dz=0.33;mobSet('left',dx<-dz);mobSet('right',dx>dz);mobSet('up',dy<-dz);mobSet('down',dy>dz);if(th)th.style.transform='translate(-50%,-50%) translate('+(dx*r.width*0.26)+'px,'+(dy*r.width*0.26)+'px)';}\n");
        sb_add(b, "function mobAct(a){a=String(a||'').toLowerCase();if(a==='jump')return 'space';if(a==='shoot'||a==='fire'||a==='leftmouse'||a==='mouse'||a==='lmb')return 'leftmouse';if(a==='rightmouse'||a==='aim'||a==='rmb')return 'rightmouse';return KN(a);}\n");
        sb_add(b, "function mobPress(b,on){var e=b.el;if(b.act==='leftmouse'){if(on){MD=true;CLICK=true;}else MD=false;}else if(b.act==='rightmouse'){if(on){RC=true;RCLICK=true;}else RC=false;}else mobKey(b.act,on);e.style.background=on?'rgba(255,255,255,0.42)':'rgba(255,255,255,0.16)';}\n");
        sb_add(b, "function mobAdd(label,x,y,r,act,joy){if(!MOBON||!MOB)return null;x=+x||0;y=+y||0;r=+r||0;if(r<8)r=8;if(!joy){for(var i=0;i<MOBJS.length;i++)if(MOBJS[i].x===x&&MOBJS[i].y===y&&MOBJS[i].label===label)return null;}var el=document.createElement('div');el.id=joy?'rsjoy':('rsmob'+MOBJS.length);el.style.cssText='position:absolute;transform:translate(-50%,-50%);border-radius:50%;background:rgba(255,255,255,0.16);border:2px solid rgba(255,255,255,0.42);color:#fff;font-family:system-ui,Arial,sans-serif;font-weight:700;display:flex;align-items:center;justify-content:center;text-align:center;pointer-events:auto;touch-action:none;user-select:none;-webkit-user-select:none;box-sizing:border-box;overflow:hidden;text-shadow:0 1px 2px rgba(0,0,0,0.55);';var thumb=null,b={el:el,x:x,y:y,r:r,label:String(label||''),act:act,thumb:null};if(joy){b.act='';el.style.background='rgba(255,255,255,0.08)';thumb=document.createElement('div');thumb.style.cssText='position:absolute;left:50%;top:50%;transform:translate(-50%,-50%);border-radius:50%;background:rgba(255,255,255,0.38);border:2px solid rgba(255,255,255,0.6);pointer-events:none;box-sizing:border-box;';el.appendChild(thumb);b.thumb=thumb;el.addEventListener('pointerdown',function(e){e.preventDefault();e.stopPropagation();try{el.setPointerCapture(e.pointerId);}catch(_){} MOBJ.id=e.pointerId;mobJoy(e,el,thumb);});el.addEventListener('pointermove',function(e){if(MOBJ.id!==e.pointerId)return;e.preventDefault();e.stopPropagation();mobJoy(e,el,thumb);});var upj=function(e){if(MOBJ.id!==e.pointerId)return;MOBJ.id=-1;mobSet('left',false);mobSet('right',false);mobSet('up',false);mobSet('down',false);if(thumb)thumb.style.transform='translate(-50%,-50%)';};el.addEventListener('pointerup',upj);el.addEventListener('pointercancel',upj);}else{el.textContent=b.label;el.addEventListener('pointerdown',function(e){e.preventDefault();e.stopPropagation();try{el.setPointerCapture(e.pointerId);}catch(_){} mobPress(b,true);});el.addEventListener('pointerup',function(e){e.preventDefault();e.stopPropagation();mobPress(b,false);});el.addEventListener('pointercancel',function(){mobPress(b,false);});}MOB.appendChild(el);MOBJS.push(b);mobLayout();return b;}\n");
        sb_add(b, "function mobInit(){if(!MOBON)return;MOB=document.createElement('div');MOB.id='rsmob';MOB.style.cssText='position:fixed;z-index:60;pointer-events:none;overflow:hidden;touch-action:none;';document.body.appendChild(MOB);var md=Math.min(cv.width,cv.height),jr=Math.max(34,Math.min(92,md*0.17)),br=Math.max(24,Math.min(54,md*0.085));mobAdd('',jr*1.65,cv.height-jr*1.65,jr,'',1);mobAdd('JUMP',cv.width-br*4.25,cv.height-br*1.6,br,'space');mobAdd('SHOOT',cv.width-br*1.65,cv.height-br*1.65,br,'leftmouse');mobLayout();window.addEventListener('resize',mobLayout);window.addEventListener('orientationchange',mobLayout);window.addEventListener('scroll',mobLayout,true);setTimeout(mobLayout,80);}\n");
        sb_add(b, "function B_mobilebutton(l,x,y,r,a){try{if(typeof MOBON!=='undefined'&&MOBON)mobAdd(S(l),x,y,r,mobAct(a));}catch(e){}return null;}\n");
        sb_add(b, "mobInit();\n");
    } else {
        sb_add(b, "function B_mobilebutton(l,x,y,r,a){return null;}\n");
    }
    sb_add(b, "var FILETXT='',FILENAME='',FILEDONE=false,PASTED='';\n");
    sb_add(b, "function B_savefile(name,text){try{var b=new Blob([S(text)],{type:'text/plain;charset=utf-8'});var a=document.createElement('a');a.href=URL.createObjectURL(b);a.download=S(name)||'file.txt';a.style.display='none';document.body.appendChild(a);a.click();setTimeout(function(){try{URL.revokeObjectURL(a.href);}catch(_){}if(a.parentNode)a.parentNode.removeChild(a);},800);return true;}catch(e){return false;}}\n");
    sb_add(b, "function B_asktext(msg,def){try{var r=window.prompt(S(msg),def===undefined?'':S(def));return r===null?'':String(r);}catch(e){return '';}}\n");
    sb_add(b, "function B_openfile(){try{var inp=document.getElementById('rsfile');if(!inp){inp=document.createElement('input');inp.type='file';inp.id='rsfile';inp.style.display='none';inp.accept='.rs,.rsp,.txt,.md,.html,.js,.json,.csv,text/*';inp.addEventListener('change',function(){var f=inp.files&&inp.files[0];if(!f)return;var rd=new FileReader();rd.onload=function(){FILETXT=String(rd.result||'');FILENAME=f.name;FILEDONE=true;inp.value='';};rd.readAsText(f);});document.body.appendChild(inp);}inp.value='';inp.click();return true;}catch(e){return false;}}\n");
    sb_add(b, "function B_filedone(){if(FILEDONE){FILEDONE=false;return true;}return false;}\n");
    sb_add(b, "function B_filetext(){return FILETXT;}\n");
    sb_add(b, "function B_filename(){return FILENAME;}\n");
    sb_add(b, "function B_clipcopy(t){try{var s=S(t);if(navigator.clipboard&&navigator.clipboard.writeText){navigator.clipboard.writeText(s).catch(function(){});return true;}var ta=document.createElement('textarea');ta.value=s;ta.style.position='fixed';ta.style.left='-9999px';document.body.appendChild(ta);ta.select();var ok=document.execCommand('copy');if(ta.parentNode)ta.parentNode.removeChild(ta);return !!ok;}catch(e){return false;}}\n");
    sb_add(b, "function B_pasted(){if(PASTED){var s=PASTED;PASTED='';return s;}return '';}\n");
    sb_add(b, "var SNDS=[];function B_playsound(src){try{var a=new Audio(S(src));SNDS.push(a);if(SNDS.length>16)SNDS.shift();var pr=a.play();if(pr&&pr.catch)pr.catch(function(){});return true;}catch(e){return false;}}\n");
    sb_add(b, "function B_stopsound(){try{for(var i=0;i<SNDS.length;i++){try{SNDS[i].pause();SNDS[i].currentTime=0;}catch(_){}}SNDS=[];}catch(e){}return true;}\n");
    sb_add(b, "function B_webview(u,x,y,w,h){try{u=S(u);x=+x||0;y=+y||0;if(w===undefined)w=cv.width;if(h===undefined)h=cv.height;w=+w;h=+h;var f=document.getElementById('rsweb');if(!f){f=document.createElement('iframe');f.id='rsweb';f.style.cssText='position:fixed;border:2px solid #5aa9e6;border-radius:8px;background:#fff;z-index:80;box-shadow:0 8px 30px rgba(0,0,0,.45)';document.body.appendChild(f);}var r=cv.getBoundingClientRect(),sx=r.width/(cv.width||1),sy=r.height/(cv.height||1);f.style.left=(r.left+x*sx)+'px';f.style.top=(r.top+y*sy)+'px';f.style.width=(w*sx)+'px';f.style.height=(h*sy)+'px';f.src=u;f.style.display='block';return true;}catch(e){return false;}}\n");
    sb_add(b, "function B_webviewclose(){try{var f=document.getElementById('rsweb');if(f)f.style.display='none';return true;}catch(e){return false;}}\n");
    sb_add(b, "document.addEventListener('paste',function(e){try{var t=(e.clipboardData||window.clipboardData).getData('text');if(t)PASTED=PASTED+t;}catch(_){}});\n");
    sb_add(b, "setTimeout(function(){try{ensureKeyFocus();}catch(e){}},60);\n");
    sb_add(b, "function B_random(a,b){a=+a;b=+b;if(b<a){var t=a;a=b;b=t;}return Math.floor(a+Math.random()*(b-a+1));}\n");
    sb_add(b, "function B_ask(){return '';}\n");
    sb_add(b, "function B_length(x){if(typeof x==='string'||Array.isArray(x))return x.length;return 0;}\n");
    sb_add(b, "function B_upper(x){return S(x).toUpperCase();}\n");
    sb_add(b, "function B_lower(x){return S(x).toLowerCase();}\n");
    sb_add(b, "function B_join(l,sep){if(sep===undefined)sep='';return (Array.isArray(l)?l:[]).map(S).join(S(sep));}\n");
    sb_add(b, "function B_split(s,sep){s=S(s);sep=S(sep);return sep===''?s.split(''):s.split(sep);}\n");
    sb_add(b, "function B_put(l,x){return (Array.isArray(l)?l.slice():[]).concat([x]);}\n");
    sb_add(b, "function B_contains(a,b){if(Array.isArray(a))return a.some(function(v){return eq(v,b);});if(typeof a==='string')return a.indexOf(S(b))>=0;return false;}\n");
    sb_add(b, "function B_number(s){var v=parseFloat(S(s));return isNaN(v)?0:v;}\n");
    sb_add(b, "function B_str(x){return S(x);}\n");
    sb_add(b, "function B_now(){return Math.floor(Date.now()/1000);}\n");
    sb_add(b, "function B_sin(x){return Math.sin(+x);}\n");
    sb_add(b, "function B_cos(x){return Math.cos(+x);}\n");
    sb_add(b, "function B_abs(x){return Math.abs(+x);}\n");
    sb_add(b, "function B_round(x){return x>=0?Math.floor(x+0.5):-Math.floor(-x+0.5);}\n");
    sb_add(b, "function B_floor(x){return Math.floor(+x);}\n");
    sb_add(b, "function B_ceil(x){return Math.ceil(+x);}\n");
    sb_add(b, "function B_sqrt(x){return Math.sqrt(+x);}\n");
    sb_add(b, "function B_min(a,b){return a<b?a:b;}\n");
    sb_add(b, "function B_max(a,b){return a>b?a:b;}\n");
    sb_add(b, "function B_clamp(v,a,b2){v=+v;a=+a;b2=+b2;return v<a?a:v>b2?b2:v;}\n");
    sb_add(b, "function B_lerp(a,b2,t){a=+a;b2=+b2;t=+t;return a+(b2-a)*t;}\n");
    sb_add(b, "function B_dist(a,b2,c,d,e,f){var x=+a-+d,y=+b2-+e,z=+c-+f;return Math.sqrt(x*x+y*y+z*z);}\n");
    sb_add(b, "function H4(x,y,z,s){var h=Math.imul(Math.floor(x)>>>0,374761393);h=(h+Math.imul(Math.floor(y)>>>0,668265263))>>>0;h=(h+Math.imul(Math.floor(z)>>>0,3266489917))>>>0;h=(h+Math.imul(Math.floor(s)>>>0,2246822519))>>>0;h^=h>>>13;h=Math.imul(h,1274126177)>>>0;h^=h>>>16;return (h>>>0)/4294967296;}\n");
    sb_add(b, "function SM(t){return t*t*(3-2*t);}\n");
    sb_add(b, "function B_hash(x,y,s){return H4(x,y,0,s);}\n");
    sb_add(b, "function B_noise2(x,z,s){x=+x;z=+z;var ix=Math.floor(x),iz=Math.floor(z),fx=x-ix,fz=z-iz,u=SM(fx),v=SM(fz);var a=H4(ix,iz,0,s),b2=H4(ix+1,iz,0,s),c=H4(ix,iz+1,0,s),d=H4(ix+1,iz+1,0,s);return ((a+(b2-a)*u)*(1-v)+(c+(d-c)*u)*v)*2-1;}\n");
    sb_add(b, "function B_noise3(x,y,z,s){x=+x;y=+y;z=+z;var ix=Math.floor(x),iy=Math.floor(y),iz=Math.floor(z),fx=x-ix,fy=y-iy,fz=z-iz,u=SM(fx),v=SM(fy),w=SM(fz);function C3(a,b2,c){return H4(ix+a,iy+b2,iz+c,s);}var x00=C3(0,0,0)+(C3(1,0,0)-C3(0,0,0))*u,x10=C3(0,1,0)+(C3(1,1,0)-C3(0,1,0))*u,x01=C3(0,0,1)+(C3(1,0,1)-C3(0,0,1))*u,x11=C3(0,1,1)+(C3(1,1,1)-C3(0,1,1))*u;var y0=x00+(x10-x00)*v,y1=x01+(x11-x01)*v;return (y0+(y1-y0)*w)*2-1;}\n");
    sb_add(b, "function B_rect(x,y,w,h,c){OPS.push(['rect',+x,+y,+w,+h,C(c)]);return null;}\n");
    sb_add(b, "function B_roundrect(x,y,w,h,r,c){OPS.push(['roundrect',+x,+y,+w,+h,+r,C(c)]);return null;}\n");
    sb_add(b, "function B_mono(x,y,t,s,c){if(s===undefined)s=18;if(c===undefined)c='#ffffff';OPS.push(['mono',+x,+y,S(t),+s,C(c)]);return null;}\n");
    sb_add(b, "function B_monowidth(s){ctx.save();ctx.font=(+s||18)+'px Consolas,\"Courier New\",monospace';var w=ctx.measureText('M').width;ctx.restore();return w;}\n");
    sb_add(b, "function B_circle(x,y,r,c){OPS.push(['circle',+x,+y,+r,C(c)]);return null;}\n");
    sb_add(b, "function B_line(x,y,x2,y2,c){OPS.push(['line',+x,+y,+x2,+y2,C(c)]);return null;}\n");
    sb_add(b, "function B_pic(img,x,y,w,h){OPS.push(['pic',+x,+y,+w,+h,IMGS[img]||'']);return null;}\n");
    sb_add(b, "function B_label(x,y,t,s,c){if(s===undefined)s=20;if(c===undefined)c='#ffffff';OPS.push(['label',+x,+y,S(t),+s,C(c)]);return null;}\n");
    sb_add(b, "function B_clear(c){if(c===undefined)c=BG;OPS.push(['clear',C(c)]);return null;}\n");
    sb_add(b, "function B_camera(a,b2,c,d,e,f){OPS.push(['camera',+a,+b2,+c,+d,+e,+f]);return null;}\n");
    sb_add(b, "function B_box(x,y,z,w,h,d,c){OPS.push(['box',+x,+y,+z,+w,+h,+d,C(c)]);return null;}\n");
    sb_add(b, "function B_block(x,y,z,w,h,d,tc,sc){OPS.push(['block',+x,+y,+z,+w,+h,+d,C(tc),C(sc)]);return null;}\n");
    sb_add(b, "function B_rbox(x,y,z,w,h,d,r,c){OPS.push(['rbox',+x,+y,+z,+w,+h,+d,+r,C(c)]);return null;}\n");
    sb_add(b, "function B_ground(x1,z1,x2,z2,y,c){OPS.push(['ground',+x1,+z1,+x2,+z2,+y,C(c)]);return null;}\n");
    sb_add(b, "function B_sphere(x,y,z,r,c){OPS.push(['sphere',+x,+y,+z,+r,C(c)]);return null;}\n");
    sb_add(b, "function B_model(n,x,y,z,s,r,c){OPS.push(['model',+x,+y,+z,+s,+r,C(c),S(n)]);return null;}\n");
    sb_add(b, "function B_tri(a,b2,c,d,e,f,g,h,i,col){OPS.push(['tri',+a,+b2,+c,+d,+e,+f,+g,+h,+i,C(col)]);return null;}\n");
    sb_add(b, "function B_quad(a,b2,c,d,e,f,g,h,i,j,k,l,col){OPS.push(['quad',+a,+b2,+c,+d,+e,+f,+g,+h,+i,+j,+k,+l,C(col)]);return null;}\n");
    if (is3d) {
        emit_live3d_js(b);
    } else {
        sb_add(b, "function drawOp(op){var k=op[0];if(k==='clear'){ctx.fillStyle=op[1];ctx.fillRect(0,0,cv.width,cv.height);}else if(k==='rect'){ctx.fillStyle=op[5];ctx.fillRect(op[1],op[2],op[3],op[4]);}else if(k==='circle'){ctx.fillStyle=op[4];ctx.beginPath();ctx.arc(op[1],op[2],Math.max(0,op[3]),0,Math.PI*2);ctx.fill();}else if(k==='line'){ctx.strokeStyle=op[5];ctx.lineWidth=2;ctx.beginPath();ctx.moveTo(op[1],op[2]);ctx.lineTo(op[3],op[4]);ctx.stroke();}else if(k==='pic'){var im=imgs[op[5]];if(im&&im.complete&&im.naturalWidth){ctx.drawImage(im,op[1],op[2],op[3],op[4]);}}else if(k==='label'){ctx.fillStyle=op[5];ctx.font=(op[4]||20)+'px system-ui,Arial';ctx.fillText(op[3],op[1],op[2]);}else if(k==='mono'){ctx.fillStyle=op[5];ctx.font=(op[4]||18)+'px Consolas,\"Courier New\",monospace';ctx.fillText(op[3],op[1],op[2]);}else if(k==='roundrect'){ctx.fillStyle=op[6];ctx.beginPath();var rr=Math.min(op[5],op[3]/2,op[4]/2);ctx.moveTo(op[1]+rr,op[2]);ctx.arcTo(op[1]+op[3],op[2],op[1]+op[3],op[2]+op[4],rr);ctx.arcTo(op[1]+op[3],op[2]+op[4],op[1],op[2]+op[4],rr);ctx.arcTo(op[1],op[2]+op[4],op[1],op[2],rr);ctx.arcTo(op[1],op[2],op[1]+op[3],op[2],rr);ctx.closePath();ctx.fill();}}\n");
        sb_add(b, "function draw(){ctx.fillStyle=BG;ctx.fillRect(0,0,cv.width,cv.height);for(var i=0;i<OPS.length;i++)drawOp(OPS[i]);}\n");
    }
    js_emit_commands(&j);
    if (ng > 0) {
        sb_add(b, "var ");
        for (i = 0; i < ng; i++) { if (i) sb_ch(b, ','); sb_add(b, "v_"); sb_add(b, gvars[i]); sb_add(b, "=0"); }
        sb_add(b, ";\n");
    }
    sb_add(b, "try{\n");
    for (i = 0; g_prog && i < g_prog->nv; i++) {
        Node *s = g_prog->v[i];
        if (s->kind == N_CMD || s->kind == N_FRAME || s->kind == N_START) continue;
        js_emit_stmt(&j, s, 1);
    }
    if (g_start) js_emit_stmt(&j, g_start, 1);
    sb_add(b, "}catch(e){if(e==='RS_FINISH')stopped=true;else throw e;}\n");
    sb_add(b, "function tick(){OPS.length=0;try{\n");
    if (g_frame) js_emit_stmt(&j, g_frame, 1);
    sb_add(b, "}catch(e){if(e==='RS_FINISH')stopped=true;else throw e;}PRESS={};CLICK=false;RCLICK=false;WH=0;MDX=0;MDY=0;}\n");
    sb_add(b, "function frame(t){if(stopped)return;if(!last)last=t;acc+=t-last;last=t;var step=1000/FPS,n=0,drew=false;while(acc>=step&&n<5){acc-=step;n++;tick();drew=true;if(stopped)break;}if(drew&&!stopped)draw();if(!stopped)requestAnimationFrame(frame);}\n");
    sb_add(b, "if(!stopped)requestAnimationFrame(frame);\n})();\n</script>\n");
    free(gvars);
}

static void add_game_script(SB *b) {
    int f, k;
    const char *bg = color_norm(g_bg ? g_bg : "#000000");
    int is3d = g_mode3d || g_nscene > 0 || g_nmodels > 0;
    sb_add(b, "<div class=\"item\"><canvas id=\"game\" tabindex=\"0\" width=\""); sb_num(b, (double)g_width); sb_add(b, "\" height=\""); sb_num(b, (double)g_height); sb_add(b, "\"></canvas></div>\n");
    sb_add(b, "<script>\n");
    if (g_live) { add_live_js(b, is3d, bg); return; }
    if (is3d) emit_scene_js(b);
    sb_add(b, "const FRAMES=[");
    for (f = 0; f < g_nmovie; f++) {
        sb_ch(b, '[');
        for (k = 0; k < g_movie[f].n; k++) {
            GOp *o = &g_movie[f].ops[k];
            if (k) sb_ch(b, ',');
            sb_ch(b, '[');
            sb_ch(b, '"'); sb_add(b, o->kind); sb_add(b, "\",");
            if (seq(o->kind, "rect") == 0) {
                js_num_op(b, o->n[0]); sb_ch(b, ','); js_num_op(b, o->n[1]); sb_ch(b, ','); js_num_op(b, o->n[2]); sb_ch(b, ','); js_num_op(b, o->n[3]); sb_ch(b, ',');
                sb_ch(b, '"'); js_esc(b, o->s); sb_ch(b, '"');
            } else if (seq(o->kind, "circle") == 0) {
                js_num_op(b, o->n[0]); sb_ch(b, ','); js_num_op(b, o->n[1]); sb_ch(b, ','); js_num_op(b, o->n[2]); sb_ch(b, ',');
                sb_ch(b, '"'); js_esc(b, o->s); sb_ch(b, '"');
            } else if (seq(o->kind, "line") == 0) {
                js_num_op(b, o->n[0]); sb_ch(b, ','); js_num_op(b, o->n[1]); sb_ch(b, ','); js_num_op(b, o->n[2]); sb_ch(b, ','); js_num_op(b, o->n[3]); sb_ch(b, ',');
                sb_ch(b, '"'); js_esc(b, o->s); sb_ch(b, '"');
            } else if (seq(o->kind, "pic") == 0) {
                js_num_op(b, o->n[0]); sb_ch(b, ','); js_num_op(b, o->n[1]); sb_ch(b, ','); js_num_op(b, o->n[2]); sb_ch(b, ','); js_num_op(b, o->n[3]); sb_ch(b, ',');
                sb_ch(b, '"'); js_esc(b, o->s2 ? o->s2 : ""); sb_ch(b, '"');
            } else if (seq(o->kind, "label") == 0 || seq(o->kind, "mono") == 0) {
                js_num_op(b, o->n[0]); sb_ch(b, ','); js_num_op(b, o->n[1]); sb_ch(b, ',');
                sb_ch(b, '"'); js_esc(b, o->s ? o->s : ""); sb_add(b, "\",");
                js_num_op(b, o->n[4]); sb_ch(b, ',');
                sb_ch(b, '"'); js_esc(b, o->s2 ? o->s2 : "#ffffff"); sb_ch(b, '"');
            } else if (seq(o->kind, "roundrect") == 0) {
                int q; for (q = 0; q < 5; q++) { js_num_op(b, o->n[q]); sb_ch(b, ','); }
                sb_ch(b, '"'); js_esc(b, o->s ? o->s : "#888888"); sb_ch(b, '"');
            } else if (seq(o->kind, "box") == 0) {
                int q; for (q = 0; q < 6; q++) { js_num_op(b, o->n[q]); sb_ch(b, ','); }
                sb_ch(b, '"'); js_esc(b, o->s ? o->s : "#888888"); sb_ch(b, '"');
            } else if (seq(o->kind, "sphere") == 0) {
                js_num_op(b, o->n[0]); sb_ch(b, ','); js_num_op(b, o->n[1]); sb_ch(b, ','); js_num_op(b, o->n[2]); sb_ch(b, ','); js_num_op(b, o->n[3]); sb_ch(b, ',');
                sb_ch(b, '"'); js_esc(b, o->s ? o->s : "#888888"); sb_ch(b, '"');
            } else if (seq(o->kind, "model") == 0) {
                js_num_op(b, o->n[0]); sb_ch(b, ','); js_num_op(b, o->n[1]); sb_ch(b, ','); js_num_op(b, o->n[2]); sb_ch(b, ','); js_num_op(b, o->n[3]); sb_ch(b, ','); js_num_op(b, o->n[4]); sb_ch(b, ',');
                sb_ch(b, '"'); js_esc(b, o->s2 ? o->s2 : "#888888"); sb_ch(b, '"'); sb_ch(b, ',');
                sb_ch(b, '"'); js_esc(b, o->s ? o->s : ""); sb_ch(b, '"');
            } else if (seq(o->kind, "camera") == 0) {
                int q; for (q = 0; q < 6; q++) { if (q) sb_ch(b, ','); js_num_op(b, o->n[q]); }
            } else if (seq(o->kind, "tri") == 0) {
                int q; for (q = 0; q < 9; q++) { if (q) sb_ch(b, ','); js_num_op(b, o->n[q]); }
                sb_ch(b, ','); sb_ch(b, '"'); js_esc(b, o->s ? o->s : "#888888"); sb_ch(b, '"');
            } else if (seq(o->kind, "quad") == 0) {
                int q; for (q = 0; q < 12; q++) { if (q) sb_ch(b, ','); js_num_op(b, o->n[q]); }
                sb_ch(b, ','); sb_ch(b, '"'); js_esc(b, o->s ? o->s : "#888888"); sb_ch(b, '"');
            } else {
                sb_ch(b, '"'); js_esc(b, o->s ? o->s : "#000000"); sb_ch(b, '"');
            }
            sb_ch(b, ']');
        }
        sb_ch(b, ']');
        if (f + 1 < g_nmovie) sb_ch(b, ',');
        sb_add(b, "\n");
    }
    sb_add(b, "];\n");
    sb_add(b, "const BG=\""); js_esc(b, bg); sb_add(b, "\",FPS="); sb_num(b, (double)g_fps); sb_add(b, ",LOOP="); sb_add(b, g_loop ? "true" : "false"); sb_add(b, ";\n");
    sb_add(b, "const cv=document.getElementById('game'),ctx=cv.getContext('2d'),imgs={};\n");
    sb_add(b, "FRAMES.forEach(function(fr){fr.forEach(function(o){if(o[0]==='pic'&&!imgs[o[5]]){var im=new Image();im.src=o[5];imgs[o[5]]=im;}});});\n");
    if (is3d) {
        sb_add(b, "function hexRGB(h){h=h||'#888888';if(h.charAt(0)!=='#')return[136,136,136];if(h.length===4)h='#'+h[1]+h[1]+h[2]+h[2]+h[3]+h[3];var v=parseInt(h.slice(1),16);if(isNaN(v))v=0x888888;return[(v>>16)&255,(v>>8)&255,v&255];}\n");
        sb_add(b, "function shade(c,f){return 'rgb('+Math.min(255,c[0]*f|0)+','+Math.min(255,c[1]*f|0)+','+Math.min(255,c[2]*f|0)+')';}\n");
        sb_add(b, "function nrm(v){var l=Math.sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);if(l<1e-9)return null;return[v[0]/l,v[1]/l,v[2]/l];}\n");
        sb_add(b, "var LIGHT=nrm([-0.4,0.85,0.35]),SPH=null,CUBE=(function(){var v=[-1,-1,-1,1,-1,-1,1,1,-1,-1,1,-1,-1,-1,1,1,-1,1,1,1,1,-1,1,1],q=[4,5,6,7,1,0,3,2,5,1,2,6,0,4,7,3,3,7,6,2,0,1,5,4],t=[];for(var i=0;i<24;i+=4){t.push(q[i],q[i+1],q[i+2],q[i],q[i+2],q[i+3]);}return{v:v,t:t};})();\n");
        sb_add(b, "function sphereGeo(){if(SPH)return SPH;var v=[],t=[],lat=6,lon=8,i,j;for(i=0;i<=lat;i++){var th=Math.PI*i/lat,y=Math.cos(th),r=Math.sin(th);for(j=0;j<lon;j++){var ph=2*Math.PI*j/lon;v.push(r*Math.cos(ph),y,r*Math.sin(ph));}}for(i=0;i<lat;i++)for(j=0;j<lon;j++){var a=i*lon+j,b=i*lon+(j+1)%lon,c=(i+1)*lon+(j+1)%lon,d=(i+1)*lon+j;t.push(a,b,c,a,c,d);}SPH={v:v,t:t};return SPH;}\n");
        sb_add(b, "function addMesh(polys,geo,x,y,z,sx,sy,sz,rot,col){var ca=Math.cos(rot*Math.PI/180),sa=Math.sin(rot*Math.PI/180),gv=geo.v,gt=geo.t,w=[],i;for(i=0;i<gv.length;i+=3){var px=gv[i]*sx,py=gv[i+1]*sy,pz=gv[i+2]*sz;w.push(px*ca+pz*sa+x,py+y,-px*sa+pz*ca+z);}var c=hexRGB(col);for(i=0;i<gt.length;i+=3){var ia=gt[i]*3,ib=gt[i+1]*3,id=gt[i+2]*3;var ax=w[ia],ay=w[ia+1],az=w[ia+2],bx=w[ib],by=w[ib+1],bz=w[ib+2],dx=w[id],dy=w[id+1],dz=w[id+2];var ux=bx-ax,uy=by-ay,uz=bz-az,vx=dx-ax,vy=dy-ay,vz=dz-az;var nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx;var nl=Math.sqrt(nx*nx+ny*ny+nz*nz);if(nl<1e-9)continue;var lam=Math.abs((nx*LIGHT[0]+ny*LIGHT[1]+nz*LIGHT[2])/nl);polys.push({p:[ax,ay,az,bx,by,bz,dx,dy,dz],f:shade(c,0.42+0.58*lam)});}}\n");
        sb_add(b, "function addBox(polys,x,y,z,sx,sy,sz,rot,col){addMesh(polys,CUBE,x,y,z,sx/2,sy/2,sz/2,rot,col);}\n");
        sb_add(b, "function addSphere(polys,x,y,z,r,col){addMesh(polys,sphereGeo(),x,y,z,r,r,r,0,col);}\n");
        sb_add(b, "function addModel(polys,name,x,y,z,size,rot,col){var m=MODELS[name];if(!m)return;addMesh(polys,{v:m.v,t:m.f},x,y,z,size,size,size,rot,col);}\n");
        sb_add(b, "function addFaceStatic(polys,o,n){var p=[],i,cx=0,cy=0,cz=0,ux,uy,uz,vx,vy,vz,nx,ny,nz,nl,lam,f,c,col,t;for(i=0;i<n*3;i++)p.push(o[i+1]);for(i=0;i<n*3;i+=3){cx+=p[i];cy+=p[i+1];cz+=p[i+2];}cx/=n;cy/=n;cz/=n;ux=p[3]-p[0];uy=p[4]-p[1];uz=p[5]-p[2];vx=p[6]-p[0];vy=p[7]-p[1];vz=p[8]-p[2];nx=uy*vz-uz*vy;ny=uz*vx-ux*vz;nz=ux*vy-uy*vx;nl=Math.sqrt(nx*nx+ny*ny+nz*nz);lam=nl<1e-9?0:Math.abs((nx*0.4581+ny*0.8144+nz*0.3563)/nl);c=hexRGB(o[n*3+1]);col=shade(c,0.62+0.48*lam);if(n===3)polys.push({p:[p[0],p[1],p[2],p[3],p[4],p[5],p[6],p[7],p[8]],f:col});else{polys.push({p:[p[0],p[1],p[2],p[3],p[4],p[5],p[6],p[7],p[8]],f:col});polys.push({p:[p[0],p[1],p[2],p[6],p[7],p[8],p[9],p[10],p[11]],f:col});}}\n");
        sb_add(b, "function render3d(ops){var cam=[0,4,12,0,1,0],bgc=BG,polys=[],labels=[],i;for(i=0;i<ops.length;i++){var o=ops[i];if(o[0]==='camera'){for(var k=0;k<6;k++)cam[k]=o[k+1];}else if(o[0]==='clear'){bgc=o[1]||BG;}else if(o[0]==='box')addBox(polys,o[1],o[2],o[3],o[4],o[5],o[6],0,o[8]||o[7]);else if(o[0]==='sphere')addSphere(polys,o[1],o[2],o[3],o[4],o[5]);else if(o[0]==='model')addModel(polys,o[7],o[1],o[2],o[3],o[4],o[5],o[6]);else if(o[0]==='tri')addFaceStatic(polys,o,3);else if(o[0]==='quad')addFaceStatic(polys,o,4);else if(o[0]==='label')labels.push(o);}SCENE.forEach(function(o){if(o[0]==='cube')addBox(polys,o[1],o[2],o[3],o[4],o[5],o[6],o[7],o[8]);else if(o[0]==='sphere')addSphere(polys,o[1],o[2],o[3],o[4],o[5]);else if(o[0]==='model')addModel(polys,o[7],o[1],o[2],o[3],o[4],o[5],o[6]);});ctx.fillStyle=bgc;ctx.fillRect(0,0,W,H);var fw=nrm([cam[3]-cam[0],cam[4]-cam[1],cam[5]-cam[2]])||[0,0,1];var rt=nrm([-fw[2],0,fw[0]])||[1,0,0];var up=[rt[1]*fw[2]-rt[2]*fw[1],rt[2]*fw[0]-rt[0]*fw[2],rt[0]*fw[1]-rt[1]*fw[0]];var F=H*0.866,out=[];for(i=0;i<polys.length;i++){var p=polys[i].p,pts=[],depth=0,ok=true;for(var j=0;j<9;j+=3){var dx=p[j]-cam[0],dy=p[j+1]-cam[1],dz=p[j+2]-cam[2];var cx=dx*rt[0]+dy*rt[1]+dz*rt[2],cy=dx*up[0]+dy*up[1]+dz*up[2],cz=dx*fw[0]+dy*fw[1]+dz*fw[2];if(cz<0.2){ok=false;break;}pts.push(W/2+cx/cz*F,H/2-cy/cz*F);depth+=cz;}if(ok)out.push({pts:pts,f:polys[i].f,d:depth/3});}out.sort(function(a,b){return b.d-a.d;});for(i=0;i<out.length;i++){var q=out[i],pp=q.pts;ctx.fillStyle=q.f;ctx.beginPath();ctx.moveTo(pp[0],pp[1]);for(var j=2;j<pp.length;j+=2)ctx.lineTo(pp[j],pp[j+1]);ctx.closePath();ctx.fill();ctx.strokeStyle=q.f;ctx.lineWidth=1;ctx.stroke();}for(i=0;i<labels.length;i++){var o=labels[i];ctx.fillStyle=o[5]||'#ffffff';ctx.font=(o[4]||20)+'px system-ui,Arial';ctx.fillText(o[3],o[1],o[2]);}}\n");
        sb_add(b, "var W=cv.width,H=cv.height;\n");
        sb_add(b, "var f=0,last=0,acc=0;function frame(t){if(!last)last=t;acc+=t-last;last=t;var step=1000/FPS;while(acc>=step&&FRAMES.length>1){acc-=step;f++;if(f>=FRAMES.length)f=LOOP?0:FRAMES.length-1;}render3d(FRAMES[f]);requestAnimationFrame(frame);}requestAnimationFrame(frame);\n</script>\n");
    } else {
        sb_add(b, "function drawOp(op){var k=op[0];if(k==='clear'){ctx.fillStyle=op[1];ctx.fillRect(0,0,cv.width,cv.height);}else if(k==='rect'){ctx.fillStyle=op[5];ctx.fillRect(op[1],op[2],op[3],op[4]);}else if(k==='circle'){ctx.fillStyle=op[4];ctx.beginPath();ctx.arc(op[1],op[2],Math.max(0,op[3]),0,Math.PI*2);ctx.fill();}else if(k==='line'){ctx.strokeStyle=op[5];ctx.lineWidth=2;ctx.beginPath();ctx.moveTo(op[1],op[2]);ctx.lineTo(op[3],op[4]);ctx.stroke();}else if(k==='pic'){var im=imgs[op[5]];if(im&&im.complete&&im.naturalWidth){ctx.drawImage(im,op[1],op[2],op[3],op[4]);}}else if(k==='label'){ctx.fillStyle=op[5];ctx.font=(op[4]||20)+'px system-ui,Arial';ctx.fillText(op[3],op[1],op[2]);}else if(k==='mono'){ctx.fillStyle=op[5];ctx.font=(op[4]||18)+'px Consolas,\"Courier New\",monospace';ctx.fillText(op[3],op[1],op[2]);}else if(k==='roundrect'){ctx.fillStyle=op[6];ctx.beginPath();var rr=Math.min(op[5],op[3]/2,op[4]/2);ctx.moveTo(op[1]+rr,op[2]);ctx.arcTo(op[1]+op[3],op[2],op[1]+op[3],op[2]+op[4],rr);ctx.arcTo(op[1]+op[3],op[2]+op[4],op[1],op[2]+op[4],rr);ctx.arcTo(op[1],op[2]+op[4],op[1],op[2],rr);ctx.arcTo(op[1],op[2],op[1]+op[3],op[2],rr);ctx.closePath();ctx.fill();}}\n");
        sb_add(b, "var f=0,last=0,acc=0;function frame(t){if(!last)last=t;acc+=t-last;last=t;var step=1000/FPS;while(acc>=step&&FRAMES.length>1){acc-=step;f++;if(f>=FRAMES.length)f=LOOP?0:FRAMES.length-1;}ctx.fillStyle=BG;ctx.fillRect(0,0,cv.width,cv.height);var fr=FRAMES[f];for(var i=0;i<fr.length;i++)drawOp(fr[i]);requestAnimationFrame(frame);}requestAnimationFrame(frame);\n</script>\n");
    }
}

static char *build_page(void) {
    SB b; int i, j, light = g_theme && seq(g_theme, "light") == 0;
    int full = g_fullapp;
    const char *title = g_title ? g_title : "RealScript";
    sb_init(&b);
    for (i = 1; i < g_nitems; i++) {
        GItem it = g_items[i]; j = i - 1;
        while (j >= 0 && g_items[j].num > it.num) { g_items[j + 1] = g_items[j]; j--; }
        g_items[j + 1] = it;
    }
    sb_add(&b, "<!DOCTYPE html>\n<html lang=\"en\"><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">\n<title>");
    html_esc(&b, title);
    sb_add(&b, "</title>\n<style>\n");
    if (light) sb_add(&b, "body{margin:0;font-family:system-ui,'Segoe UI',Arial,sans-serif;background:#f4f6fb;color:#12151c}\n");
    else sb_add(&b, "body{margin:0;font-family:system-ui,'Segoe UI',Arial,sans-serif;background:#0e1116;color:#e8edf4}\n");
    sb_add(&b, ".page{max-width:920px;margin:0 auto;padding:28px 20px 60px}\nh1{font-size:34px;margin:8px 0 22px}\n.item{margin:16px 0;line-height:1.55;font-size:20px;white-space:pre-wrap}\n.item img{max-width:100%;border-radius:16px;display:block}\n.item video{max-width:100%;border-radius:16px;display:block;background:#000}\ncanvas{display:block;width:100%;height:auto;background:#000;border-radius:16px}\n.badge{margin-top:34px;font-size:13px;opacity:.55;text-align:center}\n");
    if (full) {
        const char *fbg = color_norm(g_bg ? g_bg : (light ? "#f4f6fb" : "#0e1116"));
        sb_add(&b, "html,body{height:100%;overflow:hidden}\nbody{background:"); sb_add(&b, fbg);
        sb_add(&b, "}\n.full .page{max-width:none;margin:0;padding:0}\n.full .item{margin:0;line-height:0}\n");
        if (g_live) {
            /* a live app fills the whole window and draws at the window size (no stretch) */
            sb_add(&b, ".full canvas{display:block;width:100vw;height:100vh;max-width:none;max-height:none;border-radius:0;background:"); sb_add(&b, fbg); sb_add(&b, "}\n");
        } else {
            double fitvh = 100.0 * (double)g_width / (double)(g_height > 0 ? g_height : 1);
            sb_add(&b, "body.full{display:flex;align-items:center;justify-content:center}\n.full canvas{display:block;width:min(100vw,"); js_num_op(&b, fitvh); sb_add(&b, "vh);height:auto;max-width:100vw;max-height:100vh;border-radius:0;background:"); sb_add(&b, fbg); sb_add(&b, "}\n");
        }
    }
    sb_add(&b, "</style></head><body"); if (full) sb_add(&b, " class=\"full\""); sb_add(&b, ">\n<div class=\"page\">\n");
    if (!full) { sb_add(&b, "<h1>"); html_esc(&b, title); sb_add(&b, "</h1>\n"); }
    for (i = 0; i < g_nitems; i++) {
        if (g_items[i].kind == 0) { sb_add(&b, "<div class=\"item\">"); html_esc(&b, g_items[i].s); sb_add(&b, "</div>\n"); }
        else if (g_items[i].kind == 1) { sb_add(&b, "<div class=\"item\"><img src=\""); html_esc(&b, g_items[i].s); sb_add(&b, "\" alt=\"RealScript image\"></div>\n"); }
        else { sb_add(&b, "<div class=\"item\"><video controls preload=\"metadata\" playsinline src=\""); html_esc(&b, g_items[i].s); sb_add(&b, "\"></video></div>\n"); }
    }
    if (g_game && (g_nmovie > 0 || g_live)) add_game_script(&b);
    if (!full) sb_add(&b, "<div class=\"badge\">Made with RealScript</div>\n");
    sb_add(&b, "</div>\n</body></html>\n");
    return sb_take(&b);
}

static void open_in_browser(const char *path) {
    /* Open the page in an app window (no tabs, no address bar) when Edge or
       Chrome is there. If not, open the page in the normal browser. */
    if (getenv("REALSCRIPT_NO_OPEN")) return;
#ifdef _WIN32
    {
        char full[MAX_PATH];
        DWORD n = GetFullPathNameA(path, MAX_PATH, full, 0);
        SB url, args;
        size_t i;
        HINSTANCE r;
        if (n == 0 || n >= MAX_PATH) { strncpy(full, path, MAX_PATH - 1); full[MAX_PATH - 1] = 0; }
        sb_init(&url); sb_add(&url, "file:///");
        for (i = 0; full[i]; i++) {
            unsigned char c = (unsigned char)full[i];
            if (c == '\\') sb_ch(&url, '/');
            else if (c == ' ') sb_add(&url, "%20");
            else sb_ch(&url, (char)c);
        }
        sb_init(&args); sb_add(&args, "--app=\""); sb_add(&args, url.s); sb_add(&args, "\"");
        r = ShellExecuteA(0, "open", "msedge.exe", args.s, 0, SW_SHOWNORMAL);
        if ((INT_PTR)r <= 32) r = ShellExecuteA(0, "open", "chrome.exe", args.s, 0, SW_SHOWNORMAL);
        if ((INT_PTR)r <= 32) { SB b; sb_init(&b); sb_add(&b, "cmd /c start \"\" \""); sb_add(&b, path); sb_add(&b, "\""); if (system(b.s) != 0) { } }
    }
#else
    { SB b; sb_init(&b); sb_add(&b, "{ (chromium --app=\"file://"); sb_add(&b, path); sb_add(&b, "\" || chromium-browser --app=\"file://"); sb_add(&b, path); sb_add(&b, "\" || google-chrome --app=\"file://"); sb_add(&b, path); sb_add(&b, "\" || xdg-open \""); sb_add(&b, path); sb_add(&b, "\") >/dev/null 2>&1 &"); if (system(b.s) != 0) { } }
#endif
}

static void write_outputs(const char *rs_path) {
    char dir[1024];
    char *base = sdup(rs_path);
    char *out, *html;
    size_t n = slen(base);
    if (n > 4 && s_endswith(base, ".rsp")) base[n - 4] = 0;
    else if (n > 3 && s_endswith(base, ".rs")) base[n - 3] = 0;
    path_dir(rs_path, dir, sizeof(dir));
    { char *name = base, *slash = 0, *p; for (p = base; *p; p++) if (*p == '/' || *p == '\\') slash = p; if (slash) name = slash + 1; out = path_join(dir, scat(name, ".html")); }
    html = build_page();
    if (write_file_text(out, html)) {
        emit("RealScript page saved to: "); emit(out); emit("\n");
        open_in_browser(out);
    } else {
        emit("I could not save the page: "); emit(out); emit("\n");
    }
}

/* ============================ extensions ============================ */
static void load_ext_file(const char *path) {
    char *text = read_file_text(path);
    Node *prog;
    if (!text) return;
    had_error = 0;
    prog = compile_text(text);
    if (!had_error && prog) exec_block(prog, genv);
    if (had_error) { emit("  ^ this problem is in extension: "); emit(path); emit("\n"); had_error = 0; }
}
static void sort_names(char **names, int n) {
    int i, j;
    for (i = 1; i < n; i++) {
        char *it = names[i]; j = i - 1;
        while (j >= 0 && seq(names[j], it) > 0) { names[j + 1] = names[j]; j--; }
        names[j + 1] = it;
    }
}
#ifdef _WIN32
static void load_ext_dir(const char *dir) {
    char *names[128]; int n = 0, i; WIN32_FIND_DATAA fd; HANDLE h; char *pat;
    pat = path_join(dir, "*.rsx");
    h = FindFirstFileA(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && n < 128) names[n++] = sdup(fd.cFileName);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    sort_names(names, n);
    for (i = 0; i < n; i++) load_ext_file(path_join(dir, names[i]));
}
#else
typedef struct { char *name; } ExtEnt;
static void load_ext_dir(const char *dir) {
    DIR *d = opendir(dir);
    struct dirent *de;
    char *names[128]; int n = 0, i;
    if (!d) return;
    while ((de = readdir(d)) != 0 && n < 128) if (s_endswith(de->d_name, ".rsx")) names[n++] = sdup(de->d_name);
    closedir(d);
    sort_names(names, n);
    for (i = 0; i < n; i++) load_ext_file(path_join(dir, names[i]));
}
#endif
static void load_all_extensions(const char *argv0) {
    char exedir[1024];
    path_dir(argv0, exedir, sizeof(exedir));
    if (seq(exedir, ".") != 0) load_ext_dir(path_join(exedir, "extensions"));
    load_ext_dir("extensions");
#ifdef _WIN32
    { const char *ad = getenv("APPDATA"); if (ad) { SB b; sb_init(&b); sb_add(&b, ad); sb_add(&b, "\\RealScript\\extensions"); load_ext_dir(b.s); } }
#else
    { const char *hm = getenv("HOME"); if (hm) { SB b; sb_init(&b); sb_add(&b, hm); sb_add(&b, "/.realscript/extensions"); load_ext_dir(b.s); } }
#endif
}
static char *user_ext_dir(void) {
#ifdef _WIN32
    const char *ad = getenv("APPDATA");
    SB b; sb_init(&b);
    if (ad) sb_add(&b, ad); else sb_add(&b, ".");
    sb_add(&b, "\\RealScript\\extensions");
    return sb_take(&b);
#else
    const char *hm = getenv("HOME");
    SB b; sb_init(&b);
    if (hm) sb_add(&b, hm); else sb_add(&b, ".");
    sb_add(&b, "/.realscript/extensions");
    return sb_take(&b);
#endif
}
static void make_dirs_for(const char *dir) {
    char tmp[1200]; size_t i, n = slen(dir);
    if (n >= sizeof(tmp)) return;
    for (i = 0; i <= n; i++) tmp[i] = dir[i];
    for (i = 1; i < n; i++) {
        if (tmp[i] == '/' || tmp[i] == '\\') {
            char saved = tmp[i]; tmp[i] = 0;
            if (tmp[i - 1] != ':') { if (RS_MKDIR(tmp) != 0) { } }
            tmp[i] = saved;
        }
    }
    if (RS_MKDIR(tmp) != 0) { }
}

/* ============================ examples listing ============================ */
static int list_rs_dir(const char *dir) {
    int count = 0;
#ifdef _WIN32
    const char *pats[2] = { "*.rs", "*.rsp" };
    int pi;
    for (pi = 0; pi < 2; pi++) {
        char *pat = path_join(dir, pats[pi]); WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA(pat, &fd);
        if (h == INVALID_HANDLE_VALUE) continue;
        do {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) { printf("  %s\n", path_join(dir, fd.cFileName)); count++; }
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
#else
    DIR *d = opendir(dir); struct dirent *de;
    char *names[128]; int n = 0, i;
    if (!d) return 0;
    while ((de = readdir(d)) != 0 && n < 128) if (s_endswith(de->d_name, ".rs") || s_endswith(de->d_name, ".rsp")) names[n++] = sdup(de->d_name);
    closedir(d);
    sort_names(names, n);
    for (i = 0; i < n; i++) { printf("  %s\n", path_join(dir, names[i])); count++; }
#endif
    return count;
}
static void cmd_examples(const char *argv0) {
    char exedir[1024]; int found = 0;
    path_dir(argv0, exedir, sizeof(exedir));
    printf("RealScript examples:\n");
    if (seq(exedir, ".") != 0) {
        found += list_rs_dir(path_join(exedir, "examples"));
        found += list_rs_dir(path_join(path_join(exedir, ".."), "examples"));
    }
    found += list_rs_dir("examples");
    if (!found) printf("  No examples folder was found. Look in the RealScript folder for an 'examples' folder.\n");
    else printf("Run one with:  realscript <file.rs> run   (or <file.rsp> run for a Studio project)\n");
}

/* ============================ RealScript Studio projects (.rsp) ============================
   A .rsp file is a small text file made by 'realscript studio'. It holds the
   scene, the 3D models (vertices and triangles) and the RealScript game code. */
static void rsp_add_scene(int kind, const char *name, double *n, int nn, const char *color) {
    SceneObj o; int i;
    o.kind = kind; o.name = name ? sdup(name) : 0; o.color = sdup(color ? color : "#888888");
    for (i = 0; i < 7; i++) o.n[i] = i < nn ? n[i] : 0;
    g_scene = (SceneObj *)realloc(g_scene, (size_t)(g_nscene + 1) * sizeof(SceneObj));
    g_scene[g_nscene++] = o;
}
static int rsp_words(char *line, char **w, int max) {
    int n = 0; char *p = line;
    while (*p && n < max) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;
        w[n++] = p;
        while (*p && *p != ' ' && *p != '\t') p++;
        if (*p) *p++ = 0;
    }
    return n;
}
static char *rsp_rest(char *line, char **key) {
    char *p = line;
    while (*p == ' ' || *p == '\t') p++;
    *key = p;
    while (*p && *p != ' ' && *p != '\t') p++;
    if (*p) { *p++ = 0; while (*p == ' ' || *p == '\t') p++; }
    return p;
}
static void rsp_copy(char *dst, size_t cap, const char *src) {
    size_t i = 0;
    while (src[i] && i + 1 < cap) { dst[i] = src[i]; i++; }
    dst[i] = 0;
}
static double rsp_double(const char *s) { double v = 0; parse_number_text(s, &v); return v; }
static char *rsp_to_code(const char *raw) {
    char *buf = sdup(raw), *line = buf;
    int section = 0, curm = -1, k;
    SB rawcode, code;
    char name[128] = "RealScriptGame", mode[16] = "3d", bg[32] = "#101830";
    int w = 800, h = 600, fps = 60, frames = 480, loop = 1;
    sb_init(&rawcode);
    while (line && *line) {
        char *nl = line, *next;
        size_t ln;
        while (*nl && *nl != '\n') nl++;
        if (*nl) { *nl = 0; next = nl + 1; } else next = 0;
        ln = slen(line);
        while (ln > 0 && line[ln - 1] == '\r') line[--ln] = 0;
        if (section == 3) {
            const char *t = line;
            while (*t == ' ' || *t == '\t') t++;
            if (seq(t, "endcode") == 0) section = 0;
            else { sb_add(&rawcode, line); sb_ch(&rawcode, '\n'); }
            line = next;
            continue;
        }
        {
            const char *t = line;
            char work[2048];
            while (*t == ' ' || *t == '\t') t++;
            rsp_copy(work, sizeof(work), t);
            if (work[0]) {
                char *wd[16];
                int nw;
                if (section == 0) {
                    char *key;
                    char *val = rsp_rest(work, &key);
                    if (seq(key, "name") == 0 && val[0]) rsp_copy(name, sizeof(name), val);
                    else if (seq(key, "mode") == 0 && val[0]) rsp_copy(mode, sizeof(mode), val);
                    else if (seq(key, "background") == 0 && val[0]) rsp_copy(bg, sizeof(bg), val);
                    else if (seq(key, "width") == 0) w = (int)rsp_double(val);
                    else if (seq(key, "height") == 0) h = (int)rsp_double(val);
                    else if (seq(key, "fps") == 0) fps = (int)rsp_double(val);
                    else if (seq(key, "frames") == 0) frames = (int)rsp_double(val);
                    else if (seq(key, "loop") == 0) loop = (int)rsp_double(val) != 0;
                    else if (seq(key, "scene") == 0) section = 1;
                    else if (seq(key, "models") == 0) section = 2;
                    else if (seq(key, "code") == 0) section = 3;
                } else if (section == 1) {
                    nw = rsp_words(work, wd, 16);
                    if (seq(wd[0], "endscene") == 0) section = 0;
                    else if (seq(wd[0], "cube") == 0 && nw >= 9) {
                        double v[7]; for (k = 0; k < 7; k++) v[k] = rsp_double(wd[k + 1]);
                        rsp_add_scene(0, 0, v, 7, wd[8]);
                    } else if (seq(wd[0], "sphere") == 0 && nw >= 6) {
                        double v[4]; for (k = 0; k < 4; k++) v[k] = rsp_double(wd[k + 1]);
                        rsp_add_scene(1, 0, v, 4, wd[5]);
                    } else if (seq(wd[0], "model") == 0 && nw >= 8) {
                        double v[5]; for (k = 0; k < 5; k++) v[k] = rsp_double(wd[k + 2]);
                        rsp_add_scene(2, wd[1], v, 5, wd[7]);
                    }
                } else if (section == 2) {
                    nw = rsp_words(work, wd, 16);
                    if (seq(wd[0], "endmodels") == 0) section = 0;
                    else if (seq(wd[0], "model") == 0 && nw >= 2) {
                        ModelDef m;
                        m.name = sdup(wd[1]); m.verts = 0; m.nverts = 0; m.faces = 0; m.nfaces = 0;
                        g_models = (ModelDef *)realloc(g_models, (size_t)(g_nmodels + 1) * sizeof(ModelDef));
                        g_models[g_nmodels] = m; curm = g_nmodels++;
                        section = 4;
                    }
                } else if (section == 4) {
                    nw = rsp_words(work, wd, 16);
                    if (seq(wd[0], "endmodel") == 0) { curm = -1; section = 2; }
                    else if (seq(wd[0], "v") == 0 && nw >= 4 && curm >= 0) {
                        ModelDef *m = &g_models[curm];
                        double vx = rsp_double(wd[1]), vy = rsp_double(wd[2]), vz = rsp_double(wd[3]);
                        m->verts = (double *)realloc(m->verts, (size_t)(m->nverts + 3) * sizeof(double));
                        m->verts[m->nverts++] = vx; m->verts[m->nverts++] = vy; m->verts[m->nverts++] = vz;
                    } else if (seq(wd[0], "f") == 0 && nw >= 4 && curm >= 0) {
                        ModelDef *m = &g_models[curm];
                        int ids[16], ni = 0, q;
                        for (q = 1; q < nw && ni < 16; q++) {
                            int ix = (int)rsp_double(wd[q]) - 1;
                            if (ix >= 0 && ix * 3 < m->nverts) ids[ni++] = ix;
                        }
                        for (q = 2; q < ni; q++) {
                            m->faces = (int *)realloc(m->faces, (size_t)(m->nfaces + 3) * sizeof(int));
                            m->faces[m->nfaces++] = ids[0]; m->faces[m->nfaces++] = ids[q - 1]; m->faces[m->nfaces++] = ids[q];
                        }
                    }
                }
            }
        }
        line = next;
    }
    free(buf);
    sb_init(&code);
    sb_add(&code, "game = enabled\n");
    sb_add(&code, "title = \"");
    { size_t i; for (i = 0; name[i]; i++) { if (name[i] == '"' || name[i] == '\\') sb_ch(&code, ' '); else sb_ch(&code, name[i]); } }
    sb_add(&code, "\"\n");
    sb_add(&code, "mode = \""); sb_add(&code, mode); sb_add(&code, "\"\n");
    sb_add(&code, "width = "); sb_num(&code, (double)w); sb_ch(&code, '\n');
    sb_add(&code, "height = "); sb_num(&code, (double)h); sb_ch(&code, '\n');
    sb_add(&code, "fps = "); sb_num(&code, (double)fps); sb_ch(&code, '\n');
    sb_add(&code, "frames = "); sb_num(&code, (double)frames); sb_ch(&code, '\n');
    sb_add(&code, "loop = "); sb_add(&code, loop ? "enabled\n" : "disabled\n");
    sb_add(&code, "background = \""); sb_add(&code, bg); sb_add(&code, "\"\n");
    sb_addn(&code, rawcode.s, rawcode.n);
    free(rawcode.s);
    return sb_take(&code);
}
static const char *g_self_argv0 = 0;
static char *find_engine_file(const char *argv0, const char *rel);
/* Turn a RealScript Engine project (.rse) into a game script with the engine jar. */
static char *rse_to_code(const char *path) {
    char tmp[1200];
    char *jar;
    char cmd[3200];
#ifdef _WIN32
    char td[MAX_PATH];
    if (!GetTempPathA(MAX_PATH, td)) strcpy(td, ".");
    snprintf(tmp, sizeof(tmp), "%srealscript_rse_run_%lu.rs", td, (unsigned long)GetCurrentProcessId());
#else
    snprintf(tmp, sizeof(tmp), "/tmp/realscript_rse_run_%lu.rs", (unsigned long)getpid());
#endif
    jar = find_engine_file(g_self_argv0 ? g_self_argv0 : "realscript", "RealScriptEngine.jar");
    if (!jar) {
        printf("I can not find engine/RealScriptEngine.jar. Keep the 'engine' folder next to realscript, or install RealScript again.\n");
        return 0;
    }
    remove(tmp);
    snprintf(cmd, sizeof(cmd), "java -jar \"%s\" --export-preview \"%s\" \"%s\"", jar, tmp, path);
    if (system(cmd) != 0) {
        printf("Could not run this .rse project. Check that Java 17 or newer is installed.\n");
        return 0;
    }
    {
        char *code = read_file_text(tmp);
        remove(tmp);
        if (!code) { printf("Could not run this .rse project. Check that Java 17 or newer is installed.\n"); return 0; }
        return code;
    }
}
static char *source_for_file(const char *path) {
    char *raw = read_file_text(path);
    if (!raw) return 0;
    if (s_endswith(path, ".rsp") || s_endswith(path, ".RSP")) {
        char *code = rsp_to_code(raw);
        free(raw);
        return code;
    }
    if (s_endswith(path, ".rse") || s_endswith(path, ".RSE")) {
        free(raw);
        return rse_to_code(path);
    }
    return raw;
}

static char *find_engine_file(const char *argv0, const char *rel) {
    char dir[1024];
    char *cand;
    path_dir(argv0, dir, sizeof(dir));
    if (seq(dir, ".") != 0) {
        cand = path_join(path_join(dir, "engine"), rel);
        if (file_exists(cand)) return cand;
        cand = path_join(path_join(path_join(dir, ".."), "engine"), rel);
        if (file_exists(cand)) return cand;
    }
    cand = path_join("engine", rel);
    if (file_exists(cand)) return cand;
#ifdef _WIN32
    { const char *lad = getenv("LOCALAPPDATA"); if (lad) { SB b; sb_init(&b); sb_add(&b, lad); sb_add(&b, "\\RealScript\\engine\\"); sb_add(&b, rel); if (file_exists(b.s)) return b.s; } }
#else
    { const char *hm = getenv("HOME"); if (hm) { SB b; sb_init(&b); sb_add(&b, hm); sb_add(&b, "/.realscript/engine/"); sb_add(&b, rel); if (file_exists(b.s)) return b.s; } }
#endif
    return 0;
}
static int cmd_studio(const char *rsp_path, const char *argv0) {
    char *page = find_engine_file(argv0, "studio.html");
    char *html;
    if (!page) { printf("I can not find engine/studio.html. Keep the 'engine' folder next to realscript, or install RealScript again.\n"); return 1; }
    if (!rsp_path) { open_in_browser(page); return 0; }
    {
        char *rsp = read_file_text(rsp_path);
        char *body = 0, *target;
        char dir[1024];
        SB out, js;
        size_t i;
        if (!rsp) { printf("I can not find the project: %s\n", rsp_path); return 1; }
        html = read_file_text(page);
        if (!html) { printf("I can not read: %s\n", page); return 1; }
        for (i = 0; html[i]; i++) if (s_startswith(html + i, "<body>")) { body = html + i; break; }
        sb_init(&js); js_esc(&js, rsp);
        sb_init(&out);
        if (body) {
            sb_addn(&out, html, (size_t)(body - html));
            sb_add(&out, "<body><script>window.__RSP=\"");
            sb_addn(&out, js.s, js.n);
            sb_add(&out, "\";</script>");
            sb_add(&out, body + 6);
        } else {
            sb_add(&out, html);
            sb_add(&out, "<script>window.__RSP=\"");
            sb_addn(&out, js.s, js.n);
            sb_add(&out, "\";</script>");
        }
#ifdef _WIN32
        { const char *t = getenv("TEMP"); if (!t || !t[0]) t = getenv("USERPROFILE"); if (!t || !t[0]) t = ".";
          snprintf(dir, sizeof(dir), "%s\\RealScriptStudio", t); make_dirs_for(dir); target = path_join(dir, "studio.html"); }
#else
        { const char *t = getenv("HOME"); if (!t || !t[0]) t = "/tmp";
          snprintf(dir, sizeof(dir), "%s/.cache/realscript/studio", t); make_dirs_for(dir); target = path_join(dir, "studio.html"); }
#endif
        if (!write_file_text(target, out.s)) { printf("I could not save the editor page.\n"); return 1; }
        open_in_browser(target);
        return 0;
    }
}

/* ---- engine: open RealScript Engine v2.4.0 (Kotlin 3D editor, needs Java 17+) ---- */
static int cmd_engine(const char *project, const char *argv0) {
    char *jar = find_engine_file(argv0, "RealScriptEngine.jar");
#ifdef _WIN32
    char args[1800];
    HINSTANCE r;
    if (!jar) { printf("I can not find engine/RealScriptEngine.jar. Keep the 'engine' folder next to realscript, or install RealScript again.\n"); return 1; }
    if (project && project[0]) snprintf(args, sizeof(args), "-jar \"%s\" \"%s\"", jar, project);
    else snprintf(args, sizeof(args), "-jar \"%s\"", jar);
    r = ShellExecuteA(0, "open", "javaw", args, 0, SW_SHOWNORMAL);
    if ((INT_PTR)r <= 32) r = ShellExecuteA(0, "open", "java", args, 0, SW_SHOWNORMAL);
    if ((INT_PTR)r <= 32) {
        printf("RealScript Engine needs Java 17 or newer.\nInstall Java from https://adoptium.net, then try again: realscript engine\n");
        return 1;
    }
    return 0;
#else
    char cmd[2400];
    if (!jar) { printf("I can not find engine/RealScriptEngine.jar. Keep the 'engine' folder next to realscript, or install RealScript again.\n"); return 1; }
    if (project && project[0]) snprintf(cmd, sizeof(cmd), "java -jar '%s' '%s' >/dev/null 2>&1 &", jar, project);
    else snprintf(cmd, sizeof(cmd), "java -jar '%s' >/dev/null 2>&1 &", jar);
    if (system(cmd) != 0) { printf("RealScript Engine needs Java 17 or newer.\nInstall Java, then try again: realscript engine\n"); return 1; }
    return 0;
#endif
}

/* ============================ RealScript Agent ============================ */
static int cmd_agent(const char *project, const char *argv0) {
    char dir[1024], cand[1400], args[1400];
    int found = 0;
    path_dir(argv0, dir, sizeof(dir));
#ifdef _WIN32
    const char *bin = "RealScriptAgent.exe";
    if (seq(dir, ".") != 0) {
        snprintf(cand, sizeof(cand), "%s\\%s", dir, bin); if (file_exists(cand)) found = 1;
        if (!found) { snprintf(cand, sizeof(cand), "%s\\..\\%s", dir, bin); if (file_exists(cand)) found = 1; }
    }
    if (!found) {
        char fp[MAX_PATH];
        if (SearchPathA(0, bin, 0, MAX_PATH, fp, 0)) { snprintf(cand, sizeof(cand), "%s", fp); found = 1; }
    }
    if (!found) {
        const char *lad = getenv("LOCALAPPDATA");
        if (lad) { snprintf(cand, sizeof(cand), "%s\\RealScript\\bin\\%s", lad, bin); if (file_exists(cand)) found = 1; }
    }
    if (!found) { printf("I can not find %s. It comes with RealScript, next to realscript.exe.\n", bin); return 1; }
    if (project && project[0]) snprintf(args, sizeof(args), "\"%s\"", project); else args[0] = 0;
    { HINSTANCE r = ShellExecuteA(0, "open", cand, args, 0, SW_SHOWNORMAL); if ((INT_PTR)r <= 32) { printf("I could not open RealScript Agent.\n"); return 1; } }
#else
    const char *bin = "RealScriptAgent";
    if (seq(dir, ".") != 0) {
        snprintf(cand, sizeof(cand), "%s/%s", dir, bin); if (file_exists(cand)) found = 1;
        if (!found) { snprintf(cand, sizeof(cand), "%s/realscript-agent", dir); if (file_exists(cand)) found = 1; }
        if (!found) { snprintf(cand, sizeof(cand), "%s/RealScriptAgent-linux", dir); if (file_exists(cand)) found = 1; }
        if (!found) { snprintf(cand, sizeof(cand), "%s/compiler/RealScriptAgent-linux", dir); if (file_exists(cand)) found = 1; }
    }
    if (!found) {
        const char *hm = getenv("HOME");
        if (hm) { snprintf(cand, sizeof(cand), "%s/.local/bin/RealScriptAgent", hm); if (file_exists(cand)) found = 1; }
    }
    if (!found) { printf("I can not find RealScriptAgent. It comes with RealScript, next to realscript.\n"); return 1; }
    if (project && project[0]) snprintf(args, sizeof(args), "'%s' '%s' >/dev/null 2>&1 &", cand, project);
    else snprintf(args, sizeof(args), "'%s' >/dev/null 2>&1 &", cand);
    if (system(args) != 0) { }
#endif
    return 0;
}

/* ============================ RealUSB (bootable USB and image maker) ============================ */
static int cmd_usb(const char *argv0) {
#ifdef _WIN32
    char dir[1024], cand[1400];
    int found = 0;
    path_dir(argv0, dir, sizeof(dir));
    if (seq(dir, ".") != 0) {
        snprintf(cand, sizeof(cand), "%s\\RealUSB.exe", dir); if (file_exists(cand)) found = 1;
        if (!found) { snprintf(cand, sizeof(cand), "%s\\..\\RealUSB.exe", dir); if (file_exists(cand)) found = 1; }
    }
    if (!found) {
        char fp[MAX_PATH];
        if (SearchPathA(0, "RealUSB.exe", 0, MAX_PATH, fp, 0)) { snprintf(cand, sizeof(cand), "%s", fp); found = 1; }
    }
    if (!found) {
        const char *lad = getenv("LOCALAPPDATA");
        if (lad) { snprintf(cand, sizeof(cand), "%s\\RealScript\\bin\\RealUSB.exe", lad); if (file_exists(cand)) found = 1; }
    }
    if (!found) { printf("I can not find RealUSB.exe. It comes with RealScript, next to realscript.exe.\n"); return 1; }
    { HINSTANCE r = ShellExecuteA(0, "open", cand, 0, 0, SW_SHOWNORMAL); if ((INT_PTR)r <= 32) { printf("I could not open RealUSB.\n"); return 1; } }
    return 0;
#else
    (void)argv0;
    printf("RealUSB is the bootable USB and disk image maker for Windows.\n");
    return 1;
#endif
}

/* ============================ terminal commands ============================ */
static int cmd_run_file(const char *path, const char *argv0) {
    char *text;
    Node *prog;
    int ok = 1;
    if (!file_exists(path)) { printf("I can not find the file: %s\n", path); return 1; }
    reset_run();
    load_all_extensions(argv0);
    reset_run();
    text = source_for_file(path);
    if (!text) { printf("I can not find the file: %s\n", path); return 1; }
    prog = compile_text(text);
    if (had_error) return 1;
    run_program(prog);
    if (had_error) ok = 0;
    else if (g_game && (g_nmovie > 0 || g_live) && !g_gui) {
#if defined(_WIN32) && !defined(RS_WASM)
        /* Games run in their own real window. No browser is used. */
        if (native_run_game()) ok = had_error ? 0 : 1;
        else write_outputs(path);
#else
        write_outputs(path);
#endif
    }
    else if (g_gui || (g_game && (g_nmovie > 0 || g_live))) write_outputs(path);
    return ok ? 0 : 1;
}
static int cmd_check(const char *path) {
    char *text;
    Node *prog;
    if (!file_exists(path)) { printf("I can not find the file: %s\n", path); return 1; }
    reset_run();
    text = source_for_file(path);
    if (!text) { printf("I can not find the file: %s\n", path); return 1; }
    prog = compile_text(text);
    if (had_error) return 1;
    (void)prog;
    printf("OK: %s has no mistakes in its spelling or layout.\n", path);
    return 0;
}
static int cmd_new(const char *name) {
    char *file;
    size_t n = slen(name);
    if (n > 3 && s_endswith(name, ".rs")) file = sdup(name);
    else file = scat(name, ".rs");
    if (file_exists(file)) { printf("The file %s already exists. I did not change it.\n", file); return 1; }
    if (!write_file_text(file, "# My RealScript program\n\nsay \"Hello from RealScript!\"\n\ngui = enabled\ntitle = \"My Page\"\ntext(1) Hello from my first RealScript page!\n")) { printf("I could not make the file: %s\n", file); return 1; }
    printf("Made %s\nRun it with:  realscript %s run\n", file, file);
    return 0;
}
static void cmd_repl(const char *argv0) {
    char line[8192];
    reset_run();
    load_all_extensions(argv0);
    reset_run();
    printf("RealScript 1.15.4 chat. Type code, press Enter. Type exit to leave.\n");
    for (;;) {
        Node *prog;
        size_t n;
        printf("rs> ");
        fflush(stdout);
        if (!fgets(line, sizeof(line), stdin)) break;
        n = slen(line);
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
        if (seq(line, "exit") == 0 || seq(line, "quit") == 0 || seq(line, "bye") == 0) break;
        if (line[0] == 0) continue;
        had_error = 0;
        prog = compile_text(line);
        if (!had_error && prog) run_program(prog);
        had_error = 0;
    }
    printf("Bye!\n");
}
static void cmd_ext_list(const char *argv0) {
    Cmd *c;
    int n = 0;
    reset_run();
    load_all_extensions(argv0);
    printf("Your own commands (from extensions and loaded .rsx files):\n");
    for (c = cmds; c; c = c->next) {
        int i;
        printf("  %s(", c->name);
        for (i = 0; i < c->nparams; i++) printf("%s%s", c->params[i], i + 1 < c->nparams ? ", " : "");
        printf(")\n");
        n++;
    }
    if (!n) printf("  (none yet)  Make one with: realscript ext new mycommands\n");
    printf("\nBuilt-in commands: say, ask, random, length, upper, lower, join, split, put, contains, number, str, now,\n  abs, round, floor, ceil, sqrt, sin, cos, min, max, clamp, lerp, dist, hash, noise2, noise3,\n  fetchfile, fetchaudio, fetchvideo, readfile, writefile, run,\n  rect, circle, line, pic, label, mono, monowidth, roundrect, clear\n  camera, box, block, rbox, sphere, ground, model, tri, quad (3D)\n  key, keypressed, mousex, mousey, mousedown, clicked, rightclicked, rightdown, wheel,\n  screenwidth, screenheight (live game input)\n  lockmouse, unlockmouse, locked, movedx, movedy (mouse lock and look, live game input)\n  savefile, asktext, openfile, filedone, filetext, filename, clipcopy, pasted (live page helpers)\n  playsound, stopsound (live game sound)\n  webview, webviewclose (small browser view)\n");
    printf("Built-in words: gui, game, text, fetchimage, title, theme, background, color, width, height, frames, fps, renderfps, loop, mode, fullapp\n");
}
static int cmd_ext_new(const char *name) {
    char *base = sdup(name);
    size_t n = slen(base);
    SB b;
    char *file;
    if (n > 4 && s_endswith(base, ".rsx")) base[n - 4] = 0;
    if (RS_MKDIR("extensions") != 0) { }
    file = path_join("extensions", scat(base, ".rsx"));
    if (file_exists(file)) { printf("The file %s already exists. I did not change it.\n", file); return 1; }
    sb_init(&b);
    sb_add(&b, "# RealScript extension: "); sb_add(&b, base); sb_add(&b, "\n# Every 'command' you write here can be used in any .rs file.\n\nextension \""); sb_add(&b, base); sb_add(&b, "\"\n\ncommand hello(who)\n  say \"Hello \" + who + \"!\"\n  return who\nend\n");
    if (!write_file_text(file, sb_take(&b))) { printf("I could not make the file: %s\n", file); return 1; }
    printf("Made extension %s\nUse hello(\"Sam\") in a script placed in this folder or a folder below it.\n", file);
    return 0;
}
static int cmd_ext_install(const char *path) {
    char *text = read_file_text(path);
    char *dir, *name, *p, *slash = 0, *target;
    if (!text) { printf("I can not find the extension file: %s\n", path); return 1; }
    dir = user_ext_dir();
    make_dirs_for(dir);
    name = sdup(path);
    for (p = name; *p; p++) if (*p == '/' || *p == '\\') slash = p;
    if (slash) name = slash + 1;
    target = path_join(dir, name);
    if (!write_file_text(target, text)) { printf("I could not save the extension to: %s\n", target); return 1; }
    printf("Installed extension: %s\nIt now works in every folder. Check it with: realscript ext list\n", target);
    return 0;
}

/* ---- addcompiler: copy the compiler folder into the current folder ---- */
static int rs_copy_file_w(const char *from, const char *to) {
    FILE *fi = fopen(from, "rb"), *fo;
    char buf[65536];
    size_t n;
    if (!fi) return 0;
    fo = fopen(to, "wb");
    if (!fo) { fclose(fi); return 0; }
    while ((n = fread(buf, 1, sizeof(buf), fi)) > 0) {
        if (fwrite(buf, 1, n, fo) != n) { fclose(fi); fclose(fo); return 0; }
    }
    fclose(fi);
    return fclose(fo) == 0;
}
#ifdef _WIN32
static int rs_copy_tree_w(const char *from, const char *to) {
    WIN32_FIND_DATAA fd;
    HANDLE h;
    char *pat = path_join(from, "*");
    int ok = 1;
    RS_MKDIR(to);
    h = FindFirstFileA(pat, &fd);
    free(pat);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (seq(fd.cFileName, ".") == 0 || seq(fd.cFileName, "..") == 0) continue;
        {
            char *s = path_join(from, fd.cFileName), *d = path_join(to, fd.cFileName);
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { if (!rs_copy_tree_w(s, d)) ok = 0; }
            else if (!rs_copy_file_w(s, d)) ok = 0;
            free(s); free(d);
        }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    return ok;
}
#else
static int rs_copy_tree_w(const char *from, const char *to) {
    DIR *d = opendir(from);
    struct dirent *de;
    int ok = 1;
    if (!d) return 0;
    RS_MKDIR(to);
    while ((de = readdir(d)) != 0) {
        char *s, *t;
        struct stat st;
        if (seq(de->d_name, ".") == 0 || seq(de->d_name, "..") == 0) continue;
        s = path_join(from, de->d_name);
        t = path_join(to, de->d_name);
        if (stat(s, &st) == 0 && S_ISDIR(st.st_mode)) { if (!rs_copy_tree_w(s, t)) ok = 0; }
        else if (!rs_copy_file_w(s, t)) ok = 0;
        free(s); free(t);
    }
    closedir(d);
    return ok;
}
#endif
static int has_compiler_files(const char *dir) {
    char *a = path_join(dir, "apk/AndroidManifest.xml");
    char *b = path_join(dir, "stub-win.exe");
    int ok = file_exists(a) && file_exists(b);
    free(a); free(b);
    return ok;
}
static int same_path_w(const char *a, const char *b) {
#ifdef _WIN32
    char fa[MAX_PATH], fb[MAX_PATH];
    if (!GetFullPathNameA(a, MAX_PATH, fa, 0) || !GetFullPathNameA(b, MAX_PATH, fb, 0)) return 0;
    return _stricmp(fa, fb) == 0;
#else
    char fa[4096], fb[4096];
    if (!realpath(a, fa) || !realpath(b, fb)) return 0;
    return strcmp(fa, fb) == 0;
#endif
}
static int cmd_addcompiler(const char *argv0) {
    char *src = 0;
    char dir[1024];
#ifdef _WIN32
    {
        const char *lad = getenv("LOCALAPPDATA");
        if (lad) {
            char *c = path_join(lad, "RealScript/compiler");
            if (has_compiler_files(c)) src = c;
            if (!src) { c = path_join(lad, "RealScript/bin/compiler"); if (has_compiler_files(c)) src = c; }
        }
    }
#else
    {
        const char *hm = getenv("HOME");
        if (hm) {
            char *c = path_join(hm, ".realscript/compiler");
            if (has_compiler_files(c)) src = c;
            if (!src) { c = path_join(hm, ".local/bin/compiler"); if (has_compiler_files(c)) src = c; }
        }
    }
#endif
    if (!src) {
        path_dir(argv0, dir, sizeof(dir));
        if (seq(dir, ".") != 0) {
            char *c = path_join(dir, "compiler");
            if (has_compiler_files(c)) src = c;
            if (!src) { c = path_join(path_join(dir, ".."), "compiler"); if (has_compiler_files(c)) src = c; }
        }
    }
    if (!src && has_compiler_files("compiler")) src = sdup("compiler");
    if (!src) {
        printf("I can not find the RealScript compiler folder.\nInstall RealScript again, then try: realscript addcompiler\n");
        return 1;
    }
    if (same_path_w(src, "compiler")) {
        printf("The compiler folder is already here: ./compiler\n");
        return 0;
    }
    if (!rs_copy_tree_w(src, "compiler")) {
        printf("I could not copy the compiler folder here. Check that this folder can be written.\n");
        return 1;
    }
    printf("Added the compiler folder: ./compiler\n");
    printf("Now this works in this folder: realscript compile myfile.rs\n");
    return 0;
}

#ifndef RS_APP
#include "compiler.c"
#endif

static void print_help(void) {
    fputs(
"RealScript 1.15.4 - the easy language that makes pages and games.\n"
"\n"
"TERMINAL COMMANDS\n"
"  realscript filename.rs run     Run a .rs script\n"
"  realscript file.rsp run        Run a RealScript Studio project (2D or 3D game)\n"
"  realscript game.rse run         Run a RealScript Engine project (.rse)\n"
"  realscript run filename.rs     Run a .rs script, .rsp or .rse project (same thing)\n"
"  realscript studio [file.rsp]   Open the game editor: import 3D models, make projects\n"
"  realscript engine [file.rse]   Open RealScript Engine v2.4.0: 3D game editor and script editor\n"
"                                 (also opens .rsp projects)\n"
"  realscript agent [folder]      Open RealScript Agent: your AI helper for code and chat\n"
"  realscript usb                 Open RealUSB: make bootable USB drives and disk images (MBR/GPT)\n"
"  realscript compile file        Make an app from a .rs file or .rsp project:\n"
"                                 Windows .exe + Setup, Linux tar.gz, Android .apk\n"
"                                 It asks for the app name and Android package name\n"
"  realscript addcompiler         Copy the compiler folder here. Then 'compile' works here\n"
"  realscript check filename.rs   Only look for mistakes\n"
"  realscript repl                Chat mode: type code, see it work at once\n"
"  realscript new mygame          Make a new starter file mygame.rs\n"
"  realscript help                Show this help\n"
"  realscript version             Show the version\n"
"  realscript examples            List the example scripts\n"
"  realscript ext list            List all commands, built-in and your own\n"
"  realscript ext new boom        Make a new extension: extensions/boom.rsx\n"
"  realscript ext install f.rsx   Install an extension for every folder\n"
"\n"
"SCRIPT COMMANDS (write these in a .rs file)\n"
"  say \"Hello\"                    Print a line in the terminal\n"
"  name = ask(\"Your name?\")       Ask a question and save the answer\n"
"  gui = enabled                  Make a page and open it in an app window\n"
"  text(1) Hello                  Add a text line. The number 1-100000 sets the order\n"
"  fetchimage(2) https://...      Add an image. The number 1-100000 sets the order\n"
"  fetchfile(\"http://...\", \"file\")  Download a file from the internet and save it\n"
"  fetchaudio(\"http://...\", \"file\") Download a sound file and check that it is audio\n"
"  fetchvideo(\"http://...\", \"file\") Download a video file and check that it is video\n"
"  readfile(\"path or https://link\")  Read a text file or a web link as text\n"
"  writefile(\"file.txt\", text)   Write text to a file. Add \"append\" to add to the end\n"
"  run(\"command\")                 Run a terminal command and get its output text\n"
"  fetchvideo(2) http://...       Add a video player to the page. The number sets the order\n"
"  title = \"My Page\"              Page title\n"
"  width = 800   height = 600     Page or game size\n"
"  theme = dark   (or light)      Page colors\n"
"  background = \"#101830\"         Game background color\n"
"  color = \"#e8edf4\"              Default text color\n"
"  game = enabled                 Make a game. On Windows it opens in its own window.\n"
"  mode = \"3d\"                    Draw a 3D game (or mode = \"2d\" for flat 2D)\n"
"  when game starts ... end       Run once before the game frames\n"
"  every frame ... end            Draw one frame with the drawing commands\n"
"  frames = 300   fps = 60        How many frames to record, and how fast to play\n"
"  loop = enabled                 Play the frames again and again\n"
"  fullapp = true                 Show only the game or app. No page heading, no badge.\n"
"  mobilecontrols = true          Add touch controls on Android only: a joystick,\n"
"                                 a JUMP button (space) and a SHOOT button (left mouse).\n"
"                                 On Windows and other systems nothing is added.\n"
"                                 A live app fills the whole window, not stretched\n"
"  if ... else ... end            Pick a path. Also: if ... then ... (one line)\n"
"  repeat 10 times ... end        Loop. Also: repeat while ... end, repeat forever ... end\n"
"  for i from 1 to 10 ... end     Count. Add: step 2. Also: for x in mylist ... end\n"
"  command name(a, b) ... end     Make your own command. 'return x' gives a value back\n"
"  stop / skip / finish           Leave a loop / go to the next round / finish the game\n"
"  x = 5   name = \"Sam\"   list = [1, 2, 3]   flag = true\n"
"  Math: + - * / % ^    Compare: == != < > <= >=    Logic: and or not\n"
"  Draw 2D: rect(x,y,w,h,color)  circle(x,y,r,color)  line(x1,y1,x2,y2,color)\n"
"        pic(image number,x,y,w,h)  label(x,y,\"text\",size,color)  clear(color)\n"
"  Draw 3D: camera(x,y,z,look x,look y,look z)  box(x,y,z,w,h,d,color)\n"
"        rbox(x,y,z,w,h,d,turn,color) is a box turned around the up axis.\n"
"        ground(x1,z1,x2,z2,y,color) is a flat ground or water rectangle.\n"
"        sphere(x,y,z,r,color)  model(\"name\",x,y,z,size,turn,color)\n"
"        tri(x1,y1,z1,x2,y2,z2,x3,y3,z3,color) is one flat triangle in 3D.\n"
"        quad(x1,y1,z1,x2,y2,z2,x3,y3,z3,x4,y4,z4,color) is one flat four-sided face.\n"
"  Input (in a game): key(\"left\") is true while a key is held. Names: left right up\n"
"        down space enter or a letter like \"w\". keypressed(\"space\") is true only on the\n"
"        frame the key goes down. mousex() mousey() give the mouse point on the game.\n"
"        mousedown() is true while the mouse button is held. clicked() is true on the\n"
"        frame of a click. wheel() gives how far the mouse wheel moved this frame;\n"
"        it is positive when you scroll down. screenwidth() and screenheight() give\n"
"        the canvas size in game pixels (the window size in a fullapp live app).\n"
"        lockmouse() locks the mouse to the game after a click. unlockmouse() frees\n"
"        it. locked() is true while it is locked. movedx() and movedy() give how far\n"
"        the mouse moved this frame (mouse look). Games that use input run live\n"
"        while the window is open.\n"
"  Live game helpers (they work in a live game window or page):\n"
"        savefile(name, text) saves text to a file. asktext(q, start)\n"
"        shows a text box and gives the answer. openfile() opens a file picker.\n"
"        filedone() is true once after a file loads. filetext() gives its text.\n"
"        filename() gives its name. clipcopy(text) copies text. pasted() gives\n"
"        text the user pasted.\n"
"        playsound(\"sound.wav\") plays a sound in the game. Give a local file\n"
"        path or an http/https link (WAV or MP3). stopsound() stops it.\n"
"        webview(\"page.html\", x, y, w, h) opens a small browser view over the\n"
"        game. webviewclose() closes it.\n"
"        mobilebutton(label, x, y, size, action) adds a round touch button on\n"
"        Android when mobilecontrols is true. x, y is the button center in game\n"
"        pixels and size is its radius. action is a key name like e or space,\n"
"        or leftmouse / rightmouse. mobile() is true on Android and false on\n"
"        other systems.\n"
"        block(x,y,z,w,h,d,top,side) is a box with a top color and side colors.\n"
"        hash(x,y,seed), noise2(x,z,seed) and noise3(x,y,z,seed) help make\n"
"        procedural worlds. clamp(v,lo,hi), lerp(a,b,t), dist(x1,y1,z1,x2,y2,z2).\n"
"  Built-in commands: random(a,b) length(x) upper(s) lower(s) join(list,sep)\n"
"        split(s,sep) put(list,x) contains(x,y) number(s) str(x) abs(x) round(x)\n"
"        floor(x) ceil(x) sqrt(x) sin(x) cos(x) min(a,b) max(a,b) now() ask(prompt)\n"
"  Colors: red green blue white black yellow orange purple pink gray cyan brown\n"
"        lime navy gold skyblue teal violet silver maroon olive aqua magenta\n"
"        or any hex color like \"#ff8800\"\n"
"\n"
"EXTENSIONS\n"
"  An extension is a file with the ending .rsx. Put it in an 'extensions' folder\n"
"  next to your script, or install it with: realscript ext install myext.rsx\n"
"  Every 'command' in the .rsx file becomes a new command for every script.\n"
"\n"
"Full guide: RealScript-Guide.md\n", stdout);
}

#ifndef RS_APP
int main(int argc, char **argv) {
#ifndef _WIN32
    srand((unsigned)time(0));
#endif
    if (argc >= 0 && argv[0] && self_payload(argv[0])) return 0; /* a compiled app with a page at its end */
    g_self_argv0 = argv[0];
    if (argc < 2) {
        printf("RealScript 1.15.4\nType: realscript help\n");
        return 0;
    }
    if (seq(argv[1], "help") == 0 || seq(argv[1], "--help") == 0 || seq(argv[1], "-h") == 0) { print_help(); return 0; }
    if (seq(argv[1], "version") == 0 || seq(argv[1], "--version") == 0) { printf("RealScript 1.15.4\n"); return 0; }
    if (seq(argv[1], "agent") == 0 || seq(argv[1], "ai") == 0) return cmd_agent(argc >= 3 ? argv[2] : 0, argv[0]);
    if (seq(argv[1], "usb") == 0 || seq(argv[1], "rufus") == 0) return cmd_usb(argv[0]);
    if (seq(argv[1], "studio") == 0 || seq(argv[1], "editor") == 0) return cmd_studio(argc >= 3 ? argv[2] : 0, argv[0]);
    if (seq(argv[1], "engine") == 0) return cmd_engine(argc >= 3 ? argv[2] : 0, argv[0]);
    if (seq(argv[1], "run") == 0) {
        if (argc < 3) { printf("Which file? Type: realscript filename.rs run\n"); return 1; }
        return cmd_run_file(argv[2], argv[0]);
    }
    if (seq(argv[1], "check") == 0) {
        if (argc < 3) { printf("Which file? Type: realscript check filename.rs\n"); return 1; }
        return cmd_check(argv[2]);
    }
    if (seq(argv[1], "addcompiler") == 0) return cmd_addcompiler(argv[0]);
    if (seq(argv[1], "compile") == 0 || seq(argv[1], "build") == 0) {
        if (argc < 3) { printf("Which file? Type: realscript compile filename.rs\n"); return 1; }
        return cmd_compile(argv[2], argv[0]);
    }
    if (seq(argv[1], "new") == 0) {
        if (argc < 3) { printf("What name? Type: realscript new mygame\n"); return 1; }
        return cmd_new(argv[2]);
    }
    if (seq(argv[1], "repl") == 0) { cmd_repl(argv[0]); return 0; }
    if (seq(argv[1], "examples") == 0) { cmd_examples(argv[0]); return 0; }
    if (seq(argv[1], "ext") == 0 || seq(argv[1], "extensions") == 0) {
        if (argc >= 3 && seq(argv[2], "list") == 0) { cmd_ext_list(argv[0]); return 0; }
        if (argc >= 3 && seq(argv[2], "new") == 0) { if (argc < 4) { printf("What name? Type: realscript ext new boom\n"); return 1; } return cmd_ext_new(argv[3]); }
        if (argc >= 3 && seq(argv[2], "install") == 0) { if (argc < 4) { printf("Which file? Type: realscript ext install myext.rsx\n"); return 1; } return cmd_ext_install(argv[3]); }
        printf("Extensions: realscript ext list | ext new <name> | ext install <file.rsx>\n");
        return 1;
    }
    if (argc >= 3 && seq(argv[2], "run") == 0) return cmd_run_file(argv[1], argv[0]);
    if (s_endswith(argv[1], ".rs") || s_endswith(argv[1], ".rsp") || s_endswith(argv[1], ".rse")) { printf("To run this file, type: realscript %s run\n", argv[1]); return 1; }
    printf("I do not know '%s'. Type: realscript help\n", argv[1]);
    return 1;
}
#endif /* RS_APP */
#else /* RS_WASM */
int rs_run(const char *code) {
    Node *p;
    reset_run();
    p = compile_text(code);
    if (!had_error && p) run_program(p);
    return had_error ? 1 : 0;
}
void *rs_alloc(int n) { return malloc((size_t)n); }
#endif
