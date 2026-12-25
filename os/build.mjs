// Build RealOS: boot loader, kernel, default filesystem, floppy boot image and ISO.
import fs from 'fs';
import path from 'path';
import { execFileSync } from 'child_process';

const ROOT = process.cwd();
const OS = path.join(ROOT, 'os');
const KDIR = path.join(OS, 'kernel');
const B = path.join(ROOT, 'build', 'os');
fs.mkdirSync(B, { recursive: true });

const STAGE2_SECTORS = 16;
const KERNEL_LBA = 32;
const FS_LBA = 1536;
const FLOPPY_SIZE = 1440 * 1024;

function run(cmd, args, opts = {}) {
  try {
    execFileSync(cmd, args, { stdio: 'pipe', cwd: ROOT, ...opts });
  } catch (e) {
    if (e.stdout) process.stdout.write(e.stdout);
    if (e.stderr) process.stderr.write(e.stderr);
    throw new Error('Command failed: ' + cmd + ' ' + args.join(' '));
  }
}
function clang(args) { run('clang', args); }
const ZIG_CANDIDATES = [process.env.ZIG, 'C:/Users/laffar/AppData/Local/Temp/zigfix/zig-windows-x86_64-0.13.0/zig.exe', '/tmp/zigfix/zig-windows-x86_64-0.13.0/zig.exe', 'zig'].filter(Boolean);
const ZIG = ZIG_CANDIDATES.find(p => { try { execFileSync(p, ['version'], {stdio: 'pipe'}); return true; } catch (e) { return false; } });
function link(args) {
  if (ZIG) { run(ZIG, ['ld.lld', ...args]); return; }
  run('ld.lld', ['--image-base=0', ...args]);
}
function objcopy(args) { run('llvm-objcopy', args); }

function packFs(rootDir) {
  const nodes = [];
  function add(name, parent, isdir, data) {
    const idx = nodes.length;
    nodes.push({ name, parent, isdir, data: data || Buffer.alloc(0), off: 0 });
    return idx;
  }
  add('/', 0, true);
  function walk(dir, idx) {
    let ents = [];
    try { ents = fs.readdirSync(dir, { withFileTypes: true }); } catch (e) { return; }
    ents.sort((a, b) => a.name.localeCompare(b.name));
    for (const e of ents) {
      const full = path.join(dir, e.name);
      if (e.isDirectory()) {
        if (e.name.startsWith('.')) continue;
        const ci = add(e.name, idx, true);
        walk(full, ci);
      } else {
        add(e.name, idx, false, fs.readFileSync(full));
      }
    }
  }
  walk(rootDir, 0);
  let dataLen = 0;
  for (const n of nodes) if (!n.isdir) { n.off = dataLen; dataLen += n.data.length; dataLen = (dataLen + 3) & ~3; }
  const header = 16, rec = 36;
  const total = header + nodes.length * rec + dataLen;
  const buf = Buffer.alloc(total);
  buf.writeUInt32LE(0x53465352, 0); // RSFS
  buf.writeUInt32LE(nodes.length, 4);
  buf.writeUInt32LE(dataLen, 8);
  buf.writeUInt32LE(total, 12);
  let p = 16;
  for (const n of nodes) {
    buf.writeUInt8(1, p);
    buf.writeUInt8(n.isdir ? 1 : 0, p + 1);
    buf.writeUInt16LE(n.parent < 0 ? 0 : n.parent, p + 2);
    buf.write(n.name.slice(0, 23), p + 4, 23, 'ascii');
    buf.writeUInt32LE(n.isdir ? 0 : n.data.length, p + 28);
    buf.writeUInt32LE(n.isdir ? 0 : n.off, p + 32);
    p += rec;
  }
  for (const n of nodes) if (!n.isdir) n.data.copy(buf, header + nodes.length * rec + n.off);
  return buf;
}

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

