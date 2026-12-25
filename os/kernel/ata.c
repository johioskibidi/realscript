/* RealOS disk driver: legacy IDE PIO (primary master) and AHCI (SATA).
   Keeps a list of detected disks. All other code uses the active disk. */
#include "os.h"

#define MAX_DISKS 8

static inline void outl_(u16 port, u32 v) { __asm__ volatile("outl %0, %1" : : "a"(v), "Nd"(port)); }
static inline u32 inl_(u16 port) { u32 v; __asm__ volatile("inl %1, %0" : "=a"(v) : "Nd"(port)); return v; }

struct DiskInfo {
    int kind;        /* 1 = IDE PIO, 2 = AHCI SATA */
    u32 port_base;   /* AHCI port register base, or IDE command port */
    u32 sectors;
    u8 ide_sel;      /* IDE device select base: 0xE0 master, 0xF0 slave */
    char model[44];
};
static struct DiskInfo disks[MAX_DISKS];
static int ndisks = 0;
static int active = -1;

/* ---------------- PCI config ---------------- */
static u32 pci_read32(u8 bus, u8 dev, u8 fn, u8 off) {
    u32 addr = 0x80000000u | ((u32)bus << 16) | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC);
    outl_(0xCF8, addr);
    return inl_(0xCFC);
}
static void pci_write32(u8 bus, u8 dev, u8 fn, u8 off, u32 v) {
    u32 addr = 0x80000000u | ((u32)bus << 16) | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC);
    outl_(0xCF8, addr);
    outl_(0xCFC, v);
}
static void pci_write8(u8 bus, u8 dev, u8 fn, u8 off, u8 v) {
    u32 cur = pci_read32(bus, dev, fn, (u8)(off & 0xFC));
    u32 shift = (u32)(off & 3) * 8u;
    cur = (cur & ~(0xFFu << shift)) | ((u32)v << shift);
    pci_write32(bus, dev, fn, (u8)(off & 0xFC), cur);
}

/* ---------------- AHCI ---------------- */
static volatile u8 *ahci_mmio;
static u32 ahci_base;
static u8 ahci_cl[1024] __attribute__((aligned(1024)));
static u8 ahci_fb[256] __attribute__((aligned(256)));
static u8 ahci_ct[256] __attribute__((aligned(128)));
static u8 ahci_dma[4096] __attribute__((aligned(512)));

static u32 ahci_r(u32 off) { return *(volatile u32 *)(ahci_mmio + off); }
static void ahci_w(u32 off, u32 v) { *(volatile u32 *)(ahci_mmio + off) = v; }

#define PX_CLB   0x00
#define PX_CLBU  0x04
#define PX_FB    0x08
#define PX_FBU   0x0C
#define PX_IS    0x10
#define PX_IE    0x14
#define PX_CMD   0x18
#define PX_TFD   0x20
#define PX_SIG   0x24
#define PX_SSTS  0x28
#define PX_SERR  0x30
#define PX_CI    0x38

static int ahci_wait(u32 pb, int bit, int set, int loops) {
    int i;
    for (i = 0; i < loops; i++) {
        u32 v = ahci_r(pb + PX_CMD);
        if (set ? (v & (1u << bit)) : !(v & (1u << bit))) return 1;
    }
    return 0;
}

static int ahci_port_start(u32 pb) {
    u32 cmd = ahci_r(pb + PX_CMD);
    int i;
    /* Stop the port first. */
    cmd &= ~(1u << 0);
    ahci_w(pb + PX_CMD, cmd);
    for (i = 0; i < 1000000; i++) if (!(ahci_r(pb + PX_CMD) & (1u << 15))) break;
    ahci_w(pb + PX_CLB, (u32)(unsigned long)ahci_cl);
    ahci_w(pb + PX_CLBU, 0);
    ahci_w(pb + PX_FB, (u32)(unsigned long)ahci_fb);
    ahci_w(pb + PX_FBU, 0);
    ahci_w(pb + PX_IS, 0xFFFFFFFFu);
    ahci_w(pb + PX_SERR, 0xFFFFFFFFu);
    ahci_w(pb + PX_IE, 0);
    cmd = ahci_r(pb + PX_CMD);
    cmd |= (1u << 4) | (1u << 0);   /* FRE | ST */
    ahci_w(pb + PX_CMD, cmd);
    for (i = 0; i < 1000000; i++) if (ahci_r(pb + PX_CMD) & (1u << 15)) return 1;
    return 0;
}

