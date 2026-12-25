/* ROS (RealOS) sound: Intel AC'97 PCI audio playback of WAV (PCM) files.
   Needs an AC'97 card, for example QEMU: -device AC97 -audiodev wav,id=snd0,path=audio.wav */
#include "os.h"

static inline void outl_(u16 port, u32 v) { __asm__ volatile("outl %0, %1" : : "a"(v), "Nd"(port)); }
static inline u32 inl_(u16 port) { u32 v; __asm__ volatile("inl %1, %0" : "=a"(v) : "Nd"(port)); return v; }

static u16 nam, nabm;      /* mixer and bus master I/O port bases */
static int ac97_ok, ac97_checked;
struct Bd { u32 addr; u32 ctl_len; } __attribute__((packed));
static struct Bd bdl[32] __attribute__((aligned(16)));
static u8 *pcm;            /* 16-bit stereo playback buffer */
static int playing;

static u32 pci_r32(u8 dev, u8 off) {
    outl_(0xCF8, 0x80000000u | ((u32)dev << 11) | (off & 0xFC));
    return inl_(0xCFC);
}
static void pci_w32(u8 dev, u8 off, u32 v) {
    outl_(0xCF8, 0x80000000u | ((u32)dev << 11) | (off & 0xFC));
    outl_(0xCFC, v);
}
static u16 le16(const u8 *p) { return (u16)(p[0] | (p[1] << 8)); }
static u32 le32(const u8 *p) { return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24); }

static int ac97_init(void) {
    int dev;
    u32 bar0 = 0, bar1 = 0;
    ac97_checked = 1;
    for (dev = 0; dev < 32; dev++) {
        u32 id = pci_r32((u8)dev, 0);
        if (id == 0xFFFFFFFFu) continue;
        if ((id & 0xFFFF) == 0x8086 && (id >> 16) == 0x2415) {
            u32 cmd = pci_r32((u8)dev, 4);
            pci_w32((u8)dev, 4, cmd | 5u);          /* I/O space + bus master on */
            bar0 = pci_r32((u8)dev, 0x10);
            bar1 = pci_r32((u8)dev, 0x14);
            break;
        }
    }
    if (!bar0 || !bar1) { kprintf("[snd] no AC97 sound card found\n"); return 0; }
    nam = (u16)(bar0 & 0xFFFC);
    nabm = (u16)(bar1 & 0xFFFC);
    outb(nabm + 0x1B, 0x02);                       /* stop and reset bus master regs */
    outw(nam + 0x00, 0x0000);                      /* reset mixer */
    outw(nam + 0x2A, (u16)(inw(nam + 0x2A) | 0x0001)); /* VRA: variable sample rate */
    outw(nam + 0x02, 0x0000);                      /* master volume: unmuted, max */
    outw(nam + 0x18, 0x0000);                      /* PCM out volume: unmuted, max */
    ac97_ok = 1;
    kprintf("[snd] AC97 mixer=%x bm=%x\n", nam, nabm);
    return 1;
}

int sound_playing(void) {
    if (!playing) return 0;
    if (inb(nabm + 0x16) & 0x01) {                 /* DCH: DMA stopped = track ended */
        playing = 0;
        if (pcm) { kfree(pcm); pcm = NULL; }
        kprintf("[snd] playback finished\n");
        return 0;
    }
    return 1;
}
void sound_poll(void) { sound_playing(); }

void sound_stop(void) {
    if (ac97_ok) outb(nabm + 0x1B, 0x00);
    playing = 0;
    if (pcm) { kfree(pcm); pcm = NULL; }
}