/* ---------------- ISO9660 + El Torito (BIOS floppy emulation + UEFI no-emulation) ---------------- */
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
function makeIso(floppy, efiLoader, isoPath) {
  const PVD = 16, BRVD = 17, TERM = 18, LPT = 19, MPT = 20, CAT = 21, ROOTDIR = 22, EFIDIR = 23, BOOTDIR = 24, README = 25, IMG = 26;
  const efiImg = makeEfiImg(efiLoader);
  const imgSectors = Math.ceil(floppy.length / 2048);
  const EFIIMG = IMG + imgSectors;
  const efiImgSectors = Math.ceil(efiImg.length / 2048);
  const BOOTEFI = EFIIMG + efiImgSectors;
  const bootefiSectors = Math.ceil(efiLoader.length / 2048);
  const total = BOOTEFI + bootefiSectors;
  const iso = Buffer.alloc(total * 2048);
  const readme = Buffer.from(
    'ROS (RealOS) 1.0.0\r\n' +
    '==================\r\n\r\n' +
    'This disc starts ROS (RealOS) in live mode and can install ROS to a hard disk.\r\n' +
    '1. Start the computer from this CD.\r\n' +
    '2. Pick "ROS (RealOS) v1.0.0 LiveCD" or "ROS (RealOS) v1.0.0 Installer".\r\n' +
    '3. ROS installs its own boot loader to the hard disk. It does not use Linux.\r\n\r\n' +
    'The disc starts on BIOS computers (REALOS.IMG) and on UEFI computers (EFI/BOOT/BOOTX64.EFI).\r\n', 'ascii');

  // Root directory
  const root = Buffer.alloc(2048);
  let rp = 0;
  for (const rec of [
    dirRec(Buffer.from([0]), ROOTDIR, 2048, 2),
    dirRec(Buffer.from([1]), ROOTDIR, 2048, 2),
    dirRec('EFI', EFIDIR, 2048, 2),
    dirRec('README.TXT;1', README, readme.length, 0),
    dirRec('REALOS.IMG;1', IMG, floppy.length, 0),
  ]) { rec.copy(root, rp); rp += rec.length; }
  root.copy(iso, ROOTDIR * 2048);
  // EFI directory
  const efidir = Buffer.alloc(2048);
  let ep = 0;
  for (const rec of [
    dirRec(Buffer.from([0]), EFIDIR, 2048, 2),
    dirRec(Buffer.from([1]), ROOTDIR, 2048, 2),
    dirRec('BOOT', BOOTDIR, 2048, 2),
  ]) { rec.copy(efidir, ep); ep += rec.length; }
  efidir.copy(iso, EFIDIR * 2048);
  // EFI/BOOT directory
  const bootdir = Buffer.alloc(2048);
  let bp = 0;
  for (const rec of [
    dirRec(Buffer.from([0]), BOOTDIR, 2048, 2),
    dirRec(Buffer.from([1]), EFIDIR, 2048, 2),
    dirRec('BOOTX64.EFI;1', BOOTEFI, efiLoader.length, 0),
  ]) { rec.copy(bootdir, bp); bp += rec.length; }
  bootdir.copy(iso, BOOTDIR * 2048);
  readme.copy(iso, README * 2048);
  floppy.copy(iso, IMG * 2048);
  efiImg.copy(iso, EFIIMG * 2048);
  efiLoader.copy(iso, BOOTEFI * 2048);

  // Path tables (root, EFI, BOOT)
  const ptPaths = [[ROOTDIR, 1], [EFIDIR, 1], [BOOTDIR, 2]];
  const lpt = Buffer.alloc(ptPaths.length * 10);
  const mpt = Buffer.alloc(ptPaths.length * 10);
  let pp = 0;
  for (const [lba, parent] of ptPaths) {
    lpt[pp] = 1; lpt[pp + 1] = 0;
    lpt.writeUInt32LE(lba, pp + 2); lpt.writeUInt16LE(parent, pp + 6);
    mpt[pp] = 1; mpt[pp + 1] = 0;
    mpt.writeUInt32BE(lba, pp + 2); mpt.writeUInt16BE(parent, pp + 6);
    pp += 10;
  }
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
  // Initial/default entry: 1.44MB floppy emulation (BIOS)
  cat[32] = 0x88; cat[33] = 0x02;
  cat.writeUInt16LE(0, 34);        // load segment (0 = default)
  cat[36] = 0x00; cat[37] = 0x00;
  cat.writeUInt16LE(1, 38);        // sector count
  cat.writeUInt32LE(IMG, 40);      // load RBA
  // Final section header for UEFI (platform 0xEF) + no-emulation entry
  cat[64] = 0x91; cat[65] = 0xEF;
  cat.writeUInt16LE(1, 66);        // one section entry
  cat.write('REALOS UEFI', 68);
  cat[96] = 0x88; cat[97] = 0x00;  // bootable, no emulation
  cat.writeUInt16LE(0, 98);        // load segment
  cat[100] = 0x00; cat[101] = 0x00;
  cat.writeUInt16LE(efiImg.length / 512, 102); // 512-byte virtual sectors in the image
  cat.writeUInt32LE(EFIIMG, 104);  // load RBA

  // Primary volume descriptor
  const pvd = iso.subarray(PVD * 2048, PVD * 2048 + 2048);
  pvd[0] = 1; pvd.write('CD001', 1); pvd[6] = 1;
  pvd.fill(0x20, 8, 40); pvd.write('ROS_REALOS', 8);
  pvd.fill(0x20, 40, 72); pvd.write('REALOS', 40);
  both32(pvd, 80, total);
  both16(pvd, 120, 1); both16(pvd, 124, 1); both16(pvd, 128, 2048);
  both32(pvd, 132, lpt.length);
  pvd.writeUInt32LE(LPT, 140);
  pvd.writeUInt32BE(MPT, 148);
  dirRec(Buffer.from([0]), ROOTDIR, 2048, 2).copy(pvd, 156);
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

  fs.writeFileSync(isoPath, iso);
  return total;
}

