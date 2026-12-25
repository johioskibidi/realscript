/* ROS (RealOS) USB: UHCI host controller and a USB Bluetooth (HCI) adapter driver.
   Enumeration works in QEMU (tested with a USB keyboard). The Bluetooth part
   needs a real USB Bluetooth dongle passed to QEMU with -device usb-host.
   QEMU has no Bluetooth device of its own. */
#include "os.h"

static inline void outl_(u16 port, u32 v) { __asm__ volatile("outl %0, %1" : : "a"(v), "Nd"(port)); }
static inline u32 inl_(u16 port) { u32 v; __asm__ volatile("inl %1, %0" : "=a"(v) : "Nd"(port)); return v; }

/* ---------------- PCI config (device + function) ---------------- */
static u32 pci_r(u8 dev, u8 fn, u8 off) {
    outl_(0xCF8, 0x80000000u | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC));
    return inl_(0xCFC);
}
static void pci_w(u8 dev, u8 fn, u8 off, u32 v) {
    outl_(0xCF8, 0x80000000u | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC));
    outl_(0xCFC, v);
}

/* ---------------- UHCI structures ---------------- */
struct Td { volatile u32 link, cs, token, buf; } __attribute__((packed));
struct Qh { volatile u32 head, elem; u32 r0, r1; } __attribute__((packed));

#define NTD 80
static struct Td tds[NTD] __attribute__((aligned(16)));
static struct Qh qh __attribute__((aligned(16)));
static u32 fl[1024] __attribute__((aligned(4096)));
static u8 tbuf[1024] __attribute__((aligned(16)));   /* transfer data buffer */
static u16 uhci_io;
static int uhci_ok;

#define TD_ACTIVE   (1u << 23)
#define TD_ERRMASK  0x007E0000u        /* stall, buffer, babble, crc/timeout, bitstuff */
#define PID_IN      0x69
#define PID_OUT     0xE1
#define PID_SETUP   0x2D

static void uhci_wait_frame(void) {
    u16 f = inw(uhci_io + 0x06) & 0x3FF;
    int g = 0;
    while ((inw(uhci_io + 0x06) & 0x3FF) == f && g++ < 100000) { }
}

static void mk_td(int i, u8 pid, u8 addr, int ep, int toggle, int len, const void *data, int ls) {
    u32 ml = (len == 0) ? 0x7FFu : (((u32)len - 1u) & 0x7FFu);
    tds[i].link = 1;
    tds[i].cs = (3u << 27) | (ls ? (1u << 26) : 0) | TD_ACTIVE;
    tds[i].token = (u32)pid | ((u32)addr << 8) | ((u32)ep << 15) | ((u32)(toggle & 1) << 19) | (ml << 21);
    tds[i].buf = (u32)data;
}

/* Run the queued TDs through the controller. Returns 1 = all done, 0 = timeout, -1 = error. */
static int uhci_run(int ntd) {
    int i, ok = 0, g;
    for (i = 0; i + 1 < ntd; i++) tds[i].link = ((u32)&tds[i + 1]) | 4u;   /* depth first */
    tds[ntd - 1].link = 1;
    qh.elem = ((u32)&tds[0]) | 4u;
    for (g = 0; g < 500; g++) {
        if (!(tds[ntd - 1].cs & TD_ACTIVE)) { ok = 1; break; }
        if (inw(uhci_io + 0x02) & 0x0020) break;       /* controller halted */
        uhci_wait_frame();
    }
    qh.elem = 1;
    uhci_wait_frame();
    uhci_wait_frame();
    if (!ok) return 0;
    for (i = 0; i < ntd; i++) if (tds[i].cs & TD_ERRMASK) return -1;
    return 1;
}

static int td_actual(int i) {
    return (int)(((tds[i].cs & 0x7FFu) + 1u) & 0x7FFu);   /* encoded as n - 1 */
}