static int ahci_exec(u32 pb, int write, u8 cmd, u32 lba, u16 count, u32 bytes) {
    u8 *fis = ahci_ct;
    u32 *hdr = (u32 *)ahci_cl;
    int i;
    for (i = 0; i < 1000000; i++) if (!(ahci_r(pb + PX_CI) & 1u)) break;
    if (ahci_r(pb + PX_CI) & 1u) return 0;
    memset(ahci_ct, 0, sizeof(ahci_ct));
    fis[0] = 0x27;                 /* Register H2D */
    fis[1] = 0x80;                 /* command */
    fis[2] = cmd;
    fis[4] = (u8)(lba & 0xFF);
    fis[5] = (u8)((lba >> 8) & 0xFF);
    fis[6] = (u8)((lba >> 16) & 0xFF);
    fis[7] = 0x40;                 /* LBA mode */
    fis[8] = (u8)((lba >> 24) & 0xFF);
    fis[9] = (u8)((lba >> 32) & 0xFF);
    fis[10] = (u8)((lba >> 40) & 0xFF);
    fis[12] = (u8)(count & 0xFF);
    fis[13] = (u8)((count >> 8) & 0xFF);
    /* PRDT entry 0 at offset 0x80. */
    if (bytes) {
        u32 *prd = (u32 *)(ahci_ct + 0x80);
        prd[0] = (u32)(unsigned long)ahci_dma;
        prd[1] = 0;
        prd[2] = 0;
        prd[3] = bytes - 1;
    }
    hdr[0] = 5u | (write ? (1u << 6) : 0u) | (bytes ? (1u << 16) : 0u);   /* CFL=5, W, PRDTL */
    hdr[1] = 0;
    hdr[2] = (u32)(unsigned long)ahci_ct;
    hdr[3] = 0;
    __asm__ volatile("" ::: "memory");
    ahci_w(pb + PX_IS, 0xFFFFFFFFu);
    ahci_w(pb + PX_CI, 1);
    for (i = 0; i < 50000000; i++) {
        if (!(ahci_r(pb + PX_CI) & 1u)) break;
    }
    if (ahci_r(pb + PX_CI) & 1u) return 0;
    /* Error bits only: 26..30 (interface errors, host bus errors, task file error).
       Bit 0 (D2H register FIS) and bit 31 (cold port detect) are normal status bits. */
    if (ahci_r(pb + PX_IS) & (0x1Fu << 26)) return 0;
    if (ahci_r(pb + PX_TFD) & 0x21) return 0;
    return 1;
}

static void add_disk(int kind, u32 port_base, u32 sectors, const char *model, u8 ide_sel) {
    int i, n = 0;
    if (ndisks >= MAX_DISKS) return;
    disks[ndisks].kind = kind;
    disks[ndisks].port_base = port_base;
    disks[ndisks].sectors = sectors;
    disks[ndisks].ide_sel = ide_sel;
    for (i = 0; i < 43 && model[i]; i++) disks[ndisks].model[i] = model[i];
    disks[ndisks].model[i] = 0;
    while (n > 0 && disks[ndisks].model[n - 1] == ' ') disks[ndisks].model[--n] = 0;
    kprintf("[ata] %s: %u sectors (%s)\n", disks[ndisks].model, sectors,
            kind == 2 ? "AHCI" : "IDE");
    ndisks++;
}

