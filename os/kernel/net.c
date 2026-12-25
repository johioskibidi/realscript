/* ROS (RealOS) network: Intel e1000/e1000e, Realtek RTL8139 and virtio-net NICs, ARP, IPv4, DHCP, UDP/DNS and TCP.
   Works with QEMU user-mode networking (DHCP address, gateway 10.0.2.2). */
#include "os.h"

#define NET_MAX_DL (8u * 1024u * 1024u)

static inline void outl_(u16 port, u32 v) { __asm__ volatile("outl %0, %1" : : "a"(v), "Nd"(port)); }
static inline u32 inl_(u16 port) { u32 v; __asm__ volatile("inl %1, %0" : "=a"(v) : "Nd"(port)); return v; }

static int nic_ok;
static int nic_kind; /* 1 = e1000, 2 = rtl8139, 3 = virtio-net */
static volatile u8 *mmio;
static u8 mac[6], hw_mac[6];
static int hw_mac_ok;
static u32 my_ip = 0x0A00020Fu;   /* 10.0.2.15 */
static u32 gw_ip = 0x0A000202u;   /* 10.0.2.2  */
static u32 dns_ip = 0x0A000203u;  /* 10.0.2.3  */

static void put16(u8 *p, u16 v) { p[0] = (u8)(v >> 8); p[1] = (u8)v; }
static void put32(u8 *p, u32 v) { p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }
static u16 get16(const u8 *p) { return (u16)(((u16)p[0] << 8) | p[1]); }
static u32 get32(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }

/* ---------------- PCI ---------------- */
static u32 pci_read32(u8 dev, u8 off) {
    outl_(0xCF8, 0x80000000u | ((u32)dev << 11) | (off & 0xFC));
    return inl_(0xCFC);
}
static void pci_write32(u8 dev, u8 off, u32 v) {
    outl_(0xCF8, 0x80000000u | ((u32)dev << 11) | (off & 0xFC));
    outl_(0xCFC, v);
}

/* ---------------- e1000 ---------------- */
struct RxDesc { u64 addr; u16 len; u16 csum; u8 status; u8 errors; u16 special; } __attribute__((packed));
struct TxDesc { u64 addr; u16 len; u8 cso; u8 cmd; u8 status; u8 css; u16 special; } __attribute__((packed));
#define NRX 32
#define NTX 16
static struct RxDesc rx_ring[NRX] __attribute__((aligned(16)));
static struct TxDesc tx_ring[NTX] __attribute__((aligned(16)));
static u8 rx_buf[NRX][2048];
static u8 tx_buf[NTX][2048];
static int rx_cur, tx_cur;
static u8 net_frame[2048];

static u32 mmio_r(u32 reg) { return *(volatile u32 *)(mmio + reg); }
static void mmio_w(u32 reg, u32 v) { *(volatile u32 *)(mmio + reg) = v; }