/* Control transfer on endpoint 0. Returns bytes of data stage, or -1 on error. */
static int usb_ctrl(u8 addr, int maxpkt, int ls, u8 reqtype, u8 req, u16 val, u16 idx, int len, const void *data) {
    u8 setup[8];
    int n = 0, r, pos, toggle, dir_in, total = 0;
    if (maxpkt < 8) maxpkt = 8;
    setup[0] = reqtype; setup[1] = req;
    setup[2] = (u8)val; setup[3] = (u8)(val >> 8);
    setup[4] = (u8)idx; setup[5] = (u8)(idx >> 8);
    setup[6] = (u8)len; setup[7] = (u8)(len >> 8);
    mk_td(n++, PID_SETUP, addr, 0, 0, 8, setup, ls);
    dir_in = (reqtype & 0x80) != 0;
    toggle = 1;
    pos = 0;
    while (len > 0 && pos < len) {
        int chunk = len - pos;
        if (chunk > maxpkt) chunk = maxpkt;
        if (n >= NTD - 1) return -1;
        mk_td(n++, dir_in ? PID_IN : PID_OUT, addr, 0, toggle, chunk, (const u8 *)data + pos, ls);
        toggle ^= 1;
        pos += chunk;
    }
    if (n >= NTD) return -1;
    mk_td(n++, dir_in ? PID_OUT : PID_IN, addr, 0, 1, 0, NULL, ls);
    r = uhci_run(n);
    if (r != 1) return -1;
    for (pos = 0; pos < n - 2; pos++) total += td_actual(1 + pos);
    return total;
}

/* One IN or OUT packet on a non-control endpoint.
   Returns bytes moved (>= 0), -1 = NAK, -2 = timeout, -3 = error. */
static int usb_pkt(u8 addr, int ep, u8 pid, int toggle, void *data, int len, int ls, int frames) {
    int r, g;
    mk_td(0, pid, addr, ep, toggle, len, data, ls);
    qh.elem = ((u32)&tds[0]) | 4u;
    r = 0;
    for (g = 0; g < frames; g++) {
        if (!(tds[0].cs & TD_ACTIVE)) { r = 1; break; }
        if (inw(uhci_io + 0x02) & 0x0020) break;
        uhci_wait_frame();
    }
    qh.elem = 1;
    uhci_wait_frame();
    uhci_wait_frame();
    if (!r) return -2;
    if (tds[0].cs & TD_ERRMASK) return -3;
    if (tds[0].cs & (1u << 19)) return -1;          /* NAK */
    return td_actual(0);
}

/* ---------------- USB device / Bluetooth adapter state ---------------- */
static int usb_devs;
static int bt_present;
static u8 bt_addr[6];
static char bt_addr_text[20];
static char bt_name[32];
static int bt_hci_ver, bt_hci_rev;
static u8 bt_evt[320];
static int bt_evt_toggle;
static int bt_init_done;
static int dev_maxpkt = 8, dev_ls = 0;
static int ep_evt = 3, ep_evt_mps = 64;
static int ep_in = 1, ep_out = 2;

static void hex_byte(char *p, u8 v) {
    static const char hx[] = "0123456789abcdef";
    p[0] = hx[v >> 4]; p[1] = hx[v & 15];
}
static void bt_set_addr(const u8 *le) {
    int i, p = 0;
    for (i = 5; i >= 0; i--) {
        hex_byte(bt_addr_text + p, le[i]);
        p += 2;
        if (i) bt_addr_text[p++] = ':';
    }
    bt_addr_text[p] = 0;
}

/* Send one HCI command (class request 0x20, bRequest 0) and wait for the
   Command Complete or Command Status event. Returns 1 on status 0. */
static int bt_cmd(const u8 *cmd, int len, u8 *ret, int retcap) {
    u8 c[300];
    int r, tries, g, ep_len;
    if (!bt_present) return 0;
    if (len > (int)sizeof(c)) return 0;
    memcpy(c, cmd, (u32)len);
    r = usb_ctrl(1, dev_maxpkt, dev_ls, 0x20, 0x00, 0, 0, len, c);
    if (r < 0) return 0;
    for (tries = 0; tries < 120; tries++) {
        for (g = 0; g < 6; g++) {
            u16 op = (u16)(cmd[0] | ((u16)cmd[1] << 8));
            r = usb_pkt(1, ep_evt, PID_IN, bt_evt_toggle, bt_evt, ep_evt_mps > 64 ? 64 : ep_evt_mps, dev_ls, 12);
            if (r == -1) { sleep_ms(1); continue; }
            if (r < 0) return 0;
            bt_evt_toggle ^= 1;
            ep_len = r;
            if (ep_len >= 3 && bt_evt[0] == 0x04) {
                u8 ev = bt_evt[1];
                int plen = bt_evt[2];
                if (2 + plen > ep_len) break;
                if (ev == 0x0E && plen >= 3) {                 /* Command Complete */
                    u16 eop = (u16)(bt_evt[4] | ((u16)bt_evt[5] << 8));
                    if (eop == op) {
                        u8 st = bt_evt[6];
                        if (ret && retcap > 0) {
                            int n = plen - 3;
                            if (n > retcap) n = retcap;
                            if (n > 0) memcpy(ret, bt_evt + 7, (u32)n);
                        }
                        return st == 0;
                    }
                } else if (ev == 0x0F && plen >= 3) {          /* Command Status */
                    u16 eop = (u16)(bt_evt[4] | ((u16)bt_evt[5] << 8));
                    if (eop == op) {
                        u8 st = bt_evt[3];
                        if (ret && retcap > 0) ret[0] = st;
                        return st == 0;
                    }
                }
            }
            break;
        }
    }
    return 0;
}

