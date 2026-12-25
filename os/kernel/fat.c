/* ROS (RealOS) FAT12/16/32 reader for the USB drive (D:), read-only. */
#include "os.h"

static int f_ok, f_type = 16, f_sec_per_clus = 1, f_reserved, f_fats, f_fat_sz, f_root_entries;
static u32 f_part_lba, f_fat_lba, f_root_lba, f_root_secs, f_data_lba, f_root_clus, f_total_clus;
static char f_label[40];
int g_drive = 0;               /* 0 = R: RealOS drive, 1 = D: USB storage */
char fat_cwd[160] = "";        /* current folder on D:, no leading slash */

static u16 le16f(const u8 *p) { return (u16)(p[0] | (p[1] << 8)); }
static u32 le32f(const u8 *p) { return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24); }
static int rdsec(u32 lba, u8 *buf) { return usb_msc_read(lba, buf, 1); }

int fat_mounted(void) { return f_ok; }
const char *fat_label(void) { return f_label; }
int fat_type(void) { return f_type; }
u32 fat_capacity_mb(void) { return usb_msc_sectors() / 2048; }

static u32 fat_get(u32 clus) {
    u8 s[512];
    u32 fat_lba = f_fat_lba;
    if (f_type == 32) {
        u32 lba = fat_lba + clus / 128;
        if (!rdsec(lba, s)) return 0;
        return le32f(s + (clus % 128) * 4) & 0x0FFFFFFFu;
    } else if (f_type == 16) {
        u32 lba = fat_lba + clus / 256;
        if (!rdsec(lba, s)) return 0;
        return le16f(s + (clus % 256) * 2);
    } else {
        u32 off = clus + clus / 2;
        u32 lba = fat_lba + off / 512;
        u32 o = off % 512;
        if (!rdsec(lba, s)) return 0;
        if (o == 511) {
            u8 s2[512];
            u32 v;
            if (!rdsec(lba + 1, s2)) return 0;
            v = (u32)s[511] | ((u32)s2[0] << 8);
            return (clus & 1) ? (v >> 4) : (v & 0xFFF);
        } else {
            u32 v = (u32)s[o] | ((u32)s[o + 1] << 8);
            return (clus & 1) ? (v >> 4) : (v & 0xFFF);
        }
    }
}
static u32 clus_lba(u32 clus) { return f_data_lba + (clus - 2) * (u32)f_sec_per_clus; }
static u32 clus_end(u32 c) {
    if (f_type == 32) return c >= 0x0FFFFFF8u;
    if (f_type == 16) return c >= 0xFFF8u;
    return c >= 0xFF8u;
}
/* 8.3 name to normal text. */
static void fmt_name(const u8 *e, char *out, int cap) {
    int i, n = 0;
    for (i = 0; i < 8 && e[i] != ' '; i++) if (n < cap - 6) out[n++] = (char)e[i];
    if (e[8] != ' ' && e[8] != 0) {
        if (n < cap - 6) out[n++] = '.';
        for (i = 8; i < 11 && e[i] != ' '; i++) if (n < cap - 2) out[n++] = (char)e[i];
    }
    out[n] = 0;
}
static int name_eq(const char *a, const char *b) {
    while (*a && *b) {
        char x = *a++, y = *b++;
        if (x >= 'a' && x <= 'z') x = (char)(x - 32);
        if (y >= 'a' && y <= 'z') y = (char)(y - 32);
        if (x != y) return 0;
    }
    return *a == 0 && *b == 0;
}