/* Play a WAV file from memory. PCM only, 1 or 2 channels, 8/16/24/32 bit, 8-48 kHz. */
int sound_play_wav(const u8 *d, u32 n) {
    u32 off, dat = 0, datlen = 0, rate = 0, p;
    int fmt = 0, ch = 0, bits = 0, bps, frames, i, f, c, nchunks, chunkbytes;
    u32 field;
    sound_stop();
    if (!ac97_checked && !ac97_init()) return 0;
    if (!ac97_ok) return 0;
    if (n < 44 || memcmp(d, "RIFF", 4) || memcmp(d + 8, "WAVE", 4)) return 0;
    off = 12;
    while (off + 8 <= n) {
        u32 sz = le32(d + off + 4);
        const u8 *cd = d + off + 8;
        if (sz > n - off - 8) sz = n - off - 8;
        if (!memcmp(d + off, "fmt ", 4) && sz >= 16) {
            fmt = le16(cd); ch = le16(cd + 2); rate = le32(cd + 4); bits = le16(cd + 14);
        } else if (!memcmp(d + off, "data", 4)) {
            dat = off + 8; datlen = sz;
        }
        off += 8 + sz + (sz & 1);
    }
    if (fmt != 1 || !dat || (ch != 1 && ch != 2) || (bits != 8 && bits != 16 && bits != 24 && bits != 32)) return 0;
    if (rate < 8000 || rate > 48000) return 0;
    bps = bits / 8;
    frames = (int)(datlen / (u32)(ch * bps));
    if (frames <= 0) return 0;
    if (frames > 32 * 32767) frames = 32 * 32767;   /* max ~4 MB of 16-bit stereo */
    pcm = (u8 *)kmalloc((u32)frames * 4);
    if (!pcm) return 0;
    p = dat;
    for (f = 0; f < frames; f++) {
        i16 s[2];
        for (c = 0; c < 2; c++) {
            const u8 *q = d + p + (u32)((ch == 1 ? 0 : c) * bps);
            i16 v;
            if (bits == 8) v = (i16)(((int)q[0] - 128) << 8);
            else if (bits == 16) v = (i16)le16(q);
            else if (bits == 24) v = (i16)le16(q + 1);
            else v = (i16)le16(q + 2);
            s[c] = v;
        }
        p += (u32)(ch * bps);
        memcpy(pcm + (u32)f * 4, s, 4);
    }
    /* Fill the buffer descriptor list: 32 entries, one chunk each */
    chunkbytes = ((frames * 4) / 32 + 3) & ~3;
    if (chunkbytes < 4) chunkbytes = 4;
    if (chunkbytes > 131068) chunkbytes = 131068;
    nchunks = 0;
    {
        u32 byte_off = 0, total = (u32)frames * 4;
        while (byte_off < total && nchunks < 32) {
            u32 len = total - byte_off;
            if (len > (u32)chunkbytes) len = (u32)chunkbytes;
            len &= ~3u;
            if (len < 4) break;
            bdl[nchunks].addr = (u32)(pcm + byte_off);
            bdl[nchunks].ctl_len = (len / 2) & 0xFFFFu;
            byte_off += len;
            nchunks++;
        }
    }
    if (nchunks <= 0) { kfree(pcm); pcm = NULL; return 0; }
    outb(nabm + 0x1B, 0x02);                    /* reset bus master */
    outw(nam + 0x2C, (u16)rate);                /* front DAC sample rate */
    outw(nam + 0x02, 0x0000);                   /* master volume: unmuted, max */
    outw(nam + 0x18, 0x0000);                   /* PCM out volume: unmuted, max */
    outl_(nabm + 0x10, (u32)bdl);               /* BDBAR */
    outb(nabm + 0x15, (u8)(nchunks - 1));       /* LVI */
    outb(nabm + 0x1B, 0x01);                    /* RPBM: start PCM out */
    playing = 1;
    field = (u32)frames * 1000u / rate;
    kprintf("[snd] playing %d frames, %u Hz, %d ch, %d bit, %u ms\n", frames, rate, ch, bits, field);
    return 1;
}

int sound_play_file(const char *path) {
    u8 *data = NULL;
    u32 len = 0;
    int ok;
    if (!path || !path[0]) return 0;
    if (!fs_read(path, &data, &len)) return 0;
    ok = sound_play_wav(data, len);
    kfree(data);
    return ok;
}
/* Play a short two-tone chime (the USB drive detected sound). */
int sound_play_tone(void) {
    u32 rate = 22050, n = 0, i;
    u8 *wav;
    u32 total;
    /* 3 notes: 880 Hz, 1320 Hz, 1760 Hz, 90 ms each */
    static const u32 freqs[3] = { 880, 1320, 1760 };
    u32 samples = rate * 90 / 1000;
    total = samples * 3;
    wav = (u8 *)kmalloc(44 + total * 2);
    if (!wav) return 0;
    memcpy(wav, "RIFF", 4); wav[4] = (u8)((36 + total * 2)); wav[5] = (u8)((36 + total * 2) >> 8); wav[6] = (u8)((36 + total * 2) >> 16); wav[7] = (u8)((36 + total * 2) >> 24);
    memcpy(wav + 8, "WAVEfmt ", 8);
    wav[16] = 16; wav[17] = 0; wav[18] = 0; wav[19] = 0;
    wav[20] = 1; wav[21] = 0; wav[22] = 1; wav[23] = 0;
    wav[24] = (u8)rate; wav[25] = (u8)(rate >> 8); wav[26] = (u8)(rate >> 16); wav[27] = (u8)(rate >> 24);
    wav[28] = (u8)(rate * 2); wav[29] = (u8)((rate * 2) >> 8); wav[30] = (u8)((rate * 2) >> 16); wav[31] = (u8)((rate * 2) >> 24);
    wav[32] = 2; wav[33] = 0; wav[34] = 16; wav[35] = 0;
    memcpy(wav + 36, "data", 4);
    wav[40] = (u8)(total * 2); wav[41] = (u8)((total * 2) >> 8); wav[42] = (u8)((total * 2) >> 16); wav[43] = (u8)((total * 2) >> 24);
    for (i = 0; i < total; i++) {
        u32 note = i / samples;
        double t = (double)(i % samples) / (double)rate;
        i16 v = (i16)(ksin(2.0 * 3.14159265 * (double)freqs[note] * t) * 9000.0);
        wav[44 + i * 2] = (u8)v; wav[44 + i * 2 + 1] = (u8)((u16)v >> 8);
        n++;
    }
    i = (u32)sound_play_wav(wav, 44 + total * 2);
    kfree(wav);
    return (int)i;
}
