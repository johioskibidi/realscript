# RealOS 1.0 — Guide

RealOS is a small operating system for x86 computers. It does not use Linux.
It has its own boot loader, its own 32-bit kernel, its own file system and its
own apps. RealOS boots from a CD image (ISO) or from a hard disk.

## Start RealOS (QEMU)

    qemu-system-x86_64 -m 128 -cdrom release/RealOS.iso

To get USB, add a UHCI controller:

    qemu-system-x86_64 -m 128 -cdrom release/RealOS.iso -device piix3-usb-uhci,id=usb1

To get sound, add an AC'97 sound card. This example records the sound to
`audio.wav`:

    qemu-system-x86_64 -m 128 -cdrom release/RealOS.iso -audiodev wav,id=snd0,path=audio.wav -device AC97,audiodev=snd0

For speakers, use your host audio driver instead of `wav`, for example
`-audiodev dsound,id=snd0` (Windows) or `-audiodev pa,id=snd0` (Linux).

To try the installer, add a disk:

    qemu-system-x86_64 -m 128 -drive file=disk.img,format=raw,if=ide -cdrom release/RealOS.iso

Use the arrow keys or the mouse and press Enter in the boot menu:

- **Start RealOS Live** — runs from the CD in RAM. Nothing on the disk changes.
- **Install RealOS to hard disk** — writes the boot loader, the kernel and the
  files to the primary disk. Then restart and remove the CD.

You can also type `install` in the live terminal.

## Terminal commands

- `help` — list all commands
- `ls`, `cd`, `pwd`, `mkdir test`, `ddir test` — look around and change folders
- `cat notes.txt`, `edit hello.rs`, `type` — read and edit files
- `realscript hello.rs run` — start the desktop (if needed) and run a RealScript app
- `python hello.py` — run a Python script in the terminal
- `startdesktop` — start the desktop
- `startdesktopauto` — desktop starts on every boot (installed RealOS only)
- `browser index.html` — open an HTML page
- `files`, `editor`, `settings`, `chess`, `pong`, `snake`, `tictactoe`, `calc` — apps
- `wifi`, `users`, `bt` — settings in the terminal
- `mac` — show the network card MAC address
- `netmac default|random|aa:bb:cc:dd:ee:ff` — choose the MAC address
- `bluetooth info` — show the USB Bluetooth adapter (if one is plugged in)
- `play tone.wav` — play a WAV sound file; `stopsound` stops it
- `playvideo clip.avi` — open the video player window for an uncompressed AVI
- `shutdown`, `reboot` — power off or restart

## Desktop

- Click **RealOS** in the bottom-left corner to open the app menu.
- Click a window to make it active. Drag it by the title bar. Click `x` to close it.
- Apps and games: Terminal, Files, Text Editor, Web Browser, Settings, Chess,
  Pong, Snake, Tic-Tac-Toe, Calculator, Guide.

## RealScript

All apps in `/system/apps` are written in RealScript and run with a native
interpreter inside the kernel.

An app starts with `app "Title" 640 440`. Code runs top to bottom.
Commands are made with `command name(...) ... end`. Setup code goes in
`when game starts ... end` (the `when game starts` block runs before the first
frame; plain top-level code runs at start too). Drawing and input go in
`every frame ... end`.

- Draw: `rect`, `roundrect`, `outline`, `circle`, `ring`, `line`, `label`, `clear`
- Input: `key`, `keypressed`, `clicked`, `mousex`, `mousey`, `mousedown`, `keychar`
- Lists: `[1, 2, 3]`, `push`, `item`, `setitem`, `len`, `for x in list`
- Loops: `for i from 1 to 10`, `for i from 1 to 10 step 2`, `repeat while cond ... end`, `repeat N times ... end`
- Text: `+` joins text, `sub(s, start, count)`, `find`, `split`, `join`, `chr`, `ord`, `upper`, `lower`, `str`, `number`
- Files: `readfile`, `writefile`, `exists`, `files`, `launch("editor", path)`
- Network: `fetchfile(url, path)`, `fetchaudio(url, path)`, `fetchvideo(url, path)`, `mac()`, `setmac("random")`
- Sound: `playaudio(path)` (starts a WAV file, returns true/false), `stopsound()`, `sound_playing()`
- Video: `playvideo(path)` (opens the video window for a raw AVI file, returns true/false)
- Stop early: `stop`, `skip`, `return`, `finish`

`say "text"` prints text. In a GUI app the text appears only if the app stops
with an error. Look at `/home/user/hello.rs` for a small example.

## Python

RealOS runs a small Python subset in `python.c`: `print`, numbers, text, lists,
`if`, `while`, `for ... in range(...)`, `def`, `return`, list `append`, and
`sum`, `min`, `max` on one list. It is not full Python. Modules like `os` or
`random` are not included. Errors show as `Error on line N: ...`.

## Fetch commands (network)

RealScript can download files from an `http://` link:

- `fetchfile(url, path)` downloads any file and saves it to `path`. It returns
  the number of bytes saved, or `-1` on error. If `path` is empty, the file name
  comes from the link.
- `fetchaudio(url, path)` downloads a sound file and checks the file header.
  It accepts WAV, MP3, OGG, FLAC and other common audio starts. Returns true
  or false. A file that is not audio is deleted and false is returned.
- `fetchvideo(url, path)` downloads a video file and checks the file header.
  It accepts MP4/MOV, WebM/MKV, AVI, FLV and MPEG. Returns true or false.