static int hexv_(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
static int parse_mac(const char *s, u8 out[6]) {
    int i;
    for (i = 0; i < 6; i++) {
        int hi = hexv_(*s++), lo;
        if (hi < 0) return 0;
        lo = hexv_(*s++);
        if (lo < 0) return 0;
        out[i] = (u8)((hi << 4) | lo);
        if (i < 5) { if (*s != ':' && *s != '-') return 0; s++; }
    }
    return *s == 0;
}
static void mac_to_text(const u8 *m, char *out, int cap) {
    static const char hx[] = "0123456789abcdef";
    int i, p = 0;
    for (i = 0; i < 6 && p + 3 < cap; i++) {
        if (i) out[p++] = ':';
        out[p++] = hx[m[i] >> 4];
        out[p++] = hx[m[i] & 15];
    }
    out[p] = 0;
}

static void nic_apply_mac(const u8 *hw) {
    const char *mc = cfg_get("netmac", "default");
    int i;
    if (!hw_mac_ok) {
        memcpy(hw_mac, hw, 6);
        hw_mac_ok = 1;
    }
    memcpy(mac, hw_mac, 6);
    if (streq(mc, "random")) {
        u32 r1 = random_u32() ^ (g_ticks_100 * 2654435761u) ^ rtc_read();
        u32 r2 = random_u32() ^ (r1 << 7);
        mac[0] = (u8)(((r1 >> 8) & 0xFC) | 0x02);
        mac[1] = (u8)(r1 >> 16); mac[2] = (u8)(r1 >> 24);
        mac[3] = (u8)r2; mac[4] = (u8)(r2 >> 8); mac[5] = (u8)(r2 >> 16);
    } else if (strchr(mc, ':')) {
        u8 tmp[6];
        if (parse_mac(mc, tmp)) memcpy(mac, tmp, 6);
    }
    for (i = 0; i < 6; i++) if (mac[i] == 0 && i == 0) { /* keep as set */ }
}

static int e1000_init(void) {
    int dev, i;
    u32 bar0 = 0, cmd;
    for (dev = 0; dev < 32; dev++) {
        u32 id = pci_read32((u8)dev, 0);
        u16 ven, did;
        if (id == 0xFFFFFFFFu) continue;
        ven = (u16)(id & 0xFFFF); did = (u16)(id >> 16);
        if (ven == 0x8086 && (did == 0x100E || did == 0x100F || did == 0x1004 || did == 0x10D3 || did == 0x1000 ||
            did == 0x10EA || did == 0x10EB || did == 0x10EF || did == 0x10F0 || did == 0x1502 || did == 0x1503 ||
            did == 0x150C || did == 0x153A || did == 0x153B || did == 0x15A0 || did == 0x15A1)) {
            cmd = pci_read32((u8)dev, 4);
            pci_write32((u8)dev, 4, cmd | 0x6u);   /* memory space + bus master */
            bar0 = pci_read32((u8)dev, 0x10);
            break;
        }
    }
    if (!bar0) return 0;
    mmio = (volatile u8 *)(bar0 & ~0xFu);
    mmio_w(0x00D8, 0xFFFFFFFFu);                /* mask all interrupts */
    mmio_w(0x0000, mmio_r(0x0000) | (1u << 26)); /* CTRL.RST */
    for (i = 0; i < 1000000; i++) if (!(mmio_r(0x0000) & (1u << 26))) break;
    mmio_w(0x00D8, 0xFFFFFFFFu);
    mmio_w(0x0000, (mmio_r(0x0000) | (1u << 6)) & ~(1u << 3)); /* SLU, no LRST */
    for (i = 0; i < 2000000; i++) if (mmio_r(0x0008) & (1u << 1)) break; /* STATUS.LU */
    {
        u8 hw[6];
        u32 ral = mmio_r(0x5400), rah = mmio_r(0x5404);
        hw[0] = (u8)ral; hw[1] = (u8)(ral >> 8); hw[2] = (u8)(ral >> 16); hw[3] = (u8)(ral >> 24);
        hw[4] = (u8)rah; hw[5] = (u8)(rah >> 8);
        if (!(hw[0] | hw[1] | hw[2] | hw[3] | hw[4] | hw[5])) {
            hw[0] = 0x52; hw[1] = 0x54; hw[2] = 0x00; hw[3] = 0x12; hw[4] = 0x34; hw[5] = 0x56;
        }
        nic_apply_mac(hw);
        mmio_w(0x5400, (u32)mac[0] | ((u32)mac[1] << 8) | ((u32)mac[2] << 16) | ((u32)mac[3] << 24));
        mmio_w(0x5404, 0x80000000u | (u32)mac[4] | ((u32)mac[5] << 8));
    }
    for (i = 0; i < 128; i++) mmio_w(0x5200 + (u32)i * 4, 0); /* MTA */
    for (i = 0; i < NRX; i++) { rx_ring[i].addr = (u32)&rx_buf[i][0]; rx_ring[i].status = 0; }
    rx_cur = 0;
    mmio_w(0x2800, (u32)rx_ring);
    mmio_w(0x2804, 0);
    mmio_w(0x2808, NRX * 16);
    mmio_w(0x2810, 0);
    mmio_w(0x2818, NRX - 1);
    for (i = 0; i < NTX; i++) { tx_ring[i].addr = (u32)&tx_buf[i][0]; tx_ring[i].status = 1; tx_ring[i].cmd = 0; }
    tx_cur = 0;
    mmio_w(0x3800, (u32)tx_ring);
    mmio_w(0x3804, 0);
    mmio_w(0x3808, NTX * 16);
    mmio_w(0x3810, 0);
    mmio_w(0x3818, 0);
    mmio_w(0x0410, 0x0060200Au);   /* TIPG */
    mmio_w(0x0400, 0x000400FAu);   /* TCTL: EN | PSP | CT=0F | COLD=40 */
    mmio_w(0x0100, 0x0400801Au);   /* RCTL: EN | UPE | MPE | BAM | SECRC | 2048 */
    nic_kind = 1;
    nic_ok = 1;
    kprintf("[net] e1000 mac=%x:%x:%x:%x:%x:%x ip=10.0.2.15\n", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    return 1;
}

static int e1000_send(const u8 *data, int len) {
    int i, spin;
    if (!nic_ok || len < 14 || len > 2048) return 0;
    i = tx_cur;
    memcpy(tx_buf[i], data, (u32)len);
    tx_ring[i].len = (u16)len;
    tx_ring[i].cmd = 0x0B;     /* EOP | IFCS | RS */
    tx_ring[i].status = 0;
    mmio_w(0x3818, (u32)((i + 1) % NTX));
    for (spin = 0; spin < 2000000; spin++) if (tx_ring[i].status & 1) break;
    tx_cur = (i + 1) % NTX;
    return 1;
}

/* returns 1 if a frame was copied to out, 0 if none */
static int e1000_poll(u8 *out, int *outlen) {
    struct RxDesc *d;
    int len;
    if (!nic_ok) return 0;
    d = &rx_ring[rx_cur];
    if (!(d->status & 1)) return 0;
    len = d->len;
    if (d->errors) len = 0;
    if (len > 0 && len <= 2048) {
        memcpy(out, rx_buf[rx_cur], (u32)len);
        *outlen = len;
    }
    d->status = 0;
    mmio_w(0x2818, (u32)rx_cur);
    rx_cur = (rx_cur + 1) % NRX;
    return len > 0 ? 1 : 0;
}


/* ---------------- Realtek RTL8139 ---------------- */
static u16 rtl_io;
static int rtl_tx_cur;
static u16 rtl_rx_off;
static u8 rtl_rx_ring[8192 + 16 + 1536] __attribute__((aligned(16)));
static u8 rtl_tx_buf[4][2048] __attribute__((aligned(16)));

static int rtl8139_init(void) {
    int dev = -1, i;
    u32 id, cmd, bar;
    u8 hw[6];
    for (dev = 0; dev < 32; dev++) {
        id = pci_read32((u8)dev, 0);
        if (id == 0xFFFFFFFFu) continue;
        if ((id & 0xFFFF) == 0x10EC && (id >> 16) == 0x8139) break;
    }
    if (dev >= 32) return 0;
    cmd = pci_read32((u8)dev, 4);
    pci_write32((u8)dev, 4, cmd | 0x5u);          /* I/O space + bus master */
    bar = pci_read32((u8)dev, 0x10);
    if (!(bar & 1u)) return 0;
    rtl_io = (u16)(bar & ~3u);
    outb(rtl_io + 0x52, 0x00);                    /* power on */
    outb(rtl_io + 0x37, 0x10);                    /* software reset */
    for (i = 0; i < 1000000; i++) if (!(inb(rtl_io + 0x37) & 0x10)) break;
    for (i = 0; i < 6; i++) hw[i] = inb(rtl_io + i);
    if (!(hw[0] | hw[1] | hw[2] | hw[3] | hw[4] | hw[5])) {
        hw[0] = 0x52; hw[1] = 0x54; hw[2] = 0x00; hw[3] = 0x12; hw[4] = 0x34; hw[5] = 0x56;
    }
    nic_apply_mac(hw);
    for (i = 0; i < 6; i++) outb(rtl_io + i, mac[i]);
    memset(rtl_rx_ring, 0, sizeof(rtl_rx_ring));
    rtl_rx_off = 0;
    rtl_tx_cur = 0;
    outl_(rtl_io + 0x30, (u32)&rtl_rx_ring[0]);   /* RBSTART */
    outl_(rtl_io + 0x44, 0x0000000Fu);            /* RCR: AAP|APM|AM|AB, 8K+16 ring (no WRAP) */
    outw(rtl_io + 0x3C, 0x0005);                  /* IMR */
    outw(rtl_io + 0x3E, 0xFFFF);                  /* clear ISR */
    outl_(rtl_io + 0x40, 0x03000700u);            /* TCR */
    outb(rtl_io + 0x37, 0x0C);                    /* RE | TE */
    outw(rtl_io + 0x38, 0xFFF0);                  /* CAPR: start of ring */
    nic_kind = 2;
    nic_ok = 1;
    kprintf("[net] rtl8139 mac=%x:%x:%x:%x:%x:%x io=%x\n", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5], rtl_io);
    return 1;
}

static int rtl8139_send(const u8 *data, int len) {
    int i, spin;
    u32 st;
    if (!nic_ok || len < 14 || len > 2048) return 0;
    i = rtl_tx_cur;
    memcpy(rtl_tx_buf[i], data, (u32)len);
    outl_(rtl_io + 0x20 + i * 4, (u32)&rtl_tx_buf[i][0]); /* TSAD */
    outl_(rtl_io + 0x10 + i * 4, (u32)len);               /* TSD: OWN=0 starts DMA */
    for (spin = 0; spin < 2000000; spin++) {
        st = inl_(rtl_io + 0x10 + i * 4);
        if (st & 0x8000u) break;                          /* TOK */
    }
    rtl_tx_cur = (i + 1) & 3;
    return 1;
}

static int rtl8139_poll(u8 *out, int *outlen) {
    u16 status, len;
    int pay, i, off;
    if (!nic_ok) return 0;
    status = inw(rtl_io + 0x3E);
    if (status) outw(rtl_io + 0x3E, status);              /* clear ISR before reading */
    if (inb(rtl_io + 0x37) & 0x01) return 0;              /* BUFE: ring empty */
    status = (u16)(rtl_rx_ring[rtl_rx_off] | (rtl_rx_ring[rtl_rx_off + 1] << 8));
    len = (u16)(rtl_rx_ring[rtl_rx_off + 2] | (rtl_rx_ring[rtl_rx_off + 3] << 8));
    if (!(status & 0x01) || len < 8 || len > 1600) return 0;
    pay = (int)len - 4;
    off = rtl_rx_off + 4;
    for (i = 0; i < pay; i++) out[i] = rtl_rx_ring[(off + i) & 8191];
    *outlen = pay;
    rtl_rx_off = (u16)((rtl_rx_off + len + 4 + 3) & ~3);
    if (rtl_rx_off >= 8192) rtl_rx_off = (u16)(rtl_rx_off - 8192);
    outw(rtl_io + 0x38, (u16)(rtl_rx_off - 16));          /* CAPR */
    return 1;
}

/* ---------------- virtio-net (legacy I/O interface) ---------------- */
#define VRING_QNUM 256
static u8 vq_mem[2][12288] __attribute__((aligned(4096)));
static u16 vnet_io;
static u16 vnet_qsize[2];
static u16 vnet_avail_off[2];
static u16 vnet_used_off[2];
static u16 vnet_rx_avail, vnet_tx_avail;
static u16 vnet_rx_cur;
static int vnet_tx_cur;
static u8 vnet_rx_buf[16][2048] __attribute__((aligned(16)));
static u8 vnet_tx_buf[2][2058] __attribute__((aligned(16)));

static u16 vr16(int q, int off) { return (u16)(vq_mem[q][off] | (vq_mem[q][off + 1] << 8)); }
static void vw16(int q, int off, u16 v) { vq_mem[q][off] = (u8)v; vq_mem[q][off + 1] = (u8)(v >> 8); }
static u32 vr32(int q, int off) { return (u32)vq_mem[q][off] | ((u32)vq_mem[q][off + 1] << 8) | ((u32)vq_mem[q][off + 2] << 16) | ((u32)vq_mem[q][off + 3] << 24); }
static void vw32(int q, int off, u32 v) { vq_mem[q][off] = (u8)v; vq_mem[q][off + 1] = (u8)(v >> 8); vq_mem[q][off + 2] = (u8)(v >> 16); vq_mem[q][off + 3] = (u8)(v >> 24); }
static void vdesc_set(int q, int idx, u32 addr, u32 len, u16 flags) {
    int o = idx * 16;
    vw32(q, o, addr); vw32(q, o + 4, 0); vw32(q, o + 8, len); vw16(q, o + 12, flags); vw16(q, o + 14, 0);
}
static void vq_notify(int q) { outw((u16)(vnet_io + 0x10), (u16)q); }

static int virtio_net_init(void) {
    int dev = -1, i, q;
    u32 id, cmd, bar;
    u8 hw[6];
    for (dev = 0; dev < 32; dev++) {
        id = pci_read32((u8)dev, 0);
        if (id == 0xFFFFFFFFu) continue;
        if ((id & 0xFFFF) == 0x1AF4 && (id >> 16) == 0x1000) break;
    }
    if (dev >= 32) return 0;
    cmd = pci_read32((u8)dev, 4);
    pci_write32((u8)dev, 4, cmd | 0x7u);
    bar = pci_read32((u8)dev, 0x10);
    if (!(bar & 1u)) return 0;
    vnet_io = (u16)(bar & ~3u);
    outb((u16)(vnet_io + 0x12), 0);                 /* reset */
    outb((u16)(vnet_io + 0x12), 1);                 /* ACKNOWLEDGE */
    outb((u16)(vnet_io + 0x12), 3);                 /* DRIVER */
    outl_((u16)(vnet_io + 0x04), 0);                /* guest features: none */
    for (i = 0; i < 6; i++) hw[i] = inb((u16)(vnet_io + 0x14 + i));
    if (!(hw[0] | hw[1] | hw[2] | hw[3] | hw[4] | hw[5])) {
        hw[0] = 0x52; hw[1] = 0x54; hw[2] = 0x00; hw[3] = 0x12; hw[4] = 0x34; hw[5] = 0x56;
    }
    memcpy(hw_mac, hw, 6); hw_mac_ok = 1;
    memcpy(mac, hw_mac, 6);
    for (q = 0; q < 2; q++) {
        memset(vq_mem[q], 0, sizeof(vq_mem[q]));
        outw((u16)(vnet_io + 0x0E), (u16)q);
        vnet_qsize[q] = inw((u16)(vnet_io + 0x0C));
        if (vnet_qsize[q] == 0 || vnet_qsize[q] > VRING_QNUM) vnet_qsize[q] = VRING_QNUM;
        vnet_avail_off[q] = (u16)(vnet_qsize[q] * 16);
        vnet_used_off[q] = (u16)((vnet_avail_off[q] + 6 + vnet_qsize[q] * 2 + 4095) & ~4095);
        outl_((u16)(vnet_io + 0x08), (u32)&vq_mem[q][0] >> 12);
    }
    for (i = 0; i < 16; i++) {
        vdesc_set(0, i, (u32)&vnet_rx_buf[i][0], 2048, 2);   /* VIRTQ_DESC_F_WRITE */
        vw16(0, vnet_avail_off[0] + 4 + i * 2, (u16)i);
    }
    vnet_rx_avail = 16;
    vw16(0, vnet_avail_off[0] + 2, 16);
    vnet_rx_cur = 0;
    vnet_tx_avail = 0;
    vnet_tx_cur = 0;
    vq_notify(0);
    outb((u16)(vnet_io + 0x12), 7);                 /* DRIVER_OK */
    nic_kind = 3;
    nic_ok = 1;
    kprintf("[net] virtio-net mac=%x:%x:%x:%x:%x:%x q=%u,%u\n", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5], vnet_qsize[0], vnet_qsize[1]);
    return 1;
}

