// RealOS ISO9660 image builder with El Torito boot entries:
//  - BIOS: GRUB (i386-pc) no-emulation boot image, loads /REALOS.MB (Multiboot)
//  - UEFI: 1.44 MB FAT12 image with /EFI/BOOT/BOOTX64.EFI
// The ISO tree also has /EFI/BOOT/BOOTX64.EFI, /REALOS.MB, /BOOT/GRUB/GRUB.CFG
// and /BOOT/GRUB/I386-PC/*.mod and *.lst so Rufus can install GRUB in ISO mode.
// The first 440 bytes of the image also hold GRUB boot.img with an ISOHybrid
// MBR, so a raw (DD) write to a USB stick boots legacy BIOS too.
import fs from 'fs';

function both16(buf, off, v) { buf.writeUInt16LE(v, off); buf.writeUInt16BE(v, off + 2); }
function both32(buf, off, v) { buf.writeUInt32LE(v, off); buf.writeUInt32BE(v, off + 4); }

function dirRec(name, lba, size, flags) {
  const n = Buffer.isBuffer(name) ? name : Buffer.from(name, 'ascii');
  const len = 33 + n.length + (n.length % 2 === 0 ? 1 : 0);
  const b = Buffer.alloc(len);
  b[0] = len; b[1] = 0;
  both32(b, 2, lba); both32(b, 10, size);
  b[18] = 126; b[19] = 12; b[20] = 19; b[21] = 12; b[22] = 0; b[23] = 0; b[24] = 0;
  b[25] = flags; b[26] = 0; b[27] = 0;
  both16(b, 28, 1);
  b[32] = n.length;
  n.copy(b, 33);
  return b;
}

function recLen(n) { return 33 + n + (n % 2 === 0 ? 1 : 0); }
function isoIdent(name) { return name.toUpperCase() + ';1'; }

/* ---------------- FAT12 EFI boot image (contains /EFI/BOOT/BOOTX64.EFI) ---------------- */
function makeEfiImg(loader) {
  const SS = 512, SPC = 1, RES = 1, NFATS = 2, FATSECS = 9, ROOTENTS = 224, ROOTSECS = 14;
  const totalSec = 2880;
  const dataStart = RES + NFATS * FATSECS + ROOTSECS;
  const maxClusters = totalSec - dataStart;
  const img = Buffer.alloc(totalSec * SS);
  img[0] = 0xEB; img[1] = 0x3C; img[2] = 0x90;
  img.write('ROSREALO', 3, 'ascii');
  img.writeUInt16LE(SS, 11);
  img[13] = SPC;
  img.writeUInt16LE(RES, 14);
  img[16] = NFATS;
  img.writeUInt16LE(ROOTENTS, 17);
  img.writeUInt16LE(totalSec, 19);
  img[21] = 0xF0;
  img.writeUInt16LE(FATSECS, 22);
  img.writeUInt16LE(63, 24);
  img.writeUInt16LE(2, 26);
  img[36] = 0x80; img[37] = 0;
  img[38] = 0x29;
  img.writeUInt32LE(0x12345678, 39);
  img.write('REALOSEFI  ', 43, 11, 'ascii');
  img.write('FAT12   ', 54, 8, 'ascii');
  img[510] = 0x55; img[511] = 0xAA;

  const fileClusters = Math.max(1, Math.ceil(loader.length / SS));
  const firstFile = 2;
  const efiDir = firstFile + fileClusters;
  const bootDir = efiDir + 1;
  if (bootDir - 2 > maxClusters) throw new Error('EFI loader too large for the 1.44MB EFI boot image');

  const fat = Buffer.alloc(FATSECS * SS);
  const setFat = (i, v) => {
    const off = i + (i >> 1);
    if (i & 1) { fat[off] = (fat[off] & 0x0F) | ((v << 4) & 0xF0); fat[off + 1] = (v >> 4) & 0xFF; }
    else { fat[off] = v & 0xFF; fat[off + 1] = (fat[off + 1] & 0xF0) | ((v >> 8) & 0x0F); }
  };
  setFat(0, 0xFF0); setFat(1, 0xFFF);
  for (let i = 0; i < fileClusters; i++) setFat(firstFile + i, i === fileClusters - 1 ? 0xFFF : firstFile + i + 1);
  setFat(efiDir, 0xFFF); setFat(bootDir, 0xFFF);
  for (let f = 0; f < NFATS; f++) fat.copy(img, (RES + f * FATSECS) * SS);

  const dirEntry = (name, attr, cluster, size) => {
    const e = Buffer.alloc(32);
    e.write(name.padEnd(11, ' ').slice(0, 11), 0, 11, 'ascii');
    e[11] = attr;
    e.writeUInt16LE(cluster, 26);
    e.writeUInt32LE(size, 28);
    return e;
  };
  let p = (RES + NFATS * FATSECS) * SS;
  dirEntry('REALOSEFI', 0x08, 0, 0).copy(img, p); p += 32;
  dirEntry('EFI', 0x10, efiDir, 0).copy(img, p); p += 32;
  const clusOff = (c) => (dataStart + (c - 2) * SPC) * SS;
  let q = clusOff(efiDir);
  dirEntry('.', 0x10, efiDir, 0).copy(img, q); q += 32;
  dirEntry('..', 0x10, 0, 0).copy(img, q); q += 32;
  dirEntry('BOOT', 0x10, bootDir, 0).copy(img, q); q += 32;
  q = clusOff(bootDir);
  dirEntry('.', 0x10, bootDir, 0).copy(img, q); q += 32;
  dirEntry('..', 0x10, efiDir, 0).copy(img, q); q += 32;
  dirEntry('BOOTX64 EFI', 0x20, firstFile, loader.length).copy(img, q); q += 32;
  loader.copy(img, clusOff(firstFile));
  return img;
}