/* ---------------- Bluetooth HCI setup ---------------- */
static void bt_hci_setup(void) {
    u8 c[300], ret[8];
    int n;
    bt_present = 1;
    bt_addr_text[0] = 0;

    /* HCI Reset (OCF 0x0003, OGF 0x03 -> 0x0C03) */
    c[0] = 0x03; c[1] = 0x0C; c[2] = 0x00;
    if (!bt_cmd(c, 3, NULL, 0)) { kprintf("[bt] HCI Reset got no answer\n"); bt_present = 0; return; }
    sleep_ms(250);

    /* Read Local Version Information (0x1001) */
    c[0] = 0x01; c[1] = 0x10; c[2] = 0x00;
    memset(ret, 0, sizeof(ret));
    if (bt_cmd(c, 3, ret, 8)) { bt_hci_ver = ret[1]; bt_hci_rev = (int)(ret[2] | ((u16)ret[3] << 8)); }

    /* Read BD_ADDR (0x1009) */
    c[0] = 0x09; c[1] = 0x10; c[2] = 0x00;
    memset(ret, 0, sizeof(ret));
    if (bt_cmd(c, 3, ret, 8)) {
        memcpy(bt_addr, ret + 1, 6);
        bt_set_addr(bt_addr);
    }

    /* Read Buffer Size (0x1005) */
    c[0] = 0x05; c[1] = 0x10; c[2] = 0x00;
    bt_cmd(c, 3, ret, 8);

    /* Set Event Mask (0x0C01): enable the common events */
    c[0] = 0x01; c[1] = 0x0C; c[2] = 0x08;
    c[3] = 0xFF; c[4] = 0xFF; c[5] = 0xFF; c[6] = 0xFF;
    c[7] = 0xFF; c[8] = 0x1F; c[9] = 0x00; c[10] = 0x00;
    bt_cmd(c, 11, NULL, 0);

    /* Write Scan Enable (0x0C1A): inquiry scan + page scan = discoverable and connectable */
    c[0] = 0x1A; c[1] = 0x0C; c[2] = 0x01; c[3] = 0x03;
    bt_cmd(c, 4, NULL, 0);

    bt_init_done = 1;
    n = ksnprintf(bt_name, sizeof(bt_name), "HCI version 0x%x, revision 0x%x", bt_hci_ver, bt_hci_rev);
    (void)n;
    kprintf("[bt] USB Bluetooth adapter %s, %s\n", bt_addr_text[0] ? bt_addr_text : "(no address)", bt_name);
}

int bt_hw_present(void) { return bt_present; }
const char *bt_hw_addr(void) { return bt_present && bt_addr_text[0] ? bt_addr_text : "unknown"; }
const char *bt_hw_name(void) { return bt_present ? bt_name : ""; }

void bt_hw_poll(void) {
    int r;
    if (!bt_present) return;
    r = usb_pkt(1, ep_evt, PID_IN, bt_evt_toggle, bt_evt, ep_evt_mps > 64 ? 64 : ep_evt_mps, dev_ls, 1);
    if (r > 0) {
        bt_evt_toggle ^= 1;
        /* Async events (connection complete, inquiry result...) are received here.
           The driver keeps the adapter discoverable; event payloads are not used yet. */
    }
}

