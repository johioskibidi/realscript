/* RealOS UEFI boot loader (BOOTX64.EFI).
   The UEFI firmware of the PC runs this file from \EFI\BOOT\BOOTX64.EFI on the
   USB stick. It sets a linear 32 bpp framebuffer with GOP, copies the 32-bit
   ROS kernel and the VGA font into low memory, fills the BootInfo block at
   0x5000, leaves UEFI boot services and starts the kernel in 32-bit protected
   mode (live mode: ROS runs in RAM, the hard disk is not touched). */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef u64 UINTN;
typedef u64 EFI_STATUS;
typedef void *EFI_HANDLE;
typedef u64 EFI_PHYSICAL_ADDRESS;
typedef u16 CHAR16;

#define EFIAPI __attribute__((ms_abi))
#define NULL ((void *)0)

typedef struct {
    u32 Data1;
    u16 Data2;
    u16 Data3;
    u8 Data4[8];
} EFI_GUID;

typedef struct {
    u64 Signature;
    u32 Revision;
    u32 HeaderSize;
    u32 CRC32;
    u32 Reserved;
} EFI_TABLE_HEADER;

typedef struct _EFI_BOOT_SERVICES {
    EFI_TABLE_HEADER Hdr;
    void *RaiseTPL;
    void *RestoreTPL;
    EFI_STATUS (EFIAPI *AllocatePages)(u32 Type, u32 MemoryType, UINTN Pages, EFI_PHYSICAL_ADDRESS *Memory);
    EFI_STATUS (EFIAPI *FreePages)(EFI_PHYSICAL_ADDRESS Memory, UINTN Pages);
    EFI_STATUS (EFIAPI *GetMemoryMap)(UINTN *MemoryMapSize, void *MemoryMap, UINTN *MapKey, UINTN *DescriptorSize, u32 *DescriptorVersion);
    EFI_STATUS (EFIAPI *AllocatePool)(u32 PoolType, UINTN Size, void **Buffer);
    EFI_STATUS (EFIAPI *FreePool)(void *Buffer);
    void *CreateEvent;
    void *SetTimer;
    void *WaitForEvent;
    void *SignalEvent;
    void *CloseEvent;
    void *CheckEvent;
    void *InstallProtocolInterface;
    void *ReinstallProtocolInterface;
    void *UninstallProtocolInterface;
    EFI_STATUS (EFIAPI *HandleProtocol)(EFI_HANDLE Handle, EFI_GUID *Protocol, void **Interface);
    void *Reserved;
    void *RegisterProtocolNotify;
    void *LocateHandle;
    void *LocateDevicePath;
    void *InstallConfigurationTable;
    void *LoadImage;
    void *StartImage;
    void *Exit;
    void *UnloadImage;
    EFI_STATUS (EFIAPI *ExitBootServices)(EFI_HANDLE ImageHandle, UINTN MapKey);
    void *GetNextMonotonicCount;
    void *Stall;
    EFI_STATUS (EFIAPI *SetWatchdogTimer)(UINTN Timeout, u64 WatchdogCode, UINTN DataSize, CHAR16 *WatchdogData);
    void *ConnectController;
    void *DisconnectController;
    void *OpenProtocol;
    void *CloseProtocol;
    void *OpenProtocolInformation;
    void *ProtocolsPerHandle;
    void *LocateHandleBuffer;
    EFI_STATUS (EFIAPI *LocateProtocol)(EFI_GUID *Protocol, void *Registration, void **Interface);
} EFI_BOOT_SERVICES;

typedef struct {
    EFI_TABLE_HEADER Hdr;
    CHAR16 *FirmwareVendor;
    u32 FirmwareRevision;
    EFI_HANDLE ConsoleInHandle;
    void *ConIn;
    EFI_HANDLE ConsoleOutHandle;
    void *ConOut;
    EFI_HANDLE StandardErrorHandle;
    void *StdErr;
    void *RuntimeServices;
    EFI_BOOT_SERVICES *BootServices;
    UINTN NumberOfTableEntries;
    void *ConfigurationTable;
} EFI_SYSTEM_TABLE;