/* Walk a directory. mode 0 = look for name, mode 1 = list entries, mode 2 = count files. */
struct FatFound { int found; int isdir; u32 clus; u32 size; int count; };
static void scan_dir(u32 clus, u32 fixed_lba, int fixed_secs, const char *find, int mode, struct FsEntry *out, int max, int *outn, struct FatFound *res, int depth) {
    u32 cur = clus;
    int done = 0, sec_i = 0;
    u8 s[512];
    int e;
    while (!done) {
        u32 lba;
        if (fixed_lba) {
            if (sec_i >= fixed_secs) break;
            lba = fixed_lba + (u32)sec_i++;
        } else {
            if (cur < 2 || clus_end(cur)) break;
            lba = clus_lba(cur);
            if (sec_i >= f_sec_per_clus) {
                cur = fat_get(cur);
                sec_i = 0;
                if (cur < 2 || clus_end(cur)) break;
                lba = clus_lba(cur);
            }
            sec_i++;
        }
        if (!rdsec(lba, s)) return;
        for (e = 0; e < 16; e++) {
            u8 *ent = s + e * 32;
            char nm[40];
            u32 c, sz;
            int attr;
            if (ent[0] == 0x00) { done = 1; break; }
            if (ent[0] == 0xE5) continue;
            attr = ent[11];
            if (attr == 0x0F) continue;
            if (attr & 0x08) {
                if (!f_label[0]) {
                    int k, n = 0;
                    for (k = 0; k < 11; k++) if (ent[k] != ' ' && n < 39) f_label[n++] = (char)ent[k];
                    f_label[n] = 0;
                }
                continue;
            }
            fmt_name(ent, nm, sizeof(nm));
            if (streq(nm, ".") || streq(nm, "..")) continue;
            c = (u32)le16f(ent + 26) | ((u32)(f_type == 32 ? le16f(ent + 20) : 0) << 16);
            sz = le32f(ent + 28);
            if (mode == 0) {
                if (name_eq(nm, find)) {
                    res->found = 1; res->isdir = (attr & 0x10) ? 1 : 0; res->clus = c; res->size = sz;
                    return;
                }
            } else if (mode == 1) {
                if (*outn < max) {
                    strncpy(out[*outn].name, nm, 27);
                    out[*outn].name[27] = 0;
                    out[*outn].isdir = (attr & 0x10) ? 1 : 0;
                    out[*outn].size = sz;
                    (*outn)++;
                }
            } else if (mode == 2) {
                res->count++;
                if (attr & 0x10) {
                    if (depth < 8 && res->count < 4000) scan_dir(c, 0, 0, NULL, 2, NULL, 0, NULL, res, depth + 1);
                }
            }
        }
    }
}
static u32 root_lba(void) { return f_type == 32 ? 0 : f_root_lba; }
static u32 root_secs(void) { return f_type == 32 ? 0 : f_root_secs; }
static u32 root_clus(void) { return f_type == 32 ? f_root_clus : 0; }