/* ---------------- build steps ---------------- */
// ---- Build the ROS filesystem image: copy os/fs and add the current RealScript examples ----
const stage = path.join(B, 'fs');
fs.rmSync(stage, { recursive: true, force: true });
fs.cpSync(path.join(OS, 'fs'), stage, { recursive: true });
let rsver = '1.15.4';
try {
  const m = fs.readFileSync(path.join(ROOT, 'release', 'README.md'), 'utf8').match(/#\s*RealScript\s+([0-9]+\.[0-9]+\.[0-9]+)/);
  if (m) rsver = m[1];
} catch (e) {}
const exOut = path.join(stage, 'examples');
fs.mkdirSync(exOut, { recursive: true });
const exSrc = path.join(ROOT, 'release', 'examples');
if (fs.existsSync(exSrc)) {
  for (const f of fs.readdirSync(exSrc)) {
    const full = path.join(exSrc, f);
    let st; try { st = fs.statSync(full); } catch (e) { continue; }
    if (!st.isFile() || !f.endsWith('.rs') || st.size > 120000) continue;
    fs.copyFileSync(full, path.join(exOut, f));
  }
}
fs.writeFileSync(path.join(stage, 'system', 'version'), 'ROS (RealOS) 1.0.0\nRealScript ' + rsver + '\n');
fs.writeFileSync(path.join(stage, 'system', 'config.cfg'), 'user=user\nautostart=0\nrsver=' + rsver + '\nnet=dhcp\n');
// A small DOS example program: prints a message, waits for a key, exits.
{
  const msg = Buffer.from('Hello from DOS on ROS (RealOS)!\r\nThis is example.exe running with: dos start example.exe\r\nPress any key to exit.\r\n$', 'ascii');
  const code = Buffer.concat([Buffer.from([0xBA, 0x10, 0x00, 0xB4, 0x09, 0xCD, 0x21, 0xB4, 0x01, 0xCD, 0x21, 0xB8, 0x00, 0x4C, 0xCD, 0x21]), msg]);
  const hdr = Buffer.alloc(32);
  const total = 32 + code.length;
  const pages = Math.ceil(total / 512), last = total % 512;
  hdr.write('MZ', 0, 'ascii');
  hdr.writeUInt16LE(last, 2); hdr.writeUInt16LE(pages, 4); hdr.writeUInt16LE(0, 6); hdr.writeUInt16LE(2, 8);
  hdr.writeUInt16LE(0x10, 10); hdr.writeUInt16LE(0x1000, 12); hdr.writeUInt16LE(0, 14); hdr.writeUInt16LE(0xFFFE, 16);
  hdr.writeUInt16LE(0, 18); hdr.writeUInt16LE(0, 20); hdr.writeUInt16LE(0, 22); hdr.writeUInt16LE(0x1C, 24); hdr.writeUInt16LE(0, 26);
  const exe = Buffer.concat([hdr, code, Buffer.alloc(Math.max(0, pages * 512 - total))]);
  const dg = path.join(stage, 'home', 'user', 'dosgames');
  fs.mkdirSync(dg, { recursive: true });
  fs.writeFileSync(path.join(dg, 'example.exe'), exe);
}
const fsBlob = packFs(path.join(B, 'fs'));
fs.writeFileSync(path.join(B, 'default.fs'), fsBlob);
console.log('filesystem image:', fsBlob.length, 'bytes');

const bootSrc = fs.readFileSync(path.join(OS, 'boot.S'), 'utf8').replaceAll('@STAGE2_SECTORS@', String(STAGE2_SECTORS));
fs.writeFileSync(path.join(B, 'boot.s'), bootSrc);
clang(['-target', 'i386-none-elf', '-march=i686', '-c', path.join(B, 'boot.s'), '-o', path.join(B, 'boot.o')]);
link(['-m','elf_i386','-Ttext=0x7c00', '-o', path.join(B, 'boot.elf'), path.join(B, 'boot.o')]);
objcopy(['-O', 'binary', path.join(B, 'boot.elf'), path.join(B, 'bootsector.bin')]);
const bootsector = fs.readFileSync(path.join(B, 'bootsector.bin'));
if (bootsector.length !== 512) throw new Error('boot sector is ' + bootsector.length + ' bytes, expected 512');

const stage2Src = fs.readFileSync(path.join(OS, 'stage2.S'), 'utf8');
const cflags = ['-target', 'i386-none-elf', '-march=i686', '-ffreestanding', '-fno-pic', '-fno-pie', '-fno-stack-protector',
  '-fno-builtin', '-fno-asynchronous-unwind-tables', '-mno-sse', '-mno-mmx', '-mno-red-zone', '-O2', '-Wall', '-Wno-unused',
  '-Wno-unused-but-set-variable', '-Wno-pointer-sign'];

const csrc = fs.readdirSync(KDIR).filter(f => f.endsWith('.c')).sort();
const DOOM = path.join(OS, 'doom');
const doomCflags = ['-target', 'i386-none-elf', '-march=i686', '-ffreestanding', '-fno-pic', '-fno-pie', '-fno-stack-protector',
  '-fno-builtin', '-fno-asynchronous-unwind-tables', '-mno-sse', '-mno-mmx', '-mno-red-zone', '-fwrapv', '-fcommon', '-Os',
  '-DNORMALUNIX', '-DLINUX', '-I', path.join(DOOM, 'inc'), '-I', DOOM, '-I', KDIR,
  '-Wno-implicit-int', '-Wno-implicit-function-declaration', '-Wno-int-conversion', '-Wno-incompatible-function-pointer-types',
  '-Wno-return-type', '-Wno-error=implicit-int', '-w'];
const DOOM_ORDER = ['doom_launch.c', 'doom_plat.c', 'doomdef.c', 'doomstat.c', 'dstrings.c', 'i_system.c', 'i_video.c', 'i_sound.c', 'i_net.c',
  'tables.c', 'f_finale.c', 'f_wipe.c', 'd_main.c', 'd_net.c', 'd_items.c', 'g_game.c', 'm_menu.c', 'm_misc.c', 'm_argv.c',
  'm_bbox.c', 'm_fixed.c', 'm_swap.c', 'm_cheat.c', 'm_random.c', 'am_map.c', 'p_ceilng.c', 'p_doors.c', 'p_enemy.c',
  'p_floor.c', 'p_inter.c', 'p_lights.c', 'p_map.c', 'p_maputl.c', 'p_plats.c', 'p_pspr.c', 'p_setup.c', 'p_sight.c',
  'p_spec.c', 'p_switch.c', 'p_mobj.c', 'p_telept.c', 'p_tick.c', 'p_saveg.c', 'p_user.c', 'r_bsp.c', 'r_data.c',
  'r_draw.c', 'r_main.c', 'r_plane.c', 'r_segs.c', 'r_sky.c', 'r_things.c', 'w_wad.c', 'wi_stuff.c', 'v_video.c',
  'st_lib.c', 'st_stuff.c', 'hu_stuff.c', 'hu_lib.c', 's_sound.c', 'z_zone.c', 'info.c', 'sounds.c'];
const doomSrc = []; // ROS 1.0.0: Doom is not part of the kernel; use the DOS runner instead

let kernelSectors = 2048;
let kernelBuf = null;
for (let iter = 0; iter < 6; iter++) {
  const s2 = stage2Src.replaceAll('@KERNEL_SECTORS@', String(kernelSectors)).replaceAll('@KERNEL_LBA@', String(KERNEL_LBA));
  fs.writeFileSync(path.join(B, 'stage2.s'), s2);
  clang(['-target', 'i386-none-elf', '-march=i686', '-c', path.join(B, 'stage2.s'), '-o', path.join(B, 'stage2.o')]);
  link(['-m','elf_i386','-Ttext=0x7e00', '-o', path.join(B, 'stage2.elf'), path.join(B, 'stage2.o')]);
  objcopy(['-O', 'binary', path.join(B, 'stage2.elf'), path.join(B, 'stage2.bin')]);
  const stage2 = fs.readFileSync(path.join(B, 'stage2.bin'));
  if (stage2.length > STAGE2_SECTORS * 512) throw new Error('stage2 too large: ' + stage2.length);
  const bootBin = Buffer.alloc(512 + STAGE2_SECTORS * 512);
  bootsector.copy(bootBin, 0);
  stage2.copy(bootBin, 512);
  fs.writeFileSync(path.join(B, 'boot.bin'), bootBin);

  fs.writeFileSync(path.join(B, 'embed.S'),
    '.section .rodata\n.align 16\n.global _bootimg_start\n_bootimg_start:\n.incbin "build/os/boot.bin"\n' +
    '.global _bootimg_end\n_bootimg_end:\n.align 16\n.global _fsimg_start\n_fsimg_start:\n.incbin "build/os/default.fs"\n' +
    '.global _fsimg_end\n_fsimg_end:\n');

  const objs = [];
  // entry first
  clang(['-target', 'i386-none-elf', '-march=i686', '-c', path.join(KDIR, 'entry.S'), '-o', path.join(B, 'entry.o')]);
  objs.push(path.join(B, 'entry.o'));
  for (const f of csrc) {
    const o = path.join(B, f.replace('.c', '.o'));
    clang([...cflags, '-c', path.join(KDIR, f), '-o', o]);
    objs.push(o);
  }
  // Doom port (id Software linuxdoom-1.10) with the RealOS platform layer.
  for (const f of doomSrc) {
    const o = path.join(B, 'doom_' + f.replace('.c', '.o'));
    if (true) {
      clang([...doomCflags, '-c', path.join(DOOM, f), '-o', o]);
    }
    objs.push(o);
  }
  clang(['-target', 'i386-none-elf', '-march=i686', '-c', path.join(B, 'embed.S'), '-o', path.join(B, 'embed.o')]);
  objs.push(path.join(B, 'embed.o'));
  link(['-m','elf_i386','-T', path.join(KDIR, 'linker.ld'), '-Map=' + path.join(B, 'kernel.map'), '-o', path.join(B, 'kernel.elf'), ...objs]);
  objcopy(['-O', 'binary', path.join(B, 'kernel.elf'), path.join(B, 'kernel.bin')]);
  kernelBuf = fs.readFileSync(path.join(B, 'kernel.bin'));
  const needed = Math.ceil(kernelBuf.length / 512);
  console.log('kernel iteration', iter, 'size', kernelBuf.length, 'sectors', needed, '(stage2 assumed', kernelSectors + ')');
  if (needed === kernelSectors) break;
  kernelSectors = needed;
  if (iter === 5) throw new Error('kernel size did not settle');
}
if (kernelBuf.length > (FS_LBA - KERNEL_LBA) * 512) throw new Error('kernel too large');

const floppy = Buffer.alloc(FLOPPY_SIZE);
fs.readFileSync(path.join(B, 'boot.bin')).copy(floppy, 0);
kernelBuf.copy(floppy, KERNEL_LBA * 512);
fsBlob.copy(floppy, FS_LBA * 512);
fs.writeFileSync(path.join(B, 'RealOS.img'), floppy);

/* ---------------- UEFI boot loader for USB and ISO (BOOTX64.EFI) ---------------- */
// lld is one binary with several driver names; lld-link.exe is the COFF link driver.
function findLldLink() {
  if (process.env.LLD_LINK) return process.env.LLD_LINK;
  try {
    const out = execFileSync('where', ['ld.lld'], { stdio: 'pipe' }).toString();
    const first = out.split(/\r?\n/).map(s => s.trim()).find(Boolean);
    if (first) {
      const dst = path.join(B, 'lld-link.exe');
      try { fs.copyFileSync(first, dst); } catch (e) {}
      if (fs.existsSync(dst)) return dst;
    }
  } catch (e) {}
  return 'lld-link';
}
{
  fs.mkdirSync(path.join(ROOT, 'release'), { recursive: true });
  const UEFI = path.join(OS, 'uefi');
  const uefiCflags = ['-target', 'x86_64-unknown-windows', '-mno-red-zone', '-mno-sse', '-mno-mmx', '-ffreestanding',
    '-fno-builtin', '-fno-stack-protector', '-fno-asynchronous-unwind-tables', '-fno-unwind-tables', '-fno-ident',
    '-O2', '-Wall', '-Wno-unused'];
  clang([...uefiCflags, '-c', path.join(UEFI, 'loader.c'), '-o', path.join(B, 'loader.o')]);
  clang(['-target', 'x86_64-unknown-windows', '-c', path.join(UEFI, 'handoff.S'), '-o', path.join(B, 'handoff.o')]);
  const efi = path.join(B, 'BOOTX64.EFI');
  const lldLink = findLldLink();
  run(lldLink, ['-subsystem:efi_application', '-entry:efi_main', '-nodefaultlib', '-out:' + efi,
    path.join(B, 'loader.o'), path.join(B, 'handoff.o')]);
  fs.copyFileSync(efi, path.join(ROOT, 'release', 'BOOTX64.EFI'));
  console.log('UEFI loader: BOOTX64.EFI', fs.statSync(efi).size, 'bytes');
}

const isoPath = path.join(ROOT, 'build', 'os', 'RealOS.iso');
const efiLoaderBuf = fs.readFileSync(path.join(B, 'BOOTX64.EFI'));
const sectors = makeIso(floppy, efiLoaderBuf, isoPath);
fs.copyFileSync(isoPath, path.join(ROOT, 'release', 'RealOS.iso'));
console.log('ROS (RealOS) 1.0.0 image:', sectors * 2048, 'bytes,', sectors, 'sectors, RealScript', rsver);