static int virtio_net_send(const u8 *data, int len) {
    int id, spin;
    u16 before, slot;
    if (!nic_ok || len < 14 || len > 2048) return 0;
    id = vnet_tx_cur;
    memset(vnet_tx_buf[id], 0, 10);
    memcpy(vnet_tx_buf[id] + 10, data, (u32)len);
    vdesc_set(1, id, (u32)&vnet_tx_buf[id][0], (u32)len + 10, 0);
    slot = (u16)(vnet_tx_avail % vnet_qsize[1]);
    vw16(1, vnet_avail_off[1] + 4 + slot * 2, (u16)id);
    vnet_tx_avail++;
    vw16(1, vnet_avail_off[1] + 2, vnet_tx_avail);
    before = vr16(1, vnet_used_off[1] + 2);
    vq_notify(1);
    for (spin = 0; spin < 2000000; spin++) {
        if (vr16(1, vnet_used_off[1] + 2) != before) break;
    }
    vnet_tx_cur ^= 1;
    (void)inb((u16)(vnet_io + 0x13));
    return 1;
}

static int virtio_net_poll(u8 *out, int *outlen) {
    u16 used_idx;
    if (!nic_ok) return 0;
    used_idx = vr16(0, vnet_used_off[0] + 2);
    while (vnet_rx_cur != used_idx) {
        int slot = vnet_rx_cur % vnet_qsize[0];
        int ro = vnet_used_off[0] + 4 + slot * 8;
        u32 id = vr32(0, ro);
        u32 len = vr32(0, ro + 4);
        vnet_rx_cur++;
        (void)inb((u16)(vnet_io + 0x13));
        if (id < 16) {
            int flen = (int)len - 10;
            if (flen > 2038) flen = 2038;
            if (flen > 0) memcpy(out, vnet_rx_buf[id] + 10, (u32)flen);
            vw16(0, vnet_avail_off[0] + 4 + (vnet_rx_avail % vnet_qsize[0]) * 2, (u16)id);
            vnet_rx_avail++;
            vw16(0, vnet_avail_off[0] + 2, vnet_rx_avail);
            vq_notify(0);
            if (flen > 0) { *outlen = flen; return 1; }
        }
    }
    return 0;
}

