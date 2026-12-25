#!/bin/bash
# Rebuild the prebuilt GRUB 2.12 (Ubuntu 24.04, grub-pc-bin 2.12-1ubuntu7.3)
# BIOS assets in this folder. Run it from the repository root in Linux/WSL.
# It needs the files from grub-pc-bin and grub-common extracted to $GRUBX:
#   apt-get download grub-pc-bin grub-common
#   for f in *.deb; do dpkg-deb -x "$f" "$GRUBX"; done
set -e
GRUBX=${GRUBX:-$HOME/grubx/x}
G="$GRUBX/usr/lib/grub/i386-pc"
MG="$GRUBX/usr/bin/grub-mkimage"
cd "$(dirname "$0")/../.."
mkdir -p os/grub/i386-pc
# Modules loaded from /boot/grub/i386-pc when Rufus installs GRUB in ISO mode
# (normal.mod and its dependencies, multiboot, disk and file systems), plus
# command.lst, fs.lst and moddep.lst.
MODS="normal multiboot fat iso9660 part_msdos part_gpt search search_fs_file search_fs_uuid search_label configfile test echo boot biosdisk"
python3 - "$G" $MODS <<'PY'
import sys, os, shutil
G=sys.argv[1]; req=sys.argv[2:]
deps={}
for line in open(os.path.join(G,'moddep.lst')):
    line=line.strip()
    if not line or ':' not in line: continue
    k,v=line.split(':',1)
    deps[k.strip()]=v.split()
seen=set(); todo=list(req)
while todo:
    m=todo.pop()
    if m in seen: continue
    seen.add(m)
    for d in deps.get(m,[]):
        if d not in seen: todo.append(d)
for m in sorted(seen):
    p=os.path.join(G,m+'.mod')
    if os.path.exists(p):
        shutil.copyfile(p, os.path.join('os/grub/i386-pc', m+'.mod'))
PY
# Module lists that GRUB reads to load modules and their dependencies by
# command name (for example multiboot) from /boot/grub/i386-pc.
cp "$G"/*.lst os/grub/i386-pc/
# El Torito BIOS boot image (cdboot.img + core.img with embedded early config).
"$MG" -O i386-pc-eltorito -d "$G" -o os/grub/eltorito.img -p /boot/grub \
    -c os/grub/early.cfg \
    biosdisk iso9660 fat part_msdos part_gpt multiboot normal \
    search search_fs_file configfile test echo boot
# Pad the boot image to full 2048-byte ISO blocks.
size=$(stat -c%s os/grub/eltorito.img)
pad=$(( (2048 - size % 2048) % 2048 ))
if [ "$pad" -gt 0 ]; then head -c "$pad" /dev/zero >> os/grub/eltorito.img; fi
# GRUB MBR boot code (boot.img) for the ISOHybrid USB boot path.
cp "$G/boot.img" os/grub/boot.img
ls -l os/grub/eltorito.img os/grub/boot.img os/grub/i386-pc/normal.mod
