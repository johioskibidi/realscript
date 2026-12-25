# ROS (RealOS) 1.0.0 — Guide

ROS (RealOS) is a small operating system for x86 computers. It does not use
Linux. It has its own boot manager, 32-bit kernel, file system (RealFS), USB
storage driver, network stack, SSH server, FTP server and apps. ROS boots from
one ISO: pick **LiveCD** to run in memory or **Installer** to write ROS to the
hard disk.

## Start ROS (QEMU)

    qemu-system-x86_64 -m 128 -cdrom release/RealOS.iso -nic user,model=e1000

Add USB, sound and a disk for the installer:

    qemu-system-x86_64 -m 128 -cdrom release/RealOS.iso -nic user,model=e1000 \
      -device piix3-usb-uhci,id=usb1 \
      -audiodev wav,id=snd0,path=audio.wav -device AC97,audiodev=snd0 \
      -drive file=disk.img,format=raw,if=ide

For speakers, replace `wav` with your host audio driver, for example
`-audiodev dsound,id=snd0` (Windows) or `-audiodev pa,id=snd0` (Linux).

The ISO starts on legacy BIOS computers and on UEFI computers:

- **BIOS:** GRUB (i386-pc) starts from the CD (El Torito) or from a USB stick
  (ISOHybrid MBR). GRUB shows the menu item `ROS (RealOS) 1.0.0`, then it loads
  `/REALOS.MB`, the RealOS Multiboot loader.
- **UEFI:** `/EFI/BOOT/BOOTX64.EFI` starts from the CD or the USB stick.

The ISO tree also has `/BOOT/GRUB/GRUB.CFG` and `/BOOT/GRUB/I386-PC` (GRUB
modules and module lists), so Rufus can also install GRUB in ISO mode.

In the boot manager use the up and down arrow keys, then press Enter:

- **ROS (RealOS) v1.0.0 LiveCD** — runs from the CD in RAM. Nothing on the disk changes.
- **ROS (RealOS) v1.0.0 Installer** — writes the boot loader, the kernel and the
  files to the primary hard disk. Press Enter to install, then `R` to restart.
  Remove the CD to start ROS from the disk.

## Boot ROS on a legacy BIOS PC (HP ProBook 6460b and others)

The HP ProBook 6460b starts in Legacy boot mode by default. `RealOS.iso` now
has a GRUB BIOS boot loader for these PCs, and it still boots on UEFI.

Make the USB stick with Rufus:

1. Open Rufus. **Device:** pick the USB stick.
2. **Boot selection:** pick `RealOS.iso`.
3. **Partition scheme:** `MBR`. **Target system:** `BIOS (or UEFI-CSM)`.
4. Press **START**. Rufus shows an **ISOHybrid** box. Pick
   **Write in DD image mode** (not ISO Image mode). This writes the ISO raw to
   the stick, with GRUB in the MBR and `/REALOS.MB` on the stick.
5. Wait for Rufus to finish.

Start the HP ProBook 6460b from the stick:

1. Turn on the PC and press `Esc`, then `F9` (boot menu). If the USB stick is
   not in the list, press `F10` (BIOS setup), turn on USB boot and keep
   **Boot Mode = Legacy**.
2. Pick the USB stick. The GRUB menu shows `ROS (RealOS) 1.0.0` (it starts by
   itself after 5 seconds).
3. The ROS boot manager starts. Pick **LiveCD** or **Installer**.

A CD/DVD made from `RealOS.iso` also starts with GRUB on a BIOS PC.

Notes:

- In Rufus **ISO Image mode** for a BIOS target, Rufus installs its own GRUB.
  If Rufus asks to download GRUB files, accept it, or use DD image mode above.
  DD image mode is the tested path.
- On UEFI mode (HP `F10` -> Boot Options -> Boot Mode = UEFI Native), the same
  stick also starts ROS with `BOOTX64.EFI`. Secure Boot must be off.
- ROS reads a PS/2 keyboard and mouse. The firmware USB legacy emulation
  usually gives a PS/2 keyboard on the ProBook.

## Boot ROS from a USB stick (UEFI)

ROS also boots from a USB stick on UEFI computers:

- The boot loader is `BOOTX64.EFI`. The kernel, the font and the file system
  are inside this one file. Put it on a FAT partition of the stick as
  `\EFI\BOOT\BOOTX64.EFI`. No admin rights are needed for this file copy.
- Boot steps: turn on the PC, press `F8` (ASUS boot menu), pick the USB stick
  with `UEFI` in the name. The ROS boot manager starts. LiveCD starts after 5
  seconds, or press Enter. ROS runs in RAM (Live USB); the hard disk is not
  changed.
- `RealOS.iso` and a DD-mode Rufus stick also start ROS on UEFI (`BOOTX64.EFI`
  is in the ISO and in the EFI boot entry).
