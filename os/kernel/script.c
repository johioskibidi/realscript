/* ROS (RealOS) RealScript runtime: native interpreter for RealScript apps. */
#include "os.h"

/* ---------------- values ---------------- */
enum { V_NULL, V_NUM, V_STR, V_BOOL, V_LIST };
struct Value;
struct List { int n, cap; struct Value *it; };
struct Value { int type; double num; char *str; struct List *list; };

static struct Value v_null(void) { struct Value v; v.type = V_NULL; v.num = 0; v.str = 0; v.list = 0; return v; }
static struct Value v_num(double x) { struct Value v = v_null(); v.type = V_NUM; v.num = x; return v; }
static struct Value v_bool(int b) { struct Value v = v_null(); v.type = V_BOOL; v.num = b ? 1 : 0; return v; }
static struct Value v_str(const char *s) { struct Value v = v_null(); unsigned int n = s ? strlen(s) : 0; v.type = V_STR; v.str = (char *)kmalloc((u32)n + 1); if (v.str) { if (s) memcpy(v.str, s, n); v.str[n] = 0; } return v; }
static struct Value v_strn(const char *s, int n) { struct Value v = v_null(); v.type = V_STR; v.str = (char *)kmalloc((u32)n + 1); if (v.str) { memcpy(v.str, s, (unsigned int)n); v.str[n] = 0; } return v; }
static struct Value v_list(struct List *l) { struct Value v = v_null(); v.type = V_LIST; v.list = l; return v; }
static struct List *list_new(void) { struct List *l = (struct List *)kcalloc(sizeof(struct List)); return l; }
static void list_push(struct List *l, struct Value v) {
    if (!l) return;
    if (l->n >= l->cap) {
        int nc = l->cap ? l->cap * 2 : 4;
        struct Value *ni = (struct Value *)krealloc(l->it, (u32)nc * sizeof(struct Value));
        if (!ni) return;
        l->it = ni; l->cap = nc;
    }
    l->it[l->n++] = v;
}
static int truthy(struct Value v) {
    switch (v.type) {
        case V_NUM: case V_BOOL: return v.num != 0;
        case V_STR: return v.str && v.str[0];
        case V_LIST: return v.list && v.list->n > 0;
        default: return 0;
    }
}
static double parse_num(const char *s) {
    double v = 0, sign = 1, p = 0.1;
    int frac = 0;
    if (!s) return 0;
    while (*s == ' ') s++;
    if (*s == '-') { sign = -1; s++; } else if (*s == '+') s++;
    while ((*s >= '0' && *s <= '9') || *s == '.') {
        if (*s == '.') { if (frac) break; frac = 1; s++; continue; }
        if (!frac) v = v * 10 + (*s - '0');
        else { v += (*s - '0') * p; p *= 0.1; }
        s++;
    }
    return v * sign;
}
static const char *val_str(struct Value v, char *buf, int cap) {
    if (v.type == V_STR) return v.str ? v.str : "";
    if (v.type == V_NUM) { fmt_num(v.num, buf); return buf; }
    if (v.type == V_BOOL) return v.num ? "true" : "false";
    if (v.type == V_LIST) {
        int i, pos = 0;
        pos += ksnprintf(buf + pos, cap - pos, "[");
        for (i = 0; v.list && i < v.list->n && pos < cap - 4; i++) {
            char nb[48]; const char *s;
            if (i) pos += ksnprintf(buf + pos, cap - pos, ", ");
            s = val_str(v.list->it[i], nb, sizeof(nb));
            pos += ksnprintf(buf + pos, cap - pos, "%s", s);
        }
        ksnprintf(buf + pos, cap - pos, "]");
        return buf;
    }
    return "nothing";
}
static double val_num(struct Value v, char *tmp, int cap) {
    if (v.type == V_NUM || v.type == V_BOOL) return v.num;
    if (v.type == V_STR) return parse_num(v.str);
    (void)tmp; (void)cap;
    return 0;
}
static int val_equal(struct Value a, struct Value b) {
    if ((a.type == V_NUM || a.type == V_BOOL) && (b.type == V_NUM || b.type == V_BOOL)) return a.num == b.num;
    if (a.type == V_STR && b.type == V_STR) return streq(a.str ? a.str : "", b.str ? b.str : "");
    if (a.type == V_NULL && b.type == V_NULL) return 1;
    if (a.type == V_LIST && b.type == V_LIST) {
        int i;
        if (!a.list || !b.list) return a.list == b.list;
        if (a.list->n != b.list->n) return 0;
        for (i = 0; i < a.list->n; i++) if (!val_equal(a.list->it[i], b.list->it[i])) return 0;
        return 1;
    }
    return 0;
}

/* ---------------- lexer ---------------- */
enum { TK_EOF, TK_NL, TK_NUM, TK_STR, TK_ID, TK_OP, TK_RAW };
struct Tok { int type; double num; char *str; int line; };
struct Node;
struct Command { char *name; struct Node *body; struct Node **params; int nparams; };
struct Program {
    struct Tok *toks; int ntoks;
    struct Node *top, *start;
    struct Node **frames; int nframes;
    struct Command cmds[64]; int ncmds;
    double app_w, app_h; int has_app; char app_title[48];
    int is_gui;
};
struct Node { int kind; int line; double num; char *str; struct Node *a, *b, *c, *d; struct Node **v; int nv; };
enum {
    N_NUM, N_STR, N_BOOL, N_VAR, N_LIST, N_BIN, N_NOT, N_NEG, N_CALL, N_INDEX,
    N_BLOCK, N_SET, N_SAY, N_IF, N_REPEAT, N_WHILE, N_FOREVER, N_FOR, N_FORIN,
    N_CMD, N_RETURN, N_BREAK, N_CONTINUE, N_FINISH, N_EXPR, N_FRAME, N_START, N_APP, N_PAGE
};

static char g_err[160];
static int g_has_err;
static void serr_line(int line, const char *msg) {
    if (g_has_err) return;
    g_has_err = 1;
    ksnprintf(g_err, sizeof(g_err), "Error on line %d: %s", line, msg);
}
static void serr(const char *msg) { if (!g_has_err) { g_has_err = 1; ksnprintf(g_err, sizeof(g_err), "%s", msg); } }

static struct Program *CP;
static int tp;

