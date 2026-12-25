/* ROS (RealOS) FTP file server (port 21, passive mode). Shares the R: RealOS drive. */
#include "os.h"

static int ftp_on;
static int f_ctrl = -1;
static char f_user[40], f_pass[40];
static int f_none;
static char f_in[300], f_userin[40];
static int f_inlen, f_got_user, f_logged;
static char f_cwd[160];
static int f_pasv_port;

static void f_send(int c, const char *s) { if (c >= 0) tcp_write(c, s, (int)strlen(s)); }
static void f_abs(const char *arg, char *out, int cap) {
    if (arg && arg[0] == '/') { ksnprintf(out, cap, "%s", arg); }
    else if (!arg || !arg[0]) { ksnprintf(out, cap, "%s", f_cwd); }
    else if (streq(f_cwd, "/")) { ksnprintf(out, cap, "/%s", arg); }
    else ksnprintf(out, cap, "%s/%s", f_cwd, arg);
}
static int f_wait_data(int secs) {
    u32 end = g_ticks_100 + (u32)secs * 100;
    while ((i32)(g_ticks_100 - end) < 0) {
        int d;
        net_poll();
        d = tcp_accept(f_pasv_port);
        if (d >= 0) return d;
        hlt();
    }
    return -1;
}
static void f_list_cmd(const char *arg) {
    struct FsEntry ents[64];
    char abs[200], line[220], data[4096];
    int n, i, pos = 0, d;
    f_abs(arg, abs, sizeof(abs));
    if (arg && arg[0] && (arg[0] == '-')) f_abs("", abs, sizeof(abs));
    n = fs_list(abs[0] ? abs : "/", ents, 64);
    f_send(f_ctrl, "150 Opening data connection for directory list.\r\n");
    d = f_wait_data(5);
    if (d < 0) { f_send(f_ctrl, "425 No data connection.\r\n"); return; }
    if (n < 0) n = 0;
    for (i = 0; i < n; i++) {
        int l = ksnprintf(line, sizeof(line), "%s 1 ros ros %u Jan 01 00:00 %s\r\n",
                          ents[i].isdir ? "drwxr-xr-x" : "-rw-r--r--", ents[i].size, ents[i].name);
        if (pos + l < (int)sizeof(data) - 2) { memcpy(data + pos, line, (u32)l); pos += l; }
        else { tcp_write(d, data, pos); pos = 0; memcpy(data, line, (u32)l); pos = l; }
    }
    if (pos > 0) tcp_write(d, data, pos);
    tcp_close(d);
    f_send(f_ctrl, "226 Transfer complete.\r\n");
}
static void f_retr(const char *arg) {
    char abs[200];
    u8 *buf; u32 len;
    int d, off = 0;
    f_abs(arg, abs, sizeof(abs));
    if (!fs_read(abs, &buf, &len)) { f_send(f_ctrl, "550 File not found.\r\n"); return; }
    f_send(f_ctrl, "150 Opening data connection.\r\n");
    d = f_wait_data(5);
    if (d < 0) { kfree(buf); f_send(f_ctrl, "425 No data connection.\r\n"); return; }
    while (off < (int)len) {
        int chunk = (int)len - off;
        if (chunk > 1200) chunk = 1200;
        tcp_write(d, buf + off, chunk);
        off += chunk;
    }
    kfree(buf);
    tcp_close(d);
    f_send(f_ctrl, "226 Transfer complete.\r\n");
}
static void f_stor(const char *arg) {
    char abs[200], rep[100];
    u8 *buf = NULL;
    int cap = 0, len = 0, d;
    u32 end;
    f_abs(arg, abs, sizeof(abs));
    f_send(f_ctrl, "150 Opening data connection.\r\n");
    d = f_wait_data(5);
    if (d < 0) { f_send(f_ctrl, "425 No data connection.\r\n"); return; }
    buf = (u8 *)kmalloc(8192); cap = 8192;
    if (!buf) { tcp_close(d); f_send(f_ctrl, "451 Out of memory.\r\n"); return; }
    end = g_ticks_100 + 300;
    while ((i32)(g_ticks_100 - end) < 0 && tcp_conn_state(d) != 0) {
        int av = tcp_avail(d);
        if (tcp_conn_state(d) == 4 && av == 0) break;
        if (av > 0) {
            if (len + av > cap && cap < 1024 * 1024) {
                int nc = cap * 2; u8 *nb;
                while (nc < len + av) nc += 8192;
                if (nc > 1024 * 1024) nc = 1024 * 1024;
                nb = (u8 *)krealloc(buf, (u32)nc);
                if (nb) { buf = nb; cap = nc; }
            }
            { int r = tcp_read(d, buf + len, cap - len); if (r > 0) { len += r; end = g_ticks_100 + 300; } }
        } else { net_poll(); hlt(); }
    }
    tcp_close(d);
    if (fs_write(abs, buf, (u32)len, 0)) { ksnprintf(rep, sizeof(rep), "226 Stored %d bytes.\r\n", len); f_send(f_ctrl, rep); }
    else f_send(f_ctrl, "550 Could not write the file.\r\n");
    kfree(buf);
}
static void f_cmd(char *line) {
    char arg[160], abs[200];
    char *sp;
    int i;
    while (*line == ' ' || *line == '\t') line++;
    sp = strchr(line, ' ');
    if (sp) { *sp = 0; strncpy(arg, sp + 1, 159); arg[159] = 0; }
    else arg[0] = 0;
    for (i = 0; line[i]; i++) if (line[i] >= 'a' && line[i] <= 'z') line[i] = (char)(line[i] - 32);
    if (streq(line, "USER")) {
        strncpy(f_userin, arg, 39); f_userin[39] = 0; f_got_user = 1;
        f_logged = 0;
        f_send(f_ctrl, "331 User name ok, need password.\r\n");
    } else if (streq(line, "PASS")) {
        if (f_none) { f_logged = 1; f_send(f_ctrl, "230 Anonymous login ok.\r\n"); }
        else if (f_got_user && streq(f_userin, f_user) && streq(arg, f_pass)) { f_logged = 1; f_send(f_ctrl, "230 Login ok.\r\n"); }
        else f_send(f_ctrl, "530 Login incorrect.\r\n");
    } else if (streq(line, "QUIT")) {
        f_send(f_ctrl, "221 Goodbye.\r\n");
        tcp_close(f_ctrl); f_ctrl = -1;
    } else if (streq(line, "SYST")) f_send(f_ctrl, "215 UNIX Type: L8\r\n");
    else if (streq(line, "FEAT")) f_send(f_ctrl, "211-Features:\r\n PASV\r\n211 End\r\n");
    else if (streq(line, "NOOP")) f_send(f_ctrl, "200 OK.\r\n");
    else if (streq(line, "TYPE")) f_send(f_ctrl, "200 Type set.\r\n");
    else if (streq(line, "OPTS")) f_send(f_ctrl, "200 OK.\r\n");
    else if (!f_logged) f_send(f_ctrl, "530 Please log in with USER and PASS.\r\n");
    else if (streq(line, "PWD") || streq(line, "XPWD")) {
        char rep[220];
        ksnprintf(rep, sizeof(rep), "257 \"%s\" is the current folder.\r\n", f_cwd[0] ? f_cwd : "/");
        f_send(f_ctrl, rep);
    } else if (streq(line, "CWD") || streq(line, "XCWD")) {
        f_abs(arg, abs, sizeof(abs));
        if (fs_isdir(abs)) {
            strncpy(f_cwd, abs, 159); f_cwd[159] = 0;
            if (f_cwd[0] == 0) strcpy(f_cwd, "/");
            f_send(f_ctrl, "250 Folder changed.\r\n");
        } else f_send(f_ctrl, "550 Not a folder.\r\n");
    } else if (streq(line, "CDUP")) {
        int n = (int)strlen(f_cwd);
        while (n > 1 && f_cwd[n - 1] != '/') n--;
        if (n > 1) f_cwd[n - 1] = 0;
        f_send(f_ctrl, "250 Folder changed.\r\n");
    } else if (streq(line, "PASV")) {
        int p1, p2;
        char rep[120];
        u32 ip = net_my_ip();
        if (f_pasv_port) tcp_unlisten(f_pasv_port);
        f_pasv_port = 2122;
        tcp_listen(f_pasv_port);
        p1 = f_pasv_port >> 8; p2 = f_pasv_port & 255;
        ksnprintf(rep, sizeof(rep), "227 Entering Passive Mode (%u,%u,%u,%u,%d,%d).\r\n",
                  (ip >> 24) & 255, (ip >> 16) & 255, (ip >> 8) & 255, ip & 255, p1, p2);
        f_send(f_ctrl, rep);
    } else if (streq(line, "LIST") || streq(line, "NLST")) f_list_cmd(arg);
    else if (streq(line, "RETR")) f_retr(arg);
    else if (streq(line, "STOR")) f_stor(arg);
    else if (streq(line, "DELE")) {
        f_abs(arg, abs, sizeof(abs));
        f_send(f_ctrl, fs_remove(abs) ? "250 File deleted.\r\n" : "550 Could not delete the file.\r\n");
    } else if (streq(line, "MKD") || streq(line, "XMKD")) {
        f_abs(arg, abs, sizeof(abs));
        f_send(f_ctrl, fs_mkdir(abs) ? "257 Folder made.\r\n" : "550 Could not make the folder.\r\n");
    } else if (streq(line, "RMD") || streq(line, "XRMD")) {
        f_abs(arg, abs, sizeof(abs));
        f_send(f_ctrl, fs_rmdir(abs) ? "250 Folder removed.\r\n" : "550 Could not remove the folder.\r\n");
    } else if (streq(line, "SIZE")) {
        char rep[80];
        f_abs(arg, abs, sizeof(abs));
        i = fs_size(abs);
        if (i >= 0) { ksnprintf(rep, sizeof(rep), "213 %d\r\n", i); f_send(f_ctrl, rep); }
        else f_send(f_ctrl, "550 File not found.\r\n");
    } else f_send(f_ctrl, "502 Command not implemented.\r\n");
}
int ftp_running(void) { return ftp_on; }
int ftp_start(const char *user, const char *pass) {
    if (!net_init()) return 0;
    net_dhcp();
    tcp_listen(21);
    strncpy(f_user, user ? user : "", 39); f_user[39] = 0;
    strncpy(f_pass, pass ? pass : "", 39); f_pass[39] = 0;
    f_none = (!f_user[0] && !f_pass[0]);
    f_ctrl = -1; f_inlen = 0; f_logged = 0; f_got_user = 0;
    strcpy(f_cwd, "/");
    ftp_on = 1;
    return 1;
}
void ftp_stop(void) {
    if (f_ctrl >= 0) tcp_close(f_ctrl);
    if (f_pasv_port) tcp_unlisten(f_pasv_port);
    f_ctrl = -1; f_pasv_port = 0;
    tcp_unlisten(21);
    ftp_on = 0;
}
void ftp_poll(void) {
    int c;
    if (!ftp_on) return;
    if (f_ctrl < 0) {
        c = tcp_accept(21);
        if (c < 0) return;
        f_ctrl = c; f_inlen = 0; f_logged = 0; f_got_user = 0; f_userin[0] = 0;
        strcpy(f_cwd, "/");
        f_send(f_ctrl, "220 ROS (RealOS) FTP server ready.\r\n");
    } else if (tcp_conn_state(f_ctrl) == 0) { f_ctrl = -1; return; }
    if (tcp_conn_state(f_ctrl) == 4 && tcp_avail(f_ctrl) == 0) { tcp_close(f_ctrl); f_ctrl = -1; return; }
    while (f_ctrl >= 0 && tcp_avail(f_ctrl) > 0) {
        char ch;
        if (tcp_read(f_ctrl, &ch, 1) != 1) break;
        if (ch == '\r') continue;
        if (ch == '\n') {
            f_in[f_inlen] = 0;
            f_inlen = 0;
            f_cmd(f_in);
        } else if (f_inlen < 295) f_in[f_inlen++] = ch;
    }
}