- Limits: Secure Boot must be off, because `BOOTX64.EFI` is not signed.

## Terminal

The terminal opens after boot. The top bar shows the host name, kernel version,
CPU, memory, network and clock. The prompt is `ros@realos-core-01:~$`.

Common commands:

- `help` — list all commands
- `ls`, `cd`, `pwd`, `drives` — look around files and drives
- `ctfile notes.txt`, `ctfolder games` — create a file or a folder
- `dlfile notes.txt`, `dlfolder games` — delete a file or a folder
- `cat notes.txt` — show a text file
- `edit notes.txt` — open the full screen text editor. Esc saves and closes.
- `startbrowser /system/web/home.html` — open the full screen browser. Also `startbrowser http://example.com/` for a real web page. Without an argument it opens the RealOS network portal (`realscript://welcome.ros`).
- `wifi` — open the Wi-Fi manager: scans 2.4 GHz and 5 GHz networks, select with the up/down arrow keys, Enter connects, password is asked for WPA2/WPA3 networks and saved. Also `wifi scan`, `wifi status`, `wifi off`.
- `realscript /examples/snake.rs run` — run a RealScript app. UI apps close the terminal and draw full screen; Esc returns to the terminal.
- `dos start example.exe` — run a DOS program from the current folder (use `cd dosgames` first). F12 exits.
- `switchdrive D`, `switchdrive R` — switch between the R: RealOS drive and the D: USB drive
- `netinfo` — show the real network card, MAC, IP, gateway, DNS and Wi-Fi state
- `sshenable`, `sshdisable`, `sshstatus` — start, stop or check the SSH server
- `startfileserver`, `stopfileserver`, `ftpstatus` — start or stop the FTP server
- `install` — start the installer from the live terminal
- `python hello.py` — run a small Python subset script
- `shutdown`, `reboot` — power off or restart

Old commands such as `startdesktop`, `settings`, `mac`, `netmac`, `bluetooth`,
`play`, `playvideo`, `type` and `ddir` are still accepted.

## Boot manager and USB box

The boot manager looks like the ROS design: ROS block logo, version 1.0.0,
hardware line, boxed **BOOT MENU SELECTION** with LiveCD and Installer, and a
5 second automatic boot countdown.

When a USB storage device is connected (USB stick, phone in USB storage mode,
USB SSD, in QEMU `usb-storage`), ROS plays a tone and shows a **SYSTEM HARDWARE
EVENT** box in the bottom right corner. It shows the drive letter (`D:`), the
device name, the volume label, the size and file system, the status, the
throughput and the file count. Press Esc, [X] or DISMISS to close it. OPEN SHELL
and BROWSE switch to drive D:, DIAGNOSTICS shows the USB info.

## Network (real Ethernet + DHCP) and Wi-Fi manager

- Drivers: Intel e1000 and e1000e, Realtek RTL8139 and virtio-net PCI cards.
  The drivers are real: packets go to the card and back. `netinfo` shows the
  card in use. In QEMU use `-nic user,model=e1000`, `model=rtl8139` or
  `model=virtio-net-pci` (any of these works with SSH and DHCP).
- Address: a real DHCP client runs at boot. In QEMU user mode the IP is
  10.0.2.15, gateway 10.0.2.2, DNS 10.0.2.3. `netinfo` shows the live values.
- **Wi-Fi:** type `wifi`. The Wi-Fi manager shows a scan list with 2.4 GHz and
  5 GHz networks, channel, signal and security type. Use the up/down arrow keys
  and press Enter. For WPA2/WPA3 networks ROS asks for the password (typed
  characters show as `*`). After the connection the network name and password
  are saved in `/system/config.cfg` (`wifi_ssid`, `wifi_password`, `wifi_band`,
  `wifi_security`) and written to `/home/user/wifi.txt`. The settings are
  loaded again at boot. `wifi scan`, `wifi status` and `wifi off` work from the
  terminal and over SSH.
- **Important limit:** QEMU has no emulated Wi-Fi radio. ROS uses a virtual
  Wi-Fi adapter: the scan list and the saved network are real ROS settings,
  and all traffic of the virtual Wi-Fi adapter goes over the real network link
  (Ethernet NIC + DHCP). No physical Wi-Fi card driver is included.
- Browser: `startbrowser` opens the RealScript Browser v2.1 window with the
  ROS network portal, `[G]` URL entry, `[S]` search, `[B]` bookmarks, `[H]`
  help, `[C]` reload and `[Q]`/Esc quit. Both keys and the mouse work for the
  toolbar and the directory. `http://` pages use the real TCP stack and HTTP
  GET. HTTPS is not supported. Local `.html` pages open from `fs`.

## Mouse cursor in UI apps

