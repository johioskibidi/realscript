/* RealOS Python subset: print, variables, if/elif/else, while, for..range, def, lists, strings, math. */
#include "os.h"

enum { PV_NULL, PV_NUM, PV_STR, PV_BOOL, PV_LIST };
struct PList { int n, cap; struct PVal *it; };
struct PVal { int type; double num; char *str; struct PList *list; };

static struct PVal pv_null(void) { struct PVal v; v.type = PV_NULL; v.num = 0; v.str = 0; v.list = 0; return v; }
static struct PVal pv_num(double x) { struct PVal v = pv_null(); v.type = PV_NUM; v.num = x; return v; }
static struct PVal pv_bool(int b) { struct PVal v = pv_null(); v.type = PV_BOOL; v.num = b ? 1 : 0; return v; }
static struct PVal pv_str(const char *s) {
    struct PVal v = pv_null();
    unsigned int n = s ? strlen(s) : 0;
    v.type = PV_STR;
    v.str = (char *)kmalloc(n + 1);
    if (v.str) { if (s) memcpy(v.str, s, n); v.str[n] = 0; }
    return v;
}
static struct PVal pv_strn(const char *s, int n) {
    struct PVal v = pv_null();
    v.type = PV_STR;
    v.str = (char *)kmalloc((u32)n + 1);
    if (v.str) { memcpy(v.str, s, (unsigned int)n); v.str[n] = 0; }
    return v;
}
static struct PList *plist_new(void) { return (struct PList *)kcalloc(sizeof(struct PList)); }
static void plist_push(struct PList *l, struct PVal v) {
    if (l->n >= l->cap) {
        int nc = l->cap ? l->cap * 2 : 4;
        struct PVal *ni = (struct PVal *)krealloc(l->it, (u32)nc * sizeof(struct PVal));
        if (!ni) return;
        l->it = ni; l->cap = nc;
    }
    l->it[l->n++] = v;
}
static int p_truthy(struct PVal v) {
    switch (v.type) {
        case PV_NUM: case PV_BOOL: return v.num != 0;
        case PV_STR: return v.str && v.str[0];
        case PV_LIST: return v.list && v.list->n > 0;
        default: return 0;
    }
}
static const char *pval_str(struct PVal v, char *buf, int cap) {
    if (v.type == PV_STR) return v.str ? v.str : "";
    if (v.type == PV_NUM) { fmt_num(v.num, buf); return buf; }
    if (v.type == PV_BOOL) return v.num ? "True" : "False";
    if (v.type == PV_LIST) {
        int i, pos = 0;
        pos += ksnprintf(buf + pos, cap - pos, "[");
        for (i = 0; v.list && i < v.list->n && pos < cap - 8; i++) {
            char nb[48];
            if (i) pos += ksnprintf(buf + pos, cap - pos, ", ");
            pos += ksnprintf(buf + pos, cap - pos, "%s", pval_str(v.list->it[i], nb, sizeof(nb)));
        }
        ksnprintf(buf + pos, cap - pos, "]");
        return buf;
    }
    return "None";
}
static double pval_num(struct PVal v) {
    if (v.type == PV_NUM || v.type == PV_BOOL) return v.num;
    if (v.type == PV_STR && v.str) {
        double x = 0, sign = 1; const char *s = v.str;
        while (*s == ' ') s++;
        if (*s == '-') { sign = -1; s++; }
        while (*s >= '0' && *s <= '9') { x = x * 10 + (*s - '0'); s++; }
        return x * sign;
    }
    return 0;
}
static int pval_eq(struct PVal a, struct PVal b) {
    if ((a.type == PV_NUM || a.type == PV_BOOL) && (b.type == PV_NUM || b.type == PV_BOOL)) return a.num == b.num;
    if (a.type == PV_STR && b.type == PV_STR) return streq(a.str ? a.str : "", b.str ? b.str : "");
    if (a.type == PV_NULL && b.type == PV_NULL) return 1;
    if (a.type == PV_LIST && b.type == PV_LIST) {
        int i;
        if (!a.list || !b.list) return a.list == b.list;
        if (a.list->n != b.list->n) return 0;
        for (i = 0; i < a.list->n; i++) if (!pval_eq(a.list->it[i], b.list->it[i])) return 0;
        return 1;
    }
    return 0;
}

/* ---------------- expression AST ---------------- */
enum { E_NUM, E_STR, E_BOOL, E_NONE, E_VAR, E_LIST, E_BIN, E_UN, E_CALL, E_METHOD, E_INDEX };
struct Expr { int kind; double num; char *str; struct Expr *a, *b; struct Expr **args; int nargs; };
static struct Expr *enew(int kind) { struct Expr *e = (struct Expr *)kcalloc(sizeof(struct Expr)); e->kind = kind; return e; }

/* ---------------- statement AST ---------------- */
enum { S_PRINT, S_SET, S_SETIDX, S_IF, S_WHILE, S_FOR, S_DEF, S_RETURN, S_BREAK, S_CONTINUE, S_PASS, S_EXPR };
struct Stmt {
    int kind, line;
    char *name, *op;
    struct Expr *e, *e2;
    struct Expr **args; int nargs;
    struct Stmt *body, *els;
    char *params[8]; int nparams;
    struct Stmt *next;
};
static struct Stmt *snew(int kind, int line) { struct Stmt *s = (struct Stmt *)kcalloc(sizeof(struct Stmt)); s->kind = kind; s->line = line; return s; }

struct PLine { char *text; int indent, no; };
static struct PLine plines[300];
static int nplines;

static char perr_buf[200];
static int p_has_err;
static int p_cur_line;
static void perr(const char *msg) {
    if (p_has_err) return;
    p_has_err = 1;
    ksnprintf(perr_buf, sizeof(perr_buf), "Error on line %d: %s", p_cur_line, msg);
}
static void (*p_out)(const char *text);
static int p_sig;
static struct PVal p_ret;
enum { P_OK, P_RET, P_BREAK, P_CONT, P_ERR };

