/* ROS (RealOS) filesystem: RAM tree, saved to disk when RealOS is installed. */
#include "os.h"

struct DiskHdr { u32 magic, nnodes, datalen, total; } __attribute__((packed));
struct DiskNode { u8 used, isdir; u16 parent; char name[24]; u32 size; u32 off; } __attribute__((packed));
#define FS_MAGIC 0x53465352u
#define FS_LBA 1536
#define FS_LIMIT (1024u * 1024u)

extern u8 _fsimg_start[], _fsimg_end[];

static struct FsNode nodes[FS_MAXNODES];
static int nnodes = 0;
char fs_cwd[160] = "/home/user";
static int cwd_node = 0;
int fs_installed = 0;
static char cur_user[32] = "user";
static char home_dir[64] = "/home/user";
char cfg_buf[160];

static int find_child(int parent, const char *name) {
    int i;
    for (i = 0; i < nnodes; i++)
        if (nodes[i].used && nodes[i].parent == parent && streq(nodes[i].name, name)) return i;
    return -1;
}
static int valid_name(const char *s) {
    int n = 0;
    if (!s || !*s) return 0;
    for (; *s; s++, n++) {
        char c = *s;
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.')) return 0;
    }
    return n > 0 && n < FS_MAXNAME;
}
int fs_abs(const char *path, char *out, int cap) {
    char raw[320], tmp[200], seg[64];
    int len = 0, i = 0, rl = 0;
    const char *p;
    if (!path) path = ".";
    if (path[0] == '/') { rl = 0; }
    else {
        for (p = fs_cwd; *p && rl < (int)sizeof(raw) - 2; p++) raw[rl++] = *p;
        raw[rl++] = '/';
    }
    for (p = path; *p && rl < (int)sizeof(raw) - 2; p++) raw[rl++] = *p;
    raw[rl] = 0;
    tmp[0] = 0;
    while (i < rl) {
        int sn = 0;
        while (i < rl && raw[i] == '/') i++;
        while (i < rl && raw[i] != '/' && sn < (int)sizeof(seg) - 1) seg[sn++] = raw[i++];
        seg[sn] = 0;
        if (sn == 0 || streq(seg, ".")) continue;
        if (streq(seg, "..")) {
            while (len > 1 && tmp[len - 1] != '/') len--;
            if (len > 1) len--;
            tmp[len] = 0;
            continue;
        }
        if (len + sn + 1 >= (int)sizeof(tmp)) break;
        tmp[len++] = '/';
        memcpy(tmp + len, seg, (unsigned int)sn);
        len += sn;
        tmp[len] = 0;
    }
    if (len == 0) { tmp[0] = '/'; tmp[1] = 0; }
    if ((int)strlen(tmp) >= cap) return 0;
    strcpy(out, tmp);
    return 1;
}
static int find_abs(const char *abs) {
    int idx = 0, i = 0;
    if (!abs || abs[0] != '/') return -1;
    while (abs[i] == '/') i++;
    while (abs[i]) {
        char seg[64]; int sn = 0, c;
        while (abs[i] && abs[i] != '/' && sn < (int)sizeof(seg) - 1) seg[sn++] = abs[i++];
        seg[sn] = 0;
        while (abs[i] == '/') i++;
        c = find_child(idx, seg);
        if (c < 0) return -1;
        idx = c;
    }
    return idx;
}
int fs_find(const char *path) {
    char abs[200];
    if (!fs_abs(path, abs, sizeof(abs))) return -1;
    return find_abs(abs);
}
int fs_isdir(const char *path) { int i = fs_find(path); return i >= 0 && nodes[i].isdir; }
int fs_exists(const char *path) { return fs_find(path) >= 0; }
static int split_parent(const char *abs, char *name, int namecap) {
    int i = (int)strlen(abs), j;
    char parent[200];
    if (i == 0) return -1;
    j = i;
    while (j > 0 && abs[j - 1] != '/') j--;
    if (i - j <= 0 || i - j >= namecap) return -1;
    memcpy(name, abs + j, (unsigned int)(i - j));
    name[i - j] = 0;
    if (j == 0) strcpy(parent, "/");
    else {
        memcpy(parent, abs, (unsigned int)(j - 1));
        parent[j - 1] = 0;
        if (parent[0] == 0) strcpy(parent, "/");
    }
    return find_abs(parent);
}
static int alloc_node(void) {
    int i;
    for (i = 0; i < FS_MAXNODES; i++) if (!nodes[i].used) {
        memset(&nodes[i], 0, sizeof(nodes[i]));
        nodes[i].used = 1;
        if (i + 1 > nnodes) nnodes = i + 1;
        return i;
    }
    return -1;
}
int fs_mkdir(const char *path) {
    char abs[200], name[40];
    int p, n;
    if (!fs_abs(path, abs, sizeof(abs))) return 0;
    if (streq(abs, "/")) return 0;
    if (find_abs(abs) >= 0) return 0;
    p = split_parent(abs, name, sizeof(name));
    if (p < 0 || !nodes[p].isdir || !valid_name(name)) return 0;
    n = alloc_node();
    if (n < 0) return 0;
    nodes[n].isdir = 1;
    nodes[n].parent = (i16)p;
    strncpy(nodes[n].name, name, 23);
    fs_save();
    return 1;
}
int fs_rmdir(const char *path) {
    char abs[200];
    int idx, i;
    if (!fs_abs(path, abs, sizeof(abs))) return 0;
    if (streq(abs, "/")) return 0;
    idx = find_abs(abs);
    if (idx <= 0 || !nodes[idx].isdir) return 0;
    for (i = 0; i < nnodes; i++) if (nodes[i].used && nodes[i].parent == idx) return 0;
    nodes[idx].used = 0;
    fs_save();
    return 1;
}
int fs_remove(const char *path) {
    char abs[200];
    int idx;
    if (!fs_abs(path, abs, sizeof(abs))) return 0;
    idx = find_abs(abs);
    if (idx <= 0 || nodes[idx].isdir) return 0;
    if (nodes[idx].data) kfree(nodes[idx].data);
    memset(&nodes[idx], 0, sizeof(nodes[idx]));
    fs_save();
    return 1;
}
int fs_rename(const char *path, const char *newname) {
    char abs[200], nm[40];
    int idx, p;
    if (!valid_name(newname) || !fs_abs(path, abs, sizeof(abs))) return 0;
    idx = find_abs(abs);
    if (idx <= 0) return 0;
    p = nodes[idx].parent;
    if (find_child(p, newname) >= 0) return 0;
    strncpy(nm, newname, 23);
    nm[23] = 0;
    strcpy(nodes[idx].name, nm);
    fs_save();
    return 1;
}
static void sort_idx(int *v, int n) {
    int i, j;
    for (i = 1; i < n; i++) {
        int k = v[i];
        for (j = i - 1; j >= 0 && strcmp(nodes[v[j]].name, nodes[k].name) > 0; j--) v[j + 1] = v[j];
        v[j + 1] = k;
    }
}
int fs_list(const char *path, struct FsEntry *out, int max) {
    int idx, i, n = 0, list[FS_MAXNODES];
    if (!fs_exists(path)) return -1;
    idx = fs_find(path);
    if (idx < 0 || !nodes[idx].isdir) return -2;
    for (i = 0; i < nnodes; i++) if (nodes[i].used && nodes[i].parent == idx) list[n++] = i;
    sort_idx(list, n);
    for (i = 0; i < n && i < max; i++) {
        strncpy(out[i].name, nodes[list[i]].name, 27);
        out[i].name[27] = 0;
        out[i].isdir = nodes[list[i]].isdir;
        out[i].size = nodes[list[i]].size;
    }
    return n > max ? max : n;
}
int fs_read(const char *path, u8 **out, u32 *len) {
    int idx = fs_find(path);
    u8 *b;
    if (idx < 0 || nodes[idx].isdir) return 0;
    b = (u8 *)kmalloc(nodes[idx].size + 1);
    if (!b) return 0;
    if (nodes[idx].size) memcpy(b, nodes[idx].data, nodes[idx].size);
    b[nodes[idx].size] = 0;
    if (out) *out = b; else kfree(b);
    if (len) *len = nodes[idx].size;
    return 1;
}
int fs_read_text(const char *path, char *out, int cap) {
    int idx = fs_find(path);
    u32 n;
    if (cap <= 0) return 0;
    if (idx < 0 || nodes[idx].isdir) { out[0] = 0; return 0; }
    n = nodes[idx].size;
    if (n > (u32)(cap - 1)) n = (u32)(cap - 1);
    if (n) memcpy(out, nodes[idx].data, n);
    out[n] = 0;
    return 1;
}
int fs_write(const char *path, const void *data, u32 len, int append) {
    char abs[200], name[40];
    int idx, p;
    u8 *nb;
    if (!fs_abs(path, abs, sizeof(abs))) return 0;
    if (streq(abs, "/")) return 0;
    idx = find_abs(abs);
    if (idx >= 0) {
        if (nodes[idx].isdir) return 0;
        if (append) {
            u32 old = nodes[idx].size;
            nb = (u8 *)krealloc(nodes[idx].data, old + len + 1);
            if (!nb) return 0;
            nodes[idx].data = nb;
            if (len) memcpy(nodes[idx].data + old, data, len);
            nodes[idx].size = old + len;
            nodes[idx].data[nodes[idx].size] = 0;
        } else {
            nb = (u8 *)kmalloc(len + 1);
            if (!nb) return 0;
            if (len) memcpy(nb, data, len);
            nb[len] = 0;
            if (nodes[idx].data) kfree(nodes[idx].data);
            nodes[idx].data = nb;
            nodes[idx].size = len;
        }
    } else {
        p = split_parent(abs, name, sizeof(name));
        if (p < 0 || !nodes[p].isdir || !valid_name(name)) return 0;
        idx = alloc_node();
        if (idx < 0) return 0;
        nodes[idx].parent = (i16)p;
        strncpy(nodes[idx].name, name, 23);
        nb = (u8 *)kmalloc(len + 1);
        if (!nb) { nodes[idx].used = 0; return 0; }
        if (len) memcpy(nb, data, len);
        nb[len] = 0;
        nodes[idx].data = nb;
        nodes[idx].size = len;
    }
    fs_save();
    return 1;
}
int fs_write_text(const char *path, const char *text) { return fs_write(path, text, (u32)strlen(text), 0); }
int fs_append_text(const char *path, const char *text) { return fs_write(path, text, (u32)strlen(text), 1); }
int fs_size(const char *path) { int idx = fs_find(path); return idx >= 0 && !nodes[idx].isdir ? (int)nodes[idx].size : -1; }
int fs_chdir(const char *path) {
    char abs[200];
    int idx;
    if (!fs_abs(path, abs, sizeof(abs))) return 0;
    idx = find_abs(abs);
    if (idx < 0 || !nodes[idx].isdir) return 0;
    strcpy(fs_cwd, abs);
    cwd_node = idx;
    return 1;
}
u32 fs_used_bytes(void) {
    u32 t = 0; int i;
    for (i = 0; i < nnodes; i++) if (nodes[i].used && !nodes[i].isdir) t += nodes[i].size;
    return t;
}
int fs_total_files(void) {
    int i, n = 0;
    for (i = 0; i < nnodes; i++) if (nodes[i].used && !nodes[i].isdir) n++;
    return n;
}
const char *fs_home(void) { return home_dir; }
const char *fs_current_user(void) { return cur_user; }