static void detect_ahci(void) {
    int bus, dev, fn, port, found = 0;
    u8 fbus = 0, fdev = 0, ffn = 0;
    u32 abar = 0;
    for (bus = 0; bus < 4 && !found; bus++)
        for (dev = 0; dev < 32 && !found; dev++)
            for (fn = 0; fn < 8 && !found; fn++) {
                u32 id = pci_read32((u8)bus, (u8)dev, (u8)fn, 0);
                u32 cls;
                if (id == 0xFFFFFFFFu) continue;
                cls = pci_read32((u8)bus, (u8)dev, (u8)fn, 8);
                if ((cls >> 24) != 0x01) continue;
                if (((cls >> 16) & 0xFF) != 0x06) continue;
                if (((cls >> 8) & 0xFF) != 0x01) continue;
                abar = pci_read32((u8)bus, (u8)dev, (u8)fn, 0x24) & ~0xFu;
                if (!abar) continue;
                fbus = (u8)bus; fdev = (u8)dev; ffn = (u8)fn;
                found = 1;
            }
    if (!found) return;
    {
        u32 cmd = pci_read32(fbus, fdev, ffn, 4);
        pci_write32(fbus, fdev, ffn, 4, cmd | 0x7u);   /* I/O + memory space + bus master */
        /* Intel ICH9/PCH AHCI: port enable mask at PCI config byte 0x92.
           Firmware usually sets it; QEMU and some BIOSes leave it 0. */
        pci_write8(fbus, fdev, ffn, 0x92, (u8)((pci_read32(fbus, fdev, ffn, 0x90) >> 16) | 0x3Fu));
    }
    ahci_base = abar;
    ahci_mmio = (volatile u8 *)(unsigned long)ahci_base;
    {
        u32 pi, ghc;
        kprintf("[ata] AHCI controller at %x\n", ahci_base);
        ghc = ahci_r(0x04);
        ahci_w(0x04, ghc | (1u << 31));               /* AE */
        ahci_w(0x14, 0xFFFFFFFFu);
        ahci_w(0x10, 0xFFFFFFFFu);
        pi = ahci_r(0x0C);
        for (port = 0; port < 32; port++) {
            u32 pb, ssts, sig;
            u16 id[256];
            char model[44];
            int i;
            if (!(pi & (1u << port))) continue;
            pb = 0x100u + (u32)port * 0x80u;   /* port register offset from ABAR */
            ssts = ahci_r(pb + PX_SSTS);
            if ((ssts & 0x0F) != 3) continue;          /* DET: device present */
            if (((ssts >> 8) & 0x0F) != 1) continue;   /* IPM: active */
            sig = ahci_r(pb + PX_SIG);
            if (sig == 0xEB140101u) continue;          /* ATAPI (CD/DVD) */
            if (!ahci_port_start(pb)) continue;
            memset(ahci_dma, 0, 512);
            ahci_w(pb + PX_IS, 0xFFFFFFFFu);
            if (!ahci_exec(pb, 0, 0xEC, 0, 0, 512)) continue;   /* IDENTIFY DEVICE */
            memcpy(id, ahci_dma, 512);
            {
                u32 sec = (u32)id[60] | ((u32)id[61] << 16);
                u32 sec48 = (u32)id[100] | ((u32)id[101] << 16);
                if (sec48) sec = sec48;
                if (!sec) continue;
                for (i = 0; i < 20; i++) {
                    model[i * 2] = (char)(id[27 + i] >> 8);
                    model[i * 2 + 1] = (char)(id[27 + i] & 255);
                }
                model[40] = 0;
                add_disk(2, pb, sec, model, 0);
            }
        }
    }
}

/* ---------------- IDE PIO (primary master) ---------------- */
static int ide_wait_bsy(void) {
    int i;
    for (i = 0; i < 2000000; i++) if (!(inb(0x1F7) & 0x80)) return 1;
    return 0;
}
static int ide_wait_drq(void) {
    int i;
    for (i = 0; i < 2000000; i++) {
        u8 s = inb(0x1F7);
        if (s & 0x01) return 0;
        if (s & 0x08) return 1;
    }
    return 0;
}
static void insw(u16 port, void *buf, u32 words) {
    u16 *p = (u16 *)buf;
    while (words--) { u16 v; __asm__ volatile("inw %1, %0" : "=a"(v) : "Nd"(port)); *p++ = v; }
}
static void outsw(u16 port, const void *buf, u32 words) {
    const u16 *p = (const u16 *)buf;
    while (words--) { u16 v = *p++; __asm__ volatile("outw %0, %1" : : "a"(v), "Nd"(port)); }
}

static void detect_ide_one(u8 devsel) {
    u16 id[256];
    u32 nsectors = 0, sec48;
    char model[44];
    int i;
    outb(0x1F6, devsel);
    for (i = 0; i < 4; i++) inb(0x1F7);
    outb(0x1F2, 0); outb(0x1F3, 0); outb(0x1F4, 0); outb(0x1F5, 0);
    outb(0x1F7, 0xEC);
    if (inb(0x1F7) == 0xFF || inb(0x1F7) == 0) return;
    if (!ide_wait_bsy()) return;
    if (inb(0x1F4) != 0 || inb(0x1F5) != 0) return;   /* ATAPI or not ATA */
    if (!ide_wait_drq()) return;
    insw(0x1F0, id, 256);
    nsectors = (u32)id[60] | ((u32)id[61] << 16);
    sec48 = (u32)id[100] | ((u32)id[101] << 16);
    if (sec48) nsectors = sec48;
    for (i = 0; i < 20; i++) {
        model[i * 2] = (char)(id[27 + i] >> 8);
        model[i * 2 + 1] = (char)(id[27 + i] & 255);
    }
    model[40] = 0;
    if (nsectors > 0) add_disk(1, 0x1F0, nsectors, model, devsel == 0xB0 ? 0xF0 : 0xE0);
}
static void detect_ide(void) {
    detect_ide_one(0xA0);   /* primary master */
    detect_ide_one(0xB0);   /* primary slave */
}