typedef struct {
    u32 RedMask;
    u32 GreenMask;
    u32 BlueMask;
    u32 ReservedMask;
} EFI_PIXEL_BITMASK;

typedef struct {
    u32 Version;
    u32 HorizontalResolution;
    u32 VerticalResolution;
    u32 PixelFormat;
    EFI_PIXEL_BITMASK PixelInformation;
    u32 PixelsPerScanLine;
} EFI_GRAPHICS_OUTPUT_MODE_INFORMATION;

typedef struct {
    u32 MaxMode;
    u32 Mode;
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *Info;
    UINTN SizeOfInfo;
    EFI_PHYSICAL_ADDRESS FrameBufferBase;
    UINTN FrameBufferSize;
} EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE;

typedef struct _EFI_GRAPHICS_OUTPUT_PROTOCOL {
    EFI_STATUS (EFIAPI *QueryMode)(struct _EFI_GRAPHICS_OUTPUT_PROTOCOL *This, u32 ModeNumber, UINTN *SizeOfInfo, EFI_GRAPHICS_OUTPUT_MODE_INFORMATION **Info);
    EFI_STATUS (EFIAPI *SetMode)(struct _EFI_GRAPHICS_OUTPUT_PROTOCOL *This, u32 ModeNumber);
    void *Blt;
    EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE *Mode;
} EFI_GRAPHICS_OUTPUT_PROTOCOL;

/* kernel and font blobs linked into this file (handoff.S) */
extern const u8 ros_kernel_blob_start[];
extern const u8 ros_kernel_blob_end[];
extern const u8 ros_font_blob[];

/* provided by handoff.S */
void ros_handoff(u64 entry, void *gdtr);

/* ---------- tiny runtime ---------- */
void *memset(void *d, int c, unsigned long long n) {
    u8 *p = (u8 *)d;
    while (n--) *p++ = (u8)c;
    return d;
}
void *memcpy(void *d, const void *s, unsigned long long n) {
    u8 *a = (u8 *)d;
    const u8 *b = (const u8 *)s;
    while (n--) *a++ = *b++;
    return d;
}

static void outb_(u16 port, u8 v) { __asm__ volatile("outb %0, %1" : : "a"(v), "Nd"(port)); }
static u8 inb_(u16 port) { u8 v; __asm__ volatile("inb %1, %0" : "=a"(v) : "Nd"(port)); return v; }

static void ser_init(void) {
    outb_(0x3F9, 0x00);
    outb_(0x3FB, 0x80);
    outb_(0x3F8, 0x01);
    outb_(0x3F9, 0x00);
    outb_(0x3FB, 0x03);
    outb_(0x3FA, 0xC7);
    outb_(0x3FC, 0x0B);
}
static void ser_putc(char c) {
    int i;
    for (i = 0; i < 200000; i++) if (inb_(0x3FD) & 0x20) break;
    outb_(0x3F8, (u8)c);
}
static void ser_puts(const char *s) {
    while (s && *s) {
        if (*s == '\n') ser_putc('\r');
        ser_putc(*s++);
    }
}
static void ser_hex(u64 v) {
    static const char hx[] = "0123456789abcdef";
    char b[19];
    int i;
    b[0] = '0'; b[1] = 'x';
    for (i = 0; i < 16; i++) b[2 + i] = hx[(v >> (60 - i * 4)) & 15];
    b[18] = 0;
    ser_puts(b);
}

/* ---------- GOP mode selection ---------- */
static int abs_i(int v) { return v < 0 ? -v : v; }

