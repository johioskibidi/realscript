/* RealOS ATA PIO disk driver (primary master). */
#include "os.h"

static int present = 0;
static u32 nsectors = 0;
static char model[48];

static int wait_bsy(void) { int i; for (i = 0; i < 2000000; i++) { if (!(inb(0x1F7) & 0x80)) return 1; } return 0; }
static int wait_drq(void) { int i; for (i = 0; i < 2000000; i++) { u8 s = inb(0x1F7); if (s & 0x01) return 0; if (s & 0x08) return 1; } return 0; }
static void insw(u16 port, void *buf, u32 words) {
    u16 *p = (u16 *)buf;
    while (words--) { u16 v; __asm__ volatile("inw %1, %0" : "=a"(v) : "Nd"(port)); *p++ = v; }
}
static void outsw(u16 port, const void *buf, u32 words) {
    const u16 *p = (const u16 *)buf;
    while (words--) { u16 v = *p++; __asm__ volatile("outw %0, %1" : : "a"(v), "Nd"(port)); }
}

int ata_init(void) {
    u16 id[256];
    int i;
    outb(0x1F6, 0xA0);
    for (i = 0; i < 4; i++) inb(0x1F7);
    outb(0x1F2, 0); outb(0x1F3, 0); outb(0x1F4, 0); outb(0x1F5, 0);
    outb(0x1F7, 0xEC);
    if (inb(0x1F7) == 0) { present = 0; return 0; }
    if (!wait_bsy()) { present = 0; return 0; }
    if (inb(0x1F4) != 0 || inb(0x1F5) != 0) { present = 0; return 0; }
    if (!wait_drq()) { present = 0; return 0; }
    insw(0x1F0, id, 256);
    nsectors = (u32)id[60] | ((u32)id[61] << 16);
    for (i = 0; i < 24; i++) { model[i * 2] = (char)(id[27 + i] >> 8); model[i * 2 + 1] = (char)(id[27 + i] & 255); }
    model[40] = 0;
    for (i = 39; i >= 0 && model[i] == ' '; i--) model[i] = 0;
    present = nsectors > 0;
    kprintf("[ata] %s: %u sectors\n", model, nsectors);
    return present;
}
int ata_present(void) { return present; }
u32 ata_sectors(void) { return nsectors; }
const char *ata_model(void) { return model[0] ? model : "IDE disk"; }

int ata_read(u32 lba, void *buf, u32 count) {
    u32 i;
    u8 *p = (u8 *)buf;
    if (!present) return 0;
    for (i = 0; i < count; i++) {
        u32 l = lba + i;
        if (!wait_bsy()) return 0;
        outb(0x1F6, (u8)(0xE0 | ((l >> 24) & 0x0F)));
        outb(0x1F2, 1);
        outb(0x1F3, (u8)(l & 255));
        outb(0x1F4, (u8)((l >> 8) & 255));
        outb(0x1F5, (u8)((l >> 16) & 255));
        outb(0x1F7, 0x20);
        if (!wait_drq()) return 0;
        insw(0x1F0, p, 256);
        p += 512;
    }
    return 1;
}
int ata_write(u32 lba, const void *buf, u32 count) {
    u32 i;
    const u8 *p = (const u8 *)buf;
    if (!present || count == 0) return 0;
    for (i = 0; i < count; i++) {
        u32 l = lba + i;
        if (!wait_bsy()) return 0;
        outb(0x1F6, (u8)(0xE0 | ((l >> 24) & 0x0F)));
        outb(0x1F2, 1);
        outb(0x1F3, (u8)(l & 255));
        outb(0x1F4, (u8)((l >> 8) & 255));
        outb(0x1F5, (u8)((l >> 16) & 255));
        outb(0x1F7, 0x30);
        if (!wait_drq()) return 0;
        outsw(0x1F0, p, 256);
        p += 512;
    }
    ata_flush();
    return 1;
}
void ata_flush(void) {
    if (!present) return;
    wait_bsy();
    outb(0x1F6, 0xE0);
    outb(0x1F7, 0xE7);
    wait_bsy();
}