/* ---------------- expression tokenizer and parser ---------------- */
struct PTok { int type; double num; char *s; };
enum { PT_NUM, PT_STR, PT_ID, PT_OP, PT_END };
static struct PTok ptoks[256];
static int nptoks, tpos;

static int tk_is_digit(int c) { return c >= '0' && c <= '9'; }
static int tk_is_alpha(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
static void ptok_add(int type, double num, char *s) {
    if (nptoks >= 256) { perr("The line is too long."); return; }
    ptoks[nptoks].type = type; ptoks[nptoks].num = num; ptoks[nptoks].s = s; nptoks++;
}
static int tokenize(const char *s) {
    const char *two[] = { "//", "**", "==", "!=", "<=", ">=", "->", 0 };
    nptoks = 0; tpos = 0;
    while (*s && !p_has_err) {
        char c = *s;
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') { s++; continue; }
        if (c == '#') break;
        if (c == '"' || c == '\'') {
            char q = c, sb[256]; int sn = 0;
            s++;
            while (*s && *s != q) {
                if (*s == '\\' && s[1]) {
                    char e = s[1];
                    if (e == 'n') sb[sn++] = '\n';
                    else if (e == 't') sb[sn++] = '\t';
                    else sb[sn++] = e;
                    s += 2; continue;
                }
                if (sn < 250) sb[sn++] = *s;
                s++;
            }
            if (*s != q) { perr("I opened a quote but never closed it."); break; }
            s++;
            sb[sn] = 0;
            ptok_add(PT_STR, 0, pv_str(sb).str);
            continue;
        }
        if (tk_is_digit((unsigned char)c) || (c == '.' && tk_is_digit((unsigned char)s[1]))) {
            double v = 0, p10 = 0.1; int frac = 0;
            while (tk_is_digit((unsigned char)*s) || (*s == '.' && !frac)) {
                if (*s == '.') { frac = 1; s++; continue; }
                if (!frac) v = v * 10 + (*s - '0');
                else { v += (*s - '0') * p10; p10 *= 0.1; }
                s++;
            }
            ptok_add(PT_NUM, v, 0);
            continue;
        }
        if (tk_is_alpha((unsigned char)c)) {
            unsigned int st = 0;
            while (tk_is_alpha((unsigned char)s[st]) || tk_is_digit((unsigned char)s[st])) st++;
            ptok_add(PT_ID, 0, pv_strn(s, (int)st).str);
            s += st;
            continue;
        }
        {
            int k, found = 0;
            for (k = 0; two[k]; k++) if (s[0] == two[k][0] && s[1] == two[k][1]) {
                ptok_add(PT_OP, 0, pv_strn(two[k], 2).str); s += 2; found = 1; break;
            }
            if (found) continue;
            if (strchr("+-*/%()[],.<>=", c)) { ptok_add(PT_OP, 0, pv_strn(s, 1).str); s++; continue; }
            perr("I do not understand this symbol in Python code.");
            break;
        }
    }
    ptok_add(PT_END, 0, (char *)"");
    return !p_has_err;
}
static int is_op(const char *s) { return tpos < nptoks && ptoks[tpos].type == PT_OP && streq(ptoks[tpos].s, s); }
static int is_id(const char *s) { return tpos < nptoks && ptoks[tpos].type == PT_ID && streq(ptoks[tpos].s, s); }
static int eat_op(const char *s) { if (is_op(s)) { tpos++; return 1; } return 0; }
static int eat_id(const char *s) { if (is_id(s)) { tpos++; return 1; } return 0; }
static struct Expr *p_or(void);
static struct Expr *p_primary(void) {
    struct Expr *e = NULL;
    if (tpos >= nptoks) { perr("I need a value here."); return enew(E_NUM); }
    if (ptoks[tpos].type == PT_NUM) { e = enew(E_NUM); e->num = ptoks[tpos].num; tpos++; }
    else if (ptoks[tpos].type == PT_STR) { e = enew(E_STR); e->str = ptoks[tpos].s; tpos++; }
    else if (is_op("(")) { tpos++; e = p_or(); if (!eat_op(")")) perr("I need a ')' here."); }
    else if (is_op("[")) {
        tpos++;
        e = enew(E_LIST);
        if (!is_op("]")) {
            for (;;) {
                struct Expr **na = (struct Expr **)krealloc(e->args, (u32)(e->nargs + 1) * sizeof(struct Expr *));
                if (na) { e->args = na; e->args[e->nargs++] = p_or(); }
                if (!eat_op(",")) break;
                if (is_op("]")) break;
            }
        }
        if (!eat_op("]")) perr("I need a ']' here to close the list.");
    } else if (ptoks[tpos].type == PT_ID) {
        char *name = ptoks[tpos].s;
        tpos++;
        if (streq(name, "True")) { e = enew(E_BOOL); e->num = 1; }
        else if (streq(name, "False")) { e = enew(E_BOOL); e->num = 0; }
        else if (streq(name, "None")) { e = enew(E_NONE); }
        else if (is_op("(")) {
            tpos++;
            e = enew(E_CALL); e->str = name;
            if (!is_op(")")) {
                for (;;) {
                    struct Expr **na = (struct Expr **)krealloc(e->args, (u32)(e->nargs + 1) * sizeof(struct Expr *));
                    if (na) { e->args = na; e->args[e->nargs++] = p_or(); }
                    if (!eat_op(",")) break;
                }
            }
            if (!eat_op(")")) perr("I need a ')' after the inputs of this call.");
        } else { e = enew(E_VAR); e->str = name; }
    } else { perr("I need a value here: a number, text, a name, or a list."); return enew(E_NUM); }
    for (;;) {
        if (is_op("[")) {
            struct Expr *ix = enew(E_INDEX);
            tpos++;
            ix->a = e; ix->b = p_or();
            if (!eat_op("]")) perr("I need a ']' here.");
            e = ix;
        } else if (is_op(".")) {
            struct Expr *m = enew(E_METHOD);
            tpos++;
            if (tpos < nptoks && ptoks[tpos].type == PT_ID) { m->str = ptoks[tpos].s; tpos++; }
            else { perr("I need a method name after the dot."); break; }
            if (!eat_op("(")) { perr("I need '(' after the method name."); break; }
            m->a = e;
            if (!is_op(")")) {
                for (;;) {
                    struct Expr **na = (struct Expr **)krealloc(m->args, (u32)(m->nargs + 1) * sizeof(struct Expr *));
                    if (na) { m->args = na; m->args[m->nargs++] = p_or(); }
                    if (!eat_op(",")) break;
                }
            }
            if (!eat_op(")")) perr("I need a ')' after the inputs of this method.");
            e = m;
        } else break;
    }
    return e;
}
static struct Expr *p_un(void) {
    if (is_op("-")) { struct Expr *e = enew(E_UN); tpos++; e->str = (char *)"-"; e->a = p_un(); return e; }
    if (is_op("+")) { tpos++; return p_un(); }
    if (is_id("not")) { struct Expr *e = enew(E_UN); tpos++; e->str = (char *)"not"; e->a = p_un(); return e; }
    return p_primary();
}
static struct Expr *p_pow(void) {
    struct Expr *a = p_un();
    if (is_op("**")) { struct Expr *e = enew(E_BIN); tpos++; e->str = (char *)"**"; e->a = a; e->b = p_un(); return e; }
    return a;
}
static struct Expr *p_mul(void) {
    struct Expr *l = p_pow();
    while (is_op("*") || is_op("/") || is_op("//") || is_op("%")) {
        struct Expr *e = enew(E_BIN); e->str = ptoks[tpos].s; tpos++; e->a = l; e->b = p_pow(); l = e;
    }
    return l;
}
static struct Expr *p_add(void) {
    struct Expr *l = p_mul();
    while (is_op("+") || is_op("-")) {
        struct Expr *e = enew(E_BIN); e->str = ptoks[tpos].s; tpos++; e->a = l; e->b = p_mul(); l = e;
    }
    return l;
}
static struct Expr *p_cmp(void) {
    struct Expr *l = p_add();
    while (is_op("==") || is_op("!=") || is_op("<") || is_op(">") || is_op("<=") || is_op(">=")) {
        struct Expr *e = enew(E_BIN); e->str = ptoks[tpos].s; tpos++; e->a = l; e->b = p_add(); l = e;
    }
    return l;
}
static struct Expr *p_and(void) {
    struct Expr *l = p_cmp();
    while (eat_id("and")) { struct Expr *e = enew(E_BIN); e->str = (char *)"and"; e->a = l; e->b = p_cmp(); l = e; }
    return l;
}
static struct Expr *p_or(void) {
    struct Expr *l = p_and();
    while (eat_id("or")) { struct Expr *e = enew(E_BIN); e->str = (char *)"or"; e->a = l; e->b = p_and(); l = e; }
    return l;
}
static struct Expr *parse_expr_text(const char *text) {
    struct Expr *e;
    if (!tokenize(text)) return enew(E_NUM);
    e = p_or();
    if (!p_has_err && tpos < nptoks && ptoks[tpos].type != PT_END) perr("I do not understand the end of this Python expression.");
    return e;
}
static int parse_expr_list(const char *text, struct Expr ***out, int line) {
    int n = 0;
    struct Expr **arr = NULL;
    p_cur_line = line;
    if (!tokenize(text)) return 0;
    if (tpos < nptoks && ptoks[tpos].type != PT_END) {
        for (;;) {
            struct Expr **na = (struct Expr **)krealloc(arr, (u32)(n + 1) * sizeof(struct Expr *));
            if (!na) break;
            arr = na; arr[n++] = p_or();
            if (p_has_err) break;
            if (!eat_op(",")) break;
            if (tpos >= nptoks || ptoks[tpos].type == PT_END) break;
        }
        if (!p_has_err && tpos < nptoks && ptoks[tpos].type != PT_END) perr("I do not understand the end of this Python expression.");
    }
    *out = arr;
    return n;
}

/* ---------------- runtime values and environments ---------------- */
struct PVar { char *name; struct PVal v; struct PVar *next; };
struct PEnv { struct PVar *vars; struct PEnv *parent; };
struct PDef { char *name; char *params[8]; int nparams; struct Stmt *body; struct PDef *next; };
static struct PEnv *genv, *curenv;
static struct PDef *defs;

static struct PEnv *penv_new(struct PEnv *parent) { struct PEnv *e = (struct PEnv *)kcalloc(sizeof(struct PEnv)); e->parent = parent; return e; }
static struct PVar *penv_find(struct PEnv *e, const char *name) {
    for (; e; e = e->parent) {
        struct PVar *v;
        for (v = e->vars; v; v = v->next) if (streq(v->name, name)) return v;
    }
    return NULL;
}
static void penv_set(struct PEnv *e, const char *name, struct PVal v) {
    struct PVar *var = penv_find(e, name);
    if (var) { var->v = v; return; }
    var = (struct PVar *)kcalloc(sizeof(struct PVar));
    var->name = (char *)name; var->v = v; var->next = e->vars; e->vars = var;
}
static struct PDef *find_def(const char *name) {
    struct PDef *d;
    for (d = defs; d; d = d->next) if (streq(d->name, name)) return d;
    return NULL;
}
static void rerr(int line, const char *msg) {
    if (p_sig == P_ERR) return;
    ksnprintf(perr_buf, sizeof(perr_buf), "Error on line %d: %s", line, msg);
    p_sig = P_ERR;
}
static struct PVal peval(struct Expr *e);
static int p_exec(struct Stmt *s);

static void p_print_vals(struct PVal *vals, int n) {
    char line[1024];
    int i, pos = 0;
    line[0] = 0;
    for (i = 0; i < n; i++) {
        char nb[300];
        if (i) pos += ksnprintf(line + pos, (int)sizeof(line) - pos, " ");
        pos += ksnprintf(line + pos, (int)sizeof(line) - pos, "%s", pval_str(vals[i], nb, sizeof(nb)));
    }
    pos += ksnprintf(line + pos, (int)sizeof(line) - pos, "\n");
    if (p_out) p_out(line);
}
static struct PVal pcall_def(struct PDef *d, struct PVal *args, int nargs, int line) {
    struct PEnv *save = curenv;
    int i, savesig;
    struct PVal ret;
    curenv = penv_new(genv);
    for (i = 0; i < d->nparams && i < 8; i++) penv_set(curenv, d->params[i], i < nargs ? args[i] : pv_null());
    p_sig = P_OK;
    p_exec(d->body);
    savesig = p_sig; ret = p_ret;
    curenv = save;
    if (savesig == P_RET) { p_sig = P_OK; return ret; }
    if (savesig == P_ERR) { p_sig = P_ERR; return pv_null(); }
    p_sig = P_OK;
    (void)line;
    return pv_null();
}
static struct PVal peval_call(const char *name, struct Expr **args, int nargs, int line) {
    struct PVal a[8];
    int i, na = nargs > 8 ? 8 : nargs;
    for (i = 0; i < na; i++) { a[i] = peval(args[i]); if (p_sig) return pv_null(); }
    if (streq(name, "print")) { p_print_vals(a, na); return pv_null(); }
    if (streq(name, "len")) {
        if (na < 1) return pv_num(0);
        if (a[0].type == PV_STR) return pv_num((double)strlen(a[0].str ? a[0].str : ""));
        if (a[0].type == PV_LIST) return pv_num(a[0].list ? (double)a[0].list->n : 0);
        return pv_num(0);
    }
    if (streq(name, "str")) { char b[300]; return pv_str(na > 0 ? pval_str(a[0], b, sizeof(b)) : ""); }
    if (streq(name, "int")) { if (na < 1) return pv_num(0); if (a[0].type == PV_STR) return pv_num((double)atoi_simple(a[0].str)); return pv_num(kfloor(pval_num(a[0]))); }
    if (streq(name, "float")) return pv_num(na > 0 ? pval_num(a[0]) : 0);
    if (streq(name, "abs")) return pv_num(na > 0 ? kfabs(pval_num(a[0])) : 0);
    if (streq(name, "round")) return pv_num(na > 0 ? kfloor(pval_num(a[0]) + 0.5) : 0);
    if (streq(name, "min") || streq(name, "max")) {
        int ismax = streq(name, "max");
        double m;
        if (na == 1 && a[0].type == PV_LIST && a[0].list && a[0].list->n > 0) {
            int k;
            m = pval_num(a[0].list->it[0]);
            for (k = 1; k < a[0].list->n; k++) { double x = pval_num(a[0].list->it[k]); if (ismax ? x > m : x < m) m = x; }
            return pv_num(m);
        }
        m = na > 0 ? pval_num(a[0]) : 0;
        for (i = 1; i < na; i++) { double x = pval_num(a[i]); if (ismax ? x > m : x < m) m = x; }
        return pv_num(m);
    }
    if (streq(name, "sum")) {
        double s = 0;
        if (na > 0 && a[0].type == PV_LIST && a[0].list) for (i = 0; i < a[0].list->n; i++) s += pval_num(a[0].list->it[i]);
        return pv_num(s);
    }
    if (streq(name, "range")) {
        int start = 0, stop = 0, step = 1, k;
        struct PList *l = plist_new();
        if (na == 1) stop = (int)pval_num(a[0]);
        else if (na == 2) { start = (int)pval_num(a[0]); stop = (int)pval_num(a[1]); }
        else if (na >= 3) { start = (int)pval_num(a[0]); stop = (int)pval_num(a[1]); step = (int)pval_num(a[2]); }
        if (step == 0) step = 1;
        for (k = start; step > 0 ? k < stop : k > stop; k += step) {
            plist_push(l, pv_num(k));
            if (l->n > 100000) break;
        }
        { struct PVal v = pv_null(); v.type = PV_LIST; v.list = l; return v; }
    }
    if (streq(name, "chr")) { char b[2]; b[0] = (char)(int)(na > 0 ? pval_num(a[0]) : 0); b[1] = 0; return pv_str(b); }
    if (streq(name, "ord")) { const char *s = na > 0 ? pval_str(a[0], 0, 0) : ""; return pv_num(s && s[0] ? (double)(unsigned char)s[0] : 0); }
    {
        struct PDef *d = find_def(name);
        if (d) return pcall_def(d, a, na, line);
    }
    {
        char b[100];
        ksnprintf(b, sizeof(b), "I do not know the Python function '%s'.", name);
        rerr(line, b);
    }
    return pv_null();
}
static struct PVal peval(struct Expr *e) {
    struct PVal v = pv_null();
    if (p_sig || !e) return v;
    switch (e->kind) {
        case E_NUM: return pv_num(e->num);
        case E_STR: return pv_str(e->str ? e->str : "");
        case E_BOOL: return pv_bool((int)e->num);
        case E_NONE: return pv_null();
        case E_VAR: {
            struct PVar *var = penv_find(curenv, e->str);
            if (var) return var->v;
            if (streq(e->str, "pi")) return pv_num(3.14159265358979);
            if (streq(e->str, "e")) return pv_num(2.718281828459045);
            return pv_null();
        }
        case E_LIST: {
            struct PList *l = plist_new();
            int i;
            for (i = 0; i < e->nargs; i++) { struct PVal x = peval(e->args[i]); if (p_sig) break; plist_push(l, x); }
            v.type = PV_LIST; v.list = l; return v;
        }
        case E_INDEX: {
            struct PVal b = peval(e->a);
            int i;
            if (p_sig) return pv_null();
            i = (int)pval_num(peval(e->b));
            if (b.type == PV_LIST && b.list) {
                if (i < 0) i += b.list->n;
                if (i >= 0 && i < b.list->n) return b.list->it[i];
                rerr(0, "The list index is outside the list.");
                return pv_null();
            }
            if (b.type == PV_STR && b.str) {
                int l = (int)strlen(b.str);
                if (i < 0) i += l;
                if (i >= 0 && i < l) return pv_strn(b.str + i, 1);
                rerr(0, "The string index is outside the text.");
                return pv_null();
            }
            rerr(0, "I can only use [ ] on lists and text.");
            return pv_null();
        }
        case E_CALL: return peval_call(e->str, e->args, e->nargs, p_cur_line);
        case E_UN: {
            struct PVal a = peval(e->a);
            if (streq(e->str, "not")) return pv_bool(!p_truthy(a));
            return pv_num(-pval_num(a));
        }
        case E_METHOD: {
            struct PVal obj = peval(e->a);
            struct PVal a[8];
            int i, na = e->nargs > 8 ? 8 : e->nargs;
            if (p_sig) return pv_null();
            for (i = 0; i < na; i++) { a[i] = peval(e->args[i]); if (p_sig) return pv_null(); }
            if (streq(e->str, "append") && obj.type == PV_LIST && obj.list) { if (na > 0) plist_push(obj.list, a[0]); return pv_null(); }
            if (streq(e->str, "upper") && obj.type == PV_STR) {
                const char *s = obj.str ? obj.str : ""; int l = (int)strlen(s), k; char *b = (char *)kmalloc((u32)l + 1);
                for (k = 0; k < l; k++) b[k] = (s[k] >= 'a' && s[k] <= 'z') ? (char)(s[k] - 32) : s[k];
                b[l] = 0; return pv_str(b);
            }
            if (streq(e->str, "lower") && obj.type == PV_STR) {
                const char *s = obj.str ? obj.str : ""; int l = (int)strlen(s), k; char *b = (char *)kmalloc((u32)l + 1);
                for (k = 0; k < l; k++) b[k] = (s[k] >= 'A' && s[k] <= 'Z') ? (char)(s[k] + 32) : s[k];
                b[l] = 0; return pv_str(b);
            }
            if (streq(e->str, "strip") && obj.type == PV_STR) {
                const char *s = obj.str ? obj.str : ""; int l = (int)strlen(s), a0 = 0, b0 = l;
                while (a0 < b0 && (s[a0] == ' ' || s[a0] == '\t' || s[a0] == '\n')) a0++;
                while (b0 > a0 && (s[b0 - 1] == ' ' || s[b0 - 1] == '\t' || s[b0 - 1] == '\n')) b0--;
                return pv_strn(s + a0, b0 - a0);
            }
            rerr(p_cur_line, "I do not know this method for Python values.");
            return pv_null();
        }
        case E_BIN: {
            const char *op = e->str;
            if (streq(op, "and")) { v = peval(e->a); if (!p_truthy(v)) return pv_bool(0); v = peval(e->b); return pv_bool(p_truthy(v)); }
            if (streq(op, "or")) { v = peval(e->a); if (p_truthy(v)) return pv_bool(1); v = peval(e->b); return pv_bool(p_truthy(v)); }
            {
                struct PVal a = peval(e->a);
                struct PVal b;
                if (p_sig) return pv_null();
                b = peval(e->b);
                if (p_sig) return pv_null();
                if (streq(op, "+")) {
                    if (a.type == PV_STR || b.type == PV_STR) {
                        char b1[400], b2[400], out[900];
                        ksnprintf(out, sizeof(out), "%s%s", pval_str(a, b1, sizeof(b1)), pval_str(b, b2, sizeof(b2)));
                        return pv_str(out);
                    }
                    if (a.type == PV_LIST && b.type == PV_LIST) {
                        struct PList *l = plist_new(); int k;
                        for (k = 0; a.list && k < a.list->n; k++) plist_push(l, a.list->it[k]);
                        for (k = 0; b.list && k < b.list->n; k++) plist_push(l, b.list->it[k]);
                        v.type = PV_LIST; v.list = l; return v;
                    }
                    return pv_num(pval_num(a) + pval_num(b));
                }
                if (streq(op, "-")) return pv_num(pval_num(a) - pval_num(b));
                if (streq(op, "*")) {
                    if (a.type == PV_STR && b.type == PV_NUM) {
                        char out[600]; int k, cnt = (int)pval_num(b), pos = 0;
                        out[0] = 0;
                        for (k = 0; k < cnt && pos + (int)strlen(a.str) < (int)sizeof(out) - 2; k++) pos += ksnprintf(out + pos, (int)sizeof(out) - pos, "%s", a.str);
                        return pv_str(out);
                    }
                    return pv_num(pval_num(a) * pval_num(b));
                }
                if (streq(op, "/")) { double d = pval_num(b); if (d == 0) { rerr(p_cur_line, "You cannot divide by zero."); return pv_null(); } return pv_num(pval_num(a) / d); }
                if (streq(op, "//")) { double d = pval_num(b); if (d == 0) { rerr(p_cur_line, "You cannot divide by zero."); return pv_null(); } return pv_num(kfloor(pval_num(a) / d)); }
                if (streq(op, "%")) { double d = pval_num(b); if (d == 0) { rerr(p_cur_line, "You cannot divide by zero."); return pv_null(); } return pv_num(pval_num(a) - kfloor(pval_num(a) / d) * d); }
                if (streq(op, "**")) return pv_num(kpow(pval_num(a), pval_num(b)));
                if (streq(op, "==")) return pv_bool(pval_eq(a, b));
                if (streq(op, "!=")) return pv_bool(!pval_eq(a, b));
                if (a.type == PV_STR && b.type == PV_STR) {
                    int c = strcmp(a.str ? a.str : "", b.str ? b.str : "");
                    if (streq(op, "<")) return pv_bool(c < 0);
                    if (streq(op, ">")) return pv_bool(c > 0);
                    if (streq(op, "<=")) return pv_bool(c <= 0);
                    if (streq(op, ">=")) return pv_bool(c >= 0);
                } else {
                    double x = pval_num(a), y = pval_num(b);
                    if (streq(op, "<")) return pv_bool(x < y);
                    if (streq(op, ">")) return pv_bool(x > y);
                    if (streq(op, "<=")) return pv_bool(x <= y);
                    if (streq(op, ">=")) return pv_bool(x >= y);
                }
                return pv_null();
            }
        }
        default: return pv_null();
    }
}

/* ---------------- statement execution ---------------- */
static int p_exec(struct Stmt *s) {
    static int steps = 0;
    struct Stmt *cur;
    if (++steps > 3000000) { rerr(0, "The Python program is doing too much work."); return 0; }
    for (cur = s; cur && p_sig == P_OK; cur = cur->next) {
        switch (cur->kind) {
            case S_PRINT: {
                struct PVal vals[8];
                int i, na = cur->nargs > 8 ? 8 : cur->nargs;
                for (i = 0; i < na; i++) { vals[i] = peval(cur->args[i]); if (p_sig) return 0; }
                p_print_vals(vals, na);
                break;
            }
            case S_SET: {
                struct PVal v;
                p_cur_line = cur->line;
                v = peval(cur->e);
                if (p_sig) return 0;
                if (cur->op && (*cur->op == '+' || *cur->op == '-' || *cur->op == '*')) {
                    struct PVar *ov = penv_find(curenv, cur->name);
                    struct PVal old = ov ? ov->v : pv_num(0);
                    char b1[300], b2[300];
                    if (*cur->op == '+' && (old.type == PV_STR || v.type == PV_STR)) {
                        char out[700];
                        ksnprintf(out, sizeof(out), "%s%s", pval_str(old, b1, sizeof(b1)), pval_str(v, b2, sizeof(b2)));
                        v = pv_str(out);
                    } else if (*cur->op == '+') v = pv_num(pval_num(old) + pval_num(v));
                    else if (*cur->op == '-') v = pv_num(pval_num(old) - pval_num(v));
                    else v = pv_num(pval_num(old) * pval_num(v));
                }
                penv_set(curenv, cur->name, v);
                break;
            }
            case S_SETIDX: {
                struct PVal base;
                int idx;
                p_cur_line = cur->line;
                base = peval(cur->e);
                idx = (int)pval_num(peval(cur->e2));
                if (p_sig) return 0;
                if (base.type == PV_LIST && base.list) {
                    struct PVal v = peval(cur->args[0]);
                    if (idx < 0) idx += base.list->n;
                    if (idx >= 0 && idx < base.list->n) base.list->it[idx] = v;
                    else rerr(cur->line, "The list index is outside the list.");
                } else rerr(cur->line, "I can only set items of a list.");
                break;
            }
            case S_EXPR: p_cur_line = cur->line; (void)peval(cur->e); break;
            case S_IF: {
                struct PVal c;
                p_cur_line = cur->line;
                c = peval(cur->e);
                if (p_sig) return 0;
                if (p_truthy(c)) p_exec(cur->body);
                else if (cur->els) p_exec(cur->els);
                break;
            }
            case S_WHILE: {
                int guard = 0;
                for (;;) {
                    struct PVal c;
                    p_cur_line = cur->line;
                    c = peval(cur->e);
                    if (p_sig) return 0;
                    if (!p_truthy(c)) break;
                    p_exec(cur->body);
                    if (p_sig == P_BREAK) { p_sig = P_OK; break; }
                    if (p_sig == P_CONT) p_sig = P_OK;
                    if (p_sig) return 0;
                    if (++guard > 200000) { rerr(cur->line, "This while loop never ends."); return 0; }
                }
                break;
            }
            case S_FOR: {
                struct PVal it;
                int i;
                p_cur_line = cur->line;
                it = peval(cur->e);
                if (p_sig) return 0;
                if (it.type == PV_LIST && it.list) {
                    int cnt = it.list->n;
                    for (i = 0; i < cnt; i++) {
                        penv_set(curenv, cur->name, it.list->it[i]);
                        p_exec(cur->body);
                        if (p_sig == P_BREAK) { p_sig = P_OK; break; }
                        if (p_sig == P_CONT) p_sig = P_OK;
                        if (p_sig) return 0;
                    }
                } else if (it.type == PV_STR && it.str) {
                    int l = (int)strlen(it.str);
                    for (i = 0; i < l; i++) {
                        penv_set(curenv, cur->name, pv_strn(it.str + i, 1));
                        p_exec(cur->body);
                        if (p_sig == P_BREAK) { p_sig = P_OK; break; }
                        if (p_sig == P_CONT) p_sig = P_OK;
                        if (p_sig) return 0;
                    }
                } else rerr(cur->line, "A for loop needs range(...), a list, or text.");
                break;
            }
            case S_DEF: break;
            case S_RETURN:
                p_ret = cur->e ? peval(cur->e) : pv_null();
                if (!p_sig) p_sig = P_RET;
                return 0;
            case S_BREAK: p_sig = P_BREAK; return 0;
            case S_CONTINUE: p_sig = P_CONT; return 0;
            case S_PASS: break;
            default: break;
        }
    }
    return 1;
}

/* ---------------- line parser ---------------- */
static int is_cmd(const char *line, const char *word) {
    unsigned int l = strlen(word);
    return strncmp(line, word, l) == 0 && (line[l] == 0 || line[l] == ' ' || line[l] == '(' || line[l] == ':');
}
static char *trim_dup(const char *s, int a, int b) {
    while (a < b && (s[a] == ' ' || s[a] == '\t')) a++;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t')) b--;
    { char *r = (char *)kmalloc((u32)(b - a) + 1); memcpy(r, s + a, (unsigned)b - a); r[b - a] = 0; return r; }
}
static struct Stmt *parse_block(int *i, int indent);
static struct Stmt *append_stmt(struct Stmt *head, struct Stmt *st) {
    struct Stmt *t;
    if (!head) return st;
    for (t = head; t->next; t = t->next) {}
    t->next = st;
    return head;
}
static struct Stmt *parse_indented(int *i, int parent_indent) {
    if (*i < nplines && plines[*i].indent > parent_indent) {
        int ind = plines[*i].indent;
        return parse_block(i, ind);
    }
    return NULL;
}
static struct Stmt *parse_if_rest(int *i, int indent);
static struct Stmt *parse_if_line(int *i, int indent, int line) {
    char *text = plines[*i].text;
    p_cur_line = line;
    if (streq(text, "else:")) {
        struct Stmt *node = snew(S_IF, line);
        node->e = enew(E_BOOL); node->e->num = 1;
        (*i)++;
        node->body = parse_indented(i, indent);
        return node;
    }
    {
        int off = is_cmd(text, "elif") ? 5 : 3;
        int len = (int)strlen(text);
        char *cond;
        struct Stmt *node = snew(S_IF, line);
        if (len > off && text[len - 1] == ':') len--;
        cond = trim_dup(text, off, len);
        node->e = parse_expr_text(cond);
        (*i)++;
        node->body = parse_indented(i, indent);
        if (!p_has_err) node->els = parse_if_rest(i, indent);
        return node;
    }
}
static struct Stmt *parse_if_rest(int *i, int indent) {
    if (*i < nplines && plines[*i].indent == indent) {
        char *t = plines[*i].text;
        if (is_cmd(t, "elif") || streq(t, "else:")) return parse_if_line(i, indent, plines[*i].no);
    }
    return NULL;
}
static struct Stmt *parse_stmt_line(int *i) {
    struct PLine *ln = &plines[*i];
    char *text = ln->text;
    int indent = ln->indent, line = ln->no, len = (int)strlen(text);
    p_cur_line = line;
    if (is_cmd(text, "if") && len > 3 && text[len - 1] == ':') {
        struct Stmt *node = parse_if_line(i, indent, line);
        return node;
    }
    if (is_cmd(text, "while") && len > 6 && text[len - 1] == ':') {
        char *cond = trim_dup(text, 6, len - 1);
        struct Stmt *node = snew(S_WHILE, line);
        node->e = parse_expr_text(cond);
        (*i)++;
        node->body = parse_indented(i, indent);
        return node;
    }
    if (is_cmd(text, "for") && len > 4 && text[len - 1] == ':') {
        char *inside = trim_dup(text, 4, len - 1);
        char *in = strstr(inside, " in ");
        struct Stmt *node = snew(S_FOR, line);
        if (!in) { perr("Write: for i in range(1, 10):"); return node; }
        *in = 0;
        node->name = trim_dup(inside, 0, (int)strlen(inside));
        node->e = parse_expr_text(in + 4);
        (*i)++;
        node->body = parse_indented(i, indent);
        return node;
    }
    if (is_cmd(text, "def") && len > 4 && text[len - 1] == ':') {
        struct Stmt *node = snew(S_DEF, line);
        struct PDef *d = (struct PDef *)kcalloc(sizeof(struct PDef));
        char *inside = trim_dup(text, 4, len - 1);
        char *lp = strchr(inside, '(');
        int np = 0;
        if (!lp) { perr("Write: def name(a, b):"); return node; }
        *lp = 0;
        node->name = trim_dup(inside, 0, (int)strlen(inside));
        {
            char *rp = strchr(lp + 1, ')');
            if (rp) {
                char *q = lp + 1;
                *rp = 0;
                while (*q) {
                    char *sl;
                    while (*q == ' ' || *q == ',') q++;
                    if (!*q || np >= 8) break;
                    sl = q;
                    while (*q && *q != ',') q++;
                    { char *pn = trim_dup(sl, 0, (int)(q - sl)); int k; for (k = 0; pn[k]; k++) {} node->params[np] = pn; d->params[np] = pn; np++; }
                }
            }
        }
        node->nparams = np; d->nparams = np; d->name = node->name;
        (*i)++;
        node->body = parse_indented(i, indent);
        d->body = node->body;
        d->next = defs; defs = d;
        return node;
    }
    if (is_cmd(text, "print")) {
        struct Stmt *node = snew(S_PRINT, line);
        struct Expr **arr = NULL; int n = 0;
        if (text[5] == '(') {
            int end = len;
            char *inside;
            if (text[len - 1] == ')') end = len - 1;
            inside = trim_dup(text, 6, end);
            n = parse_expr_list(inside, &arr, line);
        } else {
            char *inside = trim_dup(text, 5, len);
            n = parse_expr_list(inside, &arr, line);
        }
        node->args = arr; node->nargs = n;
        (*i)++;
        return node;
    }
    if (is_cmd(text, "return")) {
        struct Stmt *node = snew(S_RETURN, line);
        if (len > 6) { char *t = trim_dup(text, 6, len); if (*t) node->e = parse_expr_text(t); }
        (*i)++;
        return node;
    }
    if (streq(text, "break")) { (*i)++; return snew(S_BREAK, line); }
    if (streq(text, "continue")) { (*i)++; return snew(S_CONTINUE, line); }
    if (streq(text, "pass")) { (*i)++; return snew(S_PASS, line); }
    /* assignment? find '=' outside strings and brackets */
    {
        int k, depth = 0, inq = 0, eqpos = -1, oplen = 1;
        char qc = 0;
        for (k = 0; k < len; k++) {
            char c = text[k];
            if (inq) { if (c == '\\') k++; else if (c == qc) inq = 0; continue; }
            if (c == '"' || c == '\'') { inq = 1; qc = c; continue; }
            if (c == '(' || c == '[') depth++;
            else if (c == ')' || c == ']') depth--;
            else if (c == '=' && depth == 0) {
                char nx = k + 1 < len ? text[k + 1] : 0;
                char pv = k > 0 ? text[k - 1] : 0;
                if (nx == '=') { k++; continue; }
                if (pv == '=' || pv == '!' || pv == '<' || pv == '>' || pv == '+' || pv == '-' || pv == '*' || pv == '/') {
                    if (pv == '+' || pv == '-' || pv == '*' || pv == '/') { eqpos = k; oplen = 2; }
                    continue;
                }
                eqpos = k; oplen = 1; break;
            }
        }
        if (eqpos > 0) {
            char *lhs = trim_dup(text, 0, eqpos - (oplen == 2 ? 1 : 0));
            char *rhs = trim_dup(text, eqpos + 1, len);
            char *br = strchr(lhs, '[');
            struct Expr *rhs_e = parse_expr_text(rhs);
            if (br) {
                struct Stmt *node = snew(S_SETIDX, line);
                int ll = (int)strlen(lhs);
                char *nm = trim_dup(lhs, 0, (int)(br - lhs));
                char *ix = trim_dup(lhs, (int)(br - lhs) + 1, ll - 1);
                node->name = nm;
                node->e = enew(E_VAR); node->e->str = nm;
                node->e2 = parse_expr_text(ix);
                node->args = (struct Expr **)kcalloc(sizeof(struct Expr *));
                node->args[0] = rhs_e; node->nargs = 1;
                (*i)++;
                return node;
            } else {
                struct Stmt *node = snew(S_SET, line);
                node->name = lhs;
                node->op = NULL;
                if (oplen == 2) {
                    char o = text[eqpos - 1];
                    node->op = (char *)kmalloc(2); node->op[0] = o; node->op[1] = 0;
                }
                node->e = rhs_e;
                (*i)++;
                return node;
            }
        }
    }
    {
        struct Stmt *node = snew(S_EXPR, line);
        node->e = parse_expr_text(text);
        (*i)++;
        return node;
    }
}
static struct Stmt *parse_block(int *i, int indent) {
    struct Stmt *head = NULL;
    while (*i < nplines && plines[*i].indent == indent) {
        struct Stmt *st = parse_stmt_line(i);
        head = append_stmt(head, st);
        if (p_has_err) break;
    }
    if (*i < nplines && plines[*i].indent > indent) { p_cur_line = plines[*i].no; perr("This line is indented too far. Check the spaces."); }
    return head;
}

/* ---------------- entry ---------------- */
static void split_lines(const char *src) {
    const char *p = src;
    int lno = 0;
    nplines = 0;
    while (*p && nplines < 300) {
        const char *nl = strchr(p, '\n');
        int len = nl ? (int)(nl - p) : (int)strlen(p);
        int a = 0, b = len, ind = 0, inq = 0, k;
        char qc = 0;
        lno++;
        while (b > a && (p[b - 1] == '\r' || p[b - 1] == ' ' || p[b - 1] == '\t')) b--;
        while (a < b && (p[a] == ' ' || p[a] == '\t')) { ind += (p[a] == '\t') ? 4 : 1; a++; }
        for (k = a; k < b; k++) {
            char c = p[k];
            if (inq) { if (c == '\\') k++; else if (c == qc) inq = 0; }
            else if (c == '"' || c == '\'') { inq = 1; qc = c; }
            else if (c == '#') { b = k; break; }
        }
        while (b > a && (p[b - 1] == ' ' || p[b - 1] == '\t')) b--;
        if (b > a) {
            char *t = (char *)kmalloc((u32)(b - a) + 1);
            memcpy(t, p + a, (unsigned)(b - a)); t[b - a] = 0;
            plines[nplines].text = t; plines[nplines].indent = ind; plines[nplines].no = lno;
            nplines++;
        }
        if (!nl) break;
        p = nl + 1;
    }
}
int python_run(const char *src, void (*out)(const char *text), char *err, int errcap) {
    int i = 0;
    struct Stmt *prog;
    p_has_err = 0; perr_buf[0] = 0; p_sig = P_OK; p_out = out; defs = NULL;
    if (err && errcap > 0) err[0] = 0;
    split_lines(src);
    if (nplines == 0) return 0;
    genv = penv_new(NULL); curenv = genv;
    prog = parse_block(&i, plines[0].indent);
    if (!p_has_err && i < nplines) { p_cur_line = plines[i].no; perr("I do not understand this line."); }
    if (p_has_err) {
        if (err) ksnprintf(err, errcap, "%s", perr_buf);
        return 1;
    }
    p_exec(prog);
    if (p_sig == P_ERR) {
        if (err) ksnprintf(err, errcap, "%s", perr_buf);
        return 1;
    }
    return 0;
}