/* ---------- config ---------- */
static char cfgfile[4096];
int cfg_get_int(const char *key, int def);
const char *cfg_get(const char *key, const char *def) {
    char *line;
    int kl = (int)strlen(key);
    cfgfile[0] = 0;
    fs_read_text("/system/config.cfg", cfgfile, sizeof(cfgfile));
    for (line = cfgfile; line && *line; ) {
        char *nl = strchr(line, '\n');
        if (strncmp(line, key, (unsigned int)kl) == 0 && line[kl] == '=') {
            char *v = line + kl + 1;
            int n = 0;
            while (v[n] && v[n] != '\n' && n < 100) n++;
            memcpy(cfg_buf, v, (unsigned int)n);
            cfg_buf[n] = 0;
            return cfg_buf;
        }
        if (!nl) break;
        line = nl + 1;
    }
    return def;
}
void cfg_set(const char *key, const char *value) {
    char out[4096];
    char *line;
    int kl = (int)strlen(key), on = 0, done = 0;
    cfgfile[0] = 0;
    fs_read_text("/system/config.cfg", cfgfile, sizeof(cfgfile));
    for (line = cfgfile; line && *line; ) {
        char *nl = strchr(line, '\n');
        int len = nl ? (int)(nl - line) : (int)strlen(line);
        char cur[200];
        if (len > 190) len = 190;
        memcpy(cur, line, (unsigned int)len);
        cur[len] = 0;
        if (strncmp(cur, key, (unsigned int)kl) == 0 && cur[kl] == '=') {
            on += ksnprintf(out + on, (int)sizeof(out) - on, "%s=%s\n", key, value);
            done = 1;
        } else if (len > 0) {
            on += ksnprintf(out + on, (int)sizeof(out) - on, "%s\n", cur);
        }
        if (!nl) break;
        line = nl + 1;
    }
    if (!done) on += ksnprintf(out + on, (int)sizeof(out) - on, "%s=%s\n", key, value);
    fs_write_text("/system/config.cfg", out);
}
int setting_get_int(const char *key, int def) {
    const char *v = cfg_get(key, NULL);
    if (!v) return def;
    return atoi_simple(v) != 0;
}
void setting_set_int(const char *key, int v) { cfg_set(key, v ? "1" : "0"); }
int setting_toggle(const char *key, int def) {
    int v = !setting_get_int(key, def);
    setting_set_int(key, v);
    return v;
}

