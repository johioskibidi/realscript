/* ============================ native window and renderer ============================
   Windows only. Runs live RealScript games in their own Win32 window with a
   software framebuffer, keyboard and mouse input. No browser is needed.
   The drawing matches the game page: 2D shapes, text, 3D sky, boxes, turned
   boxes, ground, spheres and models with the same shading and fog. */
#ifdef _WIN32
#ifndef RS_WASM
#include <commdlg.h>
#include <mmsystem.h>
#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#include <emmintrin.h>
#define RS_SSE2 1
#endif

typedef struct { double r, g, b, a; } RsCol;

static int rs_hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
static RsCol rs_col_hex(const char *s, int fallback_gray) {
    RsCol c; int i, n;
    c.r = 136; c.g = 136; c.b = 136; c.a = 1.0;
    (void)fallback_gray;
    if (!s || !s[0]) return c;
    n = (int)slen(s);
    if (s[0] != '#') return c;
    if (n == 4 || n == 5) {
        int v[4];
        for (i = 0; i < n - 1 && i < 4; i++) { int h = rs_hexval(s[i + 1]); if (h < 0) return c; v[i] = h * 17; }
        c.r = v[0]; c.g = v[1]; c.b = v[2];
        if (n == 5) c.a = (double)v[3] / 255.0;
        return c;
    }
    if (n >= 7) {
        int v[6];
        for (i = 0; i < 6; i++) { int h = rs_hexval(s[i + 1]); if (h < 0) return c; v[i] = h; }
        c.r = v[0] * 16 + v[1]; c.g = v[2] * 16 + v[3]; c.b = v[4] * 16 + v[5];
        if (n >= 9) {
            int h1 = rs_hexval(s[7]), h2 = rs_hexval(s[8]);
            if (h1 >= 0 && h2 >= 0) c.a = (double)(h1 * 16 + h2) / 255.0;
        }
        return c;
    }
    return c;
}
static RsCol rs_col_parse(const char *s) {
    RsCol c = {136, 136, 136, 1.0};
    const char *p;
    if (!s || !s[0]) return c;
    if (s[0] == '#') return rs_col_hex(s, 1);
    p = s;
    while (*p == ' ' || *p == '\t') p++;
    if ((p[0] == 'r' || p[0] == 'R') && (p[1] == 'g' || p[1] == 'G') && (p[2] == 'b' || p[2] == 'B')) {
        int k = 0;
        double num[4] = {0, 0, 0, 1};
        p += 3;
        if (*p == 'a' || *p == 'A') p++;
        if (*p == '(') {
            p++;
            while (*p && *p != ')' && k < 4) {
                char *end;
                double d;
                while (*p == ' ' || *p == ',' || *p == '\t') p++;
                if (*p == ')' || !*p) break;
                d = strtod(p, &end);
                if (end == p) break;
                num[k++] = d;
                p = end;
            }
        }
        if (k >= 3) {
            c.r = num[0]; c.g = num[1]; c.b = num[2];
            c.a = k >= 4 ? num[3] : 1.0;
            if (c.a > 1.5) c.a = c.a / 255.0;
            if (c.r < 0) c.r = 0; if (c.r > 255) c.r = 255;
            if (c.g < 0) c.g = 0; if (c.g > 255) c.g = 255;
            if (c.b < 0) c.b = 0; if (c.b > 255) c.b = 255;
            if (c.a < 0) c.a = 0; if (c.a > 1) c.a = 1;
            return c;
        }
    }
    {
        const char *nm = color_norm(s);
        if (nm && nm[0] == '#') return rs_col_hex(nm, 1);
    }
    return c;
}

/* ---- framebuffer ---- */
static HWND rs_hwnd = 0;
static HDC rs_memdc = 0;
static HBITMAP rs_bmp = 0;
static unsigned int *rs_fb = 0;
static int rs_fbw = 0, rs_fbh = 0;
static double rs_sc = 1.0; /* game pixels to framebuffer pixels */
static int rs_quit = 0;
static int rs_full = 0;
static DWORD rs_saved_style = 0;
static WINDOWPLACEMENT rs_saved_wp;

/* ---- input ---- */
static unsigned char rs_key[256], rs_press[256];
static double rs_mx = 0, rs_my = 0, rs_mdx = 0, rs_mdy = 0, rs_wh = 0;
static int rs_md = 0, rs_click = 0, rs_rc = 0, rs_rclick = 0, rs_lockw = 0, rs_locked = 0;

static void native_webviewclose(void);

/* ---- page helpers ---- */
static char *rs_filetxt = 0, *rs_filename = 0;
static int rs_filedone = 0;