static int usb_enum_port(int port);
static int msc_setup(int maxpkt, int ls);
/* ---------------- USB mass storage (Bulk-Only Transport + SCSI) ---------------- */
static void uint_delay(void);
static int msc_present, msc_announced, msc_iface, msc_maxpkt, msc_ls;
static int msc_ep_in, msc_ep_out, msc_mps_in = 64, msc_mps_out = 64;
static int msc_tog_in, msc_tog_out;
static u32 msc_tag = 0x12345678u, msc_sectors;
static char msc_name[40] = "USB STORAGE";
static int msc_last_result;

static int msc_bulk(int ep, int in, void *data, int len) {
    u8 *p = (u8 *)data;
    int pos = 0;
    int tgl = in ? msc_tog_in : msc_tog_out;
    int mps = in ? msc_mps_in : msc_mps_out;
    int guard = 0;
    if (mps <= 0 || mps > 64) mps = 64;
    while (pos < len) {
        int chunk = len - pos, r = -2, tries;
        if (chunk > mps) chunk = mps;
        for (tries = 0; tries < 4000; tries++) {
            r = usb_pkt(1, ep, in ? PID_IN : PID_OUT, tgl, p + pos, chunk, msc_ls, 12);
            if (r == -1) { uint_delay(); continue; }   /* NAK: device is busy */
            if (r == -2 && ++guard < 4000) { uint_delay(); continue; }
            if (r < 0) return 0;
            break;
        }
        if (r < 0) return 0;
        pos += chunk;
        tgl ^= 1;
    }
    if (in) msc_tog_in = tgl; else msc_tog_out = tgl;
    return 1;
}
static void uint_delay(void) { int i; for (i = 0; i < 2000; i++) { __asm__ volatile("pause"); } }

static int msc_cmd(const u8 *cdb, int cdblen, void *buf, int len, int dir_in) {
    u8 cbw[31], csw[13];
    int i;
    memset(cbw, 0, 31);
    memcpy(cbw, "USBC", 4);
    msc_tag++;
    cbw[4] = (u8)msc_tag; cbw[5] = (u8)(msc_tag >> 8); cbw[6] = (u8)(msc_tag >> 16); cbw[7] = (u8)(msc_tag >> 24);
    cbw[8] = (u8)len; cbw[9] = (u8)(len >> 8); cbw[10] = (u8)(len >> 16); cbw[11] = (u8)(len >> 24);
    cbw[12] = (u8)(dir_in ? 0x80 : 0);
    cbw[13] = 0;
    cbw[14] = (u8)cdblen;
    memcpy(cbw + 15, cdb, (u32)cdblen);
    msc_tog_in = 0; msc_tog_out = 0;
    if (!msc_present && !msc_maxpkt) return 0;
    if (!msc_bulk(msc_ep_out, 0, cbw, 31)) return 0;
    if (len > 0) {
        if (dir_in) { msc_tog_in = 1; if (!msc_bulk(msc_ep_in, 1, buf, len)) return 0; }
        else { msc_tog_out = 1; if (!msc_bulk(msc_ep_out, 0, buf, len)) return 0; }
    } else {
        msc_tog_in = 1;
    }
    for (i = 0; i < 200; i++) {
        if (msc_bulk(msc_ep_in, 1, csw, 13)) break;
        uint_delay();
    }
    if (i >= 200) return 0;
    if (csw[0] != 'U' || csw[1] != 'S' || csw[2] != 'B' || csw[3] != 'S') return 0;
    msc_last_result = csw[12];
    return (csw[12] == 0 || csw[12] == 1) ? 1 : 0;   /* 1 = leftover data is fine for INQUIRY */
}

