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

In the boot manager use the up and down arrow keys, then press Enter:

- **ROS (RealOS) v1.0.0 LiveCD** — runs from the CD in RAM. Nothing on the disk changes.
- **ROS (RealOS) v1.0.0 Installer** — writes the boot loader, the kernel and the
  files to the primary hard disk. Press Enter to install, then `R` to restart.
  Remove the CD to start ROS from the disk.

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
- `startbrowser /system/web/home.html` — open the full screen browser. Also `startbrowser http://example.com/` for a real web page.
- `realscript /examples/snake.rs run` — run a RealScript app. UI apps close the terminal and draw full screen; Esc returns to the terminal.
- `dos start example.exe` — run a DOS program from the current folder (use `cd dosgames` first). F12 exits.
- `switchdrive D`, `switchdrive R` — switch between the R: RealOS drive and the D: USB drive
- `netinfo` — show the real Ethernet card, MAC, IP, gateway and DNS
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

## Network (real Ethernet + DHCP)

- Driver: Intel e1000 wired network card (the QEMU default NIC). The driver is
  real: packets go to the card and back.
- Address: a real DHCP client runs at boot. In QEMU user mode the IP is
  10.0.2.15, gateway 10.0.2.2, DNS 10.0.2.3. `netinfo` shows the live values.
- **There is no Wi-Fi driver.** `wifi` in the terminal says so. QEMU has no
  Wi-Fi radio either.
- Browser: `startbrowser http://...` uses the real TCP stack and HTTP GET. HTTPS
  is not supported.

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

- **Wi-Fi:** not implemented. No Wi-Fi driver. Ethernet is real.
- **USB storage:** read only. FAT12/16/32 only. USB keyboard and mouse are not
  supported (PS/2 is used).
- **Bluetooth:** only the legacy USB adapter check; pairing is not available.
- **SSH:** one session at a time, password or none authentication, no SFTP/SCP.
- **FTP:** no TLS, no user permissions; it shares the whole RealFS.
- **RealScript:** 2D subset of the full engine; 3D calls are no-ops (see above).
- **DOS:** text mode only; VGA graphics games do not run.
- **Python:** small subset, not full Python.
- **Graphics:** 32-bit VBE, 1024x768 (800x600 / 640x480 fallback).
- **Installed disk:** the file system is saved at sector 1536 on the primary
  ATA disk.
