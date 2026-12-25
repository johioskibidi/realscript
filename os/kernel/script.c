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
enum { TK_EOF, TK_NL, TK_NUM, TK_STR, TK_ID, TK_OP };
struct Tok { int type; double num; char *str; int line; };
struct Node;
struct Command { char *name; struct Node *body; struct Node **params; int nparams; };
struct Program {
    struct Tok *toks; int ntoks;
    struct Node *top, *start;
    struct Node **frames; int nframes;
    struct Command cmds[24]; int ncmds;
    double app_w, app_h; int has_app; char app_title[48];
    int is_gui;
};
struct Node { int kind; int line; double num; char *str; struct Node *a, *b, *c, *d; struct Node **v; int nv; };
enum {
    N_NUM, N_STR, N_BOOL, N_VAR, N_LIST, N_BIN, N_NOT, N_NEG, N_CALL, N_INDEX,
    N_BLOCK, N_SET, N_SAY, N_IF, N_REPEAT, N_WHILE, N_FOREVER, N_FOR, N_FORIN,
    N_CMD, N_RETURN, N_BREAK, N_CONTINUE, N_FINISH, N_EXPR, N_FRAME, N_START, N_APP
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
    p->toks = (struct Tok *)kmalloc((u32)cap * sizeof(struct Tok));
    while (i < len && !g_has_err) {
        char c = text[i];
        struct Tok tk;
        if (c == ' ' || c == '\t' || c == '\r') { i++; continue; }
        if (c == '\n') { tk.type = TK_NL; tk.num = 0; tk.str = 0; tk.line = line; line++; i++; goto push; }
        if (c == '#' || (c == '/' && i + 1 < len && text[i + 1] == '/')) { while (i < len && text[i] != '\n') i++; continue; }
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
            goto push;
        }
    push:
        if (!g_has_err) {
            if (n >= cap) { cap *= 2; { struct Tok *nt = (struct Tok *)krealloc(p->toks, (u32)cap * sizeof(struct Tok)); if (nt) p->toks = nt; } }
            p->toks[n++] = tk;
        }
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
    if (++nn_count > 20000 && !g_has_err) serr_line(T()->line, "This script has too many parts.");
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
static struct Node *parse_stmt(void) {
    int line = T()->line;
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
        if (CP->ncmds < 24) {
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
static int parse_rgba(const char *s, u32 *out) {
    int vals[4] = { 255, 255, 255, 255 }, k = 0;
    if (!s || strncmp(s, "rgba(", 5) != 0) return 0;
    s += 5;
    while (*s && *s != ')' && k < 4) {
        while (*s == ' ') s++;
        if (*s == '.' || *s == ',' || *s == ')') { if (*s == ',') s++; else break; }
        vals[k++] = (int)parse_num(s);
        while (*s && ((*s >= '0' && *s <= '9') || *s == '.' || *s == '-')) s++;
        while (*s == ' ') s++;
        if (*s == ',') s++;
    }
    if (k < 3) return 0;
    if (vals[0] < 0) vals[0] = 0; if (vals[0] > 255) vals[0] = 255;
    if (vals[1] < 0) vals[1] = 0; if (vals[1] > 255) vals[1] = 255;
    if (vals[2] < 0) vals[2] = 0; if (vals[2] > 255) vals[2] = 255;
    *out = ((u32)vals[0] << 16) | ((u32)vals[1] << 8) | (u32)vals[2];
    return 1;
}
static int color_from_val(struct Value v, u32 *out) {
    if (v.type == V_STR) { if (parse_rgba(v.str, out)) return 1; *out = gfx_hex(v.str, 0xFFFFFF); return 1; }
    if (v.type == V_NUM || v.type == V_BOOL) { *out = (u32)v.num & 0xFFFFFF; return 1; }
    *out = 0xFFFFFF;
    return 0;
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
    if (streq(name, "movedx") || streq(name, "movedy") || streq(name, "wheel")) return v_num(0);
    if (streq(name, "locked")) return v_bool(0);
    if (streq(name, "lockmouse") || streq(name, "unlockmouse")) return v_null();
    if (streq(name, "rightclicked") || streq(name, "rightdown")) return v_bool(0);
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
    if (streq(name, "mono") && nargs >= 4) {
        u32 c = 0xFFFFFF;
        const char *s = val_str(args[2], tb, sizeof(tb));
        int x = (int)val_num(args[0], tb, sizeof(tb)), y = (int)val_num(args[1], tb, sizeof(tb));
        int sz = (int)val_num(args[3], tb, sizeof(tb));
        int sc = sz / 16; if (sc < 1) sc = 1; if (sc > 4) sc = 4;
        if (nargs > 4) color_from_val(args[4], &c);
        gfx_text(cur->cx + x, cur->cy + y, s, sc, c);
        return v_null();
    }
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
    /* 3D drawing calls are accepted (HUD/text still shows) but ROS 1.0.0 has no 3D renderer. */
    if (streq(name, "camera") || streq(name, "ground") || streq(name, "box") || streq(name, "block") ||
        streq(name, "rbox") || streq(name, "sphere") || streq(name, "tri") || streq(name, "quad")) return v_null();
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
    if (streq(name, "ask")) return v_str("");
    /* ---------- drawing ---------- */
    if (streq(name, "clear")) {
        u32 c; color_from_val(a0, &c);
        if (nargs == 0) c = 0x101830;
        gfx_fill(cur->cx, cur->cy, cur->cw, cur->ch, c);
        return v_null();
    }
    if (streq(name, "rect") && nargs >= 5) {
        u32 c; int x = (int)val_num(args[0], tb, sizeof(tb)), y = (int)val_num(args[1], tb, sizeof(tb));
        int w = (int)val_num(args[2], tb, sizeof(tb)), h = (int)val_num(args[3], tb, sizeof(tb));
        color_from_val(args[4], &c);
        gfx_fill(cur->cx + x, cur->cy + y, w, h, c);
        return v_null();
    }
    if (streq(name, "roundrect") && nargs >= 6) {
        u32 c; int x = (int)val_num(args[0], tb, sizeof(tb)), y = (int)val_num(args[1], tb, sizeof(tb));
        int w = (int)val_num(args[2], tb, sizeof(tb)), h = (int)val_num(args[3], tb, sizeof(tb));
        int r = (int)val_num(args[4], tb, sizeof(tb));
        color_from_val(args[5], &c);
        gfx_round(cur->cx + x, cur->cy + y, w, h, r, c);
        return v_null();
    }
    if (streq(name, "outline") && nargs >= 6) {
        u32 c; int x = (int)val_num(args[0], tb, sizeof(tb)), y = (int)val_num(args[1], tb, sizeof(tb));
        int w = (int)val_num(args[2], tb, sizeof(tb)), h = (int)val_num(args[3], tb, sizeof(tb));
        int r = (int)val_num(args[4], tb, sizeof(tb));
        color_from_val(args[5], &c);
        gfx_round_line(cur->cx + x, cur->cy + y, w, h, r, c);
        return v_null();
    }
    if (streq(name, "circle") && nargs >= 4) {
        u32 c; int x = (int)val_num(args[0], tb, sizeof(tb)), y = (int)val_num(args[1], tb, sizeof(tb));
        int r = (int)val_num(args[2], tb, sizeof(tb));
        color_from_val(args[3], &c);
        if (r > 300) r = 300;
        gfx_circle_fill(cur->cx + x, cur->cy + y, r, c);
        return v_null();
    }
    if (streq(name, "ring") && nargs >= 4) {
        u32 c; int x = (int)val_num(args[0], tb, sizeof(tb)), y = (int)val_num(args[1], tb, sizeof(tb));
        int r = (int)val_num(args[2], tb, sizeof(tb));
        color_from_val(args[3], &c);
        gfx_circle(cur->cx + x, cur->cy + y, r, c);
        return v_null();
    }
    if (streq(name, "line") && nargs >= 5) {
        u32 c; int x1 = (int)val_num(args[0], tb, sizeof(tb)), y1 = (int)val_num(args[1], tb, sizeof(tb));
        int x2 = (int)val_num(args[2], tb, sizeof(tb)), y2 = (int)val_num(args[3], tb, sizeof(tb));
        int th = nargs > 5 ? (int)val_num(args[5], tb, sizeof(tb)) : 1;
        color_from_val(args[4], &c);
        if (th < 1) th = 1;
        gfx_line_t(cur->cx + x1, cur->cy + y1, cur->cx + x2, cur->cy + y2, c, th);
        return v_null();
    }
    if ((streq(name, "label") || streq(name, "text")) && nargs >= 5) {
        u32 c; int x = (int)val_num(args[0], tb, sizeof(tb)), y = (int)val_num(args[1], tb, sizeof(tb));
        const char *s = val_str(args[2], tb, sizeof(tb));
        int size = (int)val_num(args[3], tb, sizeof(tb));
        int sc = size / 16;
        if (sc < 1) sc = 1;
        if (sc > 5) sc = 5;
        color_from_val(args[4], &c);
        gfx_text(cur->cx + x, cur->cy + y, s, sc, c);
        return v_null();
    }
    /* ---------- input ---------- */
    if (streq(name, "key")) return v_bool(key_down(STR1()));
    if (streq(name, "keypressed")) return v_bool(cur->active && key_pressed(STR1()));
    if (streq(name, "ctrl")) return v_bool(key_ctrl());
    if (streq(name, "shift")) return v_bool(key_shift());
    if (streq(name, "mousex")) return v_num((double)(mouse_x() - cur->cx));
    if (streq(name, "mousey")) return v_num((double)(mouse_y() - cur->cy));
    if (streq(name, "mousedown")) return v_bool(cur->active && mouse_down(0));
    if (streq(name, "clicked")) return v_bool(cur->active && mouse_clicked(0) && mouse_x() >= cur->cx && mouse_x() < cur->cx + cur->cw && mouse_y() >= cur->cy && mouse_y() < cur->cy + cur->ch);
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
            if (b.type == V_LIST && b.list && i >= 0 && i < b.list->n) return b.list->it[i];
            if (b.type == V_STR && b.str) {
                int l = (int)strlen(b.str);
                if (i >= 0 && i < l) return v_strn(b.str + i, 1);
            }
            return v_null();
        }
        case N_CALL: {
            struct Value args[8];
            int i, na = n->nv;
            if (na > 8) na = 8;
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
            if (!g_sig) env_set(cur->env, n->str, v);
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
    if (p->has_app) {
        ksnprintf(title, sizeof(title), "%s", p->app_title);
        if (p->top) {
            /* app width/height are stored as the N_APP node's number expressions */
            int i;
            struct Node *blk = p->top;
            for (i = 0; i < blk->nv; i++) if (blk->v[i]->kind == N_APP) {
                struct Node *an = blk->v[i];
                if (an->a && an->a->kind == N_NUM) w = (int)an->a->num;
                if (an->b && an->b->kind == N_NUM) h = (int)an->b->num;
            }
        }
    } else if (p->is_gui) {
        strcpy(title, "RealScript app");
    } else {
        strcpy(title, "Script output");
        w = 580; h = 360;
    }
    if (w < 320) w = 320;
    if (h < 220) h = 220;
    if (w > 1000) w = 1000;
    if (h > 700) h = 700;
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
void script_close(struct ScriptApp *a) { if (a) kfree(a); }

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
    for (i = 0; i < a->prog->nframes && !g_sig; i++) exec(a->prog->frames[i]->d);
    app_stop_on_error(a);
    gfx_noclip();
}

/* quick look at the source to get the window title and size before compiling */
int script_title(const char *src, char *out, int cap, int *w, int *h, int *is_gui) {
    const char *p = src;
    int gui = 0, ww = 0, hh = 0;
    char tt[48];
    tt[0] = 0;
    if (out && cap > 0) out[0] = 0;
    if (strstr(src, "every frame") || strstr(src, "when game starts") || strstr(src, "mode = \"2d\"")) gui = 1;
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