Example:

    ok = fetchaudio("http://10.0.2.2:8000/theme.wav", "theme.wav")
    if ok then
      say "sound ready"
    end

Network facts:

- The driver is for the Intel e1000 network card (QEMU default NIC). RealOS
  uses the QEMU user-mode network: address 10.0.2.15, gateway 10.0.2.2, DNS
  10.0.2.3. It does not use DHCP.
- Real internet works through that network when the host has internet. RealOS
  does a DNS lookup for the host name and then an HTTP GET. Example:
  `fetchfile("http://example.com/", "ex.html")` downloaded the real page in
  the test on this machine.
- In QEMU user-mode network, host `127.0.0.1` is `10.0.2.2` from inside RealOS.
  Example: running a server on the host at port 8000, then fetch
  `http://10.0.2.2:8000/theme.wav`.
- Only `http://` works. HTTPS is not supported, so most big sites that
  redirect to HTTPS do not load.
- A fetch waits until the download ends or fails (30 s timeout, 8 MB limit).
  The desktop does not redraw during a fetch.
- The browser does not use the network. It shows local files only.

## MAC address

- `netmac default` uses the card MAC from the hardware (in QEMU:
  52:54:00:12:34:56).
- `netmac random` makes a new random MAC at each start. It is a unicast,
  locally administered address.
- `netmac 02:11:22:33:44:55` sets one fixed MAC of your choice (must be
  unicast, so the first byte is even).
- In RealScript: `mac()` returns the current MAC text and `setmac("random")`
  (or a fixed address, or `"default"`) changes the setting. The setting is
  saved in `/system/config.cfg` as `netmac`.

## USB and Bluetooth

RealOS has a USB host controller driver for UHCI (the USB 1.1 controller in PCs,
for example QEMU `piix3-usb-uhci`). It finds devices, resets the port, reads the
descriptors and sets the address and configuration. It was checked in QEMU with
a USB keyboard as a test device.

On top of that is a USB Bluetooth driver (HCI over USB). When a USB Bluetooth
dongle is plugged in it:

- sends HCI Reset, reads the local version, the Bluetooth address and the buffer
  size,
- sets the event mask and turns on inquiry scan and page scan, so the adapter is
  discoverable and connectable,
- reads HCI events from the interrupt endpoint in the main loop.

`bluetooth status` shows the adapter address when one is found. Pairing, SCO
audio and ACL data profiles (for example headphones or file transfer) are not
implemented yet.

QEMU has **no Bluetooth device of its own**. To try this driver you need a real
USB Bluetooth dongle on the host and pass it to QEMU:

    qemu-system-x86_64 -m 128 -cdrom release/RealOS.iso -device piix3-usb-uhci,id=usb1 -device usb-host,vendorid=0x0a12,productid=0x0001

Use the real vendor and product ID of your dongle. RealOS itself has no USB
keyboard or mouse driver yet; it uses the PS/2 keyboard and mouse.

## Sound and video

Sound uses an Intel AC'97 sound card and plays WAV files with PCM data
(8, 16, 24 or 32 bit, mono or stereo, 8 to 48 kHz). RealOS changes the sample
rate of the card to match the file. Playback runs while the desktop stays
usable. The longest track is about 4 MB of 16-bit stereo (around 24 seconds
at 44 kHz).

- RealScript: `playaudio("theme.wav")` starts a file, `sound_playing()` says
  if it still runs, `stopsound()` stops it.
- Terminal: `play tone.wav` and `stopsound`.
- No MP3, OGG or FLAC decoder. The fetch commands can download those files,
  but RealOS cannot play them.

Video plays uncompressed AVI files (24-bit or 32-bit colour). RealScript
`playvideo("clip.avi")` or terminal `playvideo clip.avi` opens a window that
plays the frames and holds the last frame. Close the window with `x`.

- Video files with compressed video (MP4/H.264, WebM/VP9, MJPEG AVI and so on)
  are not decoded. `fetchvideo` downloads them, but `playvideo` shows a
  message that the file cannot be played.
- Big frames are drawn with scaling and may be slow in QEMU.

## HTML

The browser reads local HTML files (for example `/system/web/home.html` and
`/home/user/index.html`). It understands `h1`, `h2`, `p`, `li`, `a href`,
`b`, `br` and `hr`. Links work between local pages. The browser does not use
the network card, so web addresses (http) are not loaded in the browser.

## Honest limits

- **Wi-Fi is simulated.** The Settings app and the `wifi` command show a panel
  with fake networks. RealOS has no Wi-Fi driver, and QEMU has no Wi-Fi (2.4 GHz
  or 5 GHz) radio. Internet traffic goes through the wired e1000 card.
- **Bluetooth:** a real USB Bluetooth (HCI) driver and UHCI USB driver exist,
  but the Bluetooth part is **untested on hardware**: QEMU has no Bluetooth
  device and there was no dongle here to pass through. The Settings app device
  list and `bluetooth pair` are still simulated. I do not know yet if a real
  dongle works end to end.
- **Network:** wired e1000 card only, QEMU user-mode network, fixed address,
  `http://` only (no HTTPS, no DHCP, no Wi-Fi).
- **Sound:** AC'97 card, WAV (PCM) only. **Video:** uncompressed AVI only.
- **Python is a subset**, not full Python.
- **Graphics:** 32-bit VBE mode, 1024x768 (or 800x600 / 640x480 fallback).
- Keyboard and mouse are PS/2. Disks are ATA PIO on the primary IDE channel.
- Files are stored in RAM and saved to the disk at sector 1024 when installed.