Full screen UI apps (RealScript apps and games, the browser, the text editor
and the DOS runner) show a software mouse cursor. **Ctrl+Alt+G** enables the
cursor in any of these apps. In QEMU, Ctrl+Alt+G is also the host keyboard
grab release key, so the host may take the key first; the cursor is ON by
default in every UI app.

## SSH

Type `sshenable` to start the SSH server on TCP port 22. It speaks real SSH-2:
key exchange group14-sha256, RSA-2048 host key (rsa-sha2-256), aes128-ctr and
hmac-sha2-256. Authentication accepts `none` and `password` (any password). One
session at a time. The shell runs the ROS terminal commands.

From another computer on the same network (or the host with QEMU port forward):

    ssh -p 2222 user@127.0.0.1

with `hostfwd=tcp:127.0.0.1:2222-:22` on the QEMU NIC.

## FTP file server

Type `startfileserver`. ROS asks for a password and then a user name:

- Press Enter on both: no user name and no password (anonymous login).
- If you give only a password: ROS sets the user name to `user` and tells you.
- Otherwise log in with the user name and password you typed.

FTP uses port 21, passive mode data port 2122 and the same R: file system. Tested
commands: LIST, CWD, RETR, STOR, DELE, QUIT.

## Drives

- `R:` — the ROS (RealOS) drive, RealFS. This is the default drive.
- `D:` — a USB storage drive with FAT12, FAT16 or FAT32. Read only.
- `switchdrive D` goes to the USB drive, `switchdrive R` comes back. The prompt
  shows the current drive, for example `D:\GAMES>`.

## RealScript in ROS

ROS has the RealScript interpreter in the kernel. All examples from the
RealScript release are copied into `/examples` when the ISO is built, so an
update to RealScript or its examples is included in the next ROS build.

- `realscript /examples/clock.rs run` — 2D clock app, full screen, Esc closes.
- `realscript /examples/breakout.rs run` — 2D game, mouse or arrow keys, Esc closes.
- Other examples: calculator, snake, pong, tictactoe, blockverse, guess and more.

Limits (important):

- ROS runs RealScript apps as scripts. It is not the full Windows engine.
- 2D drawing and input work (rect, roundrect, circle, ring, line, label, clear,
  key, keypressed, mouse, lists, loops, commands, math, text, file calls, now,
  sound).
- **3D drawing calls are accepted but not drawn.** `camera`, `ground`, `block`,
  `box`, `rbox`, `sphere`, `tri`, `quad` do nothing in ROS 1.0.0, so 3D examples
  such as blockverse show only their text or HUD.
- Native dialogs, `ask()`, webview, fetchaudio/fetchvideo and OGG/MP3 playback
  are not part of the ROS runtime.

## DOS programs

ROS has a small 8086 interpreter and DOS INT 21h / 10h / 16h support.

    cd dosgames
    dos start example.exe

Text mode COM and MZ EXE programs work. **VGA graphics DOS games do not work**,
because ROS has no VGA mode emulation. Press F12 or Esc to leave a DOS program.

## Sound and video

- Sound: AC'97 card, WAV PCM files. The USB detected tone plays on it. Terminal
  `play tone.wav`, `stopsound`.
- Video: uncompressed AVI via `playvideo clip.avi` (legacy).
- No MP3, OGG or FLAC decoder.

## Network fetch built-ins

`fetchfile(url, path)`, `fetchaudio(url, path)`, `fetchvideo(url, path)` use the
real e1000 card, DNS and HTTP GET. Only `http://` links work (no HTTPS). A fetch
waits until the download ends or fails (30 s timeout, 8 MB limit).

## Honest limits

- **Wi-Fi:** virtual Wi-Fi manager (scan, arrows, password, saved settings) over the real Ethernet link. No physical Wi-Fi radio driver; QEMU has no Wi-Fi device.
- **USB storage:** read only. FAT12/16/32 only. USB keyboard and mouse are not
  supported (PS/2 is used).
- **USB boot:** BIOS (GRUB) or UEFI (`BOOTX64.EFI`), Secure Boot off. Write
  `RealOS.iso` to the stick with Rufus in DD image mode for BIOS PCs.
- **Bluetooth:** only the legacy USB adapter check; pairing is not available.
- **SSH:** one session at a time, password or none authentication, no SFTP/SCP.
- **FTP:** no TLS, no user permissions; it shares the whole RealFS.
- **RealScript:** 2D subset of the full engine; 3D calls are no-ops (see above).
- **DOS:** text mode only; VGA graphics games do not run.
- **Python:** small subset, not full Python.
- **Graphics:** 32-bit linear framebuffer (VBE on BIOS boot, UEFI GOP on UEFI boot), 1024x768 (800x600 / 640x480 fallback).
- **Installed disk:** the file system is saved at sector 1536 on the primary
  ATA disk.