/* ---------- users ---------- */
static char users_raw[1024];
static char user_names[24][32];
static int user_cnt = -1;
static void load_users(void) {
    char *p;
    int n;
    if (user_cnt >= 0) return;
    users_raw[0] = 0;
    fs_read_text("/system/users", users_raw, sizeof(users_raw));
    user_cnt = 0;
    p = users_raw;
    while (*p && user_cnt < 24) {
        int len = 0;
        char *nl = strchr(p, '\n');
        len = nl ? (int)(nl - p) : (int)strlen(p);
        if (len > 0 && len < 31) {
            int i, ok = 1;
            for (i = 0; i < len; i++) if (!((p[i] >= 'a' && p[i] <= 'z') || (p[i] >= 'A' && p[i] <= 'Z') || (p[i] >= '0' && p[i] <= '9') || p[i] == '_' || p[i] == '-')) ok = 0;
            if (ok) { memcpy(user_names[user_cnt], p, (unsigned int)len); user_names[user_cnt][len] = 0; user_cnt++; }
        }
        if (!nl) break;
        p = nl + 1;
    }
    if (user_cnt == 0) { strcpy(user_names[0], "user"); user_cnt = 1; }
}
int fs_user_count(void) { load_users(); return user_cnt; }
const char *fs_user_at(int i) { load_users(); return i >= 0 && i < user_cnt ? user_names[i] : ""; }
void fs_set_user(const char *name) {
    int i;
    load_users();
    for (i = 0; i < user_cnt; i++) if (streq(user_names[i], name)) {
        strncpy(cur_user, name, 31);
        ksnprintf(home_dir, sizeof(home_dir), "/home/%s", name);
        if (!fs_isdir(home_dir)) { fs_mkdir("/home"); fs_mkdir(home_dir); }
        fs_chdir(home_dir);
        return;
    }
}
static void save_users(void) {
    char buf[1024];
    int i, n = 0;
    for (i = 0; i < user_cnt; i++) n += ksnprintf(buf + n, (int)sizeof(buf) - n, "%s\n", user_names[i]);
    fs_write_text("/system/users", buf);
}
int fs_add_user(const char *name) {
    int i;
    load_users();
    if (!valid_name(name) || strlen(name) > 20) return 0;
    for (i = 0; i < user_cnt; i++) if (streq(user_names[i], name)) return 0;
    if (user_cnt >= 24) return 0;
    strcpy(user_names[user_cnt++], name);
    save_users();
    {
        char h[64];
        ksnprintf(h, sizeof(h), "/home/%s", name);
        if (!fs_isdir(h)) { if (!fs_isdir("/home")) fs_mkdir("/home"); fs_mkdir(h); }
    }
    return 1;
}
int fs_del_user(const char *name) {
    int i, j;
    load_users();
    if (streq(name, "user") || streq(name, cur_user)) return 0;
    for (i = 0; i < user_cnt; i++) if (streq(user_names[i], name)) break;
    if (i >= user_cnt) return 0;
    for (j = i; j < user_cnt - 1; j++) strcpy(user_names[j], user_names[j + 1]);
    user_cnt--;
    save_users();
    return 1;
}