/* ---------------- generic NIC dispatch ---------------- */
static int nic_send(const u8 *data, int len) {
    if (!nic_ok) return 0;
    if (nic_kind == 1) return e1000_send(data, len);
    if (nic_kind == 2) return rtl8139_send(data, len);
    if (nic_kind == 3) return virtio_net_send(data, len);
    return 0;
}
static int nic_poll(u8 *out, int *outlen) {
    if (!nic_ok) return 0;
    if (nic_kind == 1) return e1000_poll(out, outlen);
    if (nic_kind == 2) return rtl8139_poll(out, outlen);
    if (nic_kind == 3) return virtio_net_poll(out, outlen);
    return 0;
}
static int nic_probe(void) {
    if (nic_ok) return 1;
    if (e1000_init()) return 1;
    if (rtl8139_init()) return 1;
    if (virtio_net_init()) return 1;
    return 0;
}

/* ---------------- ARP ---------------- */
struct ArpEnt { u32 ip; u8 mac[6]; int used; };
static struct ArpEnt arp_tab[8];

static int arp_lookup(u32 ip, u8 *out) {
    int i;
    for (i = 0; i < 8; i++) if (arp_tab[i].used && arp_tab[i].ip == ip) { memcpy(out, arp_tab[i].mac, 6); return 1; }
    return 0;
}
static void arp_put(u32 ip, const u8 *m) {
    int i, slot = 0;
    for (i = 0; i < 8; i++) {
        if (arp_tab[i].used && arp_tab[i].ip == ip) { memcpy(arp_tab[i].mac, m, 6); return; }
        if (!arp_tab[i].used) slot = i;
    }
    arp_tab[slot].used = 1; arp_tab[slot].ip = ip; memcpy(arp_tab[slot].mac, m, 6);
}
static void arp_learn(const u8 *fr, int fl) {
    if (fl >= 42 && get16(fr + 12) == 0x0806 && get16(fr + 20) == 2) {
        u32 sip = get32(fr + 28);
        if (sip) arp_put(sip, fr + 22);
    }
}
static int arp_resolve(u32 ip, u8 *out) {
    int tries;
    if (arp_lookup(ip, out)) return 1;
    for (tries = 0; tries < 3; tries++) {
        u8 fr[64];
        u8 *a = fr + 14;
        u32 end;
        memset(fr, 0xFF, 6); memcpy(fr + 6, mac, 6); put16(fr + 12, 0x0806);
        put16(a, 1); put16(a + 2, 0x0800); a[4] = 6; a[5] = 4; put16(a + 6, 1);
        memcpy(a + 8, mac, 6); put32(a + 14, my_ip); memset(a + 18, 0, 6); put32(a + 24, ip);
        nic_send(fr, 42);
        end = g_ticks_100 + 50;
        while ((i32)(g_ticks_100 - end) < 0) {
            u8 p[2048]; int pl;
            if (nic_poll(p, &pl)) { arp_learn(p, pl); if (arp_lookup(ip, out)) return 1; }
            else hlt();
        }
    }
    return 0;
}

/* ---------------- IPv4 / UDP ---------------- */
static u16 csum16(const u8 *p, int len) {
    u32 sum = 0; int i;
    for (i = 0; i + 1 < len; i += 2) sum += (u32)(((u16)p[i] << 8) | p[i + 1]);
    if (len & 1) sum += (u32)p[len - 1] << 8;
    while (sum >> 16) sum = (sum & 0xFFFF) + (sum >> 16);
    return (u16)~sum;
}
static u16 ip_id;
static int send_ip(u32 dst_ip, u8 proto, const u8 *payload, int plen) {
    u8 fr[2048];
    u8 dmac[6];
    u32 hop;
    u8 *ip;
    if (!nic_ok || plen < 0 || 14 + 20 + plen > 2048) return 0;
    hop = ((dst_ip & 0xFFFFFF00u) == (my_ip & 0xFFFFFF00u)) ? dst_ip : gw_ip;
    if (!arp_resolve(hop, dmac)) return 0;
    memcpy(fr, dmac, 6); memcpy(fr + 6, mac, 6); put16(fr + 12, 0x0800);
    ip = fr + 14;
    ip[0] = 0x45; ip[1] = 0;
    put16(ip + 2, (u16)(20 + plen));
    put16(ip + 4, ++ip_id);
    put16(ip + 6, 0);
    ip[8] = 64; ip[9] = proto;
    put16(ip + 10, 0);
    put32(ip + 12, my_ip); put32(ip + 16, dst_ip);
    put16(ip + 10, csum16(ip, 20));
    memcpy(ip + 20, payload, (u32)plen);
    return nic_send(fr, 14 + 20 + plen);
}
static int send_udp(u32 dst_ip, u16 sport, u16 dport, const u8 *data, int len) {
    u8 u[1600];
    if (len < 0 || 8 + len > 1600) return 0;
    put16(u, sport); put16(u + 2, dport); put16(u + 4, (u16)(8 + len)); put16(u + 6, 0);
    memcpy(u + 8, data, (u32)len);
    return send_ip(dst_ip, 17, u, 8 + len);
}

/* ---------------- DNS ---------------- */
static int parse_ipv4_literal(const char *s, u32 *out) {
    int part = 0, val = 0, dots = 0;
    const char *p = s;
    if (!*p) return 0;
    while (*p) {
        if (*p >= '0' && *p <= '9') { val = val * 10 + (*p - '0'); if (val > 255) return 0; }
        else if (*p == '.') { if (part == 0 && val == 0 && dots == 0) return 0; *out = (*out << 8) | (u32)val; val = 0; part++; dots++; }
        else return 0;
        p++;
    }
    if (dots != 3) return 0;
    *out = (*out << 8) | (u32)val;
    return 1;
}
static u32 dns_skip_name(const u8 *d, int len, int off) {
    while (off < len) {
        u8 l = d[off];
        if (l == 0) return (u32)(off + 1);
        if ((l & 0xC0) == 0xC0) return (u32)(off + 2);
        off += 1 + l;
    }
    return (u32)len;
}
static u32 dns_parse(const u8 *d, int len) {
    int qd, an, i;
    u32 off;
    if (len < 12) return 0;
    qd = get16(d + 4); an = get16(d + 6);
    off = 12;
    for (i = 0; i < qd && (int)off < len; i++) {
        off = dns_skip_name(d, len, (int)off);
        off += 4;
    }
    for (i = 0; i < an && (int)off + 10 <= len; i++) {
        u16 type, rdlen;
        off = dns_skip_name(d, len, (int)off);
        if ((int)off + 10 > len) return 0;
        type = get16(d + off); rdlen = get16(d + off + 8);
        off += 10;
        if ((int)off + rdlen > len) return 0;
        if (type == 1 && rdlen == 4) return get32(d + off);
        off += rdlen;
    }
    return 0;
}
static u32 dns_resolve(const char *name) {
    u8 q[512];
    int n = 12;
    const char *p = name;
    u32 literal = 0;
    if (parse_ipv4_literal(name, &literal)) return literal;
    put16(q, 0x4E4Fu); put16(q + 2, 0x0100); put16(q + 4, 1); put16(q + 6, 0); put16(q + 8, 0); put16(q + 10, 0);
    while (*p) {
        const char *d = p;
        int l;
        while (*d && *d != '.') d++;
        l = (int)(d - p);
        if (l <= 0 || l > 63 || n + l + 2 > 480) return 0;
        q[n++] = (u8)l;
        memcpy(q + n, p, (u32)l); n += l;
        p = (*d == '.') ? d + 1 : d;
    }
    q[n++] = 0;
    put16(q + n, 1); put16(q + n + 2, 1); n += 4;
    if (!send_udp(dns_ip, 53000, 53, q, n)) return 0;
    {
        u32 end = g_ticks_100 + 300;
        while ((i32)(g_ticks_100 - end) < 0) {
            u8 fr[2048]; int fl;
            while (nic_poll(fr, &fl)) {
                u8 *ip, *udp;
                int ihl, dlen;
                arp_learn(fr, fl);
                if (fl < 14 + 20 + 8 + 12 || get16(fr + 12) != 0x0800) continue;
                ip = fr + 14;
                if (ip[9] != 17 || get32(ip + 16) != my_ip) continue;
                ihl = (ip[0] & 15) * 4;
                if (ihl < 20 || 14 + ihl + 8 > fl) continue;
                udp = ip + ihl;
                if (get16(udp + 2) != 53000) continue;
                dlen = get16(udp + 4) - 8;
                if (dlen < 12 || 14 + ihl + 8 + dlen > fl) continue;
                {
                    u32 res = dns_parse(udp + 8, dlen);
                    if (res) return res;
                }
            }
            hlt();
        }
    }
    return 0;
}