static int msc_setup(int maxpkt, int ls) {
    u8 cdb[16], buf[64];
    u8 lun = 0;
    int r, i;
    msc_maxpkt = maxpkt; msc_ls = ls;
    /* GET_MAX_LUN */
    r = usb_ctrl(1, maxpkt, ls, 0xA1, 0xFE, 0, 0, 1, &lun);
    (void)r;
    /* TEST UNIT READY */
    memset(cdb, 0, 16); cdb[0] = 0x00;
    msc_cmd(cdb, 6, NULL, 0, 1);
    sleep_ms(20);
    /* INQUIRY */
    memset(cdb, 0, 16); cdb[0] = 0x12; cdb[4] = 36;
    memset(buf, 0, sizeof(buf));
    if (!msc_cmd(cdb, 6, buf, 36, 1)) { kprintf("[usb] MSC INQUIRY failed\n"); return 0; }
    for (i = 0; i < 16; i++) msc_name[i] = buf[8 + i];
    msc_name[16] = ' ';
    for (i = 0; i < 16; i++) msc_name[17 + i] = buf[16 + i];
    msc_name[33] = 0;
    for (i = 32; i > 0 && msc_name[i] == ' '; i--) msc_name[i] = 0;
    for (i = 0; i < 16 && (msc_name[i] == ' ' || msc_name[i] == 0); ) { /* trim leading spaces */ 
        if (msc_name[i] == ' ') { int k; for (k = i; k < 33; k++) msc_name[k] = msc_name[k + 1]; } else break;
    }
    if (!msc_name[0]) strcpy(msc_name, "USB STORAGE");
    /* READ CAPACITY (10) */
    memset(cdb, 0, 16); cdb[0] = 0x25;
    memset(buf, 0, sizeof(buf));
    if (!msc_cmd(cdb, 10, buf, 8, 1)) { kprintf("[usb] MSC READ CAPACITY failed\n"); return 0; }
    {
        u32 last = ((u32)buf[0] << 24) | ((u32)buf[1] << 16) | ((u32)buf[2] << 8) | buf[3];
        u32 bs = ((u32)buf[4] << 24) | ((u32)buf[5] << 16) | ((u32)buf[6] << 8) | buf[7];
        msc_sectors = last + 1;
        if (bs && bs != 512) { kprintf("[usb] MSC block size %u unsupported\n", bs); msc_sectors = 0; return 0; }
        if (msc_sectors == 0) return 0;
    }
    /* Read sector 0 to check that the drive answers */
    memset(cdb, 0, 16); cdb[0] = 0x28; cdb[8] = 1;
    {
        u8 sec0[512];
        memset(sec0, 0, sizeof(sec0));
        if (!msc_cmd(cdb, 10, sec0, 512, 1)) { kprintf("[usb] MSC READ(10) failed\n"); return 0; }
    }
    msc_present = 1;
    kprintf("[usb] mass storage: %s, %u sectors\n", msc_name, msc_sectors);
    return 1;
}

int usb_msc_present(void) { return msc_present; }
const char *usb_msc_name(void) { return msc_name; }
u32 usb_msc_sectors(void) { return msc_sectors; }
int usb_msc_read(u32 lba, void *buf, u32 count) {
    u32 i;
    u8 *p = (u8 *)buf;
    u8 cdb[16];
    if (!msc_present) return 0;
    for (i = 0; i < count; i++) {
        u32 l = lba + i;
        memset(cdb, 0, 16);
        cdb[0] = 0x28;
        cdb[2] = (u8)(l >> 24); cdb[3] = (u8)(l >> 16); cdb[4] = (u8)(l >> 8); cdb[5] = (u8)l;
        cdb[7] = 0; cdb[8] = 1;
        if (!msc_cmd(cdb, 10, p + (u32)i * 512, 512, 1)) return 0;
    }
    return 1;
}

/* Check the UHCI ports for a newly connected device. Returns 1 when a new
   USB storage device is ready to use. */
int usb_poll_hotplug(void) {
    int port;
    if (!uhci_ok) return 0;
    for (port = 0; port < 2; port++) {
        u16 reg = (u16)(uhci_io + 0x10 + port * 2);
        u16 s = inw(reg);
        if ((s & 0x0003) == 0x0003) {          /* connected and connect status changed */
            outw(reg, 0x0002);                 /* clear the change bit */
            msc_present = 0; msc_announced = 0;
            usb_enum_port(port);
            if (msc_present && !msc_announced) { msc_announced = 1; return 1; }
        }
    }
    return 0;
}