static unsigned int rs_pack(int r, int g, int b) {
    if (r < 0) r = 0; if (r > 255) r = 255;
    if (g < 0) g = 0; if (g > 255) g = 255;
    if (b < 0) b = 0; if (b > 255) b = 255;
    return ((unsigned int)r << 16) | ((unsigned int)g << 8) | (unsigned int)b;
}
static void rs_pixel_blend(int x, int y, RsCol c) {
    unsigned int *p;
    if (x < 0 || y < 0 || x >= rs_fbw || y >= rs_fbh || !rs_fb) return;
    if (c.a <= 0.002) return;
    p = rs_fb + (size_t)y * rs_fbw + x;
    if (c.a >= 0.998) { *p = rs_pack((int)(c.r + 0.5), (int)(c.g + 0.5), (int)(c.b + 0.5)); return; }
    {
        int ia = (int)(c.a * 256.0 + 0.5), na = 256 - ia;
        unsigned int o = *p;
        int rr = ((int)(c.r * ia + 0.5) + (int)((o >> 16) & 255) * na + 128) >> 8;
        int gg = ((int)(c.g * ia + 0.5) + (int)((o >> 8) & 255) * na + 128) >> 8;
        int bb = ((int)(c.b * ia + 0.5) + (int)(o & 255) * na + 128) >> 8;
        *p = ((unsigned int)rr << 16) | ((unsigned int)gg << 8) | (unsigned int)bb;
    }
}
static void rs_span(double xa, double xb, int y, RsCol c) {
    int x0, x1, x;
    unsigned int *row;
    if (y < 0 || y >= rs_fbh || !rs_fb) return;
    if (xa > xb) { double t = xa; xa = xb; xb = t; }
    x0 = (int)floor(xa + 0.5); x1 = (int)floor(xb + 0.5);
    if (x0 < 0) x0 = 0; if (x1 > rs_fbw) x1 = rs_fbw;
    if (x1 <= x0) return;
    if (c.a <= 0.002) return;
    row = rs_fb + (size_t)y * rs_fbw;
    if (c.a >= 0.998) {
        unsigned int p = rs_pack((int)(c.r + 0.5), (int)(c.g + 0.5), (int)(c.b + 0.5));
        for (x = x0; x < x1; x++) row[x] = p;
    } else {
        int ia = (int)(c.a * 256.0 + 0.5), na = 256 - ia;
        int pr = (int)(c.r * ia + 0.5), pg = (int)(c.g * ia + 0.5), pb = (int)(c.b * ia + 0.5);
#ifdef RS_SSE2
        if (x1 - x0 >= 8) {
            __m128i na16 = _mm_set1_epi16((short)na);
            __m128i a128 = _mm_set1_epi16(128);
            __m128i mask = _mm_set1_epi32(0x00FF00FF);
            __m128i gmask = _mm_set1_epi32(0xFF);
            __m128i plo = _mm_set1_epi32((((pr + 128) >> 8) << 16) | ((pb + 128) >> 8));
            __m128i phi = _mm_set1_epi32((pg + 128) >> 8);
            for (x = x0; x + 4 <= x1; x += 4) {
                __m128i o = _mm_loadu_si128((const __m128i *)(row + x));
                __m128i lo = _mm_mullo_epi16(_mm_and_si128(o, mask), na16);
                __m128i hi = _mm_mullo_epi16(_mm_and_si128(_mm_srli_epi32(o, 8), mask), na16);
                lo = _mm_add_epi16(_mm_srli_epi16(_mm_add_epi16(lo, a128), 8), plo);
                hi = _mm_add_epi16(_mm_srli_epi16(_mm_add_epi16(hi, a128), 8), phi);
                o = _mm_or_si128(_mm_and_si128(lo, mask), _mm_slli_epi32(_mm_and_si128(hi, gmask), 8));
                _mm_storeu_si128((__m128i *)(row + x), o);
            }
            x0 = x;
        }
#endif
        for (x = x0; x < x1; x++) {
            unsigned int o = row[x];
            int rr = (pr + (int)((o >> 16) & 255) * na + 128) >> 8;
            int gg = (pg + (int)((o >> 8) & 255) * na + 128) >> 8;
            int bb = (pb + (int)(o & 255) * na + 128) >> 8;
            row[x] = ((unsigned int)rr << 16) | ((unsigned int)gg << 8) | (unsigned int)bb;
        }
    }
}
static void rs_fill_rect(double x, double y, double w, double h, RsCol c) {
    int x0, x1, y0, y1, yy;
    if (w < 0) { x += w; w = -w; }
    if (h < 0) { y += h; h = -h; }
    x0 = (int)floor(x + 0.5); x1 = (int)floor(x + w + 0.5);
    y0 = (int)floor(y + 0.5); y1 = (int)floor(y + h + 0.5);
    if (x0 < 0) x0 = 0; if (x1 > rs_fbw) x1 = rs_fbw;
    if (y0 < 0) y0 = 0; if (y1 > rs_fbh) y1 = rs_fbh;
    if (x1 <= x0 || y1 <= y0) return;
    if (c.a >= 0.998) {
        unsigned int p = rs_pack((int)(c.r + 0.5), (int)(c.g + 0.5), (int)(c.b + 0.5));
        for (yy = y0; yy < y1; yy++) {
            unsigned int *row = rs_fb + (size_t)yy * rs_fbw;
            int xx; for (xx = x0; xx < x1; xx++) row[xx] = p;
        }
    } else {
        for (yy = y0; yy < y1; yy++) rs_span(x0, x1, yy, c);
    }
}
static void rs_fill_circle(double cx, double cy, double r, RsCol c) {
    int y0, y1, y;
    if (r <= 0) return;
    y0 = (int)floor(cy - r); y1 = (int)ceil(cy + r);
    if (y0 < 0) y0 = 0; if (y1 > rs_fbh) y1 = rs_fbh;
    for (y = y0; y < y1; y++) {
        double dy = (double)y + 0.5 - cy;
        double d2 = r * r - dy * dy;
        if (d2 <= 0) continue;
        { double dx = sqrt(d2); rs_span(cx - dx, cx + dx, y, c); }
    }
}
static void rs_fill_ellipse(double cx, double cy, double rx, double ry, RsCol c, int ymax) {
    int y0, y1, y;
    if (rx <= 0 || ry <= 0) return;
    y0 = (int)floor(cy - ry); y1 = (int)ceil(cy + ry);
    if (y0 < 0) y0 = 0; if (y1 > ymax) y1 = ymax; if (y1 > rs_fbh) y1 = rs_fbh;
    for (y = y0; y < y1; y++) {
        double dy = ((double)y + 0.5 - cy) / ry;
        double d2 = 1.0 - dy * dy;
        if (d2 <= 0) continue;
        { double dx = rx * sqrt(d2); rs_span(cx - dx, cx + dx, y, c); }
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
    y0 = (int)floor(miny); y1 = (int)ceil(maxy);
    if (y0 < 0) y0 = 0; if (y1 > rs_fbh) y1 = rs_fbh;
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
            if (sy >= ey0[i] && sy < ey1[i]) {
                if (nx < 64) xs[nx++] = ex0[i] + (sy - ey0[i]) * edx[i];
            }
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
    len = sqrt(dx * dx + dy * dy);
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
    y0 = (int)floor(y); y1 = (int)ceil(y + h);
    if (y0 < 0) y0 = 0; if (y1 > rs_fbh) y1 = rs_fbh;
    for (yy = y0; yy < y1; yy++) {
        double sy = (double)yy + 0.5, inset = 0;
        if (sy < y + rr && rr > 0) {
            double d = (y + rr) - sy;
            double v = rr * rr - d * d;
            inset = rr - (v > 0 ? sqrt(v) : 0);
        } else if (sy > y + h - rr && rr > 0) {
            double d = sy - (y + h - rr);
            double v = rr * rr - d * d;
            inset = rr - (v > 0 ? sqrt(v) : 0);
        }
        rs_span(x + inset, x + w - inset, yy, c);
    }
}

/* ---- GDI text ---- */
static HFONT rs_font_cache_f[64];
static int rs_font_cache_size[64], rs_font_cache_mono[64], rs_font_n = 0;
static HFONT rs_get_font(int size, int mono) {
    int i;
    LOGFONTA lf;
    HFONT f;
    if (size < 6) size = 6;
    if (size > 200) size = 200;
    for (i = 0; i < rs_font_n; i++) {
        if (rs_font_cache_size[i] == size && rs_font_cache_mono[i] == mono) return rs_font_cache_f[i];
    }
    ZeroMemory(&lf, sizeof(lf));
    lf.lfHeight = -size;
    lf.lfWeight = FW_NORMAL;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfQuality = ANTIALIASED_QUALITY;
    if (mono) { lf.lfPitchAndFamily = FIXED_PITCH | FF_MODERN; strncpy(lf.lfFaceName, "Courier New", LF_FACESIZE - 1); }
    else { lf.lfPitchAndFamily = DEFAULT_PITCH | FF_SWISS; strncpy(lf.lfFaceName, "Segoe UI", LF_FACESIZE - 1); }
    f = CreateFontIndirectA(&lf);
    if (!f) return 0;
    if (rs_font_n < 64) {
        rs_font_cache_f[rs_font_n] = f;
        rs_font_cache_size[rs_font_n] = size;
        rs_font_cache_mono[rs_font_n] = mono;
        rs_font_n++;
    }
    return f;
}
static void rs_draw_text(double x, double y, const char *txt, double size, int mono, RsCol c) {
    HFONT f, old;
    if (!rs_memdc || !txt || !txt[0]) return;
    f = rs_get_font((int)(size + 0.5), mono);
    if (!f) return;
    old = (HFONT)SelectObject(rs_memdc, f);
    SetBkMode(rs_memdc, TRANSPARENT);
    SetTextColor(rs_memdc, RGB((int)(c.r + 0.5), (int)(c.g + 0.5), (int)(c.b + 0.5)));
    SetTextAlign(rs_memdc, TA_LEFT | TA_BASELINE);
    ExtTextOutA(rs_memdc, (int)floor(x + 0.5), (int)floor(y + 0.5), 0, 0, txt, (UINT)slen(txt), 0);
    SelectObject(rs_memdc, old);
}

/* ---- 3D scene ---- */
typedef struct { double p[12]; int n; RsCol c; double d; } RsPoly;
typedef struct { double x, y, r, d; RsCol cl, cm, cd; } RsBall;
typedef struct { double pts[16]; int n; RsCol c; double d; } RsFill;
static RsPoly *rs_polys = 0; static int rs_npolys = 0, rs_cappolys = 0;
static RsBall *rs_balls = 0; static int rs_nballs = 0, rs_capballs = 0;
static RsFill *rs_fills = 0; static int rs_nfills = 0, rs_capfills = 0;
static double rs_vc[3], rs_vr[3], rs_vu[3], rs_vfw[3], rs_vf, rs_vhw, rs_vhh, rs_fog[3];
static int rs_vw = 0, rs_vh = 0;
static double rs_light[3];
static int rs_light_ok = 0;

static double rs_nrm(double *v) {
    double l = sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (l < 1e-9) return 0;
    v[0] /= l; v[1] /= l; v[2] /= l;
    return 1;
}
static RsCol rs_shade(RsCol c, double f) {
    RsCol o;
    o.r = c.r * f; if (o.r > 255) o.r = 255;
    o.g = c.g * f; if (o.g > 255) o.g = 255;
    o.b = c.b * f; if (o.b > 255) o.b = 255;
    o.a = 1.0;
    return o;
}
static RsCol rs_shade_face(const char *colstr, double lam) {
    int q = lam > 1 ? 50 : (lam < 0 ? 0 : (int)(lam * 50 + 0.5));
    RsCol c = rs_col_hex(colstr, 1);
    return rs_shade(c, 0.44 + 0.68 * ((double)q / 50.0));
}
static RsCol rs_fog_col(RsCol c, double dep) {
    double t = (dep - 45.0) / 280.0;
    int q;
    double tt;
    RsCol o;
    if (t <= 0) return c;
    if (t > 0.72) t = 0.72;
    q = (int)(t * 40.0 + 0.5);
    if (q <= 0) return c;
    tt = (double)q / 40.0;
    o.r = (int)(c.r + (rs_fog[0] - c.r) * tt);
    o.g = (int)(c.g + (rs_fog[1] - c.g) * tt);
    o.b = (int)(c.b + (rs_fog[2] - c.b) * tt);
    o.a = 1.0;
    return o;
}
static void rs_push_poly(const double *p, int n, RsCol c, double d) {
    RsPoly *po;
    int i;
    if (rs_npolys >= rs_cappolys) {
        rs_cappolys = rs_cappolys ? rs_cappolys * 2 : 1024;
        rs_polys = (RsPoly *)realloc(rs_polys, (size_t)rs_cappolys * sizeof(RsPoly));
    }
    po = &rs_polys[rs_npolys++];
    for (i = 0; i < n * 3 && i < 12; i++) po->p[i] = p[i];
    po->n = n; po->c = c; po->d = d;
}
static void rs_push_ball(double x, double y, double r, double d, RsCol cl, RsCol cm, RsCol cd) {
    RsBall *b;
    if (rs_nballs >= rs_capballs) {
        rs_capballs = rs_capballs ? rs_capballs * 2 : 256;
        rs_balls = (RsBall *)realloc(rs_balls, (size_t)rs_capballs * sizeof(RsBall));
    }
    b = &rs_balls[rs_nballs++];
    b->x = x; b->y = y; b->r = r; b->d = d; b->cl = cl; b->cm = cm; b->cd = cd;
}
static void rs_push_fill(const double *pts, int n, RsCol c, double d) {
    RsFill *f;
    int i;
    if (rs_nfills >= rs_capfills) {
        rs_capfills = rs_capfills ? rs_capfills * 2 : 1024;
        rs_fills = (RsFill *)realloc(rs_fills, (size_t)rs_capfills * sizeof(RsFill));
    }
    f = &rs_fills[rs_nfills++];
    for (i = 0; i < n && i < 8; i++) { f->pts[i * 2] = pts[i * 2]; f->pts[i * 2 + 1] = pts[i * 2 + 1]; }
    f->n = n; f->c = c; f->d = d;
}
static void rs_add_box(const char *colstr, const char *topcol, double x, double y, double z, double sx, double sy, double sz, double rot) {
    static const double bxc[8][3] = {
        {-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}
    };
    static const double bxf[6][7] = {
        {1,0,0, 1,2,6,5}, {-1,0,0, 0,4,7,3}, {0,1,0, 3,7,6,2},
        {0,-1,0, 0,1,5,4}, {0,0,1, 4,5,6,7}, {0,0,-1, 0,3,2,1}
    };
    double ca = 1, sa = 0, hx = sx / 2, hy = sy / 2, hz = sz / 2, w[8][3];
    int k, f;
    if (rot) { double ra = rot * 3.141592653589793 / 180.0; ca = cos(ra); sa = sin(ra); }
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
        if (nx * (rs_vc[0] - w[i0][0]) + ny * (rs_vc[1] - w[i0][1]) + nz * (rs_vc[2] - w[i0][2]) <= 0) continue;
        lam = nx * rs_light[0] + ny * rs_light[1] + nz * rs_light[2];
        if (lam < 0) lam = 0;
        fx = (w[i0][0] + w[i1][0] + w[i2][0] + w[i3][0]) * 0.25;
        fy = (w[i0][1] + w[i1][1] + w[i2][1] + w[i3][1]) * 0.25;
        fz = (w[i0][2] + w[i1][2] + w[i2][2] + w[i3][2]) * 0.25;
        dep = (fx - rs_vc[0]) * rs_vfw[0] + (fy - rs_vc[1]) * rs_vfw[1] + (fz - rs_vc[2]) * rs_vfw[2];
        p[0] = w[i0][0]; p[1] = w[i0][1]; p[2] = w[i0][2];
        p[3] = w[i1][0]; p[4] = w[i1][1]; p[5] = w[i1][2];
        p[6] = w[i2][0]; p[7] = w[i2][1]; p[8] = w[i2][2];
        p[9] = w[i3][0]; p[10] = w[i3][1]; p[11] = w[i3][2];
        rs_push_poly(p, 4, rs_shade_face((f == 2 && topcol) ? topcol : colstr, lam), dep);
    }
}
static void rs_add_sphere(const char *colstr, double x, double y, double z, double r) {
    double dx = x - rs_vc[0], dy = y - rs_vc[1], dz = z - rs_vc[2];
    double cx = dx * rs_vr[0] + dy * rs_vr[1] + dz * rs_vr[2];
    double cy = dx * rs_vu[0] + dy * rs_vu[1] + dz * rs_vu[2];
    double cz = dx * rs_vfw[0] + dy * rs_vfw[1] + dz * rs_vfw[2];
    double px, py, rad;
    RsCol c;
    if (cz < 0.3) return;
    px = rs_vhw + cx / cz * rs_vf;
    py = rs_vhh - cy / cz * rs_vf;
    rad = r * rs_vf / cz;
    if (rad < 0.4 || px + rad < 0 || px - rad > rs_vw || py + rad < 0 || py - rad > rs_vh) return;
    c = rs_col_hex(colstr, 1);
    rs_push_ball(px, py, rad, cz, rs_shade(c, 1.32), rs_shade(c, 0.95), rs_shade(c, 0.56));
}
static void rs_add_face(const char *colstr, const double *p, int n) {
    double ux = p[3] - p[0], uy = p[4] - p[1], uz = p[5] - p[2];
    double vx = p[6] - p[0], vy = p[7] - p[1], vz = p[8] - p[2];
    double nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
    double nl = sqrt(nx * nx + ny * ny + nz * nz), lam, cx = 0, cy = 0, cz = 0, dep;
    int i;
    if (nl < 1e-9) return;
    lam = (nx * 0.4581 + ny * 0.8144 + nz * 0.3563) / nl;
    if (lam < 0) lam = -lam;
    for (i = 0; i < n; i++) { cx += p[i * 3]; cy += p[i * 3 + 1]; cz += p[i * 3 + 2]; }
    cx /= n; cy /= n; cz /= n;
    dep = (cx - rs_vc[0]) * rs_vfw[0] + (cy - rs_vc[1]) * rs_vfw[1] + (cz - rs_vc[2]) * rs_vfw[2];
    rs_push_poly(p, n, rs_shade(rs_col_hex(colstr, 1), 0.62 + 0.48 * lam), dep);
}
static void rs_add_model(const char *name, const char *colstr, double x, double y, double z, double size, double rot) {
    ModelDef *m = 0;
    int i, nt;
    double ca, sa, *w;
    if (!name) return;
    for (i = 0; i < g_nmodels; i++) if (seq(g_models[i].name, name) == 0) { m = &g_models[i]; break; }
    if (!m || m->nverts <= 0) return;
    ca = cos(rot * 3.141592653589793 / 180.0); sa = sin(rot * 3.141592653589793 / 180.0);
    w = (double *)malloc((size_t)m->nverts * 3 * sizeof(double));
    for (i = 0; i + 2 < m->nverts; i += 3) {
        double lx = m->verts[i] * size, lz = m->verts[i + 2] * size;
        w[i] = lx * ca + lz * sa + x;
        w[i + 1] = m->verts[i + 1] * size + y;
        w[i + 2] = -lx * sa + lz * ca + z;
    }
    nt = m->nfaces / 3;
    for (i = 0; i < nt; i++) {
        int ia = m->faces[i * 3] * 3, ib = m->faces[i * 3 + 1] * 3, id = m->faces[i * 3 + 2] * 3;
        double ax, ay, az, bx, by, bz, dx, dy, dz, ux, uy, uz, vx, vy, vz, nx, ny, nz, nl, lam, fx, fy, fz, p[9];
        if (ia < 0 || ib < 0 || id < 0 || ia + 2 >= m->nverts || ib + 2 >= m->nverts || id + 2 >= m->nverts) continue;
        ax = w[ia]; ay = w[ia + 1]; az = w[ia + 2];
        bx = w[ib]; by = w[ib + 1]; bz = w[ib + 2];
        dx = w[id]; dy = w[id + 1]; dz = w[id + 2];
        ux = bx - ax; uy = by - ay; uz = bz - az;
        vx = dx - ax; vy = dy - ay; vz = dz - az;
        nx = uy * vz - uz * vy; ny = uz * vx - ux * vz; nz = ux * vy - uy * vx;
        nl = sqrt(nx * nx + ny * ny + nz * nz);
        if (nl < 1e-9) continue;
        lam = (nx * rs_light[0] + ny * rs_light[1] + nz * rs_light[2]) / nl;
        if (lam < 0) lam = -lam;
        fx = (ax + bx + dx) / 3.0; fy = (ay + by + dy) / 3.0; fz = (az + bz + dz) / 3.0;
        p[0] = ax; p[1] = ay; p[2] = az;
        p[3] = bx; p[4] = by; p[5] = bz;
        p[6] = dx; p[7] = dy; p[8] = dz;
        rs_push_poly(p, 3, rs_shade_face(colstr, lam), (fx - rs_vc[0]) * rs_vfw[0] + (fy - rs_vc[1]) * rs_vfw[1] + (fz - rs_vc[2]) * rs_vfw[2]);
    }
    free(w);
}