static int pick_mode(EFI_GRAPHICS_OUTPUT_PROTOCOL *gop, u32 *out_mode, u32 *out_w, u32 *out_h, u32 *out_fmt) {
    u32 max = gop->Mode ? gop->Mode->MaxMode : 0;
    u32 m;
    int best = -1, best_score = -1;
    u32 bw = 0, bh = 0, bf = 0;
    for (m = 0; m < max; m++) {
        UINTN sz = 0;
        EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *info = NULL;
        EFI_STATUS r = gop->QueryMode(gop, m, &sz, &info);
        u32 w, h, fmt;
        int score;
        if ((r != 0 || !info) && m == 0 && gop->Mode && gop->Mode->Info) info = gop->Mode->Info;
        if (!info) continue;
        w = info->HorizontalResolution;
        h = info->VerticalResolution;
        fmt = info->PixelFormat;
        if (fmt > 1) continue;              /* 0 = RGB, 1 = BGR; skip bitmask/BLT-only */
        if (w < 640 || h < 480) continue;
        if (w == 1024 && h == 768) score = 400;
        else if (w == 800 && h == 600) score = 300;
        else if (w == 640 && h == 480) score = 200;
        else if (w >= 800 && h >= 600) {
            score = 150 - (abs_i((int)w - 1024) + abs_i((int)h - 768)) / 4;
            if (score < 20) score = 20;
        } else score = 0;
        if (fmt == 1) score += 50;          /* BGR is native for RealOS */
        if (score > best_score) {
            best_score = score;
            best = (int)m;
            bw = w; bh = h; bf = fmt;
        }
    }
    if (best < 0) return 0;
    *out_mode = (u32)best; *out_w = bw; *out_h = bh; *out_fmt = bf;
    return 1;
}

static EFI_STATUS leave_boot_services(EFI_HANDLE image, EFI_BOOT_SERVICES *bs) {
    UINTN key = 0, desc_size = 0, cap = 128 * 1024, map_size = 0;
    u32 desc_ver = 0;
    void *map = NULL;
    int tries;
    for (tries = 0; tries < 16; tries++) {
        EFI_STATUS r;
        if (!map) {
            if (bs->AllocatePool(2, cap, &map) != 0 || !map) return 1;
        }
        map_size = cap;
        r = bs->GetMemoryMap(&map_size, map, &key, &desc_size, &desc_ver);
        if (r != 0) {
            bs->FreePool(map);
            map = NULL;
            cap = map_size + 4096;
            continue;
        }
        r = bs->ExitBootServices(image, key);
        if (r == 0) return 0;
        bs->FreePool(map);
        map = NULL;
    }
    return 1;
}

static void build_pagetables(void) {
    volatile u64 *pml4 = (volatile u64 *)0x200000;
    volatile u64 *pdpt = (volatile u64 *)0x201000;
    volatile u64 *pds = (volatile u64 *)0x202000;   /* 4 PDs = 16 KB */
    int i;
    for (i = 0; i < 512; i++) { pml4[i] = 0; pdpt[i] = 0; }
    for (i = 0; i < 2048; i++) pds[i] = ((u64)i << 21) | 0x83ULL;   /* 2 MB pages, 1:1 for 4 GB */
    pml4[0] = 0x201000ULL | 3;
    for (i = 0; i < 4; i++) pdpt[i] = (0x202000ULL + (u64)i * 0x1000ULL) | 3;
}

typedef struct __attribute__((packed)) {
    u16 limit;
    u64 base;
} GDTR;

static void build_gdt(void) {
    volatile u64 *g = (volatile u64 *)0x6800;
    volatile GDTR *p = (volatile GDTR *)0x6700;
    g[0] = 0;
    g[1] = 0x00CF9A000000FFFFULL;   /* 0x08: 32-bit flat code */
    g[2] = 0x00CF92000000FFFFULL;   /* 0x10: flat data */
    p->limit = 23;
    p->base = 0x6800;
}