int ata_init(void) {
    ndisks = 0;
    active = -1;
    detect_ide();
    detect_ahci();
    if (ndisks > 0) active = 0;
    return active >= 0;
}
int disk_count(void) { return ndisks; }
int disk_select(int i) {
    if (i < 0 || i >= ndisks) return 0;
    active = i;
    return 1;
}
int disk_active(void) { return active; }
const char *disk_model_at(int i) { return (i >= 0 && i < ndisks) ? disks[i].model : ""; }
u32 disk_sectors_at(int i) { return (i >= 0 && i < ndisks) ? disks[i].sectors : 0; }
int disk_is_ahci(int i) { return (i >= 0 && i < ndisks && disks[i].kind == 2); }

int ata_present(void) { return active >= 0 && active < ndisks; }
u32 ata_sectors(void) { return ata_present() ? disks[active].sectors : 0; }
const char *ata_model(void) { return ata_present() ? disks[active].model : "IDE disk"; }

int ata_read(u32 lba, void *buf, u32 count) {
    u8 *p = (u8 *)buf;
    u32 i;
    if (!ata_present()) return 0;
    if (disks[active].kind == 2) {
        u32 pb = disks[active].port_base;
        if (lba + count > disks[active].sectors) return 0;
        for (i = 0; i < count; ) {
            u32 n = count - i; if (n > 8) n = 8;
            if (!ahci_exec(pb, 0, 0x25, lba + i, (u16)n, n * 512)) return 0;
            memcpy(p + i * 512, ahci_dma, n * 512);
            i += n;
        }
        return 1;
    }
    for (i = 0; i < count; i++) {
        u32 l = lba + i;
        if (!ide_wait_bsy()) return 0;
        outb(0x1F6, (u8)(disks[active].ide_sel | ((l >> 24) & 0x0F)));
        outb(0x1F2, 1);
        outb(0x1F3, (u8)(l & 255));
        outb(0x1F4, (u8)((l >> 8) & 255));
        outb(0x1F5, (u8)((l >> 16) & 255));
        outb(0x1F7, 0x20);
        if (!ide_wait_drq()) return 0;
        insw(0x1F0, p, 256);
        p += 512;
    }
    return 1;
}

int ata_write(u32 lba, const void *buf, u32 count) {
    const u8 *p = (const u8 *)buf;
    u32 i;
    if (!ata_present() || count == 0) return 0;
    if (disks[active].kind == 2) {
        u32 pb = disks[active].port_base;
        if (lba + count > disks[active].sectors) return 0;
        for (i = 0; i < count; ) {
            u32 n = count - i; if (n > 8) n = 8;
            memcpy(ahci_dma, p + i * 512, n * 512);
            __asm__ volatile("" ::: "memory");
            if (!ahci_exec(pb, 1, 0x35, lba + i, (u16)n, n * 512)) return 0;
            i += n;
        }
        return 1;
    }
    for (i = 0; i < count; i++) {
        u32 l = lba + i;
        if (!ide_wait_bsy()) return 0;
        outb(0x1F6, (u8)(disks[active].ide_sel | ((l >> 24) & 0x0F)));
        outb(0x1F2, 1);
        outb(0x1F3, (u8)(l & 255));
        outb(0x1F4, (u8)((l >> 8) & 255));
        outb(0x1F5, (u8)((l >> 16) & 255));
        outb(0x1F7, 0x30);
        if (!ide_wait_drq()) return 0;
        outsw(0x1F0, p, 256);
        p += 512;
    }
    ata_flush();
    return 1;
}
void ata_flush(void) {
    if (!ata_present()) return;
    if (disks[active].kind == 2) {
        u32 pb = disks[active].port_base;
        ahci_exec(pb, 0, 0xE7, 0, 0, 0);   /* FLUSH CACHE */
        return;
    }
    ide_wait_bsy();
    outb(0x1F6, disks[active].ide_sel);
    outb(0x1F7, 0xE7);
    ide_wait_bsy();
}