/* ---------------- port probe and enumeration ---------------- */
static int usb_enum_port(int port) {
    u16 reg = (u16)(uhci_io + 0x10 + port * 2);
    u16 s, v;
    int i, r, ls, maxpkt, total, off, in_bt, bt_if;
    u16 vid, pid, cfg_val;
    u8 cfg[256];

    s = inw(reg);
    if (!(s & 0x0001)) return 0;                   /* no device */
    if (s & 0x0100) {                               /* low speed: USB Bluetooth needs full speed */
        kprintf("[usb] port %d: low speed device skipped\n", port + 1);
        return 0;
    }
    /* Port reset: hold reset 50 ms, then clear reset and enable the port */
    outw(reg, 0x0200);
    sleep_ms(60);
    outw(reg, 0x0004 | 0x0002 | 0x0008);            /* enable, clear change bits */
    for (i = 0; i < 20; i++) {
        s = inw(reg);
        if (s & 0x0004) break;
        sleep_ms(10);
    }
    if (!(s & 0x0004)) {
        kprintf("[usb] port %d: device did not enable\n", port + 1);
        return 0;
    }
    ls = (s & 0x0100) ? 1 : 0;
    (void)v;

    /* Device descriptor, first 8 bytes at address 0 with max packet 8 */
    r = usb_ctrl(0, 8, ls, 0x80, 0x06, 0x0100, 0, 8, tbuf);
    if (r < 8) { kprintf("[usb] port %d: no device descriptor (%d)\n", port + 1, r); return 0; }
    maxpkt = tbuf[7];
    if (maxpkt != 8 && maxpkt != 16 && maxpkt != 32 && maxpkt != 64) maxpkt = 8;

    /* Set address 1 */
    r = usb_ctrl(0, maxpkt, ls, 0x00, 0x05, 1, 0, 0, NULL);
    if (r < 0) { kprintf("[usb] port %d: SetAddress failed\n", port + 1); return 0; }
    sleep_ms(10);
    usb_devs++;

    /* Full device descriptor */
    r = usb_ctrl(1, maxpkt, ls, 0x80, 0x06, 0x0100, 0, 18, tbuf);
    if (r < 18) { kprintf("[usb] port %d: device descriptor read failed\n", port + 1); return 0; }
    vid = (u16)(tbuf[8] | (tbuf[9] << 8));
    pid = (u16)(tbuf[10] | (tbuf[11] << 8));
    kprintf("[usb] port %d: USB device %x:%x class %x/%x/%x maxpkt0=%d\n", port + 1, vid, pid,
            tbuf[4], tbuf[5], tbuf[6], maxpkt);

    /* Configuration descriptor: first 9 bytes, then the full set */
    r = usb_ctrl(1, maxpkt, ls, 0x80, 0x06, 0x0200, 0, 9, tbuf);
    if (r < 9) { kprintf("[usb] port %d: no configuration descriptor\n", port + 1); return 0; }
    total = tbuf[2] | (tbuf[3] << 8);
    if (total < 9) return 0;
    if (total > (int)sizeof(cfg)) total = (int)sizeof(cfg);
    r = usb_ctrl(1, maxpkt, ls, 0x80, 0x06, 0x0200, 0, total, cfg);
    if (r < 9) { kprintf("[usb] port %d: configuration read failed\n", port + 1); return 0; }
    if (r < total) total = r;
    cfg_val = (u16)(cfg[5] | (cfg[6] << 8));

    /* Find a Bluetooth interface: class 0xE0, subclass 0x01, protocol 0x01 */
    in_bt = 0; bt_if = 0; msc_iface = 0;
    ep_evt = 0; ep_in = 0; ep_out = 0;
    msc_ep_in = 0; msc_ep_out = 0; msc_mps_in = 64; msc_mps_out = 64;
    for (off = 0; off + 1 < total; ) {
        int bl = cfg[off], bt = cfg[off + 1];
        if (bl < 2 || off + bl > total) break;
        if (bt == 4 && bl >= 9) {                   /* interface */
            in_bt = (cfg[off + 5] == 0xE0 && cfg[off + 6] == 0x01 && cfg[off + 7] == 0x01);
            if (in_bt) { bt_if = 1; kprintf("[usb] Bluetooth interface found\n"); }
            if (cfg[off + 5] == 0x08 && cfg[off + 6] == 0x06 && cfg[off + 7] == 0x50) {
                msc_iface = 1; kprintf("[usb] mass storage interface found\n");
            }
        }
        if (bt == 5 && bl >= 7 && msc_iface) {      /* endpoint of the mass storage interface */
            int epa = cfg[off + 2], attr = cfg[off + 3] & 3;
            int mps = cfg[off + 4] | ((cfg[off + 5] & 7) << 8);
            if (mps <= 0) mps = 64;
            if (attr == 2 && (epa & 0x80)) { msc_ep_in = epa & 15; msc_mps_in = mps; }
            if (attr == 2 && !(epa & 0x80)) { msc_ep_out = epa & 15; msc_mps_out = mps; }
        }
        if (bt == 5 && bl >= 7 && in_bt) {          /* endpoint of the Bluetooth interface */
            int epa = cfg[off + 2], attr = cfg[off + 3] & 3;
            int mps = cfg[off + 4] | ((cfg[off + 5] & 7) << 8);
            if (mps <= 0) mps = 64;
            if (attr == 3 && (epa & 0x80)) { ep_evt = epa & 15; ep_evt_mps = mps; }
            if (attr == 2 && (epa & 0x80)) ep_in = epa & 15;
            if (attr == 2 && !(epa & 0x80)) ep_out = epa & 15;
            kprintf("[usb] Bluetooth endpoint %x type %d maxpkt %d\n", epa, attr, mps);
        }
        off += bl;
    }

    /* Set configuration */
    if (!cfg_val) return 1;
    r = usb_ctrl(1, maxpkt, ls, 0x00, 0x09, cfg_val, 0, 0, NULL);
    if (r < 0) { kprintf("[usb] port %d: SetConfiguration failed\n", port + 1); return 0; }
    sleep_ms(10);
    if (bt_if && ep_evt) {
        dev_maxpkt = maxpkt;
        dev_ls = ls;
        bt_hci_setup();
    }
    if (msc_iface && msc_ep_in && msc_ep_out) {
        dev_maxpkt = maxpkt;
        dev_ls = ls;
        msc_setup(maxpkt, ls);
    }
    return 1;
}