static int is_digit_c(int c) { return c >= '0' && c <= '9'; }
static int is_alpha_c(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
static int is_alnum_c(int c) { return is_alpha_c(c) || is_digit_c(c); }

static void lex_script(const char *text, struct Program *p) {
    int cap = 256, n = 0, line = 1;
    int i = 0, len = strlen(text);
    int at_line_start = 1, raw_pending = 0;
    const char *raw_tail = NULL;
    int raw_len = 0;
    p->toks = (struct Tok *)kmalloc((u32)cap * sizeof(struct Tok));
    while (i < len && !g_has_err) {
        char c = text[i];
        struct Tok tk;
        if (c == ' ' || c == '\t' || c == '\r') { i++; continue; }
        if (c == '\n') { tk.type = TK_NL; tk.num = 0; tk.str = 0; tk.line = line; line++; i++; goto push; }
        if (c == '#' || (c == '/' && i + 1 < len && text[i + 1] == '/')) { while (i < len && text[i] != '\n') i++; continue; }
        if (c == '.' && i + 1 < len && is_digit_c((unsigned char)text[i + 1])) {
            double v = 0, p10 = 0.1;
            i++;
            while (i < len && is_digit_c((unsigned char)text[i])) { v += (text[i] - '0') * p10; p10 *= 0.1; i++; }
            tk.type = TK_NUM; tk.num = v; tk.str = 0; tk.line = line;
            goto push;
        }
        if (c == '"') {
            char sb[256]; int sn = 0;
            int st = i;
            i++;
            while (i < len && text[i] != '"' && text[i] != '\n') {
                if (text[i] == '\\' && i + 1 < len) {
                    char e = text[i + 1];
                    if (e == 'n') sb[sn++] = '\n';
                    else if (e == 't') sb[sn++] = '\t';
                    else sb[sn++] = e;
                    i += 2;
                    continue;
                }
                if (sn < 250) sb[sn++] = text[i];
                i++;
            }
            if (i >= len || text[i] != '"') { serr_line(line, "I opened a quote but never closed it."); break; }
            i++;
            sb[sn] = 0;
            tk.type = TK_STR; tk.num = 0; tk.str = v_str(sb).str; tk.line = line;
            (void)st;
            goto push;
        }
        if (is_digit_c((unsigned char)c)) {
            double v = 0;
            if (c == '0' && i + 1 < len && (text[i + 1] == 'x' || text[i + 1] == 'X')) {
                i += 2;
                while (i < len) {
                    int h = -1;
                    char d = text[i];
                    if (d >= '0' && d <= '9') h = d - '0';
                    else if (d >= 'a' && d <= 'f') h = d - 'a' + 10;
                    else if (d >= 'A' && d <= 'F') h = d - 'A' + 10;
                    if (h < 0) break;
                    v = v * 16 + h; i++;
                }
            } else {
                while (i < len && is_digit_c((unsigned char)text[i])) { v = v * 10 + (text[i] - '0'); i++; }
                if (i < len && text[i] == '.') { double p10 = 0.1; i++; while (i < len && is_digit_c((unsigned char)text[i])) { v += (text[i] - '0') * p10; p10 *= 0.1; i++; } }
            }
            tk.type = TK_NUM; tk.num = v; tk.str = 0; tk.line = line;
            goto push;
        }
        if (is_alpha_c((unsigned char)c)) {
            int st = i;
            char *id;
            while (i < len && is_alnum_c((unsigned char)text[i])) i++;
            id = (char *)kmalloc((u32)(i - st + 1));
            memcpy(id, text + st, i - st); id[i - st] = 0;
            tk.type = TK_ID; tk.num = 0; tk.str = id; tk.line = line;
            /* Page item with a raw text line: text(1) Hello ... */
            if (at_line_start && (streq(id, "text") || streq(id, "fetchimage") || streq(id, "fetchvideo")) && i < len && text[i] == '(') {
                int j = i, depth = 0, inq = 0;
                while (j < len && text[j] != '\n') {
                    char d = text[j];
                    if (d == '"') inq = !inq;
                    else if (!inq && d == '(') depth++;
                    else if (!inq && d == ')') { depth--; if (depth == 0) { j++; break; } }
                    j++;
                }
                if (depth == 0 && j > i + 1) {
                    while (j < len && (text[j] == ' ' || text[j] == '\t')) j++;
                    if (j < len && text[j] != '\n' && text[j] != '#' && j > 0) {
                        int k = j;
                        while (k < len && text[k] != '\n') k++;
                        while (k > j && (text[k - 1] == ' ' || text[k - 1] == '\t' || text[k - 1] == '\r')) k--;
                        raw_tail = text + j; raw_len = k - j; raw_pending = 1;
                    }
                }
            }
            goto push;
        }
        {
            const char *two[] = { "==", "!=", "<=", ">=", "+=", "-=", "*=", "/=", 0 };
            const char *one = "+-*/%^()[]{},<>;=:!";
            int k, found = 0;
            for (k = 0; two[k]; k++) if (text[i] == two[k][0] && i + 1 < len && text[i + 1] == two[k][1]) {
                tk.type = TK_OP; tk.num = 0; tk.str = v_strn(two[k], 2).str; tk.line = line;
                i += 2; found = 1; break;
            }
            if (found) goto push;
            for (k = 0; one[k]; k++) if (one[k] == c) {
                tk.type = TK_OP; tk.num = 0; tk.str = v_strn(&c, 1).str; tk.line = line;
                i++; found = 1; break;
            }
            if (!found) { serr_line(line, "I do not understand this symbol."); break; }
            if (c == ')' && raw_pending && raw_tail) {
                struct Tok rtk;
                char *rs = (char *)kmalloc((u32)raw_len + 1);
                if (rs) { memcpy(rs, raw_tail, (unsigned int)raw_len); rs[raw_len] = 0; }
                if (n + 2 >= cap) { cap *= 2; { struct Tok *nt = (struct Tok *)krealloc(p->toks, (u32)cap * sizeof(struct Tok)); if (nt) p->toks = nt; } }
                p->toks[n++] = tk;
                rtk.type = TK_RAW; rtk.num = 0; rtk.str = rs; rtk.line = line;
                p->toks[n++] = rtk;
                raw_pending = 0; raw_tail = NULL; at_line_start = 0;
                while (i < len && text[i] != '\n') i++;
                continue;
            }
            goto push;
        }
    push:
        if (!g_has_err) {
            if (n >= cap) { cap *= 2; { struct Tok *nt = (struct Tok *)krealloc(p->toks, (u32)cap * sizeof(struct Tok)); if (nt) p->toks = nt; } }
            p->toks[n++] = tk;
        }
        at_line_start = (tk.type == TK_NL);
    }
    { struct Tok tk; tk.type = TK_EOF; tk.num = 0; tk.str = 0; tk.line = line;
      if (n >= cap) { struct Tok *nt = (struct Tok *)krealloc(p->toks, (u32)(cap + 1) * sizeof(struct Tok)); if (nt) p->toks = nt; }
      p->toks[n++] = tk; }
    p->ntoks = n; tp = 0;
}

/* ---------------- parser ---------------- */
static struct Tok *T(void) { return &CP->toks[tp < CP->ntoks ? tp : CP->ntoks - 1]; }
static struct Tok *Tat(int k) { int i = tp + k; if (i >= CP->ntoks) i = CP->ntoks - 1; return &CP->toks[i]; }
static int at_id(const char *s) { return T()->type == TK_ID && streq(T()->str, s); }
static int at_op(const char *s) { return T()->type == TK_OP && streq(T()->str, s); }
static int eat_id(const char *s) { if (at_id(s)) { tp++; return 1; } return 0; }
static int eat_op(const char *s) { if (at_op(s)) { tp++; return 1; } return 0; }
static void skip_nl(void) { while (T()->type == TK_NL || at_op(";")) tp++; }
static int nn_count = 0;
static struct Node *nn(int kind, int line) {
    struct Node *n = (struct Node *)kcalloc(sizeof(struct Node));
    n->kind = kind; n->line = line;
    if (++nn_count > 60000 && !g_has_err) serr_line(T()->line, "This script has too many parts.");
    return n;
}
static void nadd(struct Node *parent, struct Node *child) {
    struct Node **nv = (struct Node **)krealloc(parent->v, (u32)(parent->nv + 1) * sizeof(struct Node *));
    if (!nv) return;
    parent->v = nv;
    parent->v[parent->nv++] = child;
}
static char *expect_id(const char *what) {
    if (T()->type == TK_ID) { char *s = T()->str; tp++; return s; }
    serr_line(T()->line, what);
    return "?";
}
static void expect_end(const char *what) {
    skip_nl();
    if (!eat_id("end")) { char b[80]; ksnprintf(b, sizeof(b), "I need 'end' to close '%s'.", what); serr_line(T()->line, b); }
}
static struct Node *parse_stmt(void);
static struct Node *parse_expr(void);
static struct Node *parse_or(void);

static struct Node *parse_block(void) {
    struct Node *blk = nn(N_BLOCK, T()->line);
    int guard = 0;
    for (;;) {
        int before;
        skip_nl();
        if (g_has_err || T()->type == TK_EOF || at_id("end") || at_id("else")) break;
        before = tp;
        { struct Node *s = parse_stmt(); if (!s || g_has_err) break; nadd(blk, s); }
        if (tp == before) { serr_line(T()->line, "The parser stopped at this token."); break; }
        if (++guard > 5000) { serr_line(T()->line, "This script has too many parts."); break; }
    }
    return blk;
}
static struct Node *parse_if(void) {
    int line = T()->line;
    struct Node *n = nn(N_IF, line);
    int had_then, inline_form = 0;
    tp++;
    n->a = parse_or();
    had_then = eat_id("then");
    if (had_then && T()->type != TK_NL && T()->type != TK_EOF) inline_form = 1;
    if (inline_form) {
        struct Node *tb = nn(N_BLOCK, line);
        nadd(tb, parse_stmt());
        n->b = tb;
        if (eat_id("else")) { struct Node *eb = nn(N_BLOCK, line); nadd(eb, parse_stmt()); n->c = eb; }
        return n;
    }
    if (T()->type == TK_NL) tp++;
    n->b = parse_block();
    if (g_has_err) return n;
    if (at_id("else")) {
        tp++;
        if (at_id("if")) { struct Node *eb = nn(N_BLOCK, line); nadd(eb, parse_if()); n->c = eb; return n; }
        n->c = parse_block();
        expect_end("if");
        return n;
    }
    expect_end("if");
    return n;
}
static struct Node *mkbin(const char *op, struct Node *a, struct Node *b, int line) {
    struct Node *n = nn(N_BIN, line);
    n->str = (char *)op; n->a = a; n->b = b;
    return n;
}
static struct Node *parse_page_item(void) {
    int line = T()->line;
    int kind = at_id("text") ? 0 : (at_id("fetchimage") ? 1 : 2);
    struct Node *n = nn(N_PAGE, line);
    n->num = kind;
    tp++;
    if (!eat_op("(")) { serr_line(line, "Put a number in ( ) after 'text' or 'fetchimage'."); return n; }
    n->a = parse_or();
    if (at_op(",")) {
        nadd(n, n->a);
        while (eat_op(",")) nadd(n, parse_or());
        if (!eat_op(")")) serr_line(line, "I need a ')' here.");
        if (T()->type == TK_RAW) { n->str = T()->str; tp++; }
    } else {
        if (!eat_op(")")) serr_line(line, "I need a ')' here.");
        if (T()->type == TK_RAW) { n->str = T()->str; tp++; }
    }
    return n;
}
static struct Node *parse_stmt(void) {
    int line = T()->line;
    if (at_id("text") || at_id("fetchimage") || at_id("fetchvideo")) return parse_page_item();
    if (at_id("say")) { struct Node *n = nn(N_SAY, line); tp++; n->a = parse_or(); return n; }
    if (at_id("if")) return parse_if();
    if (at_id("repeat")) {
        struct Node *n;
        tp++;
        if (eat_id("while")) { n = nn(N_WHILE, line); n->a = parse_or(); }
        else if (eat_id("forever")) { n = nn(N_FOREVER, line); }
        else { n = nn(N_REPEAT, line); n->a = parse_or(); eat_id("times"); }
        skip_nl();
        n->d = parse_block();
        expect_end("repeat");
        return n;
    }
    if (at_id("for")) {
        char *vn;
        struct Node *n;
        tp++;
        vn = expect_id("Write a name after 'for'.");
        if (eat_id("in")) { n = nn(N_FORIN, line); n->str = vn; n->a = parse_or(); skip_nl(); n->d = parse_block(); expect_end("for"); return n; }
        n = nn(N_FOR, line); n->str = vn;
        if (!eat_id("from")) serr_line(T()->line, "Write 'for i from 1 to 10'.");
        n->a = parse_or();
        if (!eat_id("to")) serr_line(T()->line, "I need the word 'to' here.");
        n->b = parse_or();
        if (eat_id("step")) n->c = parse_or();
        skip_nl();
        n->d = parse_block();
        expect_end("for");
        return n;
    }
    if (at_id("command")) {
        struct Node *n = nn(N_CMD, line);
        struct Command *cm;
        tp++;
        n->str = expect_id("I need a name after 'command'.");
        if (eat_op("(")) {
            if (!at_op(")")) {
                for (;;) {
                    char *pn = expect_id("I need a parameter name.");
                    struct Node *pv = nn(N_VAR, T()->line); pv->str = pn; nadd(n, pv);
                    if (!eat_op(",")) break;
                }
            }
            if (!eat_op(")")) serr_line(T()->line, "I need a ')' after the command inputs.");
        }
        skip_nl();
        n->d = parse_block();
        expect_end("command");
        if (CP->ncmds < 64) {
            cm = &CP->cmds[CP->ncmds++];
            cm->name = n->str; cm->body = n->d; cm->params = n->v; cm->nparams = n->nv;
        }
        return n;
    }
    if (at_id("when")) {
        struct Node *n = nn(N_START, line);
        tp++;
        if (!eat_id("game") || !eat_id("starts")) serr_line(line, "Write 'when game starts'.");
        skip_nl(); n->d = parse_block(); expect_end("when game starts");
        CP->start = n;
        return n;
    }
    if (at_id("every")) {
        struct Node *n = nn(N_FRAME, line);
        tp++;
        if (!eat_id("frame")) serr_line(line, "Write 'every frame'.");
        skip_nl(); n->d = parse_block(); expect_end("every frame");
        {
            struct Node **nf = (struct Node **)krealloc(CP->frames, (u32)(CP->nframes + 1) * sizeof(struct Node *));
            if (nf) { CP->frames = nf; CP->frames[CP->nframes++] = n; }
        }
        CP->is_gui = 1;
        return n;
    }
    if (at_id("app")) {
        struct Node *n = nn(N_APP, line);
        int line2 = line;
        tp++;
        if (T()->type == TK_STR) { n->str = T()->str; tp++; }
        else { n->str = (char *)"RealScript app"; serr_line(line, "Put the window title in quotes after 'app'."); }
        CP->has_app = 1; CP->is_gui = 1;
        strncpy(CP->app_title, n->str, 47); CP->app_title[47] = 0;
        n->a = parse_or();
        n->b = parse_or();
        (void)line2;
        return n;
    }
    if (at_id("return")) {
        struct Node *n = nn(N_RETURN, line);
        tp++;
        if (!(T()->type == TK_NL || T()->type == TK_EOF || at_op(";") || at_id("end") || at_id("else"))) n->a = parse_or();
        return n;
    }
    if (at_id("stop")) { tp++; return nn(N_BREAK, line); }
    if (at_id("skip")) { tp++; return nn(N_CONTINUE, line); }
    if (at_id("finish")) { tp++; return nn(N_FINISH, line); }
    if (at_id("do")) { struct Node *n = nn(N_EXPR, line); tp++; n->a = parse_or(); return n; }
    if (T()->type == TK_ID && Tat(1)->type == TK_OP &&
        (streq(Tat(1)->str, "=") || streq(Tat(1)->str, "+=") || streq(Tat(1)->str, "-=") ||
         streq(Tat(1)->str, "*=") || streq(Tat(1)->str, "/="))) {
        struct Node *n = nn(N_SET, line);
        char *name = T()->str;
        char *op = Tat(1)->str;
        tp += 2;
        if (streq(name, "gui") || streq(name, "game") || streq(name, "mode")) CP->is_gui = 1;
        if (streq(op, "=")) { n->str = name; n->a = parse_or(); return n; }
        {
            struct Node *lv = nn(N_VAR, line); lv->str = name;
            struct Node *rhs = parse_or();
            const char *bop = streq(op, "+=") ? "+" : streq(op, "-=") ? "-" : streq(op, "*=") ? "*" : "/";
            n->str = name; n->a = mkbin(bop, lv, rhs, line);
        }
        return n;
    }
    { struct Node *n = nn(N_EXPR, line); n->a = parse_or(); return n; }
}
static struct Node *parse_primary(void) {
    int line = T()->line;
    struct Node *n;
    if (T()->type == TK_NUM) { n = nn(N_NUM, line); n->num = T()->num; tp++; }
    else if (T()->type == TK_STR) { n = nn(N_STR, line); n->str = T()->str; tp++; }
    else if (at_op("(")) {
        tp++;
        n = parse_or();
        if (!eat_op(")")) serr_line(line, "I need a ')' here.");
    } else if (at_op("[")) {
        tp++;
        n = nn(N_LIST, line);
        if (!at_op("]")) {
            for (;;) { nadd(n, parse_or()); if (!eat_op(",")) break; }
        }
        if (!eat_op("]")) serr_line(line, "I need a ']' here to close the list.");
    } else if (T()->type == TK_ID) {
        char *name = T()->str;
        tp++;
        if (streq(name, "true")) { n = nn(N_BOOL, line); n->num = 1; }
        else if (streq(name, "false")) { n = nn(N_BOOL, line); n->num = 0; }
        else if (at_op("(")) {
            tp++;
            n = nn(N_CALL, line); n->str = name;
            if (!at_op(")")) {
                for (;;) { nadd(n, parse_or()); if (!eat_op(",")) break; }
            }
            if (!eat_op(")")) serr_line(line, "I need a ')' here.");
        } else { n = nn(N_VAR, line); n->str = name; }
    } else {
        serr_line(line, "I expected a value here: a number, text in quotes, or a name.");
        n = nn(N_NUM, line);
        if (T()->type != TK_EOF && T()->type != TK_NL) tp++;
        return n;
    }
    while (at_op("[")) {
        struct Node *ix = nn(N_INDEX, line);
        tp++;
        ix->a = n; ix->b = parse_or();
        if (!eat_op("]")) serr_line(line, "I need a ']' here.");
        n = ix;
    }
    return n;
}
static struct Node *parse_un(void) {
    int line = T()->line;
    if (at_op("-")) { struct Node *n = nn(N_NEG, line); tp++; n->a = parse_un(); return n; }
    if (at_op("+")) { tp++; return parse_un(); }
    if (at_op("!")) { struct Node *n = nn(N_NOT, line); tp++; n->a = parse_un(); return n; }
    {
        struct Node *l = parse_primary();
        if (at_op("^")) { tp++; return mkbin("^", l, parse_un(), line); }
        return l;
    }
}
static struct Node *parse_mul(void) {
    struct Node *l = parse_un();
    while (at_op("*") || at_op("/") || at_op("%")) {
        char *op = T()->str; int line = T()->line;
        tp++;
        l = mkbin(op, l, parse_un(), line);
    }
    return l;
}
static struct Node *parse_add(void) {
    struct Node *l = parse_mul();
    while (at_op("+") || at_op("-")) {
        char *op = T()->str; int line = T()->line;
        tp++;
        l = mkbin(op, l, parse_mul(), line);
    }
    return l;
}
static struct Node *parse_cmp(void) {
    struct Node *l = parse_add();
    while (at_op("==") || at_op("!=") || at_op("<") || at_op(">") || at_op("<=") || at_op(">=")) {
        char *op = T()->str; int line = T()->line;
        tp++;
        l = mkbin(op, l, parse_add(), line);
    }
    return l;
}
static struct Node *parse_not(void) {
    int line = T()->line;
    if (at_id("not")) { struct Node *n = nn(N_NOT, line); tp++; n->a = parse_not(); return n; }
    return parse_cmp();
}
static struct Node *parse_and(void) {
    struct Node *l = parse_not();
    while (at_id("and")) { int line = T()->line; tp++; l = mkbin("and", l, parse_not(), line); }
    return l;
}
static struct Node *parse_or(void) {
    struct Node *l = parse_and();
    while (at_id("or")) { int line = T()->line; tp++; l = mkbin("or", l, parse_and(), line); }
    return l;
}
static struct Node *parse_expr(void) { return parse_or(); }

static struct Program *compile_program(const char *src) {
    struct Program *p = (struct Program *)kcalloc(sizeof(struct Program));
    g_has_err = 0; g_err[0] = 0;
    CP = p; tp = 0; nn_count = 0;
    lex_script(src, p);
    if (!g_has_err) {
        p->top = parse_block();
        skip_nl();
        if (!g_has_err && T()->type != TK_EOF) serr_line(T()->line, "I do not understand this part.");
    }
    if (g_has_err) return NULL;
    return p;
}

/* ---------------- runtime ---------------- */
typedef struct { double r, g, b, a; } RsCol;
typedef struct { const char *kind; double n[12]; u32 col, col2; double alpha; char *s; } GOp;
typedef struct { int kind; double num; char *s; } RsPage;
struct Env;
struct ScriptApp {
    struct Program *prog;
    struct Env *env;
    int started, finished, exit_req, error;
    char title[48];
    int win_w, win_h, is_gui;
    int cx, cy, cw, ch;
    int active;
    char arg[160];
    char out[8192];
    int outlen;
    int game, mode3d, loop, fullapp, fps, set_frames, renderfps;
    u32 bg, skytop, skyhor;
    int bg_set, skytop_set, skyhor_set;
    double bg_a;
    int mouse_locked;
    GOp *ops; int nops, capops;
    RsPage *pages; int npages, cappages;
};
struct Var { char *name; struct Value v; struct Var *next; };
struct Env { struct Var *vars; struct Env *parent; };

static struct ScriptApp *cur;
static struct Env *genv;
static int g_sig;
static struct Value g_ret;
static int g_steps;
enum { SIG_NONE, SIG_RETURN, SIG_BREAK, SIG_CONTINUE, SIG_FINISH, SIG_ERROR };

static struct Env *env_new(struct Env *parent) {
    struct Env *e = (struct Env *)kcalloc(sizeof(struct Env));
    e->parent = parent;
    return e;
}
static struct Var *env_find(struct Env *e, const char *name) {
    for (; e; e = e->parent) {
        struct Var *v;
        for (v = e->vars; v; v = v->next) if (streq(v->name, name)) return v;
    }
    return NULL;
}
static void env_set(struct Env *e, const char *name, struct Value val) {
    struct Var *v = env_find(e, name);
    if (v) { v->v = val; return; }
    v = (struct Var *)kcalloc(sizeof(struct Var));
    v->name = (char *)name;
    v->v = val;
    v->next = e->vars;
    e->vars = v;
}
static void env_set_global(const char *name, struct Value val) { env_set(genv, name, val); }
static void env_free(struct Env *e) {
    struct Var *v, *nx;
    if (!e) return;
    for (v = e->vars; v; v = nx) { nx = v->next; kfree(v); }
    kfree(e);
}

static void rerr(int line, const char *msg) {
    if (g_sig == SIG_ERROR) return;
    ksnprintf(g_err, sizeof(g_err), "Error on line %d: %s", line, msg);
    g_sig = SIG_ERROR;
}
static const char *app_arg(const char *path) { (void)path; return ""; }

/* colour lookup */
struct NamedColor { const char *name; u32 c; };
static const struct NamedColor ncolors[] = {
    {"white", 0xFFFFFF}, {"black", 0x000000}, {"red", 0xE84855}, {"green", 0x2ECC71}, {"blue", 0x3B82F6},
    {"yellow", 0xFACC15}, {"gold", 0xF5B301}, {"orange", 0xF97316}, {"purple", 0xA855F7}, {"pink", 0xF472B6},
    {"cyan", 0x22D3EE}, {"skyblue", 0x56CCF2}, {"navy", 0x1E3A8A}, {"gray", 0x9CA3AF}, {"grey", 0x9CA3AF},
    {"brown", 0x92400E}, {"dark", 0x1F2937}, {"light", 0xE5E7EB}, {"silver", 0xC0C0C0}, {"teal", 0x14B8A6},
    {"lime", 0x84CC16}, {"maroon", 0x7F1D1D}, {"magenta", 0xE879F9}, {"violet", 0x8B5CF6}, {"indigo", 0x6366F1},
    {"coral", 0xFF7F50}, {"salmon", 0xFA8072}, {"olive", 0x808000}, {"beige", 0xF5F5DC}, {"mint", 0x98F5E1},
    {"crimson", 0xDC143C}, {"slate", 0x64748B}, {"ivory", 0xFFFFF0}, {"turquoise", 0x40E0D0}, {"tan", 0xD2B48C}
};
static int hexval_c(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
static RsCol color_rgb(u32 rgbv) { RsCol c; c.r = (double)((rgbv >> 16) & 255); c.g = (double)((rgbv >> 8) & 255); c.b = (double)(rgbv & 255); c.a = 1.0; return c; }
static u32 color_pack(RsCol c) {
    int r = (int)(c.r + 0.5), g = (int)(c.g + 0.5), b = (int)(c.b + 0.5);
    if (r < 0) r = 0; if (r > 255) r = 255;
    if (g < 0) g = 0; if (g > 255) g = 255;
    if (b < 0) b = 0; if (b > 255) b = 255;
    return ((u32)r << 16) | ((u32)g << 8) | (u32)b;
}
static RsCol color_str(const char *s) {
    RsCol c = color_rgb(0xFFFFFF);
    const char *p = s;
    int i;
    if (!s) return c;
    while (*p == ' ' || *p == '\t') p++;
    if (*p == '#') {
        int n = 0, v[8];
        p++;
        while (*p && n < 8) { int h = hexval_c(*p); if (h < 0) break; v[n++] = h; p++; }
        if (n == 3 || n == 4) { c.r = v[0] * 17; c.g = v[1] * 17; c.b = v[2] * 17; c.a = n == 4 ? (double)v[3] * 17 / 255.0 : 1.0; return c; }
        if (n >= 6) {
            c.r = v[0] * 16 + v[1]; c.g = v[2] * 16 + v[3]; c.b = v[4] * 16 + v[5];
            c.a = n >= 8 ? (double)(v[6] * 16 + v[7]) / 255.0 : 1.0;
            return c;
        }
        return c;
    }
    if ((p[0] == 'r' || p[0] == 'R') && (p[1] == 'g' || p[1] == 'G') && (p[2] == 'b' || p[2] == 'B')) {
        int k = 0;
        double num[4] = { 0, 0, 0, 1 };
        p += 3;
        if (*p == 'a' || *p == 'A') p++;
        if (*p == '(') {
            p++;
            while (*p && *p != ')' && k < 4) {
                while (*p == ' ' || *p == ',' || *p == '\t') p++;
                if (*p == ')' || !*p) break;
                num[k++] = parse_num(p);
                while (*p && ((*p >= '0' && *p <= '9') || *p == '.' || *p == '-')) p++;
            }
        }
        if (k >= 3) {
            c.r = num[0]; c.g = num[1]; c.b = num[2]; c.a = k >= 4 ? num[3] : 1.0;
            if (c.r < 0) c.r = 0; if (c.r > 255) c.r = 255;
            if (c.g < 0) c.g = 0; if (c.g > 255) c.g = 255;
            if (c.b < 0) c.b = 0; if (c.b > 255) c.b = 255;
            if (c.a > 1.5) c.a /= 255.0;
            if (c.a < 0) c.a = 0;
            if (c.a > 1) c.a = 1;
            return c;
        }
    }
    for (i = 0; i < (int)(sizeof(ncolors) / sizeof(ncolors[0])); i++)
        if (streq(p, ncolors[i].name)) return color_rgb(ncolors[i].c);
    return c;
}
static RsCol color_from_val(struct Value v) {
    if (v.type == V_STR) return color_str(v.str);
    if (v.type == V_NUM || v.type == V_BOOL) return color_rgb((u32)v.num & 0xFFFFFF);
    return color_rgb(0xFFFFFF);
}
static struct Value eval(struct Node *n);

static void print_out(struct ScriptApp *a, const char *s) {
    int l;
    if (!a) return;
    l = (int)strlen(s);
    if (a->outlen + l + 2 >= (int)sizeof(a->out)) {
        int keep = 2048;
        if (l > keep - 2) l = keep - 2;
        memmove(a->out, a->out + a->outlen - keep, (unsigned int)keep);
        a->outlen = keep;
    }
    if (a->outlen + l + 2 >= (int)sizeof(a->out)) a->outlen = 0;
    memcpy(a->out + a->outlen, s, (unsigned int)l);
    a->outlen += l;
    a->out[a->outlen++] = '\n';
    a->out[a->outlen] = 0;
}

static struct Command *find_cmd(struct Program *p, const char *name) {
    int i;
    for (i = 0; i < p->ncmds; i++) if (streq(p->cmds[i].name, name)) return &p->cmds[i];
    return NULL;
}
static struct Value call_command(struct Command *cm, struct Value *args, int nargs, int line);
/* 1 = audio file, 2 = video file, 0 = other (checks the first bytes of the file) */
static int fetch_kind(const u8 *d, u32 n) {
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
static void fetch_default_name(const char *url, char *out, int cap) {
    const char *p = url, *last = NULL, *q;
    int i = 0;
    if (!url) url = "";
    if ((q = strstr(url, "://"))) p = q + 3;
    q = p;
    while (*q) { if (*q == '/') last = q; q++; }
    if (last && last[1]) {
        const char *s = last + 1;
        while (*s && *s != '?' && *s != '#' && i < cap - 1) {
            char c = *s++;
            if (c == '\\' || c == ':') c = '_';
            out[i++] = c;
        }
    }
    out[i] = 0;
    if (!out[0]) ksnprintf(out, cap, "download.bin");
}
static int sv_equal(struct Value a, struct Value b) {
    if (a.type == V_STR && b.type == V_STR) return streq(a.str ? a.str : "", b.str ? b.str : "");
    if ((a.type == V_STR) != (b.type == V_STR)) return 0;
    if (a.type == V_NULL && b.type == V_NULL) return 1;
    return a.num == b.num;
}
static double rs_hash01(double x, double y, double z, double s) {
    unsigned int h = (unsigned int)(long long)kfloor(x) * 374761393u;
    h += (unsigned int)(long long)kfloor(y) * 668265263u;
    h += (unsigned int)(long long)kfloor(z) * 3266489917u;
    h += (unsigned int)(long long)kfloor(s) * 2246822519u;
    h ^= h >> 13; h *= 1274126177u; h ^= h >> 16;
    return (double)h / 4294967296.0;
}
static double rs_sm(double t) { return t * t * (3.0 - 2.0 * t); }
static double rs_noise2(double x, double z, double s) {
    double ix = kfloor(x), iz = kfloor(z), fx = x - ix, fz = z - iz;
    double u = rs_sm(fx), v = rs_sm(fz);
    double a = rs_hash01(ix, iz, 0, s), b = rs_hash01(ix + 1, iz, 0, s);
    double c = rs_hash01(ix, iz + 1, 0, s), d = rs_hash01(ix + 1, iz + 1, 0, s);
    double val = (a + (b - a) * u) * (1 - v) + (c + (d - c) * u) * v;
    return val * 2 - 1;
}
static double rs_noise3(double x, double y, double z, double s) {
    double ix = kfloor(x), iy = kfloor(y), iz = kfloor(z);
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
static char rs_clipboard[1024];
static struct Value asktext_box(const char *question, const char *start) {
    char buf[160];
    int n = 0;
    if (start) { while (start[n] && n < 150) { buf[n] = start[n]; n++; } }
    buf[n] = 0;
    for (;;) {
        int ev, x = cur->cx + 24, y = cur->cy + cur->ch - 92, w = cur->cw - 48;
        gfx_noclip();
        if (w < 200) w = 200;
        gfx_fill(x, y, w, 72, 0x0E2630);
        gfx_fill(x, y, w, 1, 0x7FE6EA); gfx_fill(x, y + 71, w, 1, 0x7FE6EA);
        gfx_fill(x, y, 1, 72, 0x7FE6EA); gfx_fill(x + w - 1, y, 1, 72, 0x7FE6EA);
        gfx_text_limit(x + 10, y + 8, question ? question : "Type:", 1, 0x7FE6EA, x + w - 10);
        gfx_fill(x + 8, y + 30, w - 16, 30, 0x07131A);
        gfx_text_limit(x + 14, y + 37, buf, 1, 0xDDEFF2, x + w - 14);
        gfx_fill(x + 14 + n * 8, y + 38, 7, 15, 0x7FE6EA);
        gfx_present();
        input_frame_end();
        while ((ev = key_pop_event())) {
            if (ev == '\n' || ev == '\r') return v_str(buf);
            if (ev == 27 || ev == KM_ESCAPE) return v_str("");
            if (ev == KM_BACKSPACE || ev == 8) { if (n > 0) buf[--n] = 0; }
            else if (ev >= 32 && ev < 127 && n < 150) { buf[n++] = (char)ev; buf[n] = 0; }
        }
        hlt();
    }
}
/* ---------------- RealScript engine renderer (2D + 3D) ---------------- */
static int rs_ox, rs_oy, rs_w, rs_h;
static RsCol rs_fog = {0, 0, 0, 1};
static void rs_pixel_blend(int x, int y, RsCol c) {
    u32 *row, *p;
    if (x < 0 || y < 0 || x >= rs_w || y >= rs_h || c.a <= 0.002) return;
    row = gfx_target_row(rs_oy + y);
    if (!row) return;
    p = &row[rs_ox + x];
    if (c.a >= 0.998) { *p = gfx_pack_rgb(color_pack(c)); return; }
    {
        int ia = (int)(c.a * 256.0 + 0.5), na = 256 - ia;
        u32 o = gfx_unpack_rgb(*p);
        int rr = ((int)(c.r * ia + 0.5) + (int)((o >> 16) & 255) * na + 128) >> 8;
        int gg = ((int)(c.g * ia + 0.5) + (int)((o >> 8) & 255) * na + 128) >> 8;
        int bb = ((int)(c.b * ia + 0.5) + (int)(o & 255) * na + 128) >> 8;
        *p = gfx_pack_rgb(((u32)rr << 16) | ((u32)gg << 8) | (u32)bb);
    }
}
static void rs_span(double xa, double xb, int y, RsCol c) {
    int x0, x1, x;
    u32 *row;
    if (y < 0 || y >= rs_h || c.a <= 0.002) return;
    if (xa > xb) { double t = xa; xa = xb; xb = t; }
    x0 = (int)kfloor(xa + 0.5); x1 = (int)kfloor(xb + 0.5);
    if (x0 < 0) x0 = 0; if (x1 > rs_w) x1 = rs_w;
    if (x1 <= x0) return;
    row = gfx_target_row(rs_oy + y);
    if (!row) return;
    row += rs_ox;
    if (c.a >= 0.998) {
        u32 p = gfx_pack_rgb(color_pack(c));
        for (x = x0; x < x1; x++) row[x] = p;
    } else {
        int ia = (int)(c.a * 256.0 + 0.5), na = 256 - ia;
        int pr = (int)(c.r * ia + 0.5), pg = (int)(c.g * ia + 0.5), pb = (int)(c.b * ia + 0.5);
        for (x = x0; x < x1; x++) {
            u32 o = gfx_unpack_rgb(row[x]);
            int rr = (pr + (int)((o >> 16) & 255) * na + 128) >> 8;
            int gg = (pg + (int)((o >> 8) & 255) * na + 128) >> 8;
            int bb = (pb + (int)(o & 255) * na + 128) >> 8;
            row[x] = gfx_pack_rgb(((u32)rr << 16) | ((u32)gg << 8) | (u32)bb);
        }
    }
}
static void rs_fill_rect(double x, double y, double w, double h, RsCol c) {
    int x0, x1, y0, y1, yy;
    if (w < 0) { x += w; w = -w; }
    if (h < 0) { y += h; h = -h; }
    x0 = (int)kfloor(x + 0.5); x1 = (int)kfloor(x + w + 0.5);
    y0 = (int)kfloor(y + 0.5); y1 = (int)kfloor(y + h + 0.5);
    if (x0 < 0) x0 = 0; if (x1 > rs_w) x1 = rs_w;
    if (y0 < 0) y0 = 0; if (y1 > rs_h) y1 = rs_h;
    if (x1 <= x0 || y1 <= y0) return;
    for (yy = y0; yy < y1; yy++) rs_span(x0, x1, yy, c);
}
static void rs_fill_circle(double cx, double cy, double r, RsCol c) {
    int y0, y1, y;
    if (r <= 0) return;
    y0 = (int)kfloor(cy - r); y1 = (int)(-kfloor(-(cy + r)));
    if (y0 < 0) y0 = 0; if (y1 > rs_h) y1 = rs_h;
    for (y = y0; y < y1; y++) {
        double dy = (double)y + 0.5 - cy;
        double d2 = r * r - dy * dy;
        if (d2 <= 0) continue;
        { double dx = ksqrt(d2); rs_span(cx - dx, cx + dx, y, c); }
    }
}
static void rs_fill_poly(const double *pts, int n, RsCol c) {
    int i, y, y0, y1;
    double miny = 1e18, maxy = -1e18;
    double ey0[64], ey1[64], ex0[64], edx[64];
    if (n < 3 || n > 64 || c.a <= 0.002) return;
    for (i = 0; i < n; i++) {
        double yy = pts[i * 2 + 1];
        if (yy < miny) miny = yy;
        if (yy > maxy) maxy = yy;
    }
    y0 = (int)kfloor(miny); y1 = (int)(-kfloor(-maxy));
    if (y0 < 0) y0 = 0; if (y1 > rs_h) y1 = rs_h;
    if (y1 <= y0) return;
    for (i = 0; i < n; i++) {
        int j = (i + 1) % n;
        double ax = pts[i * 2], ay = pts[i * 2 + 1], bx = pts[j * 2], by = pts[j * 2 + 1];
        if (ay == by) { ey0[i] = 1.0; ey1[i] = 0.0; ex0[i] = 0.0; edx[i] = 0.0; }
        else {
            double dy = by - ay;
            ey0[i] = ay < by ? ay : by;
            ey1[i] = ay < by ? by : ay;
            ex0[i] = ay < by ? ax : bx;
            edx[i] = (bx - ax) / dy;
        }
    }
    for (y = y0; y < y1; y++) {
        double sy = (double)y + 0.5;
        double xs[64];
        int nx = 0, a, b;
        for (i = 0; i < n; i++) {
            if (sy >= ey0[i] && sy < ey1[i]) { if (nx < 64) xs[nx++] = ex0[i] + (sy - ey0[i]) * edx[i]; }
        }
        for (a = 1; a < nx; a++) {
            double v = xs[a]; b = a - 1;
            while (b >= 0 && xs[b] > v) { xs[b + 1] = xs[b]; b--; }
            xs[b + 1] = v;
        }
        for (i = 0; i + 1 < nx; i += 2) rs_span(xs[i], xs[i + 1], y, c);
    }
}
static void rs_fill_line(double x1, double y1, double x2, double y2, RsCol c, double hw) {
    double dx = x2 - x1, dy = y2 - y1, len, nx, ny, q[8];
    if (c.a <= 0.002) return;
    if (dx == 0 && dy == 0) return;
    len = ksqrt(dx * dx + dy * dy);
    if (hw < 0.5) hw = 0.5;
    nx = -dy / len * hw; ny = dx / len * hw;
    q[0] = x1 + nx; q[1] = y1 + ny;
    q[2] = x2 + nx; q[3] = y2 + ny;
    q[4] = x2 - nx; q[5] = y2 - ny;
    q[6] = x1 - nx; q[7] = y1 - ny;
    rs_fill_poly(q, 4, c);
}
static void rs_fill_roundrect(double x, double y, double w, double h, double r, RsCol c) {
    int y0, y1, yy;
    double rr;
    if (w <= 0 || h <= 0 || c.a <= 0.002) return;
    rr = r; if (rr > w / 2) rr = w / 2; if (rr > h / 2) rr = h / 2; if (rr < 0) rr = 0;
    y0 = (int)kfloor(y); y1 = (int)(-kfloor(-(y + h)));
    if (y0 < 0) y0 = 0; if (y1 > rs_h) y1 = rs_h;
    for (yy = y0; yy < y1; yy++) {
        double sy = (double)yy + 0.5, inset = 0;
        if (sy < y + rr && rr > 0) {
            double d = (y + rr) - sy;
            double v = rr * rr - d * d;
            inset = rr - (v > 0 ? ksqrt(v) : 0);
        } else if (sy > y + h - rr && rr > 0) {
            double d = sy - (y + h - rr);
            double v = rr * rr - d * d;
            inset = rr - (v > 0 ? ksqrt(v) : 0);
        }
        rs_span(x + inset, x + w - inset, yy, c);
    }
}
static void rs_draw_ring(double cx, double cy, double r, RsCol c) {
    int x, y, err;
    if (r < 0) return;
    x = (int)(r + 0.5); y = 0; err = 1 - x;
    while (x >= y) {
        int px[8], py[8], k;
        px[0] = (int)cx + x; py[0] = (int)cy + y; px[1] = (int)cx - x; py[1] = (int)cy + y;
        px[2] = (int)cx + x; py[2] = (int)cy - y; px[3] = (int)cx - x; py[3] = (int)cy - y;
        px[4] = (int)cx + y; py[4] = (int)cy + x; px[5] = (int)cx - y; py[5] = (int)cy + x;
        px[6] = (int)cx + y; py[6] = (int)cy - x; px[7] = (int)cx - y; py[7] = (int)cy - x;
        for (k = 0; k < 8; k++) rs_pixel_blend(px[k], py[k], c);
        y++;
        if (err < 0) err += 2 * y + 1; else { x--; err += 2 * (y - x) + 1; }
    }
}
static void rs_draw_text(double x, double y, const char *txt, double size, RsCol c) {
    int sc;
    if (!txt || !txt[0]) return;
    if (size <= 0) size = 18;
    sc = (int)(size / 16.0 + 0.5);
    if (sc < 1) sc = 1; if (sc > 6) sc = 6;
    gfx_text(rs_ox + (int)x, rs_oy + (int)y, txt, sc, color_pack(c));
}

/* ---- 3D scene ---- */
typedef struct { double p[12]; int n; RsCol c; double d; } RsPoly;
typedef struct { double x, y, r, d; RsCol cl, cm, cd; } RsBall;
typedef struct { double pts[16]; int n; RsCol c; double d; } RsFill;
typedef struct { int ball; int idx; double d; } RsDraw;
static RsPoly *rs_polys = 0; static int rs_npolys = 0, rs_cappolys = 0;
static RsBall *rs_balls = 0; static int rs_nballs = 0, rs_capballs = 0;
static RsFill *rs_fills = 0; static int rs_nfills = 0, rs_capfills = 0;
static double rs_vc[3], rs_vr[3], rs_vu[3], rs_vfw[3], rs_vf, rs_vhw, rs_vhh;
static double rs_light[3] = { -0.4, 0.85, 0.35 };
static double rs_nrm(double *v) {
    double l = ksqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (l < 1e-9) return 0;
    v[0] /= l; v[1] /= l; v[2] /= l;
    return 1;
}
static RsCol rs_shade(RsCol c, double f) {
    RsCol o;
    o.r = c.r * f; if (o.r > 255) o.r = 255; if (o.r < 0) o.r = 0;
    o.g = c.g * f; if (o.g > 255) o.g = 255; if (o.g < 0) o.g = 0;
    o.b = c.b * f; if (o.b > 255) o.b = 255; if (o.b < 0) o.b = 0;
    o.a = 1.0;
    return o;
}
static RsCol rs_fog_col(RsCol c, double dep) {
    double t = (dep - 45.0) / 280.0, tt;
    RsCol o;
    if (t <= 0) return c;
    if (t > 0.72) t = 0.72;
    tt = t;
    o.r = c.r + (rs_fog.r - c.r) * tt;
    o.g = c.g + (rs_fog.g - c.g) * tt;
    o.b = c.b + (rs_fog.b - c.b) * tt;
    o.a = 1.0;
    return o;
}
static void rs_push_poly(const double *p, int n, RsCol c, double d) {
    RsPoly *po; int i;
    if (rs_npolys >= rs_cappolys) {
        rs_cappolys = rs_cappolys ? rs_cappolys * 2 : 1024;
        rs_polys = (RsPoly *)krealloc(rs_polys, (u32)rs_cappolys * sizeof(RsPoly));
        if (!rs_polys) { rs_cappolys = 0; return; }
    }
    po = &rs_polys[rs_npolys++];
    for (i = 0; i < n * 3 && i < 12; i++) po->p[i] = p[i];
    po->n = n; po->c = c; po->d = d;
}
static void rs_push_ball(double x, double y, double r, double d, RsCol cl, RsCol cm, RsCol cd) {
    RsBall *b;
    if (rs_nballs >= rs_capballs) {
        rs_capballs = rs_capballs ? rs_capballs * 2 : 256;
        rs_balls = (RsBall *)krealloc(rs_balls, (u32)rs_capballs * sizeof(RsBall));
        if (!rs_balls) { rs_capballs = 0; return; }
    }
    b = &rs_balls[rs_nballs++];
    b->x = x; b->y = y; b->r = r; b->d = d; b->cl = cl; b->cm = cm; b->cd = cd;
}
static void rs_push_fill(const double *pts, int n, RsCol c, double d) {
    RsFill *f; int i;
    if (rs_nfills >= rs_capfills) {
        rs_capfills = rs_capfills ? rs_capfills * 2 : 1024;
        rs_fills = (RsFill *)krealloc(rs_fills, (u32)rs_capfills * sizeof(RsFill));
        if (!rs_fills) { rs_capfills = 0; return; }
    }
    f = &rs_fills[rs_nfills++];
    for (i = 0; i < n && i < 8; i++) { f->pts[i * 2] = pts[i * 2]; f->pts[i * 2 + 1] = pts[i * 2 + 1]; }
    f->n = n; f->c = c; f->d = d;
}
static void rs_add_box(RsCol col, RsCol topcol, int has_top, double x, double y, double z, double sx, double sy, double sz, double rot) {
    static const double bxc[8][3] = {
        {-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}
    };
    static const double bxf[6][7] = {
        {1,0,0, 1,2,6,5}, {-1,0,0, 0,4,7,3}, {0,1,0, 3,7,6,2},
        {0,-1,0, 0,1,5,4}, {0,0,1, 4,5,6,7}, {0,0,-1, 0,3,2,1}
    };
    double ca = 1, sa = 0, hx = sx / 2, hy = sy / 2, hz = sz / 2, w[8][3];
    int k, f;
    if (rot) { double ra = rot * 3.141592653589793 / 180.0; ca = kcos(ra); sa = ksin(ra); }
    for (k = 0; k < 8; k++) {
        double lx = bxc[k][0] * hx, lz = bxc[k][2] * hz;
        w[k][0] = lx * ca + lz * sa + x;
        w[k][1] = bxc[k][1] * hy + y;
        w[k][2] = -lx * sa + lz * ca + z;
    }
    for (f = 0; f < 6; f++) {
        double nx = bxf[f][0] * ca + bxf[f][2] * sa, ny = bxf[f][1], nz = -bxf[f][0] * sa + bxf[f][2] * ca;
        int i0 = (int)bxf[f][3], i1 = (int)bxf[f][4], i2 = (int)bxf[f][5], i3 = (int)bxf[f][6];
        double lam, dep, fx, fy, fz, p[12];
        RsCol fc;
        if (nx * (rs_vc[0] - w[i0][0]) + ny * (rs_vc[1] - w[i0][1]) + nz * (rs_vc[2] - w[i0][2]) <= 0) continue;
        lam = nx * rs_light[0] + ny * rs_light[1] + nz * rs_light[2];
        if (lam < 0) lam = 0;
        if (lam > 1) lam = 1;
        fx = (w[i0][0] + w[i1][0] + w[i2][0] + w[i3][0]) * 0.25;
        fy = (w[i0][1] + w[i1][1] + w[i2][1] + w[i3][1]) * 0.25;
        fz = (w[i0][2] + w[i1][2] + w[i2][2] + w[i3][2]) * 0.25;
        dep = (fx - rs_vc[0]) * rs_vfw[0] + (fy - rs_vc[1]) * rs_vfw[1] + (fz - rs_vc[2]) * rs_vfw[2];
        p[0] = w[i0][0]; p[1] = w[i0][1]; p[2] = w[i0][2];
        p[3] = w[i1][0]; p[4] = w[i1][1]; p[5] = w[i1][2];
        p[6] = w[i2][0]; p[7] = w[i2][1]; p[8] = w[i2][2];
        p[9] = w[i3][0]; p[10] = w[i3][1]; p[11] = w[i3][2];
        fc = (f == 2 && has_top) ? topcol : col;
        rs_push_poly(p, 4, rs_shade(fc, 0.44 + 0.68 * lam), dep);
    }
}
static void rs_add_sphere(RsCol c, double x, double y, double z, double r) {
    double dx = x - rs_vc[0], dy = y - rs_vc[1], dz = z - rs_vc[2];
    double cx = dx * rs_vr[0] + dy * rs_vr[1] + dz * rs_vr[2];
    double cy = dx * rs_vu[0] + dy * rs_vu[1] + dz * rs_vu[2];
    double cz = dx * rs_vfw[0] + dy * rs_vfw[1] + dz * rs_vfw[2];
    double px, py, rad;
    if (cz < 0.3) return;
    px = rs_vhw + cx / cz * rs_vf;
    py = rs_vhh - cy / cz * rs_vf;
    rad = r * rs_vf / cz;
    if (rad < 0.4 || px + rad < 0 || px - rad > rs_w || py + rad < 0 || py - rad > rs_h) return;
    rs_push_ball(px, py, rad, cz, rs_shade(c, 1.32), rs_shade(c, 0.95), rs_shade(c, 0.56));
}
static void rs_add_face(RsCol c, const double *p, int n) {
    double ux = p[3] - p[0], uy = p[4] - p[1], uz = p[5] - p[2];
    double vx = p[6] - p[0], vy = p[7] - p[1], vz = p[8] - p[2];
    double nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
    double nl = ksqrt(nx * nx + ny * ny + nz * nz), lam, cx = 0, cy = 0, cz = 0, dep;
    int i;
    if (nl < 1e-9) return;
    lam = (nx * rs_light[0] + ny * rs_light[1] + nz * rs_light[2]) / nl;
    if (lam < 0) lam = -lam;
    for (i = 0; i < n; i++) { cx += p[i * 3]; cy += p[i * 3 + 1]; cz += p[i * 3 + 2]; }
    cx /= n; cy /= n; cz /= n;
    dep = (cx - rs_vc[0]) * rs_vfw[0] + (cy - rs_vc[1]) * rs_vfw[1] + (cz - rs_vc[2]) * rs_vfw[2];
    rs_push_poly(p, n, rs_shade(c, 0.62 + 0.48 * lam), dep);
}
static int rs_clip_project(const double *cs, int n, double *out) {
    double cx[16], cy[16], cz[16];
    int i, nc = 0;
    double x0 = 1e18, x1 = -1e18, y0 = 1e18, y1 = -1e18;
    for (i = 0; i < n; i++) {
        double ax = cs[i * 3], ay = cs[i * 3 + 1], az = cs[i * 3 + 2];
        int j = (i + 1) % n;
        double bx = cs[j * 3], by = cs[j * 3 + 1], bz = cs[j * 3 + 2];
        int ina = az >= 0.2, inb = bz >= 0.2;
        if (ina) { if (nc < 16) { cx[nc] = ax; cy[nc] = ay; cz[nc] = az; nc++; } }
        if (ina != inb) {
            double t = (0.2 - az) / (bz - az);
            if (nc < 16) { cx[nc] = ax + (bx - ax) * t; cy[nc] = ay + (by - ay) * t; cz[nc] = 0.2; nc++; }
        }
    }
    if (nc < 3) return 0;
    for (i = 0; i < nc; i++) {
        double sx = rs_vhw + cx[i] / cz[i] * rs_vf;
        double sy = rs_vhh - cy[i] / cz[i] * rs_vf;
        out[i * 2] = sx; out[i * 2 + 1] = sy;
        if (sx < x0) x0 = sx; if (sx > x1) x1 = sx;
        if (sy < y0) y0 = sy; if (sy > y1) y1 = sy;
    }
    if (x1 < 0 || x0 > rs_w || y1 < 0 || y0 > rs_h) return 0;
    return nc;
}
static RsCol op_col(GOp *o) { RsCol c = color_rgb(o->col); c.a = o->alpha; return c; }
static void rs_ground(GOp *o) {
    RsCol raw = op_col(o);
    double x1 = o->n[0], z1 = o->n[1], x2 = o->n[2], z2 = o->n[3], gy = o->n[4];
    double ex = x2 - x1, ez = z2 - z1, cs[12], pts[16];
    int n;
    double dx1 = x1 - rs_vc[0], dy1 = gy - rs_vc[1], dz1 = z1 - rs_vc[2];
    double ax = dx1 * rs_vr[0] + dy1 * rs_vr[1] + dz1 * rs_vr[2];
    double ay = dx1 * rs_vu[0] + dy1 * rs_vu[1] + dz1 * rs_vu[2];
    double az = dx1 * rs_vfw[0] + dy1 * rs_vfw[1] + dz1 * rs_vfw[2];
    double szx = ez * rs_vr[2], szy = ez * rs_vu[2], szz = ez * rs_vfw[2];
    double sxx = ex * rs_vr[0], sxy = ex * rs_vu[0], sxz = ex * rs_vfw[0];
    cs[0] = ax; cs[1] = ay; cs[2] = az;
    cs[3] = ax + szx; cs[4] = ay + szy; cs[5] = az + szz;
    cs[6] = ax + szx + sxx; cs[7] = ay + szy + sxy; cs[8] = az + szz + sxz;
    cs[9] = ax + sxx; cs[10] = ay + sxy; cs[11] = az + sxz;
    n = rs_clip_project(cs, 4, pts);
    if (n < 3) return;
    raw.a = 1.0;
    rs_fill_poly(pts, n, raw);
}
static void rs_draw_ball(const RsBall *b) {
    int x0 = (int)kfloor(b->x - b->r), x1 = (int)(-kfloor(-(b->x + b->r)));
    int y0 = (int)kfloor(b->y - b->r), y1 = (int)(-kfloor(-(b->y + b->r)));
    int xx, yy;
    double gx = b->x - b->r * 0.32, gy = b->y - b->r * 0.36, r0 = b->r * 0.08;
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
    if (x1 > rs_w) x1 = rs_w; if (y1 > rs_h) y1 = rs_h;
    for (yy = y0; yy < y1; yy++) {
        for (xx = x0; xx < x1; xx++) {
            double dx = (double)xx + 0.5 - b->x, dy = (double)yy + 0.5 - b->y;
            double ddx, ddy, dd, t;
            RsCol c;
            if (dx * dx + dy * dy > b->r * b->r) continue;
            ddx = (double)xx + 0.5 - gx; ddy = (double)yy + 0.5 - gy;
            dd = ksqrt(ddx * ddx + ddy * ddy);
            t = (dd - r0) / (b->r - r0);
            if (t < 0) t = 0; if (t > 1) t = 1;
            if (t < 0.55) {
                double u = t / 0.55;
                c.r = b->cl.r + (b->cm.r - b->cl.r) * u;
                c.g = b->cl.g + (b->cm.g - b->cl.g) * u;
                c.b = b->cl.b + (b->cm.b - b->cl.b) * u;
            } else {
                double u = (t - 0.55) / 0.45;
                c.r = b->cm.r + (b->cd.r - b->cm.r) * u;
                c.g = b->cm.g + (b->cd.g - b->cm.g) * u;
                c.b = b->cm.b + (b->cd.b - b->cm.b) * u;
            }
            c.a = 1.0;
            rs_pixel_blend(xx, yy, c);
        }
    }
}
static void rs_sky(RsCol bcg, int have_top, RsCol topcol, int have_hor, RsCol horcol,
                   const double *fw, const double *rt, const double *up) {
    RsCol top, hz;
    double hfw[3], hdz, hdy, hy;
    int lim, y;
    (void)rt;
    if (have_top) top = topcol;
    else { top.r = bcg.r * 0.4; top.g = bcg.g * 0.55; top.b = bcg.b * 0.95; top.a = 1; }
    if (have_hor) { hz = horcol; bcg = horcol; }
    else {
        hz.r = bcg.r * 1.22 + 42; if (hz.r > 255) hz.r = 255;
        hz.g = bcg.g * 1.12 + 28; if (hz.g > 255) hz.g = 255;
        hz.b = bcg.b * 1.05 + 12; if (hz.b > 255) hz.b = 255;
        hz.a = 1;
    }
    rs_fog = hz; rs_fog.a = 1;
    hfw[0] = fw[0]; hfw[1] = 0; hfw[2] = fw[2];
    if (!rs_nrm(hfw)) { hfw[0] = 0; hfw[1] = 0; hfw[2] = 1; }
    hdz = hfw[0] * fw[0] + hfw[2] * fw[2];
    hdy = hfw[0] * up[0] + hfw[1] * up[1] + hfw[2] * up[2];
    hy = hdz > 0.05 ? (double)rs_h / 2.0 - hdy / hdz * rs_vf : (double)rs_h * 0.5;
    if (hy < rs_h * 0.1) hy = rs_h * 0.1;
    if (hy > rs_h * 0.98) hy = rs_h * 0.98;
    lim = (int)hy + 1;
    if (lim > rs_h) lim = rs_h;
    for (y = 0; y < rs_h; y++) {
        RsCol c;
        if (y < lim) {
            double t = hy > 0 ? (double)y / hy : 0;
            if (t <= 0.58) {
                double q = t / 0.58;
                c.r = top.r + (bcg.r - top.r) * q;
                c.g = top.g + (bcg.g - top.g) * q;
                c.b = top.b + (bcg.b - top.b) * q;
            } else {
                double q = (t - 0.58) / 0.42;
                c.r = bcg.r + (hz.r - bcg.r) * q;
                c.g = bcg.g + (hz.g - bcg.g) * q;
                c.b = bcg.b + (hz.b - bcg.b) * q;
            }
        } else { c = hz; }
        c.a = 1.0;
        rs_span(0, rs_w, y, c);
    }
    {
        double sd[3] = { 0.35, 0.5, 0.72 }, sx2, sy2, sz2, spx, spy, sr;
        if (rs_nrm(sd)) {
            sx2 = sd[0] * rt[0] + sd[1] * rt[1] + sd[2] * rt[2];
            sy2 = sd[0] * up[0] + sd[1] * up[1] + sd[2] * up[2];
            sz2 = sd[0] * fw[0] + sd[1] * fw[1] + sd[2] * fw[2];
            if (sz2 > 0.05) {
                spx = rs_w / 2.0 + sx2 / sz2 * rs_vf;
                spy = rs_h / 2.0 - sy2 / sz2 * rs_vf;
                sr = rs_h * 0.028; if (sr < 6.0) sr = 6.0;
                rs_fill_circle(spx, spy, sr, color_rgb(0xFFFBE8));
            }
        }
    }
}
static void rs_sort_draw(RsDraw *d, int n) {
    int gap, i, j;
    for (gap = n / 2; gap > 0; gap /= 2) {
        for (i = gap; i < n; i++) {
            RsDraw key = d[i];
            for (j = i; j >= gap && d[j - gap].d < key.d; j -= gap) d[j] = d[j - gap];
            d[j] = key;
        }
    }
}
static void rs_render_3d(struct ScriptApp *a) {
    double cam[6] = { 0, 4, 12, 0, 1, 0 };
    GOp **grounds = 0;
    int ngrounds = 0, capgrounds = 0;
    RsCol bg;
    RsDraw *draw = 0;
    int ndraw = 0, capdraw = 0;
    double fw[3], rt[3], up[3];
    int i, k;
    bg = color_rgb(a->bg_set ? a->bg : 0x000000); bg.a = a->bg_set ? a->bg_a : 1.0;
    for (i = 0; i < a->nops; i++) {
        GOp *o = &a->ops[i];
        if (streq(o->kind, "camera")) { for (k = 0; k < 6; k++) cam[k] = o->n[k]; }
        else if (streq(o->kind, "clear")) { bg = op_col(o); bg.a = 1.0; }
    }
    rs_vc[0] = cam[0]; rs_vc[1] = cam[1]; rs_vc[2] = cam[2];
    fw[0] = cam[3] - cam[0]; fw[1] = cam[4] - cam[1]; fw[2] = cam[5] - cam[2];
    if (!rs_nrm(fw)) { fw[0] = 0; fw[1] = 0; fw[2] = 1; }
    rt[0] = -fw[2]; rt[1] = 0; rt[2] = fw[0];
    if (!rs_nrm(rt)) { rt[0] = 1; rt[1] = 0; rt[2] = 0; }
    up[0] = rt[1] * fw[2] - rt[2] * fw[1];
    up[1] = rt[2] * fw[0] - rt[0] * fw[2];
    up[2] = rt[0] * fw[1] - rt[1] * fw[0];
    rs_vr[0] = rt[0]; rs_vr[1] = rt[1]; rs_vr[2] = rt[2];
    rs_vu[0] = up[0]; rs_vu[1] = up[1]; rs_vu[2] = up[2];
    rs_vfw[0] = fw[0]; rs_vfw[1] = fw[1]; rs_vfw[2] = fw[2];
    rs_light[0] = -0.4; rs_light[1] = 0.85; rs_light[2] = 0.35; rs_nrm(rs_light);
    rs_vhw = rs_w / 2.0; rs_vhh = rs_h / 2.0; rs_vf = rs_h * 0.866;
    rs_sky(bg, a->skytop_set, color_rgb(a->skytop), a->skyhor_set, color_rgb(a->skyhor), fw, rt, up);

    rs_npolys = 0; rs_nballs = 0; rs_nfills = 0;
    for (i = 0; i < a->nops; i++) {
        GOp *o = &a->ops[i];
        if (streq(o->kind, "ground")) {
            if (ngrounds >= capgrounds) {
                capgrounds = capgrounds ? capgrounds * 2 : 64;
                grounds = (GOp **)krealloc(grounds, (u32)capgrounds * sizeof(GOp *));
                if (!grounds) { capgrounds = 0; break; }
            }
            grounds[ngrounds++] = o;
        }
        else if (streq(o->kind, "rbox")) { RsCol c = op_col(o); c.a = 1; rs_add_box(c, c, 0, o->n[0], o->n[1], o->n[2], o->n[3], o->n[4], o->n[5], o->n[6]); }
        else if (streq(o->kind, "box")) { RsCol c = op_col(o); c.a = 1; rs_add_box(c, c, 0, o->n[0], o->n[1], o->n[2], o->n[3], o->n[4], o->n[5], 0); }
        else if (streq(o->kind, "block")) {
            RsCol tc = color_rgb(o->col); RsCol sc = color_rgb(o->col2);
            rs_add_box(sc, tc, 1, o->n[0], o->n[1], o->n[2], o->n[3], o->n[4], o->n[5], 0);
        }
        else if (streq(o->kind, "sphere")) { RsCol c = op_col(o); rs_add_sphere(c, o->n[0], o->n[1], o->n[2], o->n[3]); }
        else if (streq(o->kind, "tri")) { RsCol c = op_col(o); rs_add_face(c, o->n, 3); }
        else if (streq(o->kind, "quad")) { RsCol c = op_col(o); rs_add_face(c, o->n, 4); }
    }
    for (i = 1; i < ngrounds; i++) {
        GOp *g = grounds[i]; int j = i - 1;
        while (j >= 0 && grounds[j]->n[4] > g->n[4]) { grounds[j + 1] = grounds[j]; j--; }
        grounds[j + 1] = g;
    }
    for (i = 0; i < ngrounds; i++) rs_ground(grounds[i]);
    if (grounds) kfree(grounds);

    for (i = 0; i < rs_npolys; i++) {
        RsPoly *po = &rs_polys[i];
        double cs[12], pts[16];
        int j, anybehind = 0;
        for (j = 0; j < po->n; j++) {
            double dx = po->p[j * 3] - rs_vc[0], dy = po->p[j * 3 + 1] - rs_vc[1], dz = po->p[j * 3 + 2] - rs_vc[2];
            double cx = dx * rs_vr[0] + dy * rs_vr[1] + dz * rs_vr[2];
            double cy = dx * rs_vu[0] + dy * rs_vu[1] + dz * rs_vu[2];
            double cz = dx * rs_vfw[0] + dy * rs_vfw[1] + dz * rs_vfw[2];
            cs[j * 3] = cx; cs[j * 3 + 1] = cy; cs[j * 3 + 2] = cz;
            if (cz < 0.2) anybehind = 1;
        }
        if (!anybehind) {
            double x0 = 1e18, x1 = -1e18, y0 = 1e18, y1 = -1e18;
            int ok = 1;
            for (j = 0; j < po->n; j++) {
                double sx = rs_vhw + cs[j * 3] / cs[j * 3 + 2] * rs_vf;
                double sy = rs_vhh - cs[j * 3 + 1] / cs[j * 3 + 2] * rs_vf;
                pts[j * 2] = sx; pts[j * 2 + 1] = sy;
                if (sx < x0) x0 = sx; if (sx > x1) x1 = sx;
                if (sy < y0) y0 = sy; if (sy > y1) y1 = sy;
            }
            if (x1 < 0 || x0 > rs_w || y1 < 0 || y0 > rs_h) ok = 0;
            if (ok) {
                rs_push_fill(pts, po->n, rs_fog_col(po->c, po->d), po->d);
                if (ndraw >= capdraw) { capdraw = capdraw ? capdraw * 2 : 1024; draw = (RsDraw *)krealloc(draw, (u32)capdraw * sizeof(RsDraw)); if (!draw) { capdraw = 0; break; } }
                draw[ndraw].ball = 0; draw[ndraw].idx = rs_nfills - 1; draw[ndraw].d = po->d; ndraw++;
            }
        } else {
            int nc = rs_clip_project(cs, po->n, pts);
            if (nc >= 3) {
                rs_push_fill(pts, nc, rs_fog_col(po->c, po->d), po->d);
                if (ndraw >= capdraw) { capdraw = capdraw ? capdraw * 2 : 1024; draw = (RsDraw *)krealloc(draw, (u32)capdraw * sizeof(RsDraw)); if (!draw) { capdraw = 0; break; } }
                draw[ndraw].ball = 0; draw[ndraw].idx = rs_nfills - 1; draw[ndraw].d = po->d; ndraw++;
            }
        }
    }
    for (i = 0; i < rs_nballs; i++) {
        RsBall *b = &rs_balls[i];
        RsBall fb = *b;
        fb.cl = rs_fog_col(b->cl, b->d);
        fb.cm = rs_fog_col(b->cm, b->d);
        fb.cd = rs_fog_col(b->cd, b->d);
        *b = fb;
        if (ndraw >= capdraw) { capdraw = capdraw ? capdraw * 2 : 1024; draw = (RsDraw *)krealloc(draw, (u32)capdraw * sizeof(RsDraw)); if (!draw) { capdraw = 0; break; } }
        draw[ndraw].ball = 1; draw[ndraw].idx = i; draw[ndraw].d = b->d; ndraw++;
    }
    rs_sort_draw(draw, ndraw);
    for (i = 0; i < ndraw; i++) {
        if (draw[i].ball) rs_draw_ball(&rs_balls[draw[i].idx]);
        else { RsFill *f = &rs_fills[draw[i].idx]; rs_fill_poly(f->pts, f->n, f->c); }
    }
    if (draw) kfree(draw);
}
static void rs_draw_2d_op(GOp *o, int allow_clear) {
    const char *k = o->kind;
    RsCol c = op_col(o);
    if (streq(k, "clear")) { if (allow_clear) rs_fill_rect(0, 0, rs_w, rs_h, c); }
    else if (streq(k, "rect")) rs_fill_rect(o->n[0], o->n[1], o->n[2], o->n[3], c);
    else if (streq(k, "circle")) rs_fill_circle(o->n[0], o->n[1], o->n[2] < 0 ? 0 : o->n[2], c);
    else if (streq(k, "ring")) rs_draw_ring(o->n[0], o->n[1], o->n[2], c);
    else if (streq(k, "line")) {
        double hw = o->n[5] > 1 ? o->n[5] * 0.5 : 0.5;
        rs_fill_line(o->n[0], o->n[1], o->n[2], o->n[3], c, hw);
    }
    else if (streq(k, "roundrect")) rs_fill_roundrect(o->n[0], o->n[1], o->n[2], o->n[3], o->n[4], c);
    else if (streq(k, "outline")) {
        gfx_round_line(rs_ox + (int)o->n[0], rs_oy + (int)o->n[1], (int)o->n[2], (int)o->n[3], (int)o->n[4], color_pack(c));
    }
    else if (streq(k, "label")) rs_draw_text(o->n[0], o->n[1], o->s ? o->s : "", o->n[4], c);
    else if (streq(k, "mono")) rs_draw_text(o->n[0], o->n[1], o->s ? o->s : "", o->n[4], c);
}
static void rs_render_page(struct ScriptApp *a) {
    int i, j, y;
    RsCol bg = color_rgb(a->bg_set ? a->bg : 0x101830);
    if (a->bg_set) bg.a = a->bg_a;
    rs_fill_rect(0, 0, rs_w, rs_h, bg);
    for (i = 1; i < a->npages; i++) {
        RsPage pg = a->pages[i]; j = i - 1;
        while (j >= 0 && a->pages[j].num > pg.num) { a->pages[j + 1] = a->pages[j]; j--; }
        a->pages[j + 1] = pg;
    }
    rs_draw_text(24, 20, a->title, 28, color_rgb(0x7FE6EA));
    y = 68;
    for (i = 0; i < a->npages && y < rs_h - 16; i++) {
        RsPage *pg = &a->pages[i];
        if (pg->kind == 0) {
            const char *s = pg->s ? pg->s : "";
            int maxch = (rs_w - 48) / 8; if (maxch < 8) maxch = 8; if (maxch > 150) maxch = 150;
            while (*s && y < rs_h - 16) {
                char line[160]; int n = 0;
                while (s[n] && s[n] != '\n' && n < maxch && n < 150) { line[n] = s[n]; n++; }
                line[n] = 0;
                gfx_text(rs_ox + 24, rs_oy + y, line, 1, 0xDDEFF2);
                y += 18;
                if (s[n] == '\n') n++;
                s += n;
            }
            y += 8;
        } else {
            char line[180];
            ksnprintf(line, sizeof(line), "[%s] %s", pg->kind == 1 ? "image" : "video", pg->s ? pg->s : "");
            gfx_text_limit(rs_ox + 24, rs_oy + y, line, 1, 0x9FC7EF, rs_ox + rs_w - 24);
            y += 24;
        }
    }
}

/* ---- per-app draw list ---- */
static void op_reset(struct ScriptApp *a) {
    int i;
    if (!a) return;
    for (i = 0; i < a->nops; i++) { if (a->ops[i].s) kfree(a->ops[i].s); a->ops[i].s = NULL; }
    a->nops = 0;
}
static GOp *op_new(const char *kind) {
    GOp *o;
    if (!cur || cur->nops >= 20000) return NULL;
    if (cur->nops >= cur->capops) {
        int nc = cur->capops ? cur->capops * 2 : 128;
        GOp *no = (GOp *)krealloc(cur->ops, (u32)nc * sizeof(GOp));
        if (!no) return NULL;
        cur->ops = no; cur->capops = nc;
    }
    o = &cur->ops[cur->nops++];
    memset(o, 0, sizeof(*o));
    o->kind = kind; o->alpha = 1.0;
    return o;
}
static void op_set_col(GOp *o, struct Value v) { RsCol c; if (!o) return; c = color_from_val(v); o->col = color_pack(c); o->alpha = c.a; }
static void render_frame(struct ScriptApp *a) {
    int i;
    if (!a || !a->is_gui || a->cw <= 0 || a->ch <= 0) return;
    rs_ox = a->cx; rs_oy = a->cy; rs_w = a->cw; rs_h = a->ch;
    gfx_setclip(a->cx, a->cy, a->cw, a->ch);
    if (a->npages > 0) { rs_render_page(a); gfx_noclip(); return; }
    if (a->mode3d) {
        rs_render_3d(a);
        for (i = 0; i < a->nops; i++) rs_draw_2d_op(&a->ops[i], 0);
    } else {
        RsCol bg = color_rgb(a->bg_set ? a->bg : 0x000000);
        if (a->bg_set) bg.a = a->bg_a;
        rs_fill_rect(0, 0, rs_w, rs_h, bg);
        for (i = 0; i < a->nops; i++) rs_draw_2d_op(&a->ops[i], 1);
    }
    gfx_noclip();
}

static struct Value eval_call(struct Node *n, const char *name, struct Value *args, int nargs, int line) {
    struct Program *p = cur->prog;
    struct Value a0 = nargs > 0 ? args[0] : v_null();
    char tb[256];
    #define NUM1() val_num(a0, tb, sizeof(tb))
    #define STR1() val_str(a0, tb, sizeof(tb))
    if (streq(name, "abs")) return v_num(kfabs(NUM1()));
    if (streq(name, "sin")) return v_num(ksin(NUM1()));
    if (streq(name, "cos")) return v_num(kcos(NUM1()));
    if (streq(name, "tan")) { double x = NUM1(); return v_num(ksin(x) / kcos(x)); }
    if (streq(name, "sqrt")) return v_num(ksqrt(NUM1()));
    if (streq(name, "floor")) return v_num(kfloor(NUM1()));
    if (streq(name, "ceil")) return v_num(-kfloor(-NUM1()));
    if (streq(name, "round")) return v_num(kfloor(NUM1() + 0.5));
    if (streq(name, "sqrt2")) return v_num(ksqrt(NUM1()));
    if (streq(name, "min")) { double a = NUM1(); double b = nargs > 1 ? val_num(args[1], tb, sizeof(tb)) : 0; return v_num(a < b ? a : b); }
    if (streq(name, "max")) { double a = NUM1(); double b = nargs > 1 ? val_num(args[1], tb, sizeof(tb)) : 0; return v_num(a > b ? a : b); }
    if (streq(name, "clamp")) { double v = NUM1(); double lo = nargs > 1 ? val_num(args[1], tb, sizeof(tb)) : 0; double hi = nargs > 2 ? val_num(args[2], tb, sizeof(tb)) : 1; return v_num(v < lo ? lo : v > hi ? hi : v); }
    if (streq(name, "pow")) { double a = NUM1(); double b = nargs > 1 ? val_num(args[1], tb, sizeof(tb)) : 1; return v_num(kpow(a, b)); }
    if (streq(name, "lerp")) { double a = NUM1(); double b = nargs > 1 ? val_num(args[1], tb, sizeof(tb)) : 0; double t = nargs > 2 ? val_num(args[2], tb, sizeof(tb)) : 0; return v_num(a + (b - a) * t); }
    if (streq(name, "dist")) {
        double p[6]; int k;
        for (k = 0; k < 6; k++) p[k] = k < nargs ? val_num(args[k], tb, sizeof(tb)) : 0;
        { double dx = p[0] - p[3], dy = p[1] - p[4], dz = p[2] - p[5]; return v_num(ksqrt(dx * dx + dy * dy + dz * dz)); }
    }
    if (streq(name, "random")) {
        double lo = nargs > 0 ? NUM1() : 0;
        double hi = nargs > 1 ? val_num(args[1], tb, sizeof(tb)) : 1;
        if (nargs == 1) { hi = lo; lo = 0; }
        return v_num(script_random(lo, hi));
    }
    if (streq(name, "number")) return v_num(parse_num(STR1()));
    if (streq(name, "str")) {
        char b[1024];
        return v_str(val_str(a0, b, sizeof(b)));
    }
    if (streq(name, "len")) {
        if (a0.type == V_STR) return v_num((double)strlen(a0.str ? a0.str : ""));
        if (a0.type == V_LIST) return v_num(a0.list ? (double)a0.list->n : 0);
        return v_num(0);
    }
    if (streq(name, "length")) {
        if (a0.type == V_STR) return v_num((double)strlen(a0.str ? a0.str : ""));
        if (a0.type == V_LIST) return v_num(a0.list ? (double)a0.list->n : 0);
        return v_num(0);
    }
    if (streq(name, "put")) {
        struct List *l;
        int i;
        if (a0.type != V_LIST || !a0.list || nargs < 2) return v_null();
        l = list_new();
        for (i = 0; i < a0.list->n; i++) list_push(l, a0.list->it[i]);
        list_push(l, args[1]);
        return v_list(l);
    }
    if (streq(name, "contains")) {
        int i;
        if (nargs < 2) return v_bool(0);
        if (a0.type == V_LIST && a0.list) {
            for (i = 0; i < a0.list->n; i++) if (sv_equal(a0.list->it[i], args[1])) return v_bool(1);
            return v_bool(0);
        }
        if (a0.type == V_STR) {
            char nb[256];
            const char *nd = val_str(args[1], nb, sizeof(nb));
            return v_bool(strstr(a0.str ? a0.str : "", nd) != NULL);
        }
        return v_bool(0);
    }
    if (streq(name, "idx")) {
        int ix = nargs > 1 ? (int)val_num(args[1], tb, sizeof(tb)) : 0;
        if (a0.type == V_STR && a0.str) {
            int l = (int)strlen(a0.str);
            if (ix >= 1 && ix <= l) return v_strn(a0.str + ix - 1, 1);
            return v_str("");
        }
        if (a0.type == V_LIST && a0.list) {
            if (ix >= 1 && ix <= a0.list->n) return a0.list->it[ix - 1];
            return v_null();
        }
        return v_num(-1);
    }
    if (streq(name, "screenwidth")) return v_num((double)(cur->cw > 0 ? cur->cw : gfx_w));
    if (streq(name, "screenheight")) return v_num((double)(cur->ch > 0 ? cur->ch : gfx_h));
    if (streq(name, "now")) {
        int y, mo, d, h, mi, se;
        rtc_parts(&y, &mo, &d, &h, &mi, &se);
        return v_num((double)(h * 3600 + mi * 60 + se));
    }
    if (streq(name, "movedx")) return v_num(cur->mouse_locked ? (double)mouse_dx() : 0);
    if (streq(name, "movedy")) return v_num(cur->mouse_locked ? (double)mouse_dy() : 0);
    if (streq(name, "wheel")) return v_num((double)(-mouse_wheel()) * 100.0);
    if (streq(name, "locked")) return v_bool(cur->mouse_locked);
    if (streq(name, "lockmouse")) { cur->mouse_locked = 1; return v_null(); }
    if (streq(name, "unlockmouse")) { cur->mouse_locked = 0; return v_null(); }
    if (streq(name, "rightclicked")) return v_bool(cur->active && mouse_clicked(1) && (cur->mouse_locked || (mouse_x() >= cur->cx && mouse_x() < cur->cx + cur->cw && mouse_y() >= cur->cy && mouse_y() < cur->cy + cur->ch)));
    if (streq(name, "rightdown")) return v_bool(cur->active && mouse_down(1));
    if (streq(name, "mobile")) return v_bool(0);
    if (streq(name, "mobilebutton") || streq(name, "webview") || streq(name, "webviewclose")) return v_null();
    if (streq(name, "hash")) {
        double x = NUM1(), y = nargs > 1 ? val_num(args[1], tb, sizeof(tb)) : 0, z = nargs > 2 ? val_num(args[2], tb, sizeof(tb)) : 0;
        return v_num(rs_hash01(x, y, 0, z));
    }
    if (streq(name, "noise2")) {
        double x = NUM1(), z = nargs > 1 ? val_num(args[1], tb, sizeof(tb)) : 0, s = nargs > 2 ? val_num(args[2], tb, sizeof(tb)) : 0;
        return v_num(rs_noise2(x, z, s));
    }
    if (streq(name, "noise3")) {
        double x = NUM1(), y = nargs > 1 ? val_num(args[1], tb, sizeof(tb)) : 0, z = nargs > 2 ? val_num(args[2], tb, sizeof(tb)) : 0, s = nargs > 3 ? val_num(args[3], tb, sizeof(tb)) : 0;
        return v_num(rs_noise3(x, y, z, s));
    }
    if (streq(name, "playsound")) {
        const char *f = STR1();
        if (strstr(f, ".wav") || strstr(f, ".mp3")) return v_bool(sound_play_file(f));
        sound_play_tone();
        return v_bool(1);
    }
    if (streq(name, "monowidth")) { double sz = NUM1(); if (sz <= 0) sz = 18; return v_num(sz * 0.6); }
    if (streq(name, "asktext")) return asktext_box(nargs > 0 ? STR1() : "Type:", nargs > 1 ? val_str(args[1], tb, sizeof(tb)) : "");
    if (streq(name, "clipcopy")) {
        const char *t = STR1();
        strncpy(rs_clipboard, t, sizeof(rs_clipboard) - 1); rs_clipboard[sizeof(rs_clipboard) - 1] = 0;
        return v_bool(1);
    }
    if (streq(name, "pasted")) return v_bool(rs_clipboard[0] != 0);
    if (streq(name, "savefile")) {
        char sb[256];
        const char *name = STR1();
        const char *text = nargs > 1 ? val_str(args[1], sb, sizeof(sb)) : "";
        return v_bool(fs_write_text(name, text));
    }
    if (streq(name, "openfile") || streq(name, "filedone")) return v_bool(0);
    if (streq(name, "filename") || streq(name, "filetext")) return v_str("");
    if (streq(name, "upper") || streq(name, "lower")) {
        const char *s = STR1();
        int i, l = (int)strlen(s);
        char *b = (char *)kmalloc((u32)l + 1);
        int up = streq(name, "upper");
        for (i = 0; i < l; i++) {
            char c = s[i];
            if (up && c >= 'a' && c <= 'z') c -= 32;
            if (!up && c >= 'A' && c <= 'Z') c += 32;
            b[i] = c;
        }
        b[l] = 0;
        { struct Value v = v_null(); v.type = V_STR; v.str = b; return v; }
    }
    if (streq(name, "sub") || streq(name, "mid")) {
        const char *s = STR1();
        int start = nargs > 1 ? (int)val_num(args[1], tb, sizeof(tb)) : 0;
        int count = nargs > 2 ? (int)val_num(args[2], tb, sizeof(tb)) : 0;
        int l = (int)strlen(s);
        if (start < 0) start = 0;
        if (start > l) start = l;
        if (count < 0 || start + count > l) count = l - start;
        return v_strn(s + start, count);
    }
    if (streq(name, "find")) {
        const char *s = STR1();
        const char *nd = nargs > 1 ? val_str(args[1], tb, sizeof(tb)) : "";
        char *f = strstr(s, nd);
        return v_num(f ? (double)(f - s) : -1);
    }
    if (streq(name, "chr")) { char c = (char)(int)NUM1(); char b[2]; b[0] = c; b[1] = 0; return v_str(b); }
    if (streq(name, "ord")) { const char *s = STR1(); return v_num(s[0] ? (double)(unsigned char)s[0] : 0); }
    if (streq(name, "split")) {
        const char *s = STR1();
        const char *sep = nargs > 1 ? val_str(args[1], tb, sizeof(tb)) : " ";
        struct List *l = list_new();
        int sl = (int)strlen(sep);
        const char *p = s;
        if (sl == 0) sl = 1;
        while (*p) {
            const char *f = strstr(p, sep);
            if (!f) { list_push(l, v_str(p)); break; }
            list_push(l, v_strn(p, (int)(f - p)));
            p = f + sl;
        }
        return v_list(l);
    }
    if (streq(name, "join")) {
        char b[1024];
        const char *sep = nargs > 1 ? val_str(args[1], tb, sizeof(tb)) : ", ";
        int i, pos = 0;
        if (a0.type == V_LIST && a0.list) {
            for (i = 0; i < a0.list->n; i++) {
                char nb[64];
                if (i) pos += ksnprintf(b + pos, (int)sizeof(b) - pos, "%s", sep);
                pos += ksnprintf(b + pos, (int)sizeof(b) - pos, "%s", val_str(a0.list->it[i], nb, sizeof(nb)));
            }
        } else b[0] = 0;
        return v_str(b);
    }
    if (streq(name, "push")) {
        if (a0.type == V_LIST && a0.list && nargs > 1) list_push(a0.list, args[1]);
        return v_null();
    }
    if (streq(name, "setitem")) {
        if (a0.type == V_LIST && a0.list && nargs > 2) {
            int i = (int)val_num(args[1], tb, sizeof(tb));
            if (i >= 0 && i < a0.list->n) a0.list->it[i] = args[2];
        }
        return v_null();
    }
    if (streq(name, "item")) {
        if (a0.type == V_LIST && a0.list && nargs > 1) {
            int i = (int)val_num(args[1], tb, sizeof(tb));
            if (i >= 0 && i < a0.list->n) return a0.list->it[i];
        }
        return v_null();
    }
    if (streq(name, "rgb") || streq(name, "color")) {
        int r = nargs > 0 ? (int)NUM1() : 255;
        int g = nargs > 1 ? (int)val_num(args[1], tb, sizeof(tb)) : 0;
        int b = nargs > 2 ? (int)val_num(args[2], tb, sizeof(tb)) : 0;
        if (r < 0) r = 0; if (r > 255) r = 255;
        if (g < 0) g = 0; if (g > 255) g = 255;
        if (b < 0) b = 0; if (b > 255) b = 255;
        return v_num((double)rgb((u8)r, (u8)g, (u8)b));
    }
    /* ---------- output ---------- */
    if (streq(name, "say") || streq(name, "print")) {
        char b[1024];
        print_out(cur, val_str(a0, b, sizeof(b)));
        return v_null();
    }
    if (streq(name, "ask")) return asktext_box(nargs > 0 ? STR1() : "Type:", "");
    /* ---------- drawing (queued and rendered by the engine each frame) ---------- */
    if (streq(name, "clear")) {
        GOp *o = op_new("clear");
        if (o) { if (nargs == 0) { o->col = cur->bg_set ? cur->bg : 0x101830; o->alpha = cur->bg_set ? cur->bg_a : 1.0; } else op_set_col(o, a0); }
        return v_null();
    }
    if (streq(name, "rect") && nargs >= 5) {
        GOp *o = op_new("rect");
        if (o) { int k; for (k = 0; k < 4; k++) o->n[k] = val_num(args[k], tb, sizeof(tb)); op_set_col(o, args[4]); }
        return v_null();
    }
    if (streq(name, "roundrect") && nargs >= 6) {
        GOp *o = op_new("roundrect");
        if (o) { int k; for (k = 0; k < 5; k++) o->n[k] = val_num(args[k], tb, sizeof(tb)); op_set_col(o, args[5]); }
        return v_null();
    }
    if (streq(name, "outline") && nargs >= 6) {
        GOp *o = op_new("outline");
        if (o) { int k; for (k = 0; k < 5; k++) o->n[k] = val_num(args[k], tb, sizeof(tb)); op_set_col(o, args[5]); }
        return v_null();
    }
    if (streq(name, "circle") && nargs >= 4) {
        GOp *o = op_new("circle");
        if (o) { int k; for (k = 0; k < 3; k++) o->n[k] = val_num(args[k], tb, sizeof(tb)); op_set_col(o, args[3]); }
        return v_null();
    }
    if (streq(name, "ring") && nargs >= 4) {
        GOp *o = op_new("ring");
        if (o) { int k; for (k = 0; k < 3; k++) o->n[k] = val_num(args[k], tb, sizeof(tb)); op_set_col(o, args[3]); }
        return v_null();
    }
    if (streq(name, "line") && nargs >= 5) {
        GOp *o = op_new("line");
        if (o) {
            int k;
            for (k = 0; k < 4; k++) o->n[k] = val_num(args[k], tb, sizeof(tb));
            o->n[5] = nargs > 5 ? val_num(args[5], tb, sizeof(tb)) : 1;
            if (o->n[5] < 1) o->n[5] = 1;
            op_set_col(o, args[4]);
        }
        return v_null();
    }
    if ((streq(name, "label") || streq(name, "text") || streq(name, "mono")) && nargs >= 4) {
        const char *s = val_str(args[2], tb, sizeof(tb));
        GOp *o = op_new(streq(name, "mono") ? "mono" : "label");
        if (o) {
            unsigned int sl = strlen(s);
            o->n[0] = val_num(args[0], tb, sizeof(tb));
            o->n[1] = val_num(args[1], tb, sizeof(tb));
            o->n[4] = val_num(args[3], tb, sizeof(tb));
            o->s = (char *)kmalloc(sl + 1);
            if (o->s) { memcpy(o->s, s, sl); o->s[sl] = 0; }
            if (nargs > 4) op_set_col(o, args[4]); else { o->col = 0xFFFFFF; o->alpha = 1.0; }
        }
        return v_null();
    }
    /* ---------- 3D engine drawing ---------- */
    if (streq(name, "camera") && nargs >= 6) {
        GOp *o = op_new("camera");
        if (o) { int k; for (k = 0; k < 6; k++) o->n[k] = val_num(args[k], tb, sizeof(tb)); }
        return v_null();
    }
    if (streq(name, "ground") && nargs >= 6) {
        GOp *o = op_new("ground");
        if (o) { int k; for (k = 0; k < 5; k++) o->n[k] = val_num(args[k], tb, sizeof(tb)); op_set_col(o, args[5]); }
        return v_null();
    }
    if (streq(name, "box") && nargs >= 7) {
        GOp *o = op_new("box");
        if (o) { int k; for (k = 0; k < 6; k++) o->n[k] = val_num(args[k], tb, sizeof(tb)); op_set_col(o, args[6]); }
        return v_null();
    }
    if (streq(name, "block") && nargs >= 8) {
        GOp *o = op_new("block");
        if (o) {
            int k; RsCol tc, sc;
            for (k = 0; k < 6; k++) o->n[k] = val_num(args[k], tb, sizeof(tb));
            tc = color_from_val(args[6]); sc = color_from_val(args[7]);
            o->col = color_pack(tc); o->col2 = color_pack(sc); o->alpha = 1.0;
        }
        return v_null();
    }
    if (streq(name, "rbox") && nargs >= 8) {
        GOp *o = op_new("rbox");
        if (o) { int k; for (k = 0; k < 7; k++) o->n[k] = val_num(args[k], tb, sizeof(tb)); op_set_col(o, args[7]); }
        return v_null();
    }
    if (streq(name, "sphere") && nargs >= 5) {
        GOp *o = op_new("sphere");
        if (o) { int k; for (k = 0; k < 4; k++) o->n[k] = val_num(args[k], tb, sizeof(tb)); op_set_col(o, args[4]); }
        return v_null();
    }
    if (streq(name, "model")) return v_null();
    if (streq(name, "tri") && nargs >= 10) {
        GOp *o = op_new("tri");
        if (o) { int k; for (k = 0; k < 9; k++) o->n[k] = val_num(args[k], tb, sizeof(tb)); op_set_col(o, args[9]); }
        return v_null();
    }
    if (streq(name, "quad") && nargs >= 13) {
        GOp *o = op_new("quad");
        if (o) { int k; for (k = 0; k < 12; k++) o->n[k] = val_num(args[k], tb, sizeof(tb)); op_set_col(o, args[12]); }
        return v_null();
    }
    /* ---------- input ---------- */
    if (streq(name, "key")) return v_bool(key_down(STR1()));
    if (streq(name, "keypressed")) return v_bool(cur->active && key_pressed(STR1()));
    if (streq(name, "ctrl")) return v_bool(key_ctrl());
    if (streq(name, "shift")) return v_bool(key_shift());
    if (streq(name, "mousex")) { int mx = mouse_x() - cur->cx; if (mx < 0) mx = 0; if (mx > cur->cw) mx = cur->cw; return v_num((double)mx); }
    if (streq(name, "mousey")) { int my = mouse_y() - cur->cy; if (my < 0) my = 0; if (my > cur->ch) my = cur->ch; return v_num((double)my); }
    if (streq(name, "mousedown")) return v_bool(cur->active && mouse_down(0));
    if (streq(name, "clicked")) return v_bool(cur->active && mouse_clicked(0) && (cur->mouse_locked || (mouse_x() >= cur->cx && mouse_x() < cur->cx + cur->cw && mouse_y() >= cur->cy && mouse_y() < cur->cy + cur->ch)));
    if (streq(name, "keychar")) {
        char b[2];
        int ch = cur->active ? key_pop_char() : 0;
        if (ch == '\n' || ch == '\b' || ch == '\t') { b[0] = (char)ch; b[1] = 0; return v_str(b); }
        if (ch >= 32 && ch < 127) { b[0] = (char)ch; b[1] = 0; return v_str(b); }
        return v_str("");
    }
    /* ---------- files ---------- */
    if (streq(name, "readfile")) {
        const char *path = STR1();
        u8 *buf = NULL; u32 len = 0;
        if (!fs_read(path, &buf, &len)) return v_str("");
        { struct Value v = v_strn((char *)buf, (int)len); kfree(buf); return v; }
    }
    if (streq(name, "writefile") && nargs >= 2) {
        const char *path = STR1();
        char sb[4096];
        const char *text = val_str(args[1], sb, sizeof(sb));
        return v_bool(fs_write_text(path, text));
    }
    if (streq(name, "appendfile") && nargs >= 2) {
        const char *path = STR1();
        char sb[4096];
        const char *text = val_str(args[1], sb, sizeof(sb));
        return v_bool(fs_append_text(path, text));
    }
    if (streq(name, "files")) {
        char names[48][28];
        struct FsEntry ents[48];
        int n, i;
        struct List *l = list_new();
        memset(names, 0, sizeof(names));
        n = fs_list(nargs > 0 ? STR1() : ".", ents, 48);
        for (i = 0; i < n; i++) {
            char nm[40];
            ksnprintf(nm, sizeof(nm), "%s%s", ents[i].name, ents[i].isdir ? "/" : "");
            list_push(l, v_str(nm));
        }
        return v_list(l);
    }
    if (streq(name, "fetchfile") || streq(name, "fetchaudio") || streq(name, "fetchvideo")) {
        char tb2[256], defpath[80];
        const char *url = nargs > 0 ? STR1() : "";
        const char *path = nargs > 1 ? val_str(args[1], tb2, sizeof(tb2)) : "";
        u8 *data = NULL;
        u32 len = 0;
        int want = streq(name, "fetchaudio") ? 1 : streq(name, "fetchvideo") ? 2 : 0;
        if (!path || !path[0]) { fetch_default_name(url, defpath, sizeof(defpath)); path = defpath; }
        if (!net_fetch(url, &data, &len)) return want ? v_bool(0) : v_num(-1);
        if (!fs_write(path, data, len, 0)) { kfree(data); return want ? v_bool(0) : v_num(-1); }
        if (want) {
            int kind = fetch_kind(data, len);
            kfree(data);
            if (kind != want) { fs_remove(path); return v_bool(0); }
            return v_bool(1);
        }
        kfree(data);
        return v_num((double)len);
    }
    if (streq(name, "playaudio")) return v_bool(sound_play_file(STR1()));
    if (streq(name, "stopsound")) { sound_stop(); return v_null(); }
    if (streq(name, "sound_playing")) return v_bool(sound_playing());
    if (streq(name, "playvideo")) return v_bool(video_play(STR1()));
    if (streq(name, "mac")) return v_str(net_mac_text());
    if (streq(name, "setmac")) return v_bool(net_mac_set(STR1()));
    if (streq(name, "exists")) return v_bool(fs_exists(STR1()));
    if (streq(name, "isdir")) return v_bool(fs_isdir(STR1()));
    if (streq(name, "makedir")) return v_bool(fs_mkdir(STR1()));
    if (streq(name, "removedir")) return v_bool(fs_rmdir(STR1()));
    if (streq(name, "deletefile")) return v_bool(fs_remove(STR1()));
    if (streq(name, "cwd")) return v_str(fs_cwd);
    if (streq(name, "launch")) {
        const char *what = nargs > 0 ? STR1() : "";
        const char *arg = nargs > 1 ? val_str(args[1], tb, sizeof(tb)) : "";
        char cmd[160];
        ksnprintf(cmd, sizeof(cmd), "%s %s", what, arg);
        term_exec(cmd);
        return v_null();
    }
    if (streq(name, "arg")) return v_str(cur->arg);
    if (streq(name, "close") || streq(name, "quit")) { cur->exit_req = 1; return v_null(); }
    if (streq(name, "time")) return v_num((double)g_ticks_100 / 100.0);
    if (streq(name, "shell")) {
        const char *c = STR1();
        term_exec(c);
        return v_null();
    }
    /* ---------- settings, wifi, bluetooth, users ---------- */
    if (streq(name, "wifi_list")) {
        int i, n = wifi_count();
        struct List *l = list_new();
        for (i = 0; i < n; i++) list_push(l, v_str(wifi_ssid_at(i)));
        return v_list(l);
    }
    if (streq(name, "wifi_current")) { int i = wifi_current_idx(); return v_str(i >= 0 ? wifi_ssid_at(i) : ""); }
    if (streq(name, "wifi_connect")) {
        const char *ss = STR1();
        int i, n = wifi_count();
        if (streq(ss, "")) { wifi_connect(-1); return v_bool(1); }
        for (i = 0; i < n; i++) if (streq(wifi_ssid_at(i), ss)) { wifi_connect(i); return v_bool(1); }
        return v_bool(0);
    }
    if (streq(name, "wifi_on")) return v_bool(wifi_enabled());
    if (streq(name, "wifi_set")) { wifi_set_enabled(truthy(a0)); return v_null(); }
    if (streq(name, "bt_list")) {
        int i, n = bt_count();
        struct List *l = list_new();
        for (i = 0; i < n; i++) list_push(l, v_str(bt_device_at(i)));
        return v_list(l);
    }
    if (streq(name, "bt_paired") && nargs >= 1) {
        const char *d = STR1();
        int i, n = bt_count();
        for (i = 0; i < n; i++) if (streq(bt_device_at(i), d)) return v_bool(bt_paired(i));
        return v_bool(0);
    }
    if (streq(name, "bt_pair") && nargs >= 1) {
        const char *d = STR1();
        int i, n = bt_count();
        for (i = 0; i < n; i++) if (streq(bt_device_at(i), d)) return v_bool(bt_pair(i));
        return v_bool(0);
    }
    if (streq(name, "bt_scan")) { return v_null(); }
    if (streq(name, "bt_on")) return v_bool(bt_enabled());
    if (streq(name, "bt_set")) { bt_set_enabled(truthy(a0)); return v_null(); }
    if (streq(name, "users_list")) {
        int i, n = fs_user_count();
        struct List *l = list_new();
        for (i = 0; i < n; i++) list_push(l, v_str(fs_user_at(i)));
        return v_list(l);
    }
    if (streq(name, "adduser")) return v_bool(fs_add_user(STR1()));
    if (streq(name, "deluser")) return v_bool(fs_del_user(STR1()));
    if (streq(name, "currentuser")) return v_str(fs_current_user());
    if (streq(name, "su")) { fs_set_user(STR1()); return v_bool(1); }
    if (streq(name, "version")) return v_str("ROS (RealOS) 1.0.0");
    {
        struct Command *cm = find_cmd(p, name);
        if (cm) return call_command(cm, args, nargs, line);
    }
    {
        char b[100];
        ksnprintf(b, sizeof(b), "I do not know the command '%s'.", name);
        rerr(line, b);
    }
    #undef NUM1
    #undef STR1
    return v_null();
}

static struct Value eval(struct Node *n) {
    struct Value v = v_null();
    if (g_sig || !n) return v;
    if (++g_steps > 3000000) { rerr(n->line, "The script is doing too much work."); return v; }
    switch (n->kind) {
        case N_NUM: return v_num(n->num);
        case N_STR: return v_str(n->str ? n->str : "");
        case N_BOOL: return v_bool((int)n->num);
        case N_VAR: {
            struct Var *vr = env_find(cur->env, n->str);
            if (vr) return vr->v;
            if (streq(n->str, "enabled") || streq(n->str, "true")) return v_bool(1);
            if (streq(n->str, "disabled") || streq(n->str, "false")) return v_bool(0);
            if (streq(n->str, "pi")) return v_num(3.14159265358979);
            if (streq(n->str, "inf")) return v_num(1e18);
            {
                unsigned int i;
                for (i = 0; i < sizeof(ncolors) / sizeof(ncolors[0]); i++)
                    if (streq(n->str, ncolors[i].name)) return v_num((double)ncolors[i].c);
            }
            return v_null();
        }
        case N_LIST: {
            struct List *l = list_new();
            int i;
            for (i = 0; i < n->nv; i++) list_push(l, eval(n->v[i]));
            return v_list(l);
        }
        case N_NOT: v = eval(n->a); return v_bool(!truthy(v));
        case N_NEG: v = eval(n->a); return v_num(-val_num(v, 0, 0));
        case N_INDEX: {
            struct Value b = eval(n->a);
            struct Value ix = eval(n->b);
            int i = (int)val_num(ix, 0, 0);
            /* RealScript lists and text start at position 1. */
            if (b.type == V_LIST && b.list && i >= 1 && i <= b.list->n) return b.list->it[i - 1];
            if (b.type == V_STR && b.str) {
                int l = (int)strlen(b.str);
                if (i >= 1 && i <= l) return v_strn(b.str + i - 1, 1);
            }
            return v_null();
        }
        case N_CALL: {
            struct Value args[16];
            int i, na = n->nv;
            if (na > 16) na = 16;
            for (i = 0; i < na; i++) { args[i] = eval(n->v[i]); if (g_sig) return v_null(); }
            return eval_call(n, n->str, args, na, n->line);
        }
        case N_BIN: {
            const char *op = n->str;
            if (streq(op, "and")) { v = eval(n->a); if (!truthy(v)) return v_bool(0); v = eval(n->b); return v_bool(truthy(v)); }
            if (streq(op, "or")) { v = eval(n->a); if (truthy(v)) return v_bool(1); v = eval(n->b); return v_bool(truthy(v)); }
            {
                struct Value a = eval(n->a);
                struct Value b;
                if (g_sig) return v_null();
                b = eval(n->b);
                if (g_sig) return v_null();
                if (streq(op, "+")) {
                    if (a.type == V_STR || b.type == V_STR) {
                        char b1[1024], b2[1024], out[2048];
                        ksnprintf(out, sizeof(out), "%s%s", val_str(a, b1, sizeof(b1)), val_str(b, b2, sizeof(b2)));
                        return v_str(out);
                    }
                    return v_num(val_num(a, 0, 0) + val_num(b, 0, 0));
                }
                if (streq(op, "-")) return v_num(val_num(a, 0, 0) - val_num(b, 0, 0));
                if (streq(op, "*")) return v_num(val_num(a, 0, 0) * val_num(b, 0, 0));
                if (streq(op, "/")) { double d = val_num(b, 0, 0); return v_num(d == 0 ? 0 : val_num(a, 0, 0) / d); }
                if (streq(op, "%")) { int x = (int)val_num(a, 0, 0), y = (int)val_num(b, 0, 0); return v_num(y == 0 ? 0 : (double)(x % y)); }
                if (streq(op, "^")) return v_num(kpow(val_num(a, 0, 0), val_num(b, 0, 0)));
                if (streq(op, "==")) return v_bool(val_equal(a, b));
                if (streq(op, "!=")) return v_bool(!val_equal(a, b));
                if (a.type == V_STR && b.type == V_STR) {
                    int c = strcmp(a.str ? a.str : "", b.str ? b.str : "");
                    if (streq(op, "<")) return v_bool(c < 0);
                    if (streq(op, ">")) return v_bool(c > 0);
                    if (streq(op, "<=")) return v_bool(c <= 0);
                    if (streq(op, ">=")) return v_bool(c >= 0);
                } else {
                    double x = val_num(a, 0, 0), y = val_num(b, 0, 0);
                    if (streq(op, "<")) return v_bool(x < y);
                    if (streq(op, ">")) return v_bool(x > y);
                    if (streq(op, "<=")) return v_bool(x <= y);
                    if (streq(op, ">=")) return v_bool(x >= y);
                }
                return v_null();
            }
        }
        default: return v_null();
    }
}

static void exec(struct Node *n);
static struct Value call_command(struct Command *cm, struct Value *args, int nargs, int line) {
    struct Env *save_env = cur->env;
    int save_sig;
    struct Value save_ret;
    struct Env *callenv = env_new(genv);
    int i;
    for (i = 0; i < cm->nparams && i < 8; i++) {
        env_set(callenv, cm->params[i]->str, i < nargs ? args[i] : v_null());
    }
    cur->env = callenv;
    g_sig = SIG_NONE;
    exec(cm->body);
    save_sig = g_sig;
    save_ret = g_ret;
    cur->env = save_env;
    env_free(callenv);
    if (save_sig == SIG_RETURN) { g_sig = SIG_NONE; return save_ret; }
    if (save_sig == SIG_ERROR || save_sig == SIG_FINISH) { g_sig = save_sig; return v_null(); }
    g_sig = SIG_NONE;
    if (g_sig == SIG_NONE) g_ret = v_null();
    (void)line;
    return v_null();
}

static int is_setting_name(const char *n) {
    return streq(n, "gui") || streq(n, "game") || streq(n, "title") || streq(n, "theme") ||
           streq(n, "background") || streq(n, "skytop") || streq(n, "skyhorizon") || streq(n, "color") ||
           streq(n, "loop") || streq(n, "width") || streq(n, "height") || streq(n, "frames") ||
           streq(n, "fps") || streq(n, "renderfps") || streq(n, "mode") || streq(n, "fullapp") ||
           streq(n, "mobilecontrols");
}
static void apply_setting(struct ScriptApp *a, const char *name, struct Value v) {
    char tb[64];
    if (streq(name, "gui")) { a->is_gui = truthy(v); }
    else if (streq(name, "game")) { a->game = truthy(v); if (a->game) a->is_gui = 1; }
    else if (streq(name, "title")) { char b[256]; script_set_title(a, val_str(v, b, sizeof(b))); }
    else if (streq(name, "background")) { RsCol c = color_from_val(v); a->bg = color_pack(c); a->bg_a = c.a; a->bg_set = 1; }
    else if (streq(name, "skytop")) { RsCol c = color_from_val(v); a->skytop = color_pack(c); a->skytop_set = 1; }
    else if (streq(name, "skyhorizon")) { RsCol c = color_from_val(v); a->skyhor = color_pack(c); a->skyhor_set = 1; }
    else if (streq(name, "loop")) { a->loop = truthy(v); }
    else if (streq(name, "fps")) { int x = (int)val_num(v, tb, sizeof(tb)); if (x < 1) x = 1; if (x > 500) x = 500; a->fps = x; }
    else if (streq(name, "frames")) { int x = (int)val_num(v, tb, sizeof(tb)); if (x < 1) x = 1; if (x > 3600) x = 3600; a->set_frames = x; }
    else if (streq(name, "renderfps")) { int x = (int)val_num(v, tb, sizeof(tb)); if (x < 1) x = 1; if (x > 500) x = 500; a->renderfps = x; }
    else if (streq(name, "fullapp")) { a->fullapp = truthy(v); }
    else if (streq(name, "mode")) {
        if (v.type == V_STR) a->mode3d = (streq(v.str, "3d") || streq(v.str, "3D") || streq(v.str, "3"));
        else a->mode3d = (val_num(v, tb, sizeof(tb)) >= 2.5);
    }
    else if (streq(name, "width")) { int x = (int)val_num(v, tb, sizeof(tb)); if (x >= 100 && x <= 2000 && !a->started) a->win_w = x; }
    else if (streq(name, "height")) { int x = (int)val_num(v, tb, sizeof(tb)); if (x >= 100 && x <= 2000 && !a->started) a->win_h = x; }
}
static void exec(struct Node *n) {
    if (!n || g_sig) return;
    if (++g_steps > 3000000) { rerr(n->line, "The script is doing too much work."); return; }
    switch (n->kind) {
        case N_BLOCK: {
            int i;
            for (i = 0; i < n->nv && !g_sig; i++) exec(n->v[i]);
            return;
        }
        case N_SET: {
            struct Value v = eval(n->a);
            if (!g_sig) {
                if (cur->env == genv && is_setting_name(n->str)) apply_setting(cur, n->str, v);
                else env_set(cur->env, n->str, v);
            }
            return;
        }
        case N_PAGE: {
            struct Value nv = eval(n->a);
            double num; char *txt = NULL; int i;
            if (g_sig) return;
            num = val_num(nv, 0, 0);
            if (num < 1) num = 1; if (num > 100000) num = 100000;
            if (n->str && n->str[0]) txt = n->str;
            else if (n->nv > 0) {
                char out[1024]; int pos = 0;
                out[0] = 0;
                for (i = 1; i < n->nv && pos < 1000; i++) {
                    char b[256]; const char *s = val_str(eval(n->v[i]), b, sizeof(b));
                    int l = (int)strlen(s);
                    if (pos + l > 1000) l = 1000 - pos;
                    memcpy(out + pos, s, (unsigned int)l); pos += l; out[pos] = 0;
                    if (g_sig) return;
                }
                txt = out;
            } else txt = "";
            if (cur->npages >= cur->cappages) {
                int nc = cur->cappages ? cur->cappages * 2 : 16;
                RsPage *np = (RsPage *)krealloc(cur->pages, (u32)nc * sizeof(RsPage));
                if (!np) return;
                cur->pages = np; cur->cappages = nc;
            }
            {
                RsPage *pg = &cur->pages[cur->npages];
                unsigned int sl = (unsigned int)strlen(txt);
                pg->kind = (int)n->num; pg->num = num; pg->s = (char *)kmalloc(sl + 1);
                if (pg->s) { memcpy(pg->s, txt, sl); pg->s[sl] = 0; }
                cur->npages++;
            }
            return;
        }
        case N_SAY: {
            struct Value v = eval(n->a);
            char b[1024];
            if (!g_sig) print_out(cur, val_str(v, b, sizeof(b)));
            return;
        }
        case N_EXPR: eval(n->a); return;
        case N_IF: {
            struct Value c = eval(n->a);
            if (g_sig) return;
            if (truthy(c)) exec(n->b);
            else if (n->c) exec(n->c);
            return;
        }
        case N_REPEAT: {
            struct Value c = eval(n->a);
            int count, i;
            if (g_sig) return;
            count = (int)val_num(c, 0, 0);
            if (count > 100000) count = 100000;
            for (i = 0; i < count && !g_sig; i++) {
                exec(n->d);
                if (g_sig == SIG_BREAK) { g_sig = SIG_NONE; break; }
                if (g_sig == SIG_CONTINUE) g_sig = SIG_NONE;
            }
            return;
        }
        case N_FOREVER: {
            for (;;) {
                exec(n->d);
                if (g_sig == SIG_BREAK) { g_sig = SIG_NONE; break; }
                if (g_sig == SIG_CONTINUE) g_sig = SIG_NONE;
                if (g_sig) break;
                if (++g_steps > 3000000) { rerr(n->line, "This loop never ends."); break; }
            }
            return;
        }
        case N_WHILE: {
            while (!g_sig) {
                struct Value c = eval(n->a);
                if (g_sig) return;
                if (!truthy(c)) break;
                exec(n->d);
                if (g_sig == SIG_BREAK) { g_sig = SIG_NONE; break; }
                if (g_sig == SIG_CONTINUE) g_sig = SIG_NONE;
                if (++g_steps > 3000000) { rerr(n->line, "This loop never ends."); break; }
            }
            return;
        }
        case N_FOR: {
            double a = val_num(eval(n->a), 0, 0);
            double b = val_num(eval(n->b), 0, 0);
            double st = n->c ? val_num(eval(n->c), 0, 0) : 1;
            double i;
            if (g_sig) return;
            if (st == 0) st = 1;
            for (i = a; st > 0 ? i <= b : i >= b; i += st) {
                env_set(cur->env, n->str, v_num(i));
                exec(n->d);
                if (g_sig == SIG_BREAK) { g_sig = SIG_NONE; break; }
                if (g_sig == SIG_CONTINUE) g_sig = SIG_NONE;
                if (g_sig) break;
                if (i > 1e12 || i < -1e12) break;
                if (++g_steps > 3000000) { rerr(n->line, "This loop never ends."); break; }
            }
            return;
        }
        case N_FORIN: {
            struct Value c = eval(n->a);
            int i;
            if (g_sig) return;
            if (c.type == V_LIST && c.list) {
                int cnt = c.list->n;
                for (i = 0; i < cnt && !g_sig; i++) {
                    env_set(cur->env, n->str, c.list->it[i]);
                    exec(n->d);
                    if (g_sig == SIG_BREAK) { g_sig = SIG_NONE; break; }
                    if (g_sig == SIG_CONTINUE) g_sig = SIG_NONE;
                }
            } else if (c.type == V_STR && c.str) {
                int l = (int)strlen(c.str);
                for (i = 0; i < l && !g_sig; i++) {
                    env_set(cur->env, n->str, v_strn(c.str + i, 1));
                    exec(n->d);
                    if (g_sig == SIG_BREAK) { g_sig = SIG_NONE; break; }
                    if (g_sig == SIG_CONTINUE) g_sig = SIG_NONE;
                }
            }
            return;
        }
        case N_RETURN:
            g_ret = n->a ? eval(n->a) : v_null();
            g_sig = SIG_RETURN;
            return;
        case N_BREAK: g_sig = SIG_BREAK; return;
        case N_CONTINUE: g_sig = SIG_CONTINUE; return;
        case N_FINISH: g_sig = SIG_FINISH; return;
        case N_CMD: case N_FRAME: case N_START: case N_APP: return;
        default: return;
    }
}

/* ---------------- public API ---------------- */
static void app_stop_on_error(struct ScriptApp *a) {
    if (g_sig == SIG_ERROR) {
        char b[300];
        ksnprintf(b, sizeof(b), "\n[%s]", g_err);
        a->error = 1;
        a->finished = 1;
        print_out(a, g_err);
    } else if (g_sig == SIG_FINISH) {
        a->finished = 1;
    }
    if (g_sig) g_sig = SIG_NONE;
}

struct ScriptApp *script_open(const char *src, const char *path, char *err, int errcap) {
    struct ScriptApp *a;
    struct Program *p;
    int w = 640, h = 460;
    char title[48];
    (void)path;
    if (err && errcap > 0) err[0] = 0;
    p = compile_program(src);
    if (!p) {
        if (err) ksnprintf(err, errcap, "%s", g_err);
        return NULL;
    }
    a = (struct ScriptApp *)kcalloc(sizeof(struct ScriptApp));
    a->prog = p;
    a->loop = 1; a->fps = 60; a->set_frames = 240;
    {
        char st[48]; int sw = 0, sh = 0, sgui = 0;
        script_title(src, st, sizeof(st), &sw, &sh, &sgui);
        if (p->has_app) {
            ksnprintf(title, sizeof(title), "%s", p->app_title);
            if (p->top) {
                int i;
                struct Node *blk = p->top;
                for (i = 0; i < blk->nv; i++) if (blk->v[i]->kind == N_APP) {
                    struct Node *an = blk->v[i];
                    if (an->a && an->a->kind == N_NUM) w = (int)an->a->num;
                    if (an->b && an->b->kind == N_NUM) h = (int)an->b->num;
                }
            }
        } else if (p->is_gui || sgui) {
            if (sw > 0) w = sw;
            if (sh > 0) h = sh;
            if (st[0]) ksnprintf(title, sizeof(title), "%s", st);
            else strcpy(title, "RealScript app");
            p->is_gui = 1;
        } else {
            strcpy(title, "Script output");
            w = 580; h = 360;
        }
    }
    if (w < 320) w = 320;
    if (h < 220) h = 220;
    if (w > 1600) w = 1600;
    if (h > 1200) h = 1200;
    a->win_w = w; a->win_h = h; a->is_gui = p->is_gui;
    strncpy(a->title, title, 47);
    a->env = env_new(NULL);
    genv = a->env;
    return a;
}
void script_info(struct ScriptApp *a, const char **title, int *w, int *h, int *is_gui) {
    if (title) *title = a->title;
    if (w) *w = a->win_w;
    if (h) *h = a->win_h;
    if (is_gui) *is_gui = a->is_gui;
}
const char *script_out(struct ScriptApp *a, int *len) { if (len) *len = a->outlen; return a->out; }
int script_done(struct ScriptApp *a) { return a->finished || a->exit_req; }
void script_wants_exit(struct ScriptApp *a) { a->exit_req = 1; }
void script_set_window(struct ScriptApp *a, int x, int y, int w, int h) { a->cx = x; a->cy = y; a->cw = w; a->ch = h; }
void script_set_active(struct ScriptApp *a, int active) { a->active = active; }
void script_set_arg(struct ScriptApp *a, const char *arg) { if (a) { strncpy(a->arg, arg ? arg : "", 159); a->arg[159] = 0; } }
int script_exit_req(struct ScriptApp *a) { return a ? a->exit_req : 0; }
void script_set_title(struct ScriptApp *a, const char *t) { if (a && t) { strncpy(a->title, t, 47); a->title[47] = 0; } }
void script_close(struct ScriptApp *a) {
    int i;
    if (!a) return;
    if (a->ops) {
        for (i = 0; i < a->nops; i++) if (a->ops[i].s) kfree(a->ops[i].s);
        kfree(a->ops);
    }
    if (a->pages) {
        for (i = 0; i < a->npages; i++) if (a->pages[i].s) kfree(a->pages[i].s);
        kfree(a->pages);
    }
    if (a == cur) cur = NULL;
    kfree(a);
}

void script_start(struct ScriptApp *a) {
    if (!a || a->started) return;
    cur = a;
    genv = a->env;
    g_sig = SIG_NONE;
    g_steps = 0;
    gfx_setclip(a->cx, a->cy, a->cw, a->ch);
    exec(a->prog->top);
    if (!g_sig && a->prog->start) exec(a->prog->start->d);
    app_stop_on_error(a);
    a->started = 1;
    if (!a->prog->is_gui) a->finished = 1;
    gfx_noclip();
}
void script_frame(struct ScriptApp *a) {
    int i;
    if (!a || a->finished || a->exit_req) return;
    if (!a->started) script_start(a);
    if (a->finished) return;
    cur = a;
    genv = a->env;
    g_sig = SIG_NONE;
    g_steps = 0;
    gfx_setclip(a->cx, a->cy, a->cw, a->ch);
    op_reset(a);
    for (i = 0; i < a->prog->nframes && !g_sig; i++) exec(a->prog->frames[i]->d);
    app_stop_on_error(a);
    if (a->is_gui) render_frame(a);
    gfx_noclip();
}

/* quick look at the source to get the window title and size before compiling */
int script_title(const char *src, char *out, int cap, int *w, int *h, int *is_gui) {
    const char *p = src;
    int gui = 0, ww = 0, hh = 0;
    char tt[48];
    tt[0] = 0;
    if (out && cap > 0) out[0] = 0;
    if (strstr(src, "every frame") || strstr(src, "when game starts") || strstr(src, "gui = enabled") ||
        strstr(src, "game = enabled") || strstr(src, "mode = \"2d\"") || strstr(src, "mode = \"3d\"")) gui = 1;
    while (p && *p) {
        const char *nl = strchr(p, '\n');
        int len = nl ? (int)(nl - p) : (int)strlen(p);
        while (len > 0 && (*p == ' ' || *p == '\t')) { p++; len--; }
        if (len > 4 && strncmp(p, "app ", 4) == 0) {
            const char *q = p + 4;
            int n = 0;
            gui = 1;
            while (*q == ' ') q++;
            if (*q == '"') {
                q++;
                while (*q && *q != '"' && n < 47) tt[n++] = *q++;
                tt[n] = 0;
                if (*q == '"') q++;
                ww = atoi_simple(q);
                { const char *sp = strchr(q, ' '); if (sp) hh = atoi_simple(sp + 1); }
            }
            break;
        }
        if (len > 6 && strncmp(p, "title ", 6) == 0 && tt[0] == 0) {
            const char *q = p + 6;
            int n = 0;
            while (*q == ' ' || *q == '=') q++;
            if (*q == '"') {
                q++;
                while (*q && *q != '"' && n < 47) tt[n++] = *q++;
                tt[n] = 0;
            }
        } else if (len > 5 && strncmp(p, "width", 5) == 0 && (p[5] == ' ' || p[5] == '=')) {
            const char *q = p + 5;
            while (*q == ' ' || *q == '=') q++;
            if (*q >= '0' && *q <= '9') ww = atoi_simple(q);
        } else if (len > 6 && strncmp(p, "height", 6) == 0 && (p[6] == ' ' || p[6] == '=')) {
            const char *q = p + 6;
            while (*q == ' ' || *q == '=') q++;
            if (*q >= '0' && *q <= '9') hh = atoi_simple(q);
        }
        if (!nl) break;
        p = nl + 1;
    }
    if (out && cap > 0) { strncpy(out, tt, (unsigned int)cap - 1); out[cap - 1] = 0; }
    if (w) *w = ww;
    if (h) *h = hh;
    if (is_gui) *is_gui = gui;
    return gui;
}