/* ---------------- TCP ---------------- */
static u32 tcp_my_seq, tcp_peer_seq, tcp_peer_ip;
static u16 tcp_our_port, tcp_peer_port;
static u16 csum_tcp(u32 sip, u32 dip, const u8 *seg, int len) {
    u32 sum = 0; int i;
    sum += (sip >> 16) & 0xFFFF; sum += sip & 0xFFFF;
    sum += (dip >> 16) & 0xFFFF; sum += dip & 0xFFFF;
    sum += 6; sum += (u32)len;
    for (i = 0; i + 1 < len; i += 2) sum += (u32)(((u16)seg[i] << 8) | seg[i + 1]);
    if (len & 1) sum += (u32)seg[len - 1] << 8;
    while (sum >> 16) sum = (sum & 0xFFFF) + (sum >> 16);
    return (u16)~sum;
}
static int tcp_send(u16 dport, u32 seq, u32 ack, u8 flags, const u8 *data, int len) {
    u8 t[2048];
    if (len < 0) len = 0;
    if (len > 1400) len = 1400;
    put16(t, tcp_our_port); put16(t + 2, dport);
    put32(t + 4, seq); put32(t + 8, ack);
    t[12] = 0x50; t[13] = flags;
    put16(t + 14, 16384);
    put16(t + 16, 0); put16(t + 18, 0);
    if (len) memcpy(t + 20, data, (u32)len);
    put16(t + 16, csum_tcp(my_ip, tcp_peer_ip, t, 20 + len));
    return send_ip(tcp_peer_ip, 6, t, 20 + len);
}

/* ---------------- HTTP GET ---------------- */
static int starts_ci(const char *s, const char *p) {
    while (*p) {
        char a = *s++, b = *p++;
        if (a >= 'A' && a <= 'Z') a = (char)(a + 32);
        if (b >= 'A' && b <= 'Z') b = (char)(b + 32);
        if (a != b) return 0;
    }
    return 1;
}

/* Download an http:// URL. On success returns 1 and gives a kmalloc'ed body (kfree it).
   On failure returns 0. */