int usb_init(void) {
    int dev, fn, port;
    u32 cls, bar;
    u8 ud, uf;
    if (uhci_ok) return 1;
    ud = 0; uf = 0; bar = 0;
    for (dev = 0; dev < 32 && !bar; dev++) {
        for (fn = 0; fn < 8; fn++) {
            u32 id = pci_r((u8)dev, (u8)fn, 0x00);
            cls = pci_r((u8)dev, (u8)fn, 0x08);
            if (id == 0xFFFFFFFFu) continue;
            if ((cls >> 8) == 0x000C0300u) {        /* USB / UHCI */
                u32 b4 = pci_r((u8)dev, (u8)fn, 0x20);
                if (b4 & 1u) {                      /* I/O space BAR */
                    u32 cmd = pci_r((u8)dev, (u8)fn, 0x04);
                    pci_w((u8)dev, (u8)fn, 0x04, cmd | 5u);   /* I/O space + bus master */
                    /* clear legacy support (BIOS keyboard/mouse emulation) */
                    pci_w((u8)dev, (u8)fn, 0xC0, 0x00008F00u);
                    ud = (u8)dev; uf = (u8)fn;
                    bar = b4 & 0xFFFCu;
                    break;
                }
            }
        }
    }
    if (!bar) { kprintf("[usb] no UHCI controller found\n"); return 0; }
    uhci_io = (u16)bar;
    /* stop, reset */
    outw(uhci_io + 0x00, 0x0002);
    { int i; for (i = 0; i < 100000; i++) if (!(inw(uhci_io + 0x00) & 0x0002)) break; }
    outw(uhci_io + 0x04, 0x0000);                    /* no interrupts */
    qh.head = 1;
    qh.elem = 1;
    qh.r0 = 0; qh.r1 = 0;
    for (port = 0; port < 1024; port++) fl[port] = ((u32)&qh) | 2u;   /* QH in every frame */
    outw(uhci_io + 0x06, 0);                         /* frame number = 0 */
    outl_(uhci_io + 0x08, (u32)fl);                  /* frame list base */
    outw(uhci_io + 0x0C, 0x40);                      /* SOF modify */
    outw(uhci_io + 0x02, 0x003F);                    /* clear status */
    outw(uhci_io + 0x00, 0x00C1);                    /* run + configured + 64 byte packets */
    sleep_ms(10);
    uhci_ok = 1;
    kprintf("[usb] UHCI controller io=%x at pci %d.%d\n", uhci_io, ud, uf);
    for (port = 0; port < 2; port++) usb_enum_port(port);
    if (!usb_devs) kprintf("[usb] no USB device connected\n");
    if (!bt_present) kprintf("[bt] no USB Bluetooth adapter found\n");
    return 1;
}