EFI_STATUS EFIAPI efi_main(EFI_HANDLE image, EFI_SYSTEM_TABLE *st) {
    EFI_BOOT_SERVICES *bs;
    EFI_GUID gop_guid = { 0x9042a9de, 0x23dc, 0x4a38, { 0x96, 0xfb, 0x7a, 0xde, 0xd0, 0x80, 0x51, 0x6a } };
    EFI_GRAPHICS_OUTPUT_PROTOCOL *gop = NULL;
    EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE *gm;
    EFI_STATUS r;
    u32 mode = 0, w = 0, h = 0, fmt = 0;
    u32 fb_w, fb_h, pitch;
    u64 fb_base, ksize;
    u32 flags;
    volatile u32 *bi;
    u64 sp;

    ser_init();
    ser_puts("ROS-UEFI: boot loader start\n");
    if (!st || !st->BootServices) return 1;
    bs = st->BootServices;
    bs->SetWatchdogTimer(0, 0, 0, 0);

    r = bs->LocateProtocol(&gop_guid, NULL, (void **)&gop);
    if (r != 0 || !gop || !gop->Mode) {
        ser_puts("ROS-UEFI: no Graphics Output Protocol\n");
        return 1;
    }
    if (!pick_mode(gop, &mode, &w, &h, &fmt)) {
        ser_puts("ROS-UEFI: no usable GOP mode\n");
        return 1;
    }
    r = gop->SetMode(gop, mode);
    if (r != 0) {
        ser_puts("ROS-UEFI: SetMode failed\n");
        return 1;
    }
    gm = gop->Mode;
    if (!gm || !gm->Info) {
        ser_puts("ROS-UEFI: no mode info\n");
        return 1;
    }
    fb_base = gm->FrameBufferBase;
    fb_w = gm->Info->HorizontalResolution;
    fb_h = gm->Info->VerticalResolution;
    fmt = gm->Info->PixelFormat;
    pitch = gm->Info->PixelsPerScanLine * 4;
    ser_puts("ROS-UEFI: mode ");
    ser_hex(mode);
    ser_puts(" ");
    ser_hex(fb_w);
    ser_puts("x");
    ser_hex(fb_h);
    ser_puts(" fmt ");
    ser_hex(fmt);
    ser_puts(" pitch ");
    ser_hex(pitch);
    ser_puts(" fb ");
    ser_hex(fb_base);
    ser_puts("\n");
    if (fmt > 1 || fb_w < 640 || fb_h < 480) {
        ser_puts("ROS-UEFI: unsupported framebuffer format\n");
        return 1;
    }
    if (fb_base == 0 || (fb_base >> 32) != 0) {
        ser_puts("ROS-UEFI: framebuffer is above 4 GB, 32-bit kernel cannot use it\n");
        return 1;
    }

    r = leave_boot_services(image, bs);
    if (r != 0) {
        ser_puts("ROS-UEFI: ExitBootServices failed\n");
        return 1;
    }
    __asm__ volatile("cli" : : : "memory");

    /* kernel + font to low memory */
    ksize = (u64)(ros_kernel_blob_end - ros_kernel_blob_start);
    memcpy((void *)0x10000, ros_kernel_blob_start, ksize);
    memcpy((void *)0x1F0000, ros_font_blob, 4096);

    flags = 1;                       /* BI_FLAG_UEFI: live USB boot */
    if (fmt == 0) flags |= 2;        /* BI_FLAG_RGB: swap red and blue */
    bi = (volatile u32 *)0x5000;
    bi[0] = 0x4f4f4252;              /* "RBOO" */
    bi[1] = 0;                       /* boot drive < 0x80: live mode */
    bi[2] = (u32)fb_base;
    bi[3] = fb_w;
    bi[4] = fb_h;
    bi[5] = pitch;
    bi[6] = 32;
    bi[7] = 0x1F0000;                /* font */
    bi[8] = flags;
    bi[9] = 0;                       /* part_lba: 0 (booted from media) */

    build_gdt();
    build_pagetables();

    __asm__ volatile("mov %%rsp, %0" : "=r"(sp));
    if ((u64)(void *)&efi_main < 0x100000000ULL && sp < 0x100000000ULL) {
        __asm__ volatile("mov %0, %%cr3" : : "r"(0x200000ULL) : "memory");
    }
    ser_puts("ROS-UEFI: handoff to 0x10000\n");
    ros_handoff(0x10000, (void *)0x6700);
    for (;;) { __asm__ volatile("cli; hlt"); }
    return 0;
}