int net_fetch(const char *url, u8 **out, u32 *outlen) {
    char host[120], path[300];
    int port = 80, i;
    const char *p;
    u32 ip;
    u8 *dl = NULL, *body = NULL, *res = NULL;
    u32 dl_len = 0, body_len = 0;
    int closed = 0;
    char req[600];
    int rlen;
    if (out) *out = NULL;
    if (outlen) *outlen = 0;
    if (!url) return 0;
    if (!nic_ok) {
        if (!nic_probe()) { kprintf("[net] no supported network card found\n"); return 0; }
    }
    if (!starts_ci(url, "http://")) return 0;
    p = url + 7;
    i = 0;
    while (*p && *p != '/' && *p != ':' && *p != '?' && i < 110) host[i++] = *p++;
    host[i] = 0;
    if (!host[0]) return 0;
    if (*p == ':') {
        p++;
        port = 0;
        while (*p >= '0' && *p <= '9') { port = port * 10 + (*p - '0'); p++; if (port > 65535) return 0; }
        if (port <= 0) return 0;
    }
    if (*p == '/') {
        i = 0;
        while (*p && *p != '#' && i < 290) path[i++] = *p++;
        path[i] = 0;
    } else {
        strcpy(path, "/");
    }
    ip = dns_resolve(host);
    if (!ip) { kprintf("[net] cannot find host %s\n", host); return 0; }
    if (!arp_resolve(((ip & 0xFFFFFF00u) == (my_ip & 0xFFFFFF00u)) ? ip : gw_ip, net_frame)) {
        kprintf("[net] no ARP reply\n");
        return 0;
    }
    tcp_peer_ip = ip; tcp_peer_port = (u16)port;
    tcp_our_port = (u16)(40000 + (random_u32() & 0x1FFF));
    tcp_my_seq = random_u32();
    /* SYN, up to 3 tries */
    {
        int connected = 0, tries;
        for (tries = 0; tries < 3 && !connected; tries++) {
            u32 end = g_ticks_100 + 200;
            tcp_send(tcp_peer_port, tcp_my_seq, 0, 0x02, NULL, 0);
            while ((i32)(g_ticks_100 - end) < 0 && !connected) {
                u8 fr[2048]; int fl;
                int got = 0;
                while (nic_poll(fr, &fl)) {
                    u8 *t;
                    int ihl, thl, dlen;
                    u32 seq, ack;
                    u8 flags;
                    got = 1;
                    arp_learn(fr, fl);
                    if (fl < 14 + 20 + 20 || get16(fr + 12) != 0x0800) continue;
                    if (fr[14 + 9] != 6) continue;
                    if (get32(fr + 14 + 12) != tcp_peer_ip || get32(fr + 14 + 16) != my_ip) continue;
                    ihl = (fr[14] & 15) * 4;
                    t = fr + 14 + ihl;
                    if (get16(t) != tcp_peer_port || get16(t + 2) != tcp_our_port) continue;
                    thl = (t[12] >> 4) * 4;
                    if (thl < 20) continue;
                    seq = get32(t + 4); ack = get32(t + 8); flags = t[13];
                    dlen = get16(fr + 14 + 2) - ihl - thl;
                    if ((flags & 0x04)) { end = g_ticks_100; break; } /* RST */
                    if ((flags & 0x12) == 0x12 && ack == tcp_my_seq + 1) {
                        tcp_peer_seq = seq + 1;
                        tcp_my_seq += 1;
                        tcp_send(tcp_peer_port, tcp_my_seq, tcp_peer_seq, 0x10, NULL, 0);
                        connected = 1;
                        break;
                    }
                    (void)dlen;
                }
                if (!got) hlt();
            }
        }
        if (!connected) { kprintf("[net] connect to %x:%d failed\n", ip, port); return 0; }
    }
    /* HTTP request */
    rlen = ksnprintf(req, sizeof(req), "GET %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: ROS-RealOS/1.0.0\r\nAccept: */*\r\nConnection: close\r\n\r\n", path, host);
    if (rlen <= 0 || rlen > 500) return 0;
    tcp_send(tcp_peer_port, tcp_my_seq, tcp_peer_seq, 0x18, (const u8 *)req, rlen);
    tcp_my_seq += (u32)rlen;
    dl = (u8 *)kmalloc(NET_MAX_DL);
    if (!dl) return 0;
    {
        u32 end = g_ticks_100 + 3000;  /* 30 s */
        while (!closed && (i32)(g_ticks_100 - end) < 0) {
            u8 fr[2048]; int fl;
            int got = 0;
            while (nic_poll(fr, &fl)) {
                u8 *t;
                int ihl, thl, dlen;
                u32 seq;
                u8 flags;
                got = 1;
                arp_learn(fr, fl);
                if (fl < 14 + 20 + 20 || get16(fr + 12) != 0x0800) continue;
                if (fr[14 + 9] != 6) continue;
                if (get32(fr + 14 + 12) != tcp_peer_ip || get32(fr + 14 + 16) != my_ip) continue;
                ihl = (fr[14] & 15) * 4;
                t = fr + 14 + ihl;
                if (get16(t) != tcp_peer_port || get16(t + 2) != tcp_our_port) continue;
                thl = (t[12] >> 4) * 4;
                if (thl < 20) continue;
                seq = get32(t + 4); flags = t[13];
                dlen = (int)get16(fr + 14 + 2) - ihl - thl;
                if (dlen < 0) dlen = 0;
                if (flags & 0x04) { closed = 1; break; }
                if (dlen > 0 && seq == tcp_peer_seq) {
                    int take = dlen;
                    if (dl_len + (u32)take > NET_MAX_DL) take = (int)(NET_MAX_DL - dl_len);
                    if (take > 0) memcpy(dl + dl_len, t + thl, (u32)take);
                    dl_len += (u32)take;
                    tcp_peer_seq += (u32)dlen;
                    tcp_send(tcp_peer_port, tcp_my_seq, tcp_peer_seq, 0x10, NULL, 0);
                } else if (dlen == 0 && seq != tcp_peer_seq) {
                    /* keep-alive / old segment: just ACK */
                    tcp_send(tcp_peer_port, tcp_my_seq, tcp_peer_seq, 0x10, NULL, 0);
                }
                if ((flags & 0x01) && seq + (u32)dlen == tcp_peer_seq) {
                    tcp_peer_seq += 1;
                    tcp_send(tcp_peer_port, tcp_my_seq, tcp_peer_seq, 0x10, NULL, 0);
                    closed = 1;
                    break;
                }
            }
            if (!got) hlt();
        }
        tcp_send(tcp_peer_port, tcp_my_seq, tcp_peer_seq, 0x11, NULL, 0); /* FIN */
    }
    if (!closed) { kprintf("[net] download timed out (%u bytes)\n", dl_len); kfree(dl); return 0; }
    /* parse HTTP response */
    {
        u8 *hdr_end = NULL;
        u32 hdr_len = 0, clen = 0;
        int has_cl = 0;
        if (dl_len < 12 || memcmp(dl, "HTTP/", 5) != 0) { kprintf("[net] not an HTTP answer\n"); kfree(dl); return 0; }
        if (dl[9] < '2' || dl[9] > '3') { kprintf("[net] HTTP error %c%c%c\n", dl[9], dl[10], dl[11]); kfree(dl); return 0; }
        for (hdr_len = 0; hdr_len + 3 < dl_len; hdr_len++) {
            if (dl[hdr_len] == '\r' && dl[hdr_len + 1] == '\n' && dl[hdr_len + 2] == '\r' && dl[hdr_len + 3] == '\n') {
                hdr_end = dl + hdr_len + 4;
                break;
            }
        }
        if (!hdr_end) { kfree(dl); return 0; }
        /* Content-Length (case-insensitive) */
        {
            u32 j;
            for (j = 0; j + 15 < hdr_len; j++) {
                if (dl[j] == '\n' && starts_ci((const char *)dl + j + 1, "content-length:")) {
                    u32 k = j + 1 + 15;
                    while (k < hdr_len && dl[k] == ' ') k++;
                    while (k < hdr_len && dl[k] >= '0' && dl[k] <= '9') { clen = clen * 10 + (u32)(dl[k] - '0'); k++; }
                    has_cl = 1;
                    break;
                }
            }
        }
        body_len = dl_len - (u32)(hdr_end - dl);
        if (has_cl && clen < body_len) body_len = clen;
        body = hdr_end;
        (void)i;
        res = (u8 *)kmalloc(body_len + 1);
        if (!res) { kfree(dl); return 0; }
        if (body_len) memcpy(res, body, body_len);
        res[body_len] = 0;
        kfree(dl);
    }
    if (out) *out = res; else kfree(res);
    if (outlen) *outlen = body_len;
    kprintf("[net] fetched %u bytes from %s\n", body_len, url);
    return 1;
}

/* ---------------- MAC address settings ---------------- */
int net_init(void) { if (nic_ok) return 1; return nic_probe(); }
const char *net_mac_text(void) {
    static char b[20];
    if (!net_init()) return "no network card";
    mac_to_text(mac, b, sizeof(b));
    return b;
}
/* spec: "default", "random" or "aa:bb:cc:dd:ee:ff" (also '-' separators) */
int net_mac_set(const char *spec) {
    u8 tmp[6];
    char norm[20];
    int i;
    if (!spec || !spec[0]) return 0;
    if (streq(spec, "default") || streq(spec, "random")) {
        cfg_set("netmac", spec);
    } else {
        if (!parse_mac(spec, tmp)) return 0;
        if (tmp[0] & 1) return 0;               /* must be a unicast address */
        if (!(tmp[0] | tmp[1] | tmp[2] | tmp[3] | tmp[4] | tmp[5])) return 0;
        mac_to_text(tmp, norm, sizeof(norm));
        cfg_set("netmac", norm);
    }
    nic_ok = 0;                                 /* next network use starts the card again */
    (void)i;
    return 1;
}
/* ================= ROS 1.0.0 additions: DHCP, TCP server/client, helpers ================= */
static u32 netmask_ip = 0xFFFFFF00u;

static int raw_send_udp(const u8 *dmac, u32 sip, u32 dip, u16 sport, u16 dport, const u8 *data, int len) {
    u8 fr[1600];
    u8 *ip, *udp;
    if (len < 0 || 14 + 20 + 8 + len > 1600) return 0;
    memcpy(fr, dmac, 6); memcpy(fr + 6, mac, 6); put16(fr + 12, 0x0800);
    ip = fr + 14;
    ip[0] = 0x45; ip[1] = 0;
    put16(ip + 2, (u16)(20 + 8 + len));
    put16(ip + 4, ++ip_id);
    put16(ip + 6, 0);
    ip[8] = 64; ip[9] = 17;
    put16(ip + 10, 0);
    put32(ip + 12, sip); put32(ip + 16, dip);
    put16(ip + 10, csum16(ip, 20));
    udp = ip + 20;
    put16(udp, sport); put16(udp + 2, dport); put16(udp + 4, (u16)(8 + len)); put16(udp + 6, 0);
    memcpy(udp + 8, data, (u32)len);
    return nic_send(fr, 14 + 20 + 8 + len);
}