/* Normalise a path relative to fat_cwd. Result has no leading or trailing slash. */
static int norm_path(const char *path, char *out, int cap) {
    char tmp[200];
    int n = 0, i = 0;
    const char *p;
    if (!path || !path[0] || streq(path, ".")) { strncpy(tmp, fat_cwd, 199); tmp[199] = 0; }
    else if (path[0] == '\\' || path[0] == '/') { tmp[0] = 0; }
    else { ksnprintf(tmp, sizeof(tmp), "%s%s%s", fat_cwd, fat_cwd[0] ? "/" : "", path); }
    tmp[199] = 0;
    /* resolve . and .. */
    out[0] = 0; n = 0;
    p = tmp;
    while (*p) {
        char seg[40];
        int sn = 0;
        while (*p == '/' || *p == '\\') p++;
        if (!*p) break;
        while (*p && *p != '/' && *p != '\\' && sn < 38) seg[sn++] = *p++;
        seg[sn] = 0;
        if (streq(seg, ".")) continue;
        if (streq(seg, "..")) {
            while (n > 0 && out[n - 1] != '/') n--;
            if (n > 0) n--;
            out[n] = 0;
            continue;
        }
        if (n + sn + 2 >= cap) return 0;
        if (n > 0) out[n++] = '/';
        memcpy(out + n, seg, (u32)sn); n += sn; out[n] = 0;
    }
    out[n] = 0;
    (void)i;
    return 1;
}
/* Find the folder cluster for a normalised folder path. */
static int find_dir(const char *norm, int *is_dir_out, u32 *clus_out, int *is_root) {
    char path[200], seg[40];
    u32 clus = root_clus(), fixed_lba = root_lba(), fixed_secs = root_secs();
    int pos = 0;
    *is_dir_out = 1; *is_root = 0;
    strncpy(path, norm, 199); path[199] = 0;
    if (!path[0]) { *is_root = 1; *clus_out = clus; return 1; }
    while (path[pos]) {
        int sn = 0;
        struct FatFound f;
        while (path[pos] && path[pos] != '/' && sn < 38) seg[sn++] = path[pos++];
        seg[sn] = 0;
        if (path[pos] == '/') pos++;
        memset(&f, 0, sizeof(f));
        f.found = 0;
        scan_dir(clus, fixed_lba, fixed_secs, seg, 0, NULL, 0, NULL, &f, 0);
        if (!f.found) return 0;
        if (!f.isdir) { *is_dir_out = 0; *clus_out = f.clus; return 2; }
        clus = f.clus; fixed_lba = 0; fixed_secs = 0;
    }
    *clus_out = clus;
    return 1;
}
int fat_exists(const char *path) {
    char norm[200]; int d, r, root; u32 c = 0;
    if (!f_ok || !norm_path(path, norm, sizeof(norm))) return 0;
    r = find_dir(norm, &d, &c, &root);
    return r > 0;
}
int fat_isdir(const char *path) {
    char norm[200]; int d = 0, r, root = 0; u32 c = 0;
    if (!f_ok || !norm_path(path, norm, sizeof(norm))) return 0;
    if (!norm[0]) return 1;
    r = find_dir(norm, &d, &c, &root);
    return r == 1 && d;
}
int fat_chdir(const char *path) {
    char norm[200];
    int d = 0, root = 0, r; u32 c = 0;
    if (!f_ok || !norm_path(path, norm, sizeof(norm))) return 0;
    if (!norm[0]) { fat_cwd[0] = 0; return 1; }
    r = find_dir(norm, &d, &c, &root);
    if (r != 1 || !d) return 0;
    strncpy(fat_cwd, norm, 159); fat_cwd[159] = 0;
    return 1;
}
int fat_list(const char *path, struct FsEntry *out, int max) {
    char norm[200];
    int d = 0, root = 0, r, n = 0; u32 c = 0;
    if (!f_ok) return -1;
    if (!norm_path(path, norm, sizeof(norm))) return -1;
    if (!fat_exists(path)) return -1;
    r = find_dir(norm, &d, &c, &root);
    if (r == 2) return -2;
    if (r != 1) return -1;
    if (root) scan_dir(root_clus(), root_lba(), (int)root_secs(), NULL, 1, out, max, &n, NULL, 0);
    else scan_dir(c, 0, 0, NULL, 1, out, max, &n, NULL, 0);
    return n;
}
int fat_read(const char *path, u8 **out, u32 *len) {
    char norm[200];
    int d = 0, root = 0, r; u32 c = 0;
    struct FatFound f;
    u8 *buf;
    u32 done = 0;
    if (!f_ok || !norm_path(path, norm, sizeof(norm)) || !norm[0]) return 0;
    r = find_dir(norm, &d, &c, &root);
    if (r != 2 || d) return 0;
    memset(&f, 0, sizeof(f));
    /* look up the file again to get its first cluster and size */
    {
        char dir[200];
        int i, last = -1;
        strncpy(dir, norm, 199); dir[199] = 0;
        for (i = 0; dir[i]; i++) if (dir[i] == '/') last = i;
        if (last >= 0) { dir[last] = 0; }
        else dir[0] = 0;
        {
            int dd = 0, rr, rr2 = 0; u32 dc = 0;
            char base[60];
            rr = find_dir(dir, &dd, &dc, &rr2);
            if (rr != 1) return 0;
            strncpy(base, norm + (last >= 0 ? last + 1 : 0), 59); base[59] = 0;
            scan_dir(rr2 ? root_clus() : dc, rr2 ? root_lba() : 0, rr2 ? (int)root_secs() : 0, base, 0, NULL, 0, NULL, &f, 0);
            if (!f.found || f.isdir) return 0;
        }
    }
    if (f.size == 0) { buf = (u8 *)kmalloc(1); if (!buf) return 0; buf[0] = 0; *out = buf; if (len) *len = 0; return 1; }
    if (f.size > 8u * 1024u * 1024u) return 0;
    buf = (u8 *)kmalloc(f.size + 1);
    if (!buf) return 0;
    c = f.clus;
    while (c >= 2 && !clus_end(c) && done < f.size) {
        u32 lba = clus_lba(c), si;
        for (si = 0; si < (u32)f_sec_per_clus && done < f.size; si++) {
            u8 s[512];
            u32 take = f.size - done;
            if (take > 512) take = 512;
            if (!rdsec(lba + si, s)) { kfree(buf); return 0; }
            memcpy(buf + done, s, take);
            done += take;
        }
        c = fat_get(c);
    }
    buf[done] = 0;
    if (len) *len = done;
    *out = buf;
    return 1;
}
int fat_count_files(void) {
    struct FatFound f;
    memset(&f, 0, sizeof(f));
    if (!f_ok) return 0;
    scan_dir(root_clus(), root_lba(), (int)root_secs(), NULL, 2, NULL, 0, NULL, &f, 0);
    return f.count;
}
int fat_mount(void) {
    u8 s[512];
    u32 part = 0, total, fat_sz, root_ent, reserved, fats, spc;
    f_ok = 0; f_label[0] = 0;
    if (!usb_msc_present()) return 0;
    if (!rdsec(0, s)) return 0;
    if (s[510] != 0x55 || s[511] != 0xAA) return 0;
    /* MBR partition table? */
    if (s[446 + 4] != 0 && (s[0] == 0xEB || s[0] == 0xE9 || s[0] == 0x33 || s[0] == 0xFA)) {
        part = 0;   /* boot sector is a FAT volume itself */
    } else if (s[446 + 4] != 0) {
        part = le32f(s + 446 + 8);
        if (!rdsec(part, s)) return 0;
    } else {
        part = 0;
    }
    if (le16f(s + 11) != 512 || s[0] == 0 && s[1] == 0) return 0;
    spc = s[13]; reserved = le16f(s + 14); fats = s[16]; root_ent = le16f(s + 17);
    total = le16f(s + 19) ? le16f(s + 19) : le32f(s + 32);
    fat_sz = le16f(s + 22) ? le16f(s + 22) : le32f(s + 36);
    if (!spc || !reserved || !fats || !fat_sz || !total) return 0;
    f_sec_per_clus = (int)spc; f_reserved = (int)reserved; f_fats = (int)fats; f_fat_sz = (int)fat_sz; f_root_entries = (int)root_ent;
    f_part_lba = part;
    f_total_clus = (total - reserved - fats * fat_sz) / spc;
    if (root_ent == 0) f_type = 32;
    else if (f_total_clus < 4085) f_type = 12;
    else f_type = 16;
    f_fat_lba = part + reserved;
    f_root_lba = f_fat_lba + fats * fat_sz;
    f_root_secs = ((u32)root_ent * 32 + 511) / 512;
    f_data_lba = f_root_lba + f_root_secs;
    f_root_clus = f_type == 32 ? (le32f(s + 44) & 0x0FFFFFFFu) : 0;
    f_label[0] = 0;
    f_ok = 1;
    /* read the label: boot sector first, then the root folder entry */
    if (s[43] != 0 && s[43] != ' ') {
        int i, n = 0;
        for (i = 0; i < 11 && n < 39; i++) if (s[43 + i] != ' ' && s[43 + i] != 0) f_label[n++] = (char)s[43 + i];
        f_label[n] = 0;
    }
    fat_cwd[0] = 0;
    if (!f_label[0]) {
        struct FsEntry tmp[1]; int n = 0;
        scan_dir(root_clus(), root_lba(), (int)root_secs(), NULL, 1, tmp, 0, &n, NULL, 0);
    }
    kprintf("[fat] FAT%d mounted at part %u, label '%s'\n", f_type, part, f_label);
    return 1;
}