/* ---------- save / load ---------- */
static void fs_clear(void) {
    int i;
    for (i = 0; i < nnodes; i++) if (nodes[i].used && !nodes[i].isdir && nodes[i].data) kfree(nodes[i].data);
    memset(nodes, 0, sizeof(nodes));
    nnodes = 0;
}
static int fs_parse(const u8 *blob, u32 len) {
    const struct DiskHdr *h = (const struct DiskHdr *)blob;
    const struct DiskNode *dn;
    int i;
    if (len < sizeof(struct DiskHdr) || h->magic != FS_MAGIC) return 0;
    if (h->nnodes == 0 || h->nnodes > FS_MAXNODES || h->total > len) return 0;
    if (sizeof(struct DiskHdr) + h->nnodes * sizeof(struct DiskNode) + h->datalen > len) return 0;
    fs_clear();
    dn = (const struct DiskNode *)(blob + sizeof(struct DiskHdr));
    nnodes = (int)h->nnodes;
    for (i = 0; i < nnodes; i++) {
        nodes[i].used = dn[i].used;
        nodes[i].isdir = dn[i].isdir;
        nodes[i].parent = (i16)dn[i].parent;
        memcpy(nodes[i].name, dn[i].name, 24);
        nodes[i].name[23] = 0;
        if (!dn[i].isdir && dn[i].size > 0) {
            if (dn[i].off + dn[i].size > h->datalen) return 0;
            nodes[i].data = (u8 *)kmalloc(dn[i].size + 1);
            if (nodes[i].data) {
                memcpy(nodes[i].data, blob + sizeof(struct DiskHdr) + h->nnodes * sizeof(struct DiskNode) + dn[i].off, dn[i].size);
                nodes[i].data[dn[i].size] = 0;
            }
            nodes[i].size = dn[i].size;
        }
    }
    nodes[0].used = 1; nodes[0].isdir = 1; nodes[0].parent = 0;
    return 1;
}
void fs_reload_default(void) {
    fs_parse(_fsimg_start, (u32)(_fsimg_end - _fsimg_start));
    fs_chdir("/home/user");
}
int fs_write_disk_at(u32 base) {
    int map[FS_MAXNODES];
    u32 count = 0, dataLen = 0, total, dpos = 0;
    u8 *buf;
    struct DiskHdr *h;
    struct DiskNode *dn;
    int i;
    if (!ata_present()) return 0;
    for (i = 0; i < nnodes; i++) {
        if (nodes[i].used) map[i] = (int)count++;
        else map[i] = -1;
    }
    for (i = 0; i < nnodes; i++) if (nodes[i].used && !nodes[i].isdir) { dataLen = (dataLen + 3) & ~3u; dataLen += nodes[i].size; }
    dataLen = (dataLen + 3) & ~3u;
    total = sizeof(struct DiskHdr) + count * sizeof(struct DiskNode) + dataLen;
    if (total > FS_LIMIT) return 0;
    buf = (u8 *)kcalloc((total + 511) & ~511u);
    if (!buf) return 0;
    h = (struct DiskHdr *)buf;
    h->magic = FS_MAGIC; h->nnodes = count; h->datalen = dataLen; h->total = total;
    dn = (struct DiskNode *)(buf + sizeof(struct DiskHdr));
    for (i = 0; i < nnodes; i++) {
        int k;
        if (!nodes[i].used) continue;
        k = map[i];
        dn[k].used = 1;
        dn[k].isdir = nodes[i].isdir;
        dn[k].parent = (u16)(nodes[i].parent >= 0 && map[nodes[i].parent] >= 0 ? map[nodes[i].parent] : 0);
        memcpy(dn[k].name, nodes[i].name, 24);
        if (!nodes[i].isdir) {
            dn[k].off = dpos;
            dn[k].size = nodes[i].size;
            if (nodes[i].size) memcpy(buf + sizeof(struct DiskHdr) + count * sizeof(struct DiskNode) + dpos, nodes[i].data, nodes[i].size);
            dpos = (dpos + nodes[i].size + 3) & ~3u;
        }
    }
    i = ata_write(base + FS_LBA, buf, ((u32)total + 511) / 512);
    kfree(buf);
    return i;
}
int fs_write_disk(void) {
    return fs_write_disk_at(bootinfo->part_lba);
}
void fs_save(void) {
    if (fs_installed && ata_present()) fs_write_disk();
}
int fs_init(void) {
    int ok = 0;
    fs_installed = bootinfo->bootdrv >= 0x80;
    memset(nodes, 0, sizeof(nodes));
    nnodes = 0;
    if (fs_installed && ata_present()) {
        struct DiskHdr hdr;
        u8 sec[512];
        u32 base = bootinfo->part_lba;
        memset(&hdr, 0, sizeof(hdr));
        if (ata_read(base + FS_LBA, sec, 1)) {
            memcpy(&hdr, sec, sizeof(hdr));
            if (hdr.magic == FS_MAGIC && hdr.total >= sizeof(struct DiskHdr) && hdr.total <= FS_LIMIT) {
                u8 *buf = (u8 *)kmalloc((hdr.total + 511) & ~511u);
                if (buf && ata_read(base + FS_LBA, buf, (hdr.total + 511) / 512)) ok = fs_parse(buf, hdr.total);
                if (buf) kfree(buf);
            }
        }
        if (!ok) kputs("[fs] no saved filesystem, using default image\n");
    }
    if (!ok) ok = fs_parse(_fsimg_start, (u32)(_fsimg_end - _fsimg_start));
    if (!ok) {
        /* last resort: make an empty tree */
        fs_clear();
        nodes[0].used = 1; nodes[0].isdir = 1; nodes[0].parent = 0; strcpy(nodes[0].name, "/"); nnodes = 1;
        fs_mkdir("/system"); fs_mkdir("/system/config.cfg");
        fs_mkdir("/home"); fs_mkdir("/home/user");
    }
    {
        const char *u = "user";
        char ub[64];
        fs_read_text("/system/config.cfg", ub, sizeof(ub));
        {
            char *p = strstr(ub, "user=");
            if (p) {
                int n = 0;
                p += 5;
                while (p[n] && p[n] != '\n' && n < 30) { cfg_buf[n] = p[n]; n++; }
                cfg_buf[n] = 0;
                if (cfg_buf[0]) u = cfg_buf;
            }
        }
        strncpy(cur_user, u, 31); cur_user[31] = 0;
        ksnprintf(home_dir, sizeof(home_dir), "/home/%s", cur_user);
        if (!fs_isdir(home_dir)) { if (!fs_isdir("/home")) fs_mkdir("/home"); fs_mkdir(home_dir); }
        fs_chdir(home_dir);
    }
    return ok;
}