export function makeIso(opts) {
  const { floppy, efiLoader, mbLoader, grubCfg, grubMods, eltorito, isoPath } = opts;
  const PVD = 16, BRVD = 17, TERM = 18, LPT = 19, MPT = 20, CAT = 21;
  const readme = Buffer.from(
    'ROS (RealOS) 1.0.0\r\n' +
    '==================\r\n\r\n' +
    'This disc starts ROS (RealOS) in live mode and can install ROS to a hard disk.\r\n' +
    '1. Start the computer from this CD or USB stick.\r\n' +
    '2. Pick "ROS (RealOS) v1.0.0 LiveCD" or "ROS (RealOS) v1.0.0 Installer".\r\n' +
    '3. ROS installs its own boot loader to the hard disk. It does not use Linux.\r\n\r\n' +
    'BIOS computers boot with GRUB from REALOS.MB. UEFI computers boot with\r\n' +
    'EFI/BOOT/BOOTX64.EFI. BIOS and UEFI both work from CD and from a USB stick.\r\n' +
    'For a BIOS USB stick in Rufus, pick MBR and BIOS (or UEFI-CSM), then Write\r\n' +
    'in DD image mode.\r\n', 'ascii');
  const efiImg = makeEfiImg(efiLoader);

  // ISO9660 directory tree. Index 0 is the root directory.
  const dirDefs = [
    { id: '', parent: -1, subdirs: [['EFI', 1], ['BOOT', 3]], files: [
      { name: 'README.TXT', data: readme },
      { name: 'REALOS.IMG', data: floppy },
      { name: 'REALOS.MB', data: mbLoader },
    ] },
    { id: 'EFI', parent: 0, subdirs: [['BOOT', 2]], files: [] },
    { id: 'BOOT', parent: 1, subdirs: [], files: [{ name: 'BOOTX64.EFI', data: efiLoader }] },
    { id: 'BOOT', parent: 0, subdirs: [['GRUB', 4]], files: [] },
    { id: 'GRUB', parent: 3, subdirs: [['I386-PC', 5]], files: [{ name: 'GRUB.CFG', data: grubCfg }] },
    { id: 'I386-PC', parent: 4, subdirs: [], files: grubMods.map(m => ({ name: m.name, data: m.data })) },
  ];
  const dirSizeOf = (d) => {
    let len = 0;
    const add = (nl) => {
      const rl = recLen(nl);
      if ((len % 2048) + rl > 2048) len += 2048 - (len % 2048);
      len += rl;
    };
    add(1); add(1);
    for (const [name] of d.subdirs) add(Buffer.from(name, 'ascii').length);
    for (const f of d.files) add(Buffer.from(isoIdent(f.name), 'ascii').length);
    return Math.max(2048, Math.ceil(len / 2048) * 2048);
  };
  for (const d of dirDefs) {
    d.files.sort((a, b) => (isoIdent(a.name) < isoIdent(b.name) ? -1 : 1));
    d.size = dirSizeOf(d);
  }

  let next = 22;
  for (const d of dirDefs) { d.lba = next; next += d.size / 2048; }
  for (const d of dirDefs) {
    for (const f of d.files) {
      f.lba = next;
      f.size = f.data.length;
      next += Math.max(1, Math.ceil(Math.max(1, f.data.length) / 2048));
    }
  }
  const GRUBIMG = next;
  const grubSectors = Math.max(1, Math.ceil(eltorito.length / 2048));
  next += grubSectors;
  const EFIIMG = next;
  const efiImgSectors = Math.ceil(efiImg.length / 2048);
  next += efiImgSectors;
  const total = next;
  const iso = Buffer.alloc(total * 2048);

  // Directory contents
  for (const d of dirDefs) {
    const buf = Buffer.alloc(d.size);
    let p = 0;
    const put = (rec) => {
      if ((p % 2048) + rec.length > 2048) p += 2048 - (p % 2048);
      rec.copy(buf, p);
      p += rec.length;
    };
    put(dirRec(Buffer.from([0]), d.lba, d.size, 2));
    const par = d.parent < 0 ? d : dirDefs[d.parent];
    put(dirRec(Buffer.from([1]), par.lba, par.size, 2));
    for (const [name, ci] of d.subdirs) {
      const c = dirDefs[ci];
      put(dirRec(Buffer.from(name, 'ascii'), c.lba, c.size, 2));
    }
    for (const f of d.files) put(dirRec(Buffer.from(isoIdent(f.name), 'ascii'), f.lba, f.size, 0));
    if (p > d.size) throw new Error('directory does not fit: ' + d.id);
    buf.copy(iso, d.lba * 2048);
  }
  // File data
  for (const d of dirDefs) for (const f of d.files) if (f.data.length) f.data.copy(iso, f.lba * 2048);

  // El Torito BIOS boot image (GRUB): pad to 2048 bytes and patch the boot info table.
  const grubLen = grubSectors * 2048;
  const elt = Buffer.alloc(grubLen);
  eltorito.copy(elt, 0);
  elt.writeUInt32LE(PVD, 8);
  elt.writeUInt32LE(GRUBIMG, 12);
  elt.writeUInt32LE(grubLen, 16);
  let csum = 0;
  for (let i = 64; i + 4 <= grubLen; i += 4) csum = (csum + elt.readUInt32LE(i)) >>> 0;
  elt.writeUInt32LE(csum, 20);
  elt.fill(0, 24, 64);
  // El Torito image = cdboot.img (2048 bytes) + core.img. For the hybrid disk
  // boot path, point the diskboot blocklist of core.img at its sectors here.
  const coreDiskLba = GRUBIMG * 4 + 4;      // 512-byte disk sectors from ISO start
  if (opts.grubBootImg) {
    elt.writeUInt32LE(coreDiskLba + 1, 2048 + 0x1f4);
    elt.writeUInt32LE(0, 2048 + 0x1f8);
  }
  elt.copy(iso, GRUBIMG * 2048);
  efiImg.copy(iso, EFIIMG * 2048);

  // Path tables: root, EFI, BOOT, EFI/BOOT, BOOT/GRUB, BOOT/GRUB/I386-PC
  const ptDirs = [[0, 1], [1, 1], [3, 1], [2, 2], [4, 4], [5, 5]];
  let ptSize = 0;
  for (const [di] of ptDirs) {
    const nl = di === 0 ? 1 : dirDefs[di].id.length;
    ptSize += 8 + nl + (nl & 1);
  }
  const lpt = Buffer.alloc(ptSize);
  const mpt = Buffer.alloc(ptSize);
  let pp = 0;
  for (const [di, parent] of ptDirs) {
    const d = dirDefs[di];
    const nameBuf = di === 0 ? Buffer.from([0]) : Buffer.from(d.id, 'ascii');
    const nl = nameBuf.length;
    lpt[pp] = nl; lpt[pp + 1] = 0;
    lpt.writeUInt32LE(d.lba, pp + 2);
    lpt.writeUInt16LE(parent, pp + 6);
    mpt[pp] = nl; mpt[pp + 1] = 0;
    mpt.writeUInt32BE(d.lba, pp + 2);
    mpt.writeUInt16BE(parent, pp + 6);
    nameBuf.copy(lpt, pp + 8);
    nameBuf.copy(mpt, pp + 8);
    pp += 8 + nl + (nl & 1);
  }
  if (ptSize > 2048) throw new Error('path table too large');
  lpt.copy(iso, LPT * 2048);
  mpt.copy(iso, MPT * 2048);

  // Boot catalog at CAT
  const cat = iso.subarray(CAT * 2048, CAT * 2048 + 2048);
  cat[0] = 1; cat[1] = 0;
  cat.fill(0x20, 4, 28); cat.write('REALOS', 4);
  cat[30] = 0x55; cat[31] = 0xAA;
  let sum = 0;
  for (let i = 0; i < 32; i += 2) sum += cat.readUInt16LE(i);
  cat.writeUInt16LE((0x10000 - (sum & 0xFFFF)) & 0xFFFF, 28);
  // Initial/default entry: GRUB BIOS boot image, no emulation
  cat[32] = 0x88; cat[33] = 0x00;
  cat.writeUInt16LE(0, 34);
  cat[36] = 0x00; cat[37] = 0x00;
  cat.writeUInt16LE(4, 38);                 /* GRUB cdboot: 4 x 512 = 2048 bytes; cdboot loads core.img */
  cat.writeUInt32LE(GRUBIMG, 40);
  // Final section header for UEFI (platform 0xEF) + no-emulation entry
  cat[64] = 0x91; cat[65] = 0xEF;
  cat.writeUInt16LE(1, 66);
  cat.write('REALOS UEFI', 68);
  cat[96] = 0x88; cat[97] = 0x00;
  cat.writeUInt16LE(0, 98);
  cat[100] = 0x00; cat[101] = 0x00;
  cat.writeUInt16LE(efiImg.length / 512, 102);
  cat.writeUInt32LE(EFIIMG, 104);

  // Primary volume descriptor
  const pvd = iso.subarray(PVD * 2048, PVD * 2048 + 2048);
  pvd[0] = 1; pvd.write('CD001', 1); pvd[6] = 1;
  pvd.fill(0x20, 8, 40); pvd.write('ROS_REALOS', 8);
  pvd.fill(0x20, 40, 72); pvd.write('REALOS', 40);
  both32(pvd, 80, total);
  both16(pvd, 120, 1); both16(pvd, 124, 1); both16(pvd, 128, 2048);
  both32(pvd, 132, ptSize);
  pvd.writeUInt32LE(LPT, 140);
  pvd.writeUInt32BE(MPT, 148);
  dirRec(Buffer.from([0]), dirDefs[0].lba, dirDefs[0].size, 2).copy(pvd, 156);
  pvd.fill(0x20, 190, 318);
  pvd.fill(0x20, 318, 446);
  pvd.fill(0x20, 446, 574); pvd.write('REALOS', 446);
  pvd.fill(0x20, 574, 702); pvd.write('ROS REALOS ISO BUILDER', 574);
  pvd.fill(0x20, 702, 813);
  pvd.write('2026121912000000', 813, 'ascii'); pvd[829] = 0;
  pvd.write('2026121912000000', 830, 'ascii'); pvd[846] = 0;
  pvd.fill(0x20, 847, 864); pvd.fill(0x20, 864, 881);
  pvd[881] = 1;

  // Boot record volume descriptor
  const br = iso.subarray(BRVD * 2048, BRVD * 2048 + 2048);
  br[0] = 0; br.write('CD001', 1); br[6] = 1;
  br.write('EL TORITO SPECIFICATION', 7);
  br.writeUInt32LE(CAT, 71);

  // Terminator
  const term = iso.subarray(TERM * 2048, TERM * 2048 + 2048);
  term[0] = 255; term.write('CD001', 1); term[6] = 1;

  // ISOHybrid MBR: GRUB boot.img at sector 0 loads core.img (the part after
  // cdboot.img in the El Torito image) from the ISO when the image is written
  // raw (DD mode) to a USB stick or disk. The core has an embedded config
  // that searches for /REALOS.MB, so the USB stick can be any BIOS drive.
  if (opts.grubBootImg) {
    const mbr = Buffer.alloc(512);
    opts.grubBootImg.copy(mbr, 0, 0, 440);
    mbr.writeUInt32LE(coreDiskLba, 0x5c);   // GRUB boot.img kernel_sector
    mbr.writeUInt32LE(0, 0x60);
    mbr[446] = 0x80;                          // bootable
    mbr[447] = 0x00; mbr[448] = 0x02; mbr[449] = 0x00;   // CHS first
    mbr[450] = 0x17;                          // hidden HPFS/NTFS (ISO image)
    mbr[451] = 0xFE; mbr[452] = 0xFF; mbr[453] = 0xFF;   // CHS last
    mbr.writeUInt32LE(0, 454);                // start LBA
    mbr.writeUInt32LE(total * 4, 458);        // size in 512-byte sectors
    mbr[510] = 0x55; mbr[511] = 0xAA;
    mbr.copy(iso, 0);
  }

  fs.writeFileSync(isoPath, iso);
  return total;
}