/* camera-space points to screen, with near clip at z = 0.2 */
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
    if (x1 < 0 || x0 > rs_vw || y1 < 0 || y0 > rs_vh) return 0;
    return nc;
}

static void rs_sky(const char *bghex) {
    RsCol bcg = rs_col_hex(bghex, 1);
    int topc[3], hzc[3], y;
    double fw[3], rt[3], up[3], hfw[3], hdz, hdy, hy;
    fw[0] = rs_vfw[0]; fw[1] = rs_vfw[1]; fw[2] = rs_vfw[2];
    rt[0] = rs_vr[0]; rt[1] = rs_vr[1]; rt[2] = rs_vr[2];
    up[0] = rs_vu[0]; up[1] = rs_vu[1]; up[2] = rs_vu[2];
    topc[0] = (int)(bcg.r * 0.4); topc[1] = (int)(bcg.g * 0.55); topc[2] = (int)(bcg.b * 0.95);
    hzc[0] = (int)(bcg.r * 1.22 + 42); if (hzc[0] > 255) hzc[0] = 255;
    hzc[1] = (int)(bcg.g * 1.12 + 28); if (hzc[1] > 255) hzc[1] = 255;
    hzc[2] = (int)(bcg.b * 1.05 + 12); if (hzc[2] > 255) hzc[2] = 255;
    if (g_skytop && g_skytop[0]) { RsCol t = rs_col_hex(g_skytop, 1); topc[0] = (int)t.r; topc[1] = (int)t.g; topc[2] = (int)t.b; }
    if (g_skyhor && g_skyhor[0]) { RsCol t = rs_col_hex(g_skyhor, 1); hzc[0] = (int)t.r; hzc[1] = (int)t.g; hzc[2] = (int)t.b; bcg = t; }
    rs_fog[0] = (double)hzc[0]; rs_fog[1] = (double)hzc[1]; rs_fog[2] = (double)hzc[2];
    hfw[0] = fw[0]; hfw[1] = 0; hfw[2] = fw[2];
    if (!rs_nrm(hfw)) { hfw[0] = 0; hfw[1] = 0; hfw[2] = 1; }
    hdz = hfw[0] * fw[0] + hfw[2] * fw[2];
    hdy = hfw[0] * up[0] + hfw[1] * up[1] + hfw[2] * up[2];
    hy = hdz > 0.05 ? (double)rs_vh / 2.0 - hdy / hdz * rs_vf : (double)rs_vh * 0.5;
    if (hy < rs_vh * 0.1) hy = rs_vh * 0.1;
    if (hy > rs_vh * 0.98) hy = rs_vh * 0.98;
    {
        int lim = (int)hy + 1;
        unsigned int hzp = ((unsigned int)hzc[0] << 16) | ((unsigned int)hzc[1] << 8) | (unsigned int)hzc[2];
        if (lim > rs_vh) lim = rs_vh;
        for (y = 0; y < lim; y++) {
            double t = hy > 0 ? (double)y / hy : 0;
            int rr, gg, bb, xx;
            unsigned int p;
            unsigned int *row = rs_fb + (size_t)y * rs_fbw;
            if (t <= 0.58) {
                double q = t / 0.58;
                rr = (int)(topc[0] + (bcg.r - topc[0]) * q);
                gg = (int)(topc[1] + (bcg.g - topc[1]) * q);
                bb = (int)(topc[2] + (bcg.b - topc[2]) * q);
            } else {
                double q = (t - 0.58) / 0.42;
                rr = (int)(bcg.r + (hzc[0] - bcg.r) * q);
                gg = (int)(bcg.g + (hzc[1] - bcg.g) * q);
                bb = (int)(bcg.b + (hzc[2] - bcg.b) * q);
            }
            p = ((unsigned int)rr << 16) | ((unsigned int)gg << 8) | (unsigned int)bb;
            for (xx = 0; xx < rs_vw; xx++) row[xx] = p;
        }
        for (y = lim; y < rs_vh; y++) {
            unsigned int *row = rs_fb + (size_t)y * rs_fbw;
            int xx;
            for (xx = 0; xx < rs_vw; xx++) row[xx] = hzp;
        }
    }
    {
        static const double cl[8][5] = {
            {0.58,0.28,0.62,0.095,0.032},{-0.5,0.24,0.75,0.085,0.028},{-0.85,0.3,0.25,0.075,0.024},
            {-0.3,0.36,-0.8,0.09,0.03},{0.35,0.3,-0.75,0.085,0.028},{0.85,0.25,-0.3,0.075,0.024},
            {1.0,0.45,0.1,0.07,0.022},{0.1,0.5,0.9,0.1,0.032}
        };
        int i, ymax = (int)hy + 1;
        if (ymax > rs_vh) ymax = rs_vh;
        for (i = 0; i < 8; i++) {
            double v[3], z, sx, sy, rx, ry;
            v[0] = cl[i][0]; v[1] = cl[i][1]; v[2] = cl[i][2];
            if (!rs_nrm(v)) continue;
            z = v[0] * fw[0] + v[1] * fw[1] + v[2] * fw[2];
            if (z < 0.08) continue;
            sx = rs_vw / 2.0 + (v[0] * rt[0] + v[1] * rt[1] + v[2] * rt[2]) / z * rs_vf;
            sy = rs_vh / 2.0 - (v[0] * up[0] + v[1] * up[1] + v[2] * up[2]) / z * rs_vf;
            rx = cl[i][3] * rs_vh; ry = cl[i][4] * rs_vh;
            if (sx + rx * 2 < 0 || sx - rx * 2 > rs_vw || sy + ry * 2 < 0 || sy - ry * 2 > hy) continue;
            rs_fill_ellipse(sx, sy, rx, ry, (RsCol){255, 255, 255, 0.13}, ymax);
            rs_fill_ellipse(sx + rx * 0.34, sy - ry * 0.32, rx * 0.62, ry * 0.82, (RsCol){255, 255, 255, 0.19}, ymax);
            rs_fill_ellipse(sx - rx * 0.46, sy + ry * 0.08, rx * 0.5, ry * 0.65, (RsCol){255, 255, 255, 0.15}, ymax);
        }
    }
    {
        double sd[3] = {0.35, 0.5, 0.72};
        double sx2, sy2, sz2;
        if (rs_nrm(sd)) {
            sx2 = sd[0] * rt[0] + sd[1] * rt[1] + sd[2] * rt[2];
            sy2 = sd[0] * up[0] + sd[1] * up[1] + sd[2] * up[2];
            sz2 = sd[0] * fw[0] + sd[1] * fw[1] + sd[2] * fw[2];
            if (sz2 > 0.05) {
                double spx = rs_vw / 2.0 + sx2 / sz2 * rs_vf;
                double spy = rs_vh / 2.0 - sy2 / sz2 * rs_vf;
                double sr = rs_vh * 0.42;
                int x0 = (int)floor(spx - sr), x1 = (int)ceil(spx + sr);
                int y0 = (int)floor(spy - sr), y1 = (int)ceil(spy + sr);
                int xx, yy;
                if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
                if (x1 > rs_vw) x1 = rs_vw; if (y1 > rs_vh) y1 = rs_vh;
                for (yy = y0; yy < y1; yy++) {
                    for (xx = x0; xx < x1; xx++) {
                        double dx = (double)xx + 0.5 - spx, dy = (double)yy + 0.5 - spy;
                        double d = sqrt(dx * dx + dy * dy);
                        double t, r, g, b, a;
                        if (d > sr) continue;
                        t = d / sr;
                        if (t < 0.16) {
                            double q = t / 0.16;
                            r = 255; g = 250 + (245 - 250) * q; b = 225 + (205 - 225) * q;
                            a = 0.95 + (0.7 - 0.95) * q;
                        } else if (t < 0.45) {
                            double q = (t - 0.16) / 0.29;
                            r = 255; g = 245 + (236 - 245) * q; b = 205 + (190 - 205) * q;
                            a = 0.7 + (0.2 - 0.7) * q;
                        } else {
                            double q = (t - 0.45) / 0.55;
                            r = 255; g = 236; b = 190; a = 0.2 * (1.0 - q);
                        }
                        rs_pixel_blend(xx, yy, (RsCol){r, g, b, a});
                    }
                }
                {
                    double dr = 6.0;
                    if (rs_vh * 0.028 > dr) dr = rs_vh * 0.028;
                    rs_fill_circle(spx, spy, dr, (RsCol){255, 251, 232, 1.0});
                }
            }
        }
    }
}