/* Real DHCP client. Falls back to the QEMU user-mode defaults when no server answers. */
static int dhcp_done;
int net_dhcp(void) {
    u8 d[320], fr[2048];
    u32 xid;
    int n, i, tries, got = 0, msg = 0;
    u32 offer_ip = 0, server = 0, mask = 0xFFFFFF00u, gw = 0, dns = 0;
    u8 bcast[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
    if (dhcp_done) return 1;
    if (!nic_ok && !nic_probe()) return 0;
    xid = random_u32();
    memset(d, 0, sizeof(d));
    d[0] = 1; d[1] = 1; d[2] = 6;
    put32(d + 4, xid);
    put16(d + 10, 0x8000);            /* broadcast flag */
    memcpy(d + 28, mac, 6);
    put32(d + 236, 0x63825363u);
    n = 240;
    d[n++] = 53; d[n++] = 1; d[n++] = 1;      /* DHCP Discover */
    d[n++] = 55; d[n++] = 3; d[n++] = 1; d[n++] = 3; d[n++] = 6;
    d[n++] = 255;
    for (tries = 0; tries < 3 && !got; tries++) {
        u32 end = g_ticks_100 + 80;
        raw_send_udp(bcast, 0, 0xFFFFFFFFu, 68, 67, d, n);
        while ((i32)(g_ticks_100 - end) < 0 && !got) {
            while (nic_poll(fr, &i)) {
                u8 *ip, *udp;
                int ihl;
                if (i < 14 + 20 + 8 + 240 || get16(fr + 12) != 0x0800) continue;
                ip = fr + 14;
                if (ip[9] != 17) continue;
                ihl = (ip[0] & 15) * 4;
                udp = ip + ihl;
                if (get16(udp) != 67 || get16(udp + 2) != 68) continue;
                if (get32(udp + 8 + 236) != 0x63825363u) continue;
                if (get32(udp + 8 + 4) != xid) continue;
                offer_ip = get32(udp + 8 + 16);
                {
                    u8 *o = udp + 8 + 240;
                    int olen = get16(udp + 4) - 8 - 240;
                    while (olen > 0 && *o != 255) {
                        u8 code = *o++, l = *o++;
                        if (code == 0) continue;
                        if (olen < l + 1) break;
                        if (code == 53 && l >= 1) msg = o[0];
                        else if (code == 54 && l >= 4) server = get32(o);
                        else if (code == 1 && l >= 4) mask = get32(o);
                        else if (code == 3 && l >= 4) gw = get32(o);
                        else if (code == 6 && l >= 4) dns = get32(o);
                        o += l; olen -= l + 1;
                    }
                }
                if (msg == 2 || msg == 5) { got = 1; break; }
            }
            if (!got) hlt();
        }
    }
    if (got && offer_ip) {
        /* DHCP Request */
        n = 240;
        d[n++] = 53; d[n++] = 1; d[n++] = 3;
        d[n++] = 50; d[n++] = 4; put32(d + n, offer_ip); n += 4;
        if (server) { d[n++] = 54; d[n++] = 4; put32(d + n, server); n += 4; }
        d[n++] = 255;
        got = 0; msg = 0;
        for (tries = 0; tries < 3 && !got; tries++) {
            u32 end = g_ticks_100 + 80;
            raw_send_udp(bcast, 0, 0xFFFFFFFFu, 68, 67, d, n);
            while ((i32)(g_ticks_100 - end) < 0 && !got) {
                while (nic_poll(fr, &i)) {
                    u8 *ip, *udp;
                    int ihl, olen;
                    u8 *o;
                    if (i < 14 + 20 + 8 + 240 || get16(fr + 12) != 0x0800) continue;
                    ip = fr + 14;
                    if (ip[9] != 17) continue;
                    ihl = (ip[0] & 15) * 4;
                    udp = ip + ihl;
                    if (get16(udp) != 67 || get16(udp + 2) != 68) continue;
                    if (get32(udp + 8 + 4) != xid) continue;
                    o = udp + 8 + 240;
                    olen = get16(udp + 4) - 8 - 240;
                    while (olen > 0 && *o != 255) {
                        u8 code = *o++, l = *o++;
                        if (code == 0) continue;
                        if (olen < l + 1) break;
                        if (code == 53 && l >= 1) msg = o[0];
                        else if (code == 1 && l >= 4) mask = get32(o);
                        else if (code == 3 && l >= 4) gw = get32(o);
                        else if (code == 6 && l >= 4) dns = get32(o);
                        o += l; olen -= l + 1;
                    }
                    if (msg == 5) { got = 1; break; }
                }
                if (!got) hlt();
            }
        }
        if (got) {
            my_ip = offer_ip;
            netmask_ip = mask ? mask : 0xFFFFFF00u;
            gw_ip = gw ? gw : ((offer_ip & netmask_ip) | 1u);
            dns_ip = dns ? dns : gw_ip;
            kprintf("[net] DHCP ip=%x gw=%x dns=%x\n", my_ip, gw_ip, dns_ip);
            dhcp_done = 1;
            return 1;
        }
    }
    kprintf("[net] DHCP: no answer, using the built-in address\n");
    return 0;
}

/* ---------------- TCP server / client connections ---------------- */
#define NTC 12
struct TConn {
    int state;              /* 0 free, 1 syn sent, 2 syn received, 3 established, 4 remote closed */
    u32 rip;
    u16 rport, lport;
    u32 snd_nxt, rcv_nxt;
    u8 rx[8192];
    int rx_head, rx_len;
};
static struct TConn tc[NTC];
static int tc_ports[8];

static int tcp_find(int port) {
    int i;
    for (i = 0; i < 8; i++) if (tc_ports[i] == port) return 1;
    return 0;
}
int tcp_listen(int port) {
    int i;
    for (i = 0; i < 8; i++) if (tc_ports[i] == port) return 1;
    for (i = 0; i < 8; i++) if (tc_ports[i] == 0) { tc_ports[i] = port; return 1; }
    return 0;
}
void tcp_unlisten(int port) {
    int i;
    for (i = 0; i < 8; i++) if (tc_ports[i] == port) tc_ports[i] = 0;
}
static int conn_send(int idx, u32 seq, u32 ack, u8 flags, const u8 *data, int len) {
    u8 t[1500];
    struct TConn *c = &tc[idx];
    if (len < 0) len = 0;
    if (len > 1400) len = 1400;
    put16(t, c->lport); put16(t + 2, c->rport);
    put32(t + 4, seq); put32(t + 8, ack);
    t[12] = 0x50; t[13] = flags;
    put16(t + 14, 16384);
    put16(t + 16, 0); put16(t + 18, 0);
    if (len) memcpy(t + 20, data, (u32)len);
    put16(t + 16, csum_tcp(my_ip, c->rip, t, 20 + len));
    return send_ip(c->rip, 6, t, 20 + len);
}
int tcp_conn_state(int c) { if (c < 0 || c >= NTC) return 0; return tc[c].state; }
int tcp_avail(int c) { if (c < 0 || c >= NTC) return 0; return tc[c].rx_len; }
int tcp_read(int c, void *buf, int max) {
    struct TConn *k;
    int n = 0;
    u8 *out = (u8 *)buf;
    if (c < 0 || c >= NTC || max <= 0) return 0;
    k = &tc[c];
    while (n < max && k->rx_len > 0) {
        out[n++] = k->rx[k->rx_head];
        k->rx_head = (k->rx_head + 1) & 8191;
        k->rx_len--;
    }
    return n;
}
int tcp_write(int c, const void *data, int len) {
    struct TConn *k;
    const u8 *p = (const u8 *)data;
    int off = 0;
    if (c < 0 || c >= NTC || len < 0) return 0;
    k = &tc[c];
    if (k->state != 3 && k->state != 4) return 0;
    while (off < len) {
        int chunk = len - off;
        if (chunk > 1400) chunk = 1400;
        conn_send(c, k->snd_nxt, k->rcv_nxt, 0x18, p + off, chunk);
        k->snd_nxt += (u32)chunk;
        off += chunk;
    }
    return off;
}
void tcp_close(int c) {
    struct TConn *k;
    if (c < 0 || c >= NTC) return;
    k = &tc[c];
    if (k->state) {
        conn_send(c, k->snd_nxt, k->rcv_nxt, 0x11, NULL, 0);
        k->snd_nxt++;
    }
    k->state = 0; k->rx_len = 0; k->rx_head = 0;
}
int tcp_connect(u32 ip, u16 port) {
    int i, idx = -1;
    for (i = 0; i < NTC; i++) if (!tc[i].state) { idx = i; break; }
    if (idx < 0) return -1;
    memset(&tc[idx], 0, sizeof(tc[idx]));
    tc[idx].state = 1;
    tc[idx].rip = ip;
    tc[idx].rport = port;
    tc[idx].lport = (u16)(42000 + idx * 13 + (random_u32() & 7));
    tc[idx].snd_nxt = random_u32() & 0x7FFFFFFF;
    tc[idx].rcv_nxt = 0;
    conn_send(idx, tc[idx].snd_nxt, 0, 0x02, NULL, 0);
    tc[idx].snd_nxt++;
    return idx;
}

/* Process all incoming TCP segments. Call this often from the main loop. */
void net_poll(void) {
    u8 fr[2048];
    int fl;
    if (!nic_ok) return;
    while (nic_poll(fr, &fl)) {
        u8 *ip, *t;
        int ihl, thl, dlen, i, idx = -1;
        u16 sport, dport;
        u32 seq, ack, sip, dip;
        u8 flags;
        arp_learn(fr, fl);
        if (fl < 14 + 20 + 20 || get16(fr + 12) != 0x0800) continue;
        ip = fr + 14;
        if (ip[9] != 6) continue;
        ihl = (ip[0] & 15) * 4;
        if (fl < 14 + ihl + 20) continue;
        sip = get32(ip + 12); dip = get32(ip + 16);
        if (dip != my_ip) continue;
        t = ip + ihl;
        sport = get16(t); dport = get16(t + 2);
        seq = get32(t + 4); ack = get32(t + 8);
        flags = t[13];
        thl = (t[12] >> 4) * 4;
        dlen = (int)get16(ip + 2) - ihl - thl;
        if (dlen < 0) dlen = 0;
        if (14 + ihl + thl + dlen > fl) dlen = fl - 14 - ihl - thl;
        for (i = 0; i < NTC; i++) {
            if (tc[i].state && tc[i].rip == sip && tc[i].rport == sport && tc[i].lport == dport) { idx = i; break; }
        }
        if (idx < 0) {
            if ((flags & 0x02) && !(flags & 0x10) && tcp_find(dport)) {
                for (i = 0; i < NTC; i++) if (!tc[i].state) { idx = i; break; }
                if (idx >= 0) {
                    memset(&tc[idx], 0, sizeof(tc[idx]));
                    tc[idx].rip = sip; tc[idx].rport = sport; tc[idx].lport = dport;
                    tc[idx].rcv_nxt = seq + 1;
                    tc[idx].snd_nxt = random_u32() & 0x7FFFFFFF;
                    tc[idx].state = 2;
                    conn_send(idx, tc[idx].snd_nxt, tc[idx].rcv_nxt, 0x12, NULL, 0);
                    tc[idx].snd_nxt++;
                    kprintf("[net] SYN on port %u from %x\n", dport, sip);
                }
            }
            continue;
        }
        if (flags & 0x04) { tc[idx].state = 0; tc[idx].rx_len = 0; continue; }
        if (tc[idx].state == 2) {
            if ((flags & 0x10) && ack == tc[idx].snd_nxt) tc[idx].state = 3;
            continue;
        }
        if (tc[idx].state == 3 || tc[idx].state == 4) {
            if (dlen > 0) {
                if (seq == tc[idx].rcv_nxt) {
                    int k;
                    for (k = 0; k < dlen; k++) {
                        if (tc[idx].rx_len < 8192) {
                            int tail = (tc[idx].rx_head + tc[idx].rx_len) & 8191;
                            tc[idx].rx[tail] = t[thl + k];
                            tc[idx].rx_len++;
                        }
                    }
                    tc[idx].rcv_nxt += (u32)dlen;
                }
                conn_send(idx, tc[idx].snd_nxt, tc[idx].rcv_nxt, 0x10, NULL, 0);
            }
            if (flags & 0x01) {
                tc[idx].rcv_nxt++;
                conn_send(idx, tc[idx].snd_nxt, tc[idx].rcv_nxt, 0x10, NULL, 0);
                tc[idx].state = 4;
            }
        }
    }
}
int tcp_accept(int port) {
    int i;
    for (i = 0; i < NTC; i++) if (tc[i].state == 3 && tc[i].lport == (u16)port) return i;
    return -1;
}

/* ---------------- helpers for the terminal, SSH, FTP and browser ---------------- */
u32 net_my_ip(void) { net_init(); return my_ip; }
const char *net_ip_text(void) {
    static char b[20];
    if (!nic_ok) return "offline";
    ksnprintf(b, sizeof(b), "%u.%u.%u.%u", (my_ip >> 24) & 255, (my_ip >> 16) & 255, (my_ip >> 8) & 255, my_ip & 255);
    return b;
}
const char *net_gw_text(void) {
    static char b[20];
    ksnprintf(b, sizeof(b), "%u.%u.%u.%u", (gw_ip >> 24) & 255, (gw_ip >> 16) & 255, (gw_ip >> 8) & 255, gw_ip & 255);
    return b;
}
const char *net_dns_text(void) {
    static char b[20];
    ksnprintf(b, sizeof(b), "%u.%u.%u.%u", (dns_ip >> 24) & 255, (dns_ip >> 16) & 255, (dns_ip >> 8) & 255, dns_ip & 255);
    return b;
}
const char *net_link_text(void) { return nic_ok ? (nic_kind == 2 ? "rtl8139" : nic_kind == 3 ? "virtio-net" : "e1000") : "offline"; }
const char *net_nic_name(void) { return nic_kind == 2 ? "Realtek RTL8139 (PCI)" : nic_kind == 3 ? "Virtio network device (PCI)" : "Intel e1000/e1000e (PCI)"; }
u32 net_resolve(const char *host) { return dns_resolve(host); }
int net_http_get(const char *url, u8 **out, u32 *len) { return net_fetch(url, out, len); }