static void rs_ground(const GOp *o) {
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
    rs_fill_poly(pts, n, rs_col_parse(o->s ? o->s : ""));
}

static void rs_draw_ball(const RsBall *b) {
    int x0 = (int)floor(b->x - b->r), x1 = (int)ceil(b->x + b->r);
    int y0 = (int)floor(b->y - b->r), y1 = (int)ceil(b->y + b->r);
    int xx, yy;
    double gx = b->x - b->r * 0.32, gy = b->y - b->r * 0.36, r0 = b->r * 0.08;
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
    if (x1 > rs_fbw) x1 = rs_fbw; if (y1 > rs_fbh) y1 = rs_fbh;
    for (yy = y0; yy < y1; yy++) {
        for (xx = x0; xx < x1; xx++) {
            double dx = (double)xx + 0.5 - b->x, dy = (double)yy + 0.5 - b->y;
            double ddx, ddy, dd, t;
            RsCol c;
            if (dx * dx + dy * dy > b->r * b->r) continue;
            ddx = (double)xx + 0.5 - gx; ddy = (double)yy + 0.5 - gy;
            dd = sqrt(ddx * ddx + ddy * ddy);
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

typedef struct { int ball; int idx; double d; } RsDraw;
static int rs_draw_cmp(const void *a, const void *b) {
    const RsDraw *x = (const RsDraw *)a, *y = (const RsDraw *)b;
    if (x->d < y->d) return 1;
    if (x->d > y->d) return -1;
    return 0;
}

static void rs_draw_2d_op(const GOp *o, int allow_clear) {
    const char *k = o->kind;
    double s = rs_sc;
    if (seq(k, "rect") == 0) rs_fill_rect(o->n[0] * s, o->n[1] * s, o->n[2] * s, o->n[3] * s, rs_col_parse(o->s ? o->s : ""));
    else if (seq(k, "circle") == 0) rs_fill_circle(o->n[0] * s, o->n[1] * s, (o->n[2] < 0 ? 0 : o->n[2]) * s, rs_col_parse(o->s ? o->s : ""));
    else if (seq(k, "line") == 0) rs_fill_line(o->n[0] * s, o->n[1] * s, o->n[2] * s, o->n[3] * s, rs_col_parse(o->s ? o->s : ""), s);
    else if (seq(k, "roundrect") == 0) rs_fill_roundrect(o->n[0] * s, o->n[1] * s, o->n[2] * s, o->n[3] * s, o->n[4] * s, rs_col_parse(o->s ? o->s : ""));
    else if (seq(k, "label") == 0) rs_draw_text(o->n[0] * s, o->n[1] * s, o->s ? o->s : "", (o->n[4] ? o->n[4] : 20) * s, 0, rs_col_parse(o->s2 ? o->s2 : "#ffffff"));
    else if (seq(k, "mono") == 0) rs_draw_text(o->n[0] * s, o->n[1] * s, o->s ? o->s : "", (o->n[4] ? o->n[4] : 18) * s, 1, rs_col_parse(o->s2 ? o->s2 : "#ffffff"));
    else if (allow_clear && seq(k, "clear") == 0) rs_fill_rect(0, 0, rs_fbw, rs_fbh, rs_col_parse(o->s ? o->s : "#000000"));
    /* pic: internet images are not drawn in the native window */
}

static void rs_render_3d(GOp *ops, int n, const char *bghex) {
    double cam[6] = {0, 4, 12, 0, 1, 0};
    int i, k;
    GOp **grounds = 0;
    int ngrounds = 0, capgrounds = 0;
    char *bgc_hex = sdup(bghex);
    double fw[3], rt[3], up[3];
    RsDraw *draw = 0;
    int ndraw = 0, capdraw = 0;

    for (i = 0; i < n; i++) {
        GOp *o = &ops[i];
        if (seq(o->kind, "camera") == 0) { for (k = 0; k < 6; k++) cam[k] = o->n[k]; }
        else if (seq(o->kind, "clear") == 0) { free(bgc_hex); bgc_hex = sdup(o->s ? o->s : bghex); }
    }
    rs_vw = rs_fbw; rs_vh = rs_fbh; rs_vhw = rs_vw / 2.0; rs_vhh = rs_vh / 2.0; rs_vf = rs_vh * 0.866;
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
    if (!rs_light_ok) {
        rs_light[0] = -0.4; rs_light[1] = 0.85; rs_light[2] = 0.35;
        rs_nrm(rs_light);
        rs_light_ok = 1;
    }
    rs_sky(bgc_hex);

    rs_npolys = 0; rs_nballs = 0; rs_nfills = 0;
    for (i = 0; i < n; i++) {
        GOp *o = &ops[i];
        const char *kd = o->kind;
        if (seq(kd, "ground") == 0) {
            if (ngrounds >= capgrounds) {
                capgrounds = capgrounds ? capgrounds * 2 : 64;
                grounds = (GOp **)realloc(grounds, (size_t)capgrounds * sizeof(GOp *));
            }
            grounds[ngrounds++] = o;
        }
        else if (seq(kd, "rbox") == 0) rs_add_box(o->s ? o->s : "", 0, o->n[0], o->n[1], o->n[2], o->n[3], o->n[4], o->n[5], o->n[6]);
        else if (seq(kd, "box") == 0) rs_add_box(o->s ? o->s : "", 0, o->n[0], o->n[1], o->n[2], o->n[3], o->n[4], o->n[5], 0);
        else if (seq(kd, "block") == 0) rs_add_box(o->s2 ? o->s2 : "", o->s ? o->s : "", o->n[0], o->n[1], o->n[2], o->n[3], o->n[4], o->n[5], 0);
        else if (seq(kd, "sphere") == 0) rs_add_sphere(o->s ? o->s : "", o->n[0], o->n[1], o->n[2], o->n[3]);
        else if (seq(kd, "model") == 0) rs_add_model(o->s ? o->s : "", o->s2 ? o->s2 : "", o->n[0], o->n[1], o->n[2], o->n[3], o->n[4]);
        else if (seq(kd, "tri") == 0) rs_add_face(o->s ? o->s : "", o->n, 3);
        else if (seq(kd, "quad") == 0) rs_add_face(o->s ? o->s : "", o->n, 4);
    }
    for (i = 0; i < g_nscene; i++) {
        SceneObj *o = &g_scene[i];
        if (o->kind == 0) rs_add_box(o->color ? o->color : "", 0, o->n[0], o->n[1], o->n[2], o->n[3], o->n[4], o->n[5], o->n[6]);
        else if (o->kind == 1) rs_add_sphere(o->color ? o->color : "", o->n[0], o->n[1], o->n[2], o->n[3]);
        else if (o->kind == 2) rs_add_model(o->name ? o->name : "", o->color ? o->color : "", o->n[0], o->n[1], o->n[2], o->n[3], o->n[4]);
    }
    for (i = 1; i < ngrounds; i++) {
        GOp *g = grounds[i]; int j = i - 1;
        while (j >= 0 && grounds[j]->n[4] > g->n[4]) { grounds[j + 1] = grounds[j]; j--; }
        grounds[j + 1] = g;
    }
    for (i = 0; i < ngrounds; i++) rs_ground(grounds[i]);
    free(grounds);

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
            if (x1 < 0 || x0 > rs_vw || y1 < 0 || y0 > rs_vh) ok = 0;
            if (ok) {
                rs_push_fill(pts, po->n, rs_fog_col(po->c, po->d), po->d);
                if (ndraw >= capdraw) { capdraw = capdraw ? capdraw * 2 : 1024; draw = (RsDraw *)realloc(draw, (size_t)capdraw * sizeof(RsDraw)); }
                draw[ndraw].ball = 0; draw[ndraw].idx = rs_nfills - 1; draw[ndraw].d = po->d; ndraw++;
            }
        } else {
            int nc = rs_clip_project(cs, po->n, pts);
            if (nc >= 3) {
                rs_push_fill(pts, nc, rs_fog_col(po->c, po->d), po->d);
                if (ndraw >= capdraw) { capdraw = capdraw ? capdraw * 2 : 1024; draw = (RsDraw *)realloc(draw, (size_t)capdraw * sizeof(RsDraw)); }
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
        if (ndraw >= capdraw) { capdraw = capdraw ? capdraw * 2 : 1024; draw = (RsDraw *)realloc(draw, (size_t)capdraw * sizeof(RsDraw)); }
        draw[ndraw].ball = 1; draw[ndraw].idx = i; draw[ndraw].d = b->d; ndraw++;
    }
    if (ndraw > 1) qsort(draw, (size_t)ndraw, sizeof(RsDraw), rs_draw_cmp);
    for (i = 0; i < ndraw; i++) {
        if (draw[i].ball) rs_draw_ball(&rs_balls[draw[i].idx]);
        else { RsFill *f = &rs_fills[draw[i].idx]; rs_fill_poly(f->pts, f->n, f->c); }
    }
    free(draw);
    free(bgc_hex);
}

static void rs_render_ops(GOp *ops, int n) {
    int is3d = g_mode3d || g_nscene > 0 || g_nmodels > 0;
    const char *bg = color_norm(g_bg ? g_bg : "#000000");
    int i;
    if (is3d) {
        rs_render_3d(ops, n, bg);
        for (i = 0; i < n; i++) rs_draw_2d_op(&ops[i], 0);
    } else {
        rs_fill_rect(0, 0, rs_fbw, rs_fbh, rs_col_parse(bg));
        for (i = 0; i < n; i++) rs_draw_2d_op(&ops[i], 1);
    }
}

/* ---- window, input and main loop ---- */
static void rs_reset_ops(void) {
    int i;
    for (i = 0; i < cur_nops; i++) {
        if (cur_ops[i].s) free(cur_ops[i].s);
        if (cur_ops[i].s2) free(cur_ops[i].s2);
        cur_ops[i].s = 0; cur_ops[i].s2 = 0;
    }
    cur_nops = 0;
}
static void rs_press_reset(void) {
    int i;
    for (i = 0; i < 256; i++) rs_press[i] = 0;
    rs_click = 0; rs_rclick = 0; rs_wh = 0; rs_mdx = 0; rs_mdy = 0;
}
static void rs_center_cursor(void) {
    RECT r; POINT p;
    if (!rs_hwnd) return;
    GetClientRect(rs_hwnd, &r);
    p.x = (r.right - r.left) / 2; p.y = (r.bottom - r.top) / 2;
    ClientToScreen(rs_hwnd, &p);
    SetCursorPos(p.x, p.y);
}
static void rs_reclip(void) {
    RECT r;
    if (!rs_locked || !rs_hwnd) return;
    GetClientRect(rs_hwnd, &r);
    MapWindowPoints(rs_hwnd, 0, (LPPOINT)&r, 2);
    ClipCursor(&r);
}
static void rs_do_lock(void) {
    if (rs_locked || !rs_hwnd) return;
    rs_locked = 1;
    rs_reclip();
    ShowCursor(FALSE);
    rs_center_cursor();
    rs_mdx = 0; rs_mdy = 0;
}
static void rs_do_unlock(void) {
    if (!rs_locked) return;
    rs_locked = 0;
    ClipCursor(0);
    ShowCursor(TRUE);
}
static unsigned rs_norm_vk(unsigned vk) {
    if (vk == VK_LSHIFT || vk == VK_RSHIFT) return VK_SHIFT;
    if (vk == VK_LCONTROL || vk == VK_RCONTROL) return VK_CONTROL;
    if (vk == VK_LMENU || vk == VK_RMENU) return VK_MENU;
    return vk;
}
/* The framebuffer keeps the game size. The window can be resized, maximized
   or made fullscreen; the picture is scaled to fit and stays centered. */
static int rs_fb_rect(RECT *out) {
    RECT rc;
    int cw, ch, sw, sh;
    if (!rs_hwnd || !rs_fbw || !rs_fbh) return 0;
    GetClientRect(rs_hwnd, &rc);
    cw = rc.right - rc.left; ch = rc.bottom - rc.top;
    if (cw <= 0 || ch <= 0) return 0;
    if (cw * rs_fbh <= ch * rs_fbw) { sw = cw; sh = (int)((double)rs_fbh * cw / rs_fbw + 0.5); }
    else { sh = ch; sw = (int)((double)rs_fbw * ch / rs_fbh + 0.5); }
    if (sw < 1) sw = 1; if (sh < 1) sh = 1;
    out->left = (cw - sw) / 2; out->top = (ch - sh) / 2;
    out->right = out->left + sw; out->bottom = out->top + sh;
    return 1;
}
static double rs_mouse_scale(void) {
    RECT d;
    if (!rs_fb_rect(&d) || d.right <= d.left) return 1.0;
    return (double)g_width / (double)(d.right - d.left);
}
static void rs_set_mouse(int x, int y) {
    RECT d;
    int w, h;
    if (!rs_fb_rect(&d)) { rs_mx = x; rs_my = y; return; }
    w = d.right - d.left; h = d.bottom - d.top;
    rs_mx = (double)(x - d.left) * g_width / w;
    rs_my = (double)(y - d.top) * g_height / h;
    if (rs_mx < 0) rs_mx = 0; if (rs_mx > g_width) rs_mx = g_width;
    if (rs_my < 0) rs_my = 0; if (rs_my > g_height) rs_my = g_height;
}
static void rs_toggle_full(void) {
    if (!rs_hwnd) return;
    if (!rs_full) {
        HMONITOR mon = MonitorFromWindow(rs_hwnd, MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi;
        RECT wr;
        ZeroMemory(&mi, sizeof(mi));
        mi.cbSize = sizeof(mi);
        if (!GetMonitorInfoA(mon, &mi)) return;
        ZeroMemory(&rs_saved_wp, sizeof(rs_saved_wp));
        rs_saved_wp.length = sizeof(rs_saved_wp);
        GetWindowPlacement(rs_hwnd, &rs_saved_wp);
        GetWindowRect(rs_hwnd, &wr);
        rs_saved_wp.rcNormalPosition = wr;
        rs_saved_style = (DWORD)GetWindowLongPtrA(rs_hwnd, GWL_STYLE);
        rs_full = 1;
        SetWindowLongPtrA(rs_hwnd, GWL_STYLE, (LONG_PTR)(WS_POPUP | WS_VISIBLE));
        SetWindowPos(rs_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top,
            mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top,
            SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    } else {
        rs_full = 0;
        SetWindowLongPtrA(rs_hwnd, GWL_STYLE, (LONG_PTR)rs_saved_style);
        SetWindowPlacement(rs_hwnd, &rs_saved_wp);
        SetWindowPos(rs_hwnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    }
    if (rs_locked) rs_reclip();
    SetForegroundWindow(rs_hwnd);
    SetFocus(rs_hwnd);
}
static int rs_find_cam(const GOp *ops, int n, double *cam) {
    int i, k;
    for (i = 0; i < n; i++) {
        if (seq(ops[i].kind, "camera") == 0) {
            for (k = 0; k < 6; k++) cam[k] = ops[i].n[k];
            return 1;
        }
    }
    return 0;
}
/* Draw the latest game frame. Extra frames between two game ticks are drawn
   with the camera moved a little between the last two ticks, so the view
   moves smoothly on high refresh screens while the game logic checks stay
   at the game's own speed. */
static void rs_show_interp(double alpha, const double *prevcam, const double *curcam, int blend) {
    GOp *camop = 0;
    double saved[6];
    int i, k;
    if (blend) {
        for (i = 0; i < cur_nops; i++) if (seq(cur_ops[i].kind, "camera") == 0) { camop = &cur_ops[i]; break; }
        if (camop) {
            for (k = 0; k < 6; k++) {
                saved[k] = camop->n[k];
                camop->n[k] = prevcam[k] + (curcam[k] - prevcam[k]) * alpha;
            }
        }
    }
    rs_render_ops(cur_ops, cur_nops);
    if (camop) for (k = 0; k < 6; k++) camop->n[k] = saved[k];
}
static LRESULT CALLBACK rs_wndproc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CLOSE: rs_quit = 1; return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SIZE:
        if (rs_locked) rs_reclip();
        InvalidateRect(h, 0, FALSE);
        return 0;
    case WM_PAINT: { PAINTSTRUCT ps; BeginPaint(h, &ps); EndPaint(h, &ps); return 0; }
    case WM_KEYDOWN: case WM_SYSKEYDOWN: {
        unsigned vk, raw = (unsigned)w & 255;
        if (raw == VK_F11) { if (!(l & 0x40000000)) rs_toggle_full(); return 0; }
        if (raw == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000)) { if (!(l & 0x40000000)) rs_toggle_full(); return 0; }
        if (m == WM_SYSKEYDOWN && (l & (1 << 29)) && w != VK_MENU) { /* Alt+F4 etc. */ }
        vk = rs_norm_vk(raw);
        if (!(l & 0x40000000)) rs_press[vk] = 1;
        rs_key[vk] = 1;
        if (vk == VK_SPACE || vk == VK_TAB || vk == VK_BACK || vk == VK_LEFT || vk == VK_RIGHT || vk == VK_UP || vk == VK_DOWN) return 0;
        if (vk == 'U' && (rs_key[VK_CONTROL] || rs_key[VK_MENU])) return 0;
        if (vk == VK_F4 && rs_key[VK_MENU]) { rs_quit = 1; return 0; }
        return 0;
    }
    case WM_KEYUP: case WM_SYSKEYUP: {
        unsigned vk = rs_norm_vk((unsigned)w & 255);
        rs_key[vk] = 0;
        return 0;
    }
    case WM_KILLFOCUS: {
        int i;
        for (i = 0; i < 256; i++) { rs_key[i] = 0; rs_press[i] = 0; }
        rs_md = 0; rs_rc = 0;
        return 0;
    }
    case WM_MOUSEMOVE: {
        int x = (short)LOWORD(l), y = (short)HIWORD(l);
        if (rs_locked) {
            RECT rc; int cx, cy;
            GetClientRect(rs_hwnd, &rc);
            cx = (rc.right - rc.left) / 2; cy = (rc.bottom - rc.top) / 2;
            if (x != cx || y != cy) {
                double sc = rs_mouse_scale();
                rs_mdx += (double)(x - cx) * sc; rs_mdy += (double)(y - cy) * sc;
                rs_center_cursor();
            }
        } else {
            rs_set_mouse(x, y);
        }
        return 0;
    }
    case WM_LBUTTONDOWN: {
        rs_set_mouse((short)LOWORD(l), (short)HIWORD(l));
        rs_md = 1; rs_click = 1;
        SetFocus(h);
        SetCapture(h);
        if (rs_lockw && !rs_locked) rs_do_lock();
        return 0;
    }
    case WM_LBUTTONUP:
        rs_md = 0;
        ReleaseCapture();
        return 0;
    case WM_RBUTTONDOWN: {
        rs_set_mouse((short)LOWORD(l), (short)HIWORD(l));
        rs_rc = 1; rs_rclick = 1;
        SetFocus(h);
        SetCapture(h);
        if (rs_lockw && !rs_locked) rs_do_lock();
        return 0;
    }
    case WM_RBUTTONUP:
        rs_rc = 0;
        ReleaseCapture();
        return 0;
    case WM_CONTEXTMENU:
        return 0;
    case WM_MOUSEWHEEL:
        rs_wh += -(double)((short)HIWORD(w)) * 100.0 / 120.0;
        return 0;
    }
    return DefWindowProcA(h, m, w, l);
}
/* The framebuffer follows the window size so the picture stays sharp when the
   window is maximized or fullscreen. Game code keeps the same game pixels;
   drawing commands are scaled by rs_sc. */
static int rs_resize_fb(int w, int h) {
    BITMAPINFO bi;
    unsigned char *bits = 0;
    HBITMAP nb;
    if (w < 1 || h < 1 || !rs_memdc) return 0;
    if (w == rs_fbw && h == rs_fbh && rs_fb) return 1;
    ZeroMemory(&bi, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    nb = CreateDIBSection(rs_memdc, &bi, DIB_RGB_COLORS, (void **)&bits, 0, 0);
    if (!nb || !bits) { if (nb) DeleteObject(nb); return 0; }
    SelectObject(rs_memdc, nb);
    if (rs_bmp) DeleteObject(rs_bmp);
    rs_bmp = nb; rs_fb = (unsigned int *)bits; rs_fbw = w; rs_fbh = h;
    rs_sc = (double)w / (double)g_width;
    return 1;
}
static void rs_fit_fb(void) {
    RECT rc;
    int cw, ch, sw, sh;
    double k;
    if (!rs_hwnd || !rs_memdc || g_width < 1 || g_height < 1) return;
    GetClientRect(rs_hwnd, &rc);
    cw = rc.right - rc.left; ch = rc.bottom - rc.top;
    if (cw <= 0 || ch <= 0) return;
    if ((long long)cw * g_height <= (long long)ch * g_width) { sw = cw; sh = (int)((double)g_height * cw / g_width + 0.5); }
    else { sh = ch; sw = (int)((double)g_width * ch / g_height + 0.5); }
    if (sw < 1) sw = 1; if (sh < 1) sh = 1;
    /* Keep the pixel count under about 2.3 million so big 3D games stay fast. */
    if ((double)sw * (double)sh > 2304000.0) {
        k = sqrt(2304000.0 / ((double)sw * (double)sh));
        sw = (int)(sw * k + 0.5);
        sh = (int)((double)sw * g_height / g_width + 0.5);
    }
    if (sw < 1) sw = 1; if (sh < 1) sh = 1;
    if (sw != rs_fbw || sh != rs_fbh) rs_resize_fb(sw, sh);
}
static void rs_present(void) {
    HDC dc;
    RECT d, rc;
    if (!rs_hwnd || !rs_memdc || !rs_fb) return;
    rs_fit_fb();
    if (!rs_fb) return;
    GdiFlush();
    dc = GetDC(rs_hwnd);
    if (!dc) return;
    if (rs_fb_rect(&d)) {
        GetClientRect(rs_hwnd, &rc);
        if (d.left > 0 || d.top > 0 || d.right < rc.right || d.bottom < rc.bottom) {
            HBRUSH br = (HBRUSH)GetStockObject(BLACK_BRUSH);
            if (d.left > 0) { RECT b = { 0, 0, d.left, rc.bottom }; FillRect(dc, &b, br); }
            if (d.right < rc.right) { RECT b = { d.right, 0, rc.right, rc.bottom }; FillRect(dc, &b, br); }
            if (d.top > 0) { RECT b = { 0, 0, rc.right, d.top }; FillRect(dc, &b, br); }
            if (d.bottom < rc.bottom) { RECT b = { 0, d.bottom, rc.right, rc.bottom }; FillRect(dc, &b, br); }
        }
        if (d.right - d.left == rs_fbw && d.bottom - d.top == rs_fbh) {
            BitBlt(dc, d.left, d.top, rs_fbw, rs_fbh, rs_memdc, 0, 0, SRCCOPY);
        } else {
            SetStretchBltMode(dc, COLORONCOLOR);
            StretchBlt(dc, d.left, d.top, d.right - d.left, d.bottom - d.top, rs_memdc, 0, 0, rs_fbw, rs_fbh, SRCCOPY);
        }
    }
    ReleaseDC(rs_hwnd, dc);
}
static int rs_create_window(const char *title) {
    WNDCLASSA wc;
    RECT r;
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_THICKFRAME;
    HINSTANCE hi = GetModuleHandleA(0);
    BITMAPINFO bi;
    unsigned char *bits = 0;
    HDC screen;
    ZeroMemory(&wc, sizeof(wc));
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = rs_wndproc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursorA(0, (LPCSTR)IDC_ARROW);
    wc.lpszClassName = "RealScriptNativeWindow";
    RegisterClassA(&wc);
    r.left = 0; r.top = 0; r.right = g_width; r.bottom = g_height;
    AdjustWindowRect(&r, style, FALSE);
    rs_hwnd = CreateWindowA("RealScriptNativeWindow", title, style, CW_USEDEFAULT, CW_USEDEFAULT,
        r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);
    if (!rs_hwnd) return 0;
    rs_fbw = g_width; rs_fbh = g_height;
    screen = GetDC(0);
    rs_memdc = CreateCompatibleDC(screen);
    ReleaseDC(0, screen);
    ZeroMemory(&bi, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = rs_fbw;
    bi.bmiHeader.biHeight = -rs_fbh;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    rs_bmp = CreateDIBSection(rs_memdc, &bi, DIB_RGB_COLORS, (void **)&bits, 0, 0);
    if (!rs_bmp || !bits) { rs_hwnd = 0; return 0; }
    SelectObject(rs_memdc, rs_bmp);
    rs_fb = (unsigned int *)bits;
    rs_sc = 1.0;
    rs_mx = rs_fbw / 2.0; rs_my = rs_fbh / 2.0;
    rs_quit = 0; rs_locked = 0; rs_lockw = 0; rs_md = 0; rs_click = 0; rs_rc = 0; rs_rclick = 0;
    rs_mdx = rs_mdy = rs_wh = 0;
    memset(rs_key, 0, sizeof(rs_key)); memset(rs_press, 0, sizeof(rs_press));
    ShowWindow(rs_hwnd, SW_SHOW);
    UpdateWindow(rs_hwnd);
    SetWindowPos(rs_hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
    SetForegroundWindow(rs_hwnd);
    SetFocus(rs_hwnd);
    return 1;
}
static void rs_destroy_window(void) {
    int i;
    rs_do_unlock();
    if (rs_memdc) DeleteDC(rs_memdc);
    if (rs_bmp) DeleteObject(rs_bmp);
    rs_memdc = 0; rs_bmp = 0; rs_fb = 0;
    if (rs_hwnd) { DestroyWindow(rs_hwnd); rs_hwnd = 0; }
    for (i = 0; i < rs_font_n; i++) if (rs_font_cache_f[i]) DeleteObject(rs_font_cache_f[i]);
    rs_font_n = 0;
}

static int native_run_game(void) {
    int live = g_live;
    double step, acc = 0, rstep, ts = 0, next_present = -1.0;
    LARGE_INTEGER freq, prev, now, start;
    int stopped = 0, f = 0;
    int have_cam = 0, ticks = 0;
    double prevcam[6], curcam[6], newcam[6];
    if (g_width < 160) g_width = 160;
    if (g_height < 100) g_height = 100;
    if (!rs_create_window(g_title ? g_title : "RealScript App")) return 0;
    timeBeginPeriod(1);
    srand((unsigned)time(0));
    g_native = 1;
    rs_reset_ops();
    step = 1000.0 / (double)(g_fps > 0 ? g_fps : 60);
    rstep = 1000.0 / (double)(g_renderfps > 0 ? g_renderfps : (g_fps > 0 ? g_fps : 60));
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&prev);
    start = prev;
    if (!live && g_nmovie > 0) { rs_render_ops(g_movie[0].ops, g_movie[0].n); rs_present(); }
    while (!rs_quit) {
        MSG msg;
        while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) { rs_quit = 1; break; }
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        if (rs_quit) break;
        QueryPerformanceCounter(&now);
        ts = (double)(now.QuadPart - start.QuadPart) * 1000.0 / (double)freq.QuadPart;
        {
            double dt = (double)(now.QuadPart - prev.QuadPart) * 1000.0 / (double)freq.QuadPart;
            prev = now;
            if (dt > 250.0) dt = 250.0;
            if (!stopped) {
                if (live) {
                    int n = 0, ticked = 0;
                    acc += dt;
                    while (acc >= step && n < 5) {
                        int st;
                        acc -= step; n++;
                        rs_reset_ops();
                        st = exec_block(g_frame, genv);
                        if (st == FLOW_FINISH || g_finished) stopped = 1;
                        if (had_error) { stopped = 1; break; }
                        rs_press_reset();
                        gc_collect();
                        /* remember the camera so extra frames can move smoothly between ticks */
                        if (rs_find_cam(cur_ops, cur_nops, newcam)) {
                            if (ticks > 0) memcpy(prevcam, curcam, sizeof(prevcam));
                            else memcpy(prevcam, newcam, sizeof(prevcam));
                            memcpy(curcam, newcam, sizeof(curcam));
                            ticks++;
                            have_cam = 1;
                        } else {
                            have_cam = 0;
                            ticks = 0;
                        }
                        ticked = 1;
                        if (stopped) break;
                        if (n >= 5 && acc >= step) acc = 0;
                    }
                    {
                        int want = 0, blend = 0;
                        double alpha = 1.0;
                        if (have_cam && ticks > 1 && !stopped) {
                            /* fixed display grid at renderfps: even frame times, camera moves smoothly */
                            if (next_present < 0) next_present = ts;
                            if (ts >= next_present) {
                                want = 1; blend = 1;
                                if (step > 0) {
                                    alpha = acc / step;
                                    if (alpha < 0) alpha = 0; if (alpha > 1) alpha = 1;
                                }
                                next_present += rstep;
                                if (next_present < ts - rstep) next_present = ts + rstep;
                            }
                        } else if (ticked) {
                            want = 1;
                            next_present = ts + rstep;
                        }
                        if (want) {
                            rs_show_interp(alpha, prevcam, curcam, blend);
                            rs_present();
                        }
                    }
                } else if (g_nmovie > 0) {
                    acc += dt;
                    if (g_nmovie > 1) {
                        while (acc >= step) {
                            acc -= step; f++;
                            if (f >= g_nmovie) f = g_loop ? 0 : g_nmovie - 1;
                        }
                    } else acc = 0;
                    rs_render_ops(g_movie[f].ops, g_movie[f].n);
                    rs_present();
                }
            }
        }
        {
            int close = 0;
            if (live && !stopped && have_cam && ticks > 1 && next_present > ts && next_present - ts < 1.5) close = 1;
            if (close) Sleep(0); else Sleep(1);
        }
    }
    timeEndPeriod(1);
    native_webviewclose();
    g_native = 0;
    rs_destroy_window();
    return 1;
}

/* ---- input values ---- */
static int rs_vk_for_name(const char *name, int *out) {
    char b[32];
    size_t n = slen(name), i;
    if (n >= sizeof(b)) n = sizeof(b) - 1;
    for (i = 0; i < n; i++) { char c = name[i]; if (c >= 'A' && c <= 'Z') c = (char)(c + 32); b[i] = c; }
    b[n] = 0;
    if (seq(b, " ") == 0 || seq(b, "space") == 0 || seq(b, "spacebar") == 0) { *out = VK_SPACE; return 1; }
    if (seq(b, "left") == 0 || seq(b, "arrowleft") == 0 || seq(b, "leftarrow") == 0) { *out = VK_LEFT; return 1; }
    if (seq(b, "right") == 0 || seq(b, "arrowright") == 0 || seq(b, "rightarrow") == 0) { *out = VK_RIGHT; return 1; }
    if (seq(b, "up") == 0 || seq(b, "arrowup") == 0 || seq(b, "uparrow") == 0) { *out = VK_UP; return 1; }
    if (seq(b, "down") == 0 || seq(b, "arrowdown") == 0 || seq(b, "downarrow") == 0) { *out = VK_DOWN; return 1; }
    if (seq(b, "esc") == 0 || seq(b, "escape") == 0) { *out = VK_ESCAPE; return 1; }
    if (seq(b, "return") == 0 || seq(b, "enter") == 0) { *out = VK_RETURN; return 1; }
    if (seq(b, "backspace") == 0) { *out = VK_BACK; return 1; }
    if (seq(b, "tab") == 0) { *out = VK_TAB; return 1; }
    if (seq(b, "delete") == 0 || seq(b, "del") == 0) { *out = VK_DELETE; return 1; }
    if (seq(b, "insert") == 0) { *out = VK_INSERT; return 1; }
    if (seq(b, "home") == 0) { *out = VK_HOME; return 1; }
    if (seq(b, "end") == 0) { *out = VK_END; return 1; }
    if (seq(b, "pageup") == 0) { *out = VK_PRIOR; return 1; }
    if (seq(b, "pagedown") == 0) { *out = VK_NEXT; return 1; }
    if (seq(b, "shift") == 0) { *out = VK_SHIFT; return 1; }
    if (seq(b, "control") == 0 || seq(b, "ctrl") == 0) { *out = VK_CONTROL; return 1; }
    if (seq(b, "alt") == 0) { *out = VK_MENU; return 1; }
    if (seq(b, "capslock") == 0) { *out = VK_CAPITAL; return 1; }
    if (n == 1) {
        char c = b[0];
        if (c >= 'a' && c <= 'z') { *out = (int)(c - 32); return 1; }
        if (c >= '0' && c <= '9') { *out = (int)c; return 1; }
        switch (c) {
        case ';': *out = VK_OEM_1; return 1;
        case ':': *out = VK_OEM_1; return 1;
        case '=': *out = VK_OEM_PLUS; return 1;
        case '+': *out = VK_OEM_PLUS; return 1;
        case ',': *out = VK_OEM_COMMA; return 1;
        case '<': *out = VK_OEM_COMMA; return 1;
        case '-': *out = VK_OEM_MINUS; return 1;
        case '_': *out = VK_OEM_MINUS; return 1;
        case '.': *out = VK_OEM_PERIOD; return 1;
        case '>': *out = VK_OEM_PERIOD; return 1;
        case '/': *out = VK_OEM_2; return 1;
        case '?': *out = VK_OEM_2; return 1;
        case '`': *out = VK_OEM_3; return 1;
        case '~': *out = VK_OEM_3; return 1;
        case '[': *out = VK_OEM_4; return 1;
        case '{': *out = VK_OEM_4; return 1;
        case '\\': *out = VK_OEM_5; return 1;
        case '|': *out = VK_OEM_5; return 1;
        case ']': *out = VK_OEM_6; return 1;
        case '}': *out = VK_OEM_6; return 1;
        case '\'': *out = VK_OEM_7; return 1;
        case '"': *out = VK_OEM_7; return 1;
        case '!': *out = '1'; return 1;
        case '@': *out = '2'; return 1;
        case '#': *out = '3'; return 1;
        case '$': *out = '4'; return 1;
        case '%': *out = '5'; return 1;
        case '^': *out = '6'; return 1;
        case '&': *out = '7'; return 1;
        case '*': *out = '8'; return 1;
        case '(': *out = '9'; return 1;
        case ')': *out = '0'; return 1;
        default: break;
        }
    }
    return 0;
}
static int native_key(const char *name, int pressed) {
    int vk;
    if (!rs_vk_for_name(name, &vk)) return 0;
    return pressed ? (rs_press[vk] != 0) : (rs_key[vk] != 0);
}
static double native_mousex(void) { return rs_mx; }
static double native_mousey(void) { return rs_my; }
static int native_mousedown(void) { return rs_md; }
static int native_clicked(void) { return rs_click; }
static int native_rightclicked(void) { return rs_rclick; }
static int native_rightdown(void) { return rs_rc; }
static double native_wheel(void) { return rs_wh; }
static void native_lockmouse(void) { rs_lockw = 1; }
static void native_unlockmouse(void) { rs_lockw = 0; if (rs_locked) rs_do_unlock(); }
static int native_locked(void) { return rs_locked; }
static double native_movedx(void) { return rs_mdx; }
static double native_movedy(void) { return rs_mdy; }

/* ---- page helpers (native) ---- */
static int native_savefile(const char *name, const char *text) {
    OPENFILENAMEA ofn;
    char file[MAX_PATH];
    FILE *f;
    ZeroMemory(&ofn, sizeof(ofn));
    ZeroMemory(file, sizeof(file));
    if (name && name[0]) { strncpy(file, name, MAX_PATH - 1); }
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = rs_hwnd;
    ofn.lpstrFilter = "Text files\0*.txt;*.rs;*.rsp;*.md\0All files\0*.*\0\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY;
    ofn.lpstrDefExt = "txt";
    if (!GetSaveFileNameA(&ofn)) return 0;
    f = fopen(file, "wb");
    if (!f) return 0;
    { size_t len = slen(text); if (len && fwrite(text, 1, len, f) != len) { fclose(f); return 0; } }
    fclose(f);
    return 1;
}

typedef struct { char question[512]; char text[1024]; int done; int ok; HWND edit; } RsAsk;
static LRESULT CALLBACK rs_ask_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    RsAsk *a = (RsAsk *)GetWindowLongPtrA(h, GWLP_USERDATA);
    if (m == WM_CREATE) {
        CREATESTRUCTA *cs = (CREATESTRUCTA *)l;
        a = (RsAsk *)cs->lpCreateParams;
        SetWindowLongPtrA(h, GWLP_USERDATA, (LONG_PTR)a);
        CreateWindowA("STATIC", a->question, WS_CHILD | WS_VISIBLE | SS_LEFT, 14, 12, 392, 22, h, (HMENU)100, 0, 0);
        a->edit = CreateWindowA("EDIT", a->text, WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL, 14, 38, 392, 24, h, (HMENU)101, 0, 0);
        CreateWindowA("BUTTON", "OK", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 230, 76, 84, 28, h, (HMENU)IDOK, 0, 0);
        CreateWindowA("BUTTON", "Cancel", WS_CHILD | WS_VISIBLE, 322, 76, 84, 28, h, (HMENU)IDCANCEL, 0, 0);
        SetFocus(a->edit);
        SendMessageA(a->edit, EM_SETSEL, 0, -1);
        return 0;
    }
    if (m == WM_COMMAND) {
        int id = LOWORD(w);
        if (id == IDOK) {
            if (a && a->edit) GetWindowTextA(a->edit, a->text, sizeof(a->text));
            if (a) { a->done = 1; a->ok = 1; }
            DestroyWindow(h);
            return 0;
        }
        if (id == IDCANCEL) {
            if (a) { a->done = 1; a->ok = 0; }
            DestroyWindow(h);
            return 0;
        }
    }
    if (m == WM_CLOSE) {
        if (a) { a->done = 1; a->ok = 0; }
        DestroyWindow(h);
        return 0;
    }
    return DefWindowProcA(h, m, w, l);
}
static char *native_asktext(const char *msg, const char *def) {
    RsAsk a;
    WNDCLASSA wc;
    HWND w;
    MSG m;
    RECT r;
    int sw, sh;
    ZeroMemory(&a, sizeof(a));
    if (msg) strncpy(a.question, msg, sizeof(a.question) - 1);
    if (def) strncpy(a.text, def, sizeof(a.text) - 1);
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = rs_ask_proc;
    wc.hInstance = GetModuleHandleA(0);
    wc.hCursor = LoadCursorA(0, (LPCSTR)IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "RealScriptAskBox";
    RegisterClassA(&wc);
    sw = GetSystemMetrics(SM_CXSCREEN); sh = GetSystemMetrics(SM_CYSCREEN);
    r.left = 0; r.top = 0; r.right = 420; r.bottom = 116;
    AdjustWindowRect(&r, WS_POPUP | WS_CAPTION | WS_SYSMENU, FALSE);
    if (rs_hwnd) EnableWindow(rs_hwnd, FALSE);
    w = CreateWindowA("RealScriptAskBox", "RealScript", WS_POPUP | WS_CAPTION | WS_SYSMENU,
        (sw - (r.right - r.left)) / 2, (sh - (r.bottom - r.top)) / 2,
        r.right - r.left, r.bottom - r.top, rs_hwnd, 0, GetModuleHandleA(0), &a);
    if (w) {
        ShowWindow(w, SW_SHOW);
        SetForegroundWindow(w);
        while (!a.done && GetMessageA(&m, 0, 0, 0)) {
            if (!IsDialogMessageA(w, &m)) { TranslateMessage(&m); DispatchMessageA(&m); }
        }
        if (w && IsWindow(w)) DestroyWindow(w);
    }
    if (rs_hwnd) { EnableWindow(rs_hwnd, TRUE); SetForegroundWindow(rs_hwnd); SetFocus(rs_hwnd); }
    if (!a.ok) a.text[0] = 0;
    return sdup(a.text);
}
static int native_openfile(void) {
    OPENFILENAMEA ofn;
    char file[MAX_PATH];
    ZeroMemory(&ofn, sizeof(ofn));
    ZeroMemory(file, sizeof(file));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = rs_hwnd;
    ofn.lpstrFilter = "RealScript files\0*.rs;*.rsp;*.txt;*.md;*.html;*.js;*.json;*.csv\0All files\0*.*\0\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
    if (!GetOpenFileNameA(&ofn)) return 0;
    {
        FILE *f = fopen(file, "rb");
        long len;
        char *buf;
        size_t got;
        if (!f) return 0;
        fseek(f, 0, SEEK_END); len = ftell(f); fseek(f, 0, SEEK_SET);
        if (len < 0) len = 0;
        if (len > 4 * 1024 * 1024) len = 4 * 1024 * 1024;
        buf = (char *)malloc((size_t)len + 1);
        got = fread(buf, 1, (size_t)len, f);
        buf[got] = 0;
        fclose(f);
        free(rs_filetxt); rs_filetxt = buf;
        {
            char *nm = file, *p;
            for (p = file; *p; p++) if (*p == '\\' || *p == '/') nm = p + 1;
            free(rs_filename); rs_filename = sdup(nm);
        }
        rs_filedone = 1;
    }
    return 1;
}
static int native_filedone(void) {
    if (rs_filedone) { rs_filedone = 0; return 1; }
    return 0;
}
static char *native_filetext(void) { return sdup(rs_filetxt ? rs_filetxt : ""); }
static char *native_filename(void) { return sdup(rs_filename ? rs_filename : ""); }
static int native_clipcopy(const char *text) {
    HGLOBAL h;
    size_t len;
    char *p;
    if (!OpenClipboard(rs_hwnd)) return 0;
    EmptyClipboard();
    len = slen(text) + 1;
    h = GlobalAlloc(GMEM_MOVEABLE, len);
    if (!h) { CloseClipboard(); return 0; }
    p = (char *)GlobalLock(h);
    if (!p) { GlobalFree(h); CloseClipboard(); return 0; }
    memcpy(p, text, len);
    GlobalUnlock(h);
    if (!SetClipboardData(CF_TEXT, h)) { GlobalFree(h); CloseClipboard(); return 0; }
    CloseClipboard();
    return 1;
}
static char *native_pasted(void) {
    char *res = 0;
    if (!OpenClipboard(rs_hwnd)) return sdup("");
    {
        HANDLE h = GetClipboardData(CF_TEXT);
        if (h) {
            const char *p = (const char *)GlobalLock(h);
            if (p) { res = sdup(p); GlobalUnlock(h); }
        }
    }
    CloseClipboard();
    return res ? res : sdup("");
}

/* ---- small web view: webview(url, x, y, width, height) and webviewclose() ---- */
static PROCESS_INFORMATION rs_web_pi;
static int rs_web_on = 0;
static void native_webviewclose(void) {
    if (rs_web_on) {
        if (WaitForSingleObject(rs_web_pi.hProcess, 0) == WAIT_TIMEOUT) {
            TerminateProcess(rs_web_pi.hProcess, 0);
            WaitForSingleObject(rs_web_pi.hProcess, 1500);
        }
        CloseHandle(rs_web_pi.hThread);
        CloseHandle(rs_web_pi.hProcess);
        rs_web_on = 0;
    }
}
static int rs_snd_file_ok(const char *p);
static void native_webviewclose(void);
static int rs_find_browser(char *out, size_t cap) {
    static const char *rel[] = {
        "\\Microsoft\\Edge\\Application\\msedge.exe",
        "\\Google\\Chrome\\Application\\chrome.exe",
        0
    };
    static const char *envs[] = { "ProgramFiles(x86)", "ProgramFiles", "LocalAppData", 0 };
    int e, r;
    for (e = 0; envs[e]; e++) {
        const char *base = getenv(envs[e]);
        if (!base || !base[0]) continue;
        for (r = 0; rel[r]; r++) {
            snprintf(out, cap, "%s%s", base, rel[r]);
            if (rs_snd_file_ok(out)) return 1;
        }
    }
    return 0;
}
static void rs_web_make_url(const char *src, char *out, size_t cap) {
    char full[MAX_PATH * 2];
    size_t i, o = 0;
    if (s_startswith(src, "http://") || s_startswith(src, "https://") || s_startswith(src, "file://")) {
        snprintf(out, cap, "%s", src);
        return;
    }
    full[0] = 0;
    if (!rs_snd_file_ok(src)) {
        char exe[MAX_PATH], dir[MAX_PATH];
        size_t n;
        GetModuleFileNameA(0, exe, MAX_PATH);
        strncpy(dir, exe, sizeof(dir) - 1); dir[sizeof(dir) - 1] = 0;
        n = slen(dir);
        while (n > 0 && dir[n - 1] != '\\' && dir[n - 1] != '/') n--;
        dir[n] = 0;
        snprintf(full, sizeof(full), "%s%s", dir, src);
        if (!rs_snd_file_ok(full)) full[0] = 0;
    }
    if (!full[0]) GetFullPathNameA(src, (DWORD)sizeof(full), full, 0);
    snprintf(out, cap, "file:///");
    o = slen(out);
    for (i = 0; full[i] && o + 4 < cap; i++) {
        char c = full[i];
        if (c == '\\') c = '/';
        if (c == ' ') { out[o++] = '%'; out[o++] = '2'; out[o++] = '0'; }
        else if (c == '#') { out[o++] = '%'; out[o++] = '2'; out[o++] = '3'; }
        else if (c == '%') { out[o++] = '%'; out[o++] = '2'; out[o++] = '5'; }
        else out[o++] = c;
    }
    out[o] = 0;
}
static int native_webview(const char *src, double x, double y, double w, double h) {
    char browser[MAX_PATH], url[2048], cmd[4096], profile[MAX_PATH];
    STARTUPINFOA si;
    int px, py, pw, ph;
    POINT origin;
    if (!src || !src[0]) return 0;
    native_webviewclose();
    if (!rs_find_browser(browser, sizeof(browser))) return 0;
    rs_web_make_url(src, url, sizeof(url));
    if (!rs_hwnd) { px = (int)x; py = (int)y; }
    else { origin.x = 0; origin.y = 0; ClientToScreen(rs_hwnd, &origin); px = origin.x + (int)x; py = origin.y + (int)y; }
    pw = (int)w; ph = (int)h;
    if (pw < 220) pw = 220;
    if (ph < 160) ph = 160;
    GetTempPathA(MAX_PATH, profile);
    snprintf(profile + slen(profile), sizeof(profile) - slen(profile), "RealScriptWebView_%lu", (unsigned long)GetCurrentProcessId());
    CreateDirectoryA(profile, 0);
    snprintf(cmd, sizeof(cmd), "\"%s\" --app=\"%s\" --window-size=%d,%d --window-position=%d,%d --user-data-dir=\"%s\" --no-first-run --disable-extensions --disable-background-mode --new-window", browser, url, pw, ph, px - 8, py - 31, profile);
    ZeroMemory(&si, sizeof(si)); si.cb = sizeof(si);
    ZeroMemory(&rs_web_pi, sizeof(rs_web_pi));
    if (!CreateProcessA(browser, cmd, 0, 0, FALSE, 0, 0, 0, &si, &rs_web_pi)) return 0;
    rs_web_on = 1;
    return 1;
}

/* ---- sound: playsound(source) and stopsound() ---- */
static int rs_snd_mci = 0;
static char rs_snd_url[1024];
static char rs_snd_dl[MAX_PATH];
static void native_stopsound(void) {
    if (rs_snd_mci) { mciSendStringA("close rs_snd", 0, 0, 0); rs_snd_mci = 0; }
    PlaySoundA(0, 0, 0);
}
static int rs_snd_file_ok(const char *p) { FILE *f = fopen(p, "rb"); if (f) { fclose(f); return 1; } return 0; }
static int rs_snd_kind_file(const char *p) {
    unsigned char h[12]; FILE *f = fopen(p, "rb"); size_t n;
    if (!f) return 0;
    n = fread(h, 1, 12, f); fclose(f);
    if (n >= 12 && h[0] == 'R' && h[1] == 'I' && h[2] == 'F' && h[3] == 'F' && h[8] == 'W' && h[9] == 'A' && h[10] == 'V' && h[11] == 'E') return 1;
    if (n >= 3 && h[0] == 'I' && h[1] == 'D' && h[2] == '3') return 2;
    if (n >= 2 && h[0] == 0xFF && (h[1] & 0xE0) == 0xE0) return 2;
    return 0;
}
static int native_playsound(const char *src) {
    char local[MAX_PATH * 2];
    int kind;
    if (!src || !src[0]) return 0;
    if (s_startswith(src, "http://") || s_startswith(src, "https://")) {
        if (seq(src, rs_snd_url) == 0 && rs_snd_dl[0] && rs_snd_file_ok(rs_snd_dl)) {
            strncpy(local, rs_snd_dl, sizeof(local) - 1); local[sizeof(local) - 1] = 0;
        } else {
            size_t len = 0;
            char *data = rs_http_win_get(src, &len);
            char tmp[MAX_PATH], ext[8];
            FILE *f;
            if (!data || len < 8) { if (data) free(data); return 0; }
            ext[0] = 0;
            if ((unsigned char)data[0] == 'R' && data[1] == 'I' && data[2] == 'F' && data[3] == 'F') strcpy(ext, "wav");
            else if ((data[0] == 'I' && data[1] == 'D' && data[2] == '3') || ((unsigned char)data[0] == 0xFF && ((unsigned char)data[1] & 0xE0) == 0xE0)) strcpy(ext, "mp3");
            if (!ext[0]) { free(data); return 0; }
            GetTempPathA(MAX_PATH, tmp);
            snprintf(rs_snd_dl, sizeof(rs_snd_dl), "%srealscript_snd_%lu.%s", tmp, (unsigned long)GetCurrentProcessId(), ext);
            f = fopen(rs_snd_dl, "wb");
            if (!f || fwrite(data, 1, len, f) != len) { if (f) fclose(f); free(data); return 0; }
            fclose(f); free(data);
            strncpy(rs_snd_url, src, sizeof(rs_snd_url) - 1); rs_snd_url[sizeof(rs_snd_url) - 1] = 0;
            strncpy(local, rs_snd_dl, sizeof(local) - 1); local[sizeof(local) - 1] = 0;
        }
    } else {
        strncpy(local, src, sizeof(local) - 1); local[sizeof(local) - 1] = 0;
        if (!rs_snd_file_ok(local)) {
            char exe[MAX_PATH], dir[MAX_PATH];
            size_t n;
            GetModuleFileNameA(0, exe, MAX_PATH);
            strncpy(dir, exe, sizeof(dir) - 1); dir[sizeof(dir) - 1] = 0;
            n = slen(dir);
            while (n > 0 && dir[n - 1] != '\\' && dir[n - 1] != '/') n--;
            dir[n] = 0;
            snprintf(local, sizeof(local), "%s%s", dir, src);
            if (!rs_snd_file_ok(local)) return 0;
        }
    }
    kind = rs_snd_kind_file(local);
    native_stopsound();
    if (kind == 1) return PlaySoundA(local, 0, SND_FILENAME | SND_ASYNC | SND_NODEFAULT) ? 1 : 0;
    if (kind == 2) {
        char cmd[MAX_PATH * 3];
        snprintf(cmd, sizeof(cmd), "open \"%s\" type mpegvideo alias rs_snd", local);
        if (mciSendStringA(cmd, 0, 0, 0) != 0) return 0;
        rs_snd_mci = 1;
        if (mciSendStringA("play rs_snd", 0, 0, 0) != 0) { mciSendStringA("close rs_snd", 0, 0, 0); rs_snd_mci = 0; return 0; }
        return 1;
    }
    return 0;
}
#endif
#endif
