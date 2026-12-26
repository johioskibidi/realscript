# RealScript 1.15.4

RealScript is an easy programming language for pages and games. Scripts are
files that end with `.rs`. The language has its own game engine, written in C.
On Windows, games open in their own real window: RealScript draws the 2D and 3D
frames itself and reads the keyboard and mouse itself. No browser, Edge or
WebView is needed for a game. Pages (`gui = enabled`) and RealScript Studio still
open in an app window. No Python or other language runs your scripts. RealScript also comes with
**RealScript Studio**, a visual game editor where you can import 3D models,
build a 3D scene, and save a project as a `.rsp` file.

New in 1.15.4: the Castle Realm example. RealScript Engine now opens with a
voxel castle diorama: grassy cliffs with stone layers, two waterfalls, a round
stone tower, a castle wall with a gate, a stone bridge with two arches, pine
trees, floating islands and clouds. The hero wears a blue tunic and carries a
sword. A new example game, `castle_realm.rs`, shows the same diorama in a real
game window with the same camera: the hero walks with WASD or the arrow keys,
Esc opens the Main Menu with Play Game and Settings, and Settings has a
"Show hint" switch. New built-in settings `skytop` and `skyhorizon` set the top
and horizon colors of the 3D sky. Text labels now draw on top of big 3D scenes
with more than 4000 faces.

New in 1.15.3: the game preview now looks like the 3D view of RealScript Engine.
The exported preview script draws the same island: shaped sand and grass ground,
checkered water with shore foam, pine trees, rocks, wooden bridge with rails, the
stone arch, coins, the caped player and the orc enemy. The player walks with WASD,
coins are collected when you touch them, and the orc walks on its own. New built-in
words `tri(x1, y1, z1, x2, y2, z2, x3, y3, z3, color)` and
`quad(x1, y1, z1, x2, y2, z2, x3, y3, z3, x4, y4, z4, color)` draw any flat 3D
triangle or four-sided face in the native window and in pages.

New in 1.15.2: a faster Script Editor with no typing delay. Only the changed
line is colored, so keys show up at once. Undo and Redo work with Ctrl+Z and
Ctrl+Y. Enter keeps the indentation and adds two spaces after block lines.
Make many scripts: use Assets > Create Script, the + button on the Script
Editor tab row, or Create + in Project & Asset Manager. Every script shows in
the Scripts list. Run .rse projects from the terminal with
`realscript game.rse run` or `realscript run game.rse`.

New in 1.15.1: the Move, Rotate and Scale arrows on a selected object now work.
Drag an arrow to move, rotate or scale the object along that one axis. Point at
an arrow to see a hand cursor and a brighter arrow.

New in 1.15.0: RealScript Engine fixes and upgrades. New objects now show in the
Scene Hierarchy and in the 3D view. Hold the right mouse button and move the mouse
to look around the camera. Play mode takes WASD, Space and Esc keys for playtesting.
New Project makes a blank project from the name you type. Open also loads
RealScript Studio `.rsp` projects. The Script Editor has its own tab next to
Scene View, so you can click it and edit there instead of the scene preview.
Preview export now follows your own scene.

New in 1.14.0: the new terminal command `realscript engine` opens RealScript
Engine v2.4.0, a visual 3D game editor with a Scene Hierarchy, a 3D Scene View,
an Inspector, a Project & Asset Manager, a Console and a Script Editor. Attach a
RealScript script to any object, edit it with the Tab autocomplete list, and
press F5 to run the scene in the RealScript engine. It is made with Kotlin and
Java and needs Java 17 or newer.

To build RealScript Engine from source: open the `engine-src` folder, then run
`gradle jar`. It makes `build/libs/RealScriptEngine.jar`. It needs JDK 17 or newer.

New in 1.13.1: fixed a bug that made text colors blink or change in
games after the program made more text. Color words like `white` and `red`
now keep their value for the whole run.

New in 1.13.0: the new terminal command `realscript addcompiler` copies the
RealScript `compiler` folder into the folder you are in. After that
`realscript compile myfile.rs` works from that folder.

New in 1.12.0: games on Android can show touch controls. Set
`mobilecontrols = true` in a game script and a joystick, a JUMP button (Space)
and a SHOOT button (left mouse) appear on screen, but only on Android. Add
your own buttons with `mobilebutton("label", x, y, size, "action")`; `mobile()`
tells you if the game runs on Android. On Windows the picture now stays sharp
when the game window is maximized or made fullscreen: the engine draws at the
real window size instead of stretching a small picture.

New in 1.11.0: more power for 3D games. There is a new two-color 3D block
(`block`), right mouse button input (`rightclicked`, `rightdown`), math helpers
(`clamp`, `lerp`, `dist`) and deterministic noise helpers (`hash`, `noise2`,
`noise3`) for terrain, clouds, buildings and textures made in code. A live game
can now open a small browser view with `webview("page.html", x, y, width, height)`
and close it with `webviewclose()`. On Windows this opens an Edge or Chrome app
window over the game; in a live page it shows an iframe over the canvas. Two new
example games come with it: **Blockverse**, an original endless voxel sandbox
with mining, building, trees, water and day and night; and **Neon Metro**, an
original open-world city with cars, carjacking, traffic, pedestrians, shooting,
wanted police, delivery jobs, a minimap and a CityNet page opened with `webview`.
These games are original RealScript games. They are **not** one-to-one copies of
Minecraft or GTA V.

New in 1.10.0: the **`playsound`** and **`stopsound`** commands play WAV and MP3
sounds in games from a local file path or an http/https link. There is a new
Soundboard example. Also new: **RealUSB**, a Rufus-style bootable USB and disk
image maker that works offline. It makes MBR, GPT or super floppy FAT32 images
from a folder or ISO file, copies files to a drive without admin, and writes raw
USB disks when started as admin. Start it with `realscript usb`.

From 1.9.0: **RealScript Agent**, a friendly AI helper that can chat, write
RealScript code, edit files in a project folder, run terminal commands, preview
web pages, search the web, connect to MCP servers and build whole apps. Start
it with `realscript agent`. Also: the `readfile`, `writefile` and `run`
commands, and 30 more example games and apps.

## What is in this folder

| File | What it is |
|---|---|
| `RealScriptInstaller.exe` | Windows installer. Adds `realscript` to PATH so it works in every terminal, and installs the engine and Studio editor. |
| `realscript.exe` | The RealScript engine for Windows (64-bit). Games open in their own window, with no browser. |
| `RealScriptAgent.exe` | RealScript Agent, the AI helper. It works with OpenAI, Anthropic and compatible APIs. Start it with `realscript agent`. |
| `RealUSB.exe` | RealUSB, the bootable USB and disk image maker. Makes MBR/GPT FAT32 images and USB drives. Works offline. Start it with `realscript usb`. |
| `realscript` | The RealScript engine for Linux (64-bit). |
| `compiler/` | Files the `compile` command needs: native Windows app host (`stub-win.exe`), Linux engine copy, APK template. Keep it next to `realscript`. |
| `engine/` | The RealScript Studio editor (`studio.html`), RealScript Engine (`RealScriptEngine.jar`) and the RealScript Agent files (`agent.html`, `agent-knowledge.md`). They come with RealScript. Do not delete them. |
| `install.sh` | Linux and macOS installer. Copies the engine, compiler and Studio editor to `~/.local/bin` and `~/.realscript`. |
| `Realscript.apk` | Android app. Type `.rs` code in the terminal and tap Run. |
| `RealScript-Guide.md` | The full guide: every command, pages, 2D and 3D games, Studio, extensions. |
| `examples/` | Example `.rs` scripts, including the Blockverse voxel sandbox (`blockverse.rs`), the Neon Metro city game (`metro.rs`), Pong (`pong.rs`), a 3D Studio project (`world3d.rsp`) and the CityNet page (`web/metro_phone.html`). |
| `extensions/` | An example extension (`extra.rsx`) with new commands. |
| `RealOS.iso` | ROS (RealOS) 1.0.0 bootable ISOHybrid ISO for legacy BIOS (GRUB) and UEFI: boot manager (no auto-start) with LiveCD and real Installer (IDE/AHCI disks, MBR partition manager), terminal, real Ethernet (e1000/e1000e/RTL8139/virtio-net) with DHCP, Wi-Fi card detection and Intel/Realtek/Qualcomm Atheros/Qualcomm/MediaTek/Broadcom/Ralink/Marvell probe-only driver cores, firmware file staging in RAM (Realtek RTL8192CE files in image; no card upload or connection), SSH and FTP servers, full screen editor, browser, USB drive with tone and notification box, DOS runner and RealScript examples. |
| `RealOS-Guide.md` | ROS (RealOS) 1.0.0 guide: commands, network, SSH, FTP, drives, USB, USB boot, RealScript limits. |
| `BOOTX64.EFI` | ROS (RealOS) 1.0.0 UEFI boot loader for a USB stick. Copy it to `\EFI\BOOT\BOOTX64.EFI` on a FAT partition (no admin needed). Needs UEFI boot and Secure Boot off. |
| `RealScript-Release.zip` | All of these files in one zip. |

## ROS (RealOS) 1.0.0

The folder also has `RealOS.iso`, a small operating system with its own boot
manager, kernel, file system and apps. Start it in QEMU:

```
qemu-system-x86_64 -m 128 -cdrom RealOS.iso -nic user,model=e1000
```

`RealOS.iso` boots on legacy BIOS PCs and on UEFI PCs. On BIOS, GRUB starts
from the CD or from a USB stick and loads `/REALOS.MB`. On UEFI, the ISO has
`/EFI/BOOT/BOOTX64.EFI`. The ISO also has `/BOOT/GRUB/GRUB.CFG` and
`/BOOT/GRUB/I386-PC`, so Rufus can install GRUB in ISO mode.

For a legacy BIOS PC such as the HP ProBook 6460b, make the USB stick with
Rufus: Boot selection `RealOS.iso`, Partition scheme `MBR`, Target system
`BIOS (or UEFI-CSM)`, press START and pick **Write in DD image mode**. Then
turn on the PC, press Esc and F9 (boot menu), and pick the USB stick. GRUB
loads `/REALOS.MB` and the ROS boot manager starts. It has no countdown: pick
**LiveCD** or **Installer** with the arrow keys and press Enter (or click).

To boot ROS from a USB stick on a UEFI PC, copy `BOOTX64.EFI` to
`\EFI\BOOT\BOOTX64.EFI` on a FAT partition of the stick, turn on the PC, press
F8 (ASUS boot menu) and pick the USB stick with UEFI in the name. The ROS boot
manager starts and waits for your choice (no auto-start). LiveCD runs in RAM
(Live USB). Secure Boot must be off.

The boot manager offers LiveCD (runs in RAM) and Installer. The Installer lists
all detected IDE and AHCI disks, then offers a whole-disk install (one MBR
partition of type `0x52`) or a manual partition manager (`C` create, `D` delete,
`I` install ROS to the selected partition, minimum 2 MB). ROS 1.0.0 has:

- a terminal with many more commands than a normal terminal OS (`ctfile`,
  `ctfolder`, `dlfile`, `dlfolder`, `edit`, `startbrowser`, `switchdrive`,
  `netinfo`, `sshenable`, `startfileserver`, `dos start`, `realscript ... run`)
- real Ethernet drivers (Intel e1000/e1000e including the HP ProBook 6460b 82579LM IDs, Realtek RTL8139, virtio-net) with a real DHCP client
- real Wi-Fi card detection and Intel/Realtek/Qualcomm Atheros/Qualcomm/MediaTek/Broadcom/Ralink/Marvell probe-only driver cores (`wifi`): scans PCI and reads hardware ID registers; all cores try to load their firmware file from `/system/firmware` into RAM and check its header (the image holds the Realtek RTL8192CE files; other vendor firmware files are not in the image); no card upload, no scan list, no connection, no WPA, and **no fake networks** (`wifi firmware` lists the files)
- software mouse cursor in full screen UI apps (RealScript apps, browser, editor, DOS); Ctrl+Alt+G enables it
- RealScript Browser v2.1 with the ROS network portal, URL entry, search, bookmarks and local/http pages
- a real SSH-2 server (`sshenable`) and a real FTP server (`startfileserver`)
- a full screen text editor (`edit file.txt`) and browser (`startbrowser url`)
- USB storage on drive D: with a tone and a notification box
- a DOS text mode runner (`dos start example.exe`)
- the RealScript interpreter with all examples from this release copied into
  `/examples` at build time

Limits: ROS 1.0.0 has no complete Wi-Fi connection support (Intel/Realtek/Qualcomm Atheros/MediaTek/Broadcom/Ralink/Marvell
probe-only cores, no firmware upload, PCI cards only) and no fake Wi-Fi networks (use real Ethernet), RealScript 3D calls are not drawn in ROS (2D apps and games run),
DOS VGA graphics games do not run, USB storage is read only. See
`RealOS-Guide.md` for the full list.

## Quick start (Windows)

1. Double-click `RealScriptInstaller.exe`.
2. Open a new terminal.
3. Type:

```
realscript help
realscript examples
realscript examples/bounce.rs run
realscript examples/pong.rs run
realscript examples/world3d.rsp run
realscript examples/blockverse.rs run
realscript examples/metro.rs run
realscript examples/castle_realm.rs run
realscript studio
realscript agent
```

## Quick start (no installer)

Open a terminal in this folder and type:

```
realscript.exe examples/hello.rs run
realscript.exe studio
```

or on Linux:

```
./realscript examples/hello.rs run
```

## First script

Make `hello.rs`:

```
say "Hello!"
gui = enabled
title = "My first page"
text(1) Hello from RealScript!
fetchimage(2) https://picsum.photos/seed/rs/800/400
```

Run it:

```
realscript hello.rs run
```

## Terminal commands

```
realscript filename.rs run     run a .rs script
realscript file.rsp run        run a RealScript Studio project (2D or 3D game)
realscript game.rse run        run a RealScript Engine project (.rse)
realscript run filename.rs     the same
realscript studio [file.rsp]   open the game editor: import 3D models, make projects
realscript engine [file.rse]   open RealScript Engine v2.4.0: 3D game editor and script editor
realscript addcompiler         copy the compiler folder from RealScript into this folder
realscript compile file        make apps from a .rs file or .rsp project:
                               Windows .exe + Setup, Linux tar.gz, Android .apk
realscript agent [folder]      open RealScript Agent, the AI helper (alias: ai)
realscript usb                 open RealUSB, the bootable USB and image maker
realscript check filename.rs   look for mistakes only
realscript repl                chat mode: type code, see it work
realscript new mygame          make a new starter file
realscript help                list all commands
realscript version             show the version
realscript examples            list example scripts and projects
realscript ext list            list built-in and extension commands
realscript ext new boom        make a new extension extensions/boom.rsx
realscript ext install f.rsx   install an extension for every folder
```

## RealScript Agent (AI helper)

RealScript Agent is a local web app that opens in its own window. It helps you
chat, learn and build RealScript projects. It is made simple on purpose, so
small kids can use it too.

Start it with:

```
realscript agent                 open the Agent
realscript agent C:/my/project   open the Agent with a project folder
```

How it works:

- **Settings:** click **Settings & API key**. Pick OpenAI, Anthropic, OpenRouter
  or Ollama, or type any OpenAI-compatible base URL. Add your API key (not
  needed for local Ollama) and the model name. Click **Fetch models** to load
  the model list from the API.
- **Chat mode and Code mode:** Chat mode is for questions, ideas and web search.
  For Code mode you pick a project folder first. The Agent can then read, write
  and edit files there, list files, run commands and preview pages.
- **Permission modes:** *Plan* plans first and asks before every edit or command;
  *Ask* asks before every change; *Auto* edits files freely and asks before
  commands; *Full Permission* builds everything without asking. Set it once,
  write your wish and leave the computer.
- **Preview:** when the Agent builds an HTML page or app, click **Preview** to
  test it inside the app. **Reload** and **Open** are next to it.
- **F12 terminal:** press F12 (or click the terminal button) to open a small
  terminal inside the app. The Agent can run terminal commands too.
- **Attachments:** use the paperclip, drag and drop files, or paste an image.
- **Task queue:** if the Agent is busy, your next message waits in the queue
  and starts by itself when the current task ends.
- **Chat history:** every chat is saved with its own name. Click a chat to reopen
  it, click the name to rename it, or click x to delete it.
- **Web search:** turn it on in the settings. The Agent searches the web when a
  question needs fresh facts, even if the model has no web tool.
- **MCP servers:** just tell the Agent "connect to this MCP server" and give a
  command or URL. It connects, lists the server tools, and can use them.
- **Trained on RealScript:** the Agent knows every RealScript command, setting,
  2D and 3D drawing word, and how to use itself.

Settings and chats are saved in `%APPDATA%\\RealScriptAgent` on Windows.

## RealUSB (bootable USB and image maker)

`realscript usb` opens **RealUSB**, a Rufus-style tool that works offline.

- **Boot selection:** a folder, an ISO file, or a raw disk image (DD mode).
- **Partition scheme:** MBR, GPT, or super floppy (no partition table).
- **Target system:** BIOS (or UEFI-CSM), UEFI (non-CSM), or BIOS or UEFI.
- **File system:** FAT32. Pick a volume label, cluster size, quick or full
  format, extra data partition, extended label and icon files, bad block
  check and verify after write.
- **No internet needed.** Everything is built by RealUSB itself.
- **No admin needed** for: making MBR/GPT `.img` files, and copying files to an
  existing drive letter (the drive is not formatted and existing files stay).
- **Admin needed** for raw USB disk writes (Windows blocks raw disk access
  without admin). Start RealUSB as admin, pick a disk, and press START.

Command line examples:

```
RealUSB.exe --list
RealUSB.exe --build --source C:/myiso --output myusb.img --scheme gpt --target uefi --label MYUSB
RealUSB.exe --build --source C:/images/linux.iso --output linux.img --scheme mbr --target bios --verify
RealUSB.exe --copy --source C:/images/linux.iso --drive E:
RealUSB.exe --raw --source image.img --output copy.img
```

RealUSB builds a FAT32 file system, writes MBR or GPT tables, reads ISO 9660
and Joliet files, creates long file names, and checks the result. See section 15
of `RealScript-Guide.md`.

## Game engine and RealScript Studio

`realscript studio` opens the game editor in an app window.

- **Import 3D models:** click **Import 3D model (.obj)** and pick a Wavefront
  `.obj` file. Studio fits it on the ground and adds it to the scene.
- **Build a scene:** add cubes, spheres and models, then move, turn, resize and
  color them. Drag in the 3D view to turn the camera.
- **Write game code:** the code box holds normal RealScript code. This is where
  you control the game.
- **Save:** click **Save .rsp**. The project is one file with the scene, the
  models, the settings and the code.
- **Run:** `realscript mygame.rsp run`
- **Make apps:** `realscript compile mygame.rsp`

2D or 3D is set in code. Use `mode = "2d"` for flat 2D games (made with code:
`rect`, `circle`, `line`, `pic`, `label`) or `mode = "3d"` for 3D games
(`camera`, `box`, `sphere`, `model`). A Studio project with 3D scene objects is
a 3D game automatically. The scene is drawn first, then your `every frame`
code draws moving things on top of it.

Make a game playable with keyboard and mouse input in `every frame`:
`key("left")`, `keypressed("space")`, `mousex()`, `mousey()`, `mousedown()`,
`clicked()`. A game that uses these runs its code live while the window is open.
On Windows, games open in their own real window: no browser, no Edge and no
address bar. RealScript draws the 2D or 3D frames itself. Try
`realscript examples/pong.rs run` for a complete playable Pong game.

The native game window can be resized by dragging its edge, maximized with
its maximize button, and made fullscreen with F11 or Alt+Enter. The picture keeps
its shape and scales to fit the window.

Add `fullapp = true` to a game or app script to show only the canvas. The page
heading and the "Made with RealScript" badge are removed. A live app fills the
whole window at its real size (not stretched). Use `screenwidth()` and
`screenheight()` to get that size. `realscript examples/editor.rs run` shows a full text editor made
this way, with syntax colors, mouse selection, Open and Save As, undo and redo,
and Tab autocomplete.

A live 3D game can also draw 2D HUD shapes (`rect`, `circle`, `line`, `label`,
`mono`, `roundrect`) on top of the 3D view. `rbox(x, y, z, w, h, d, turn, color)`
is a box turned around the up axis, and `ground(x1, z1, x2, z2, y, color)` is a
flat ground or water rectangle drawn under everything. `block(x, y, z, w, h, d, topColor, sideColor)`
draws a 3D box with one color on top and another on the sides, good for grass,
grass blocks, crates and roofs. `tri(...)` and `quad(...)` draw one flat 3D
triangle or four-sided face with its own color. `clamp(x, a, b)` keeps a number in a range,
`lerp(a, b, t)` blends two numbers, `dist(x1, y1, x2, y2)` gives the distance
between two points, `hash(x, y, seed)` gives a steady number from 0 to 1, and
`noise2(x, z, seed)` / `noise3(x, y, z, seed)` give smooth steady noise. The same
inputs always give the same result, so a world built with noise is the same every
time. `rightclicked()` is true on the frame of a right click and `rightdown()` is
true while the right button is held. `webview("page.html", x, y, width, height)`
opens a small browser view and `webviewclose()` closes it: on Windows it is a
small Edge or Chrome app window placed over the game, and in a live page it is
an iframe placed over the canvas. `lockmouse()` locks the
mouse to the game after a click, `locked()` tells you if it is locked, and
`movedx()` / `movedy()` give the mouse movement this frame for mouse look. Live 3D draws a sky gradient, soft clouds, a glowing sun and distance haze for far shapes. It culls hidden box faces, shades each face by the sun direction, caches colors and draws spheres as smooth shaded circles, so the same scene needs much less drawing work. Only one picture is drawn for each screen refresh, even when the game must run several logic steps on a slow frame.
Try `realscript examples/oceancity.rs run` for a 3D open-world city demo with
a 400 by 400 island, downtown towers with banded windows, glass storefronts, colored awnings, wall piers and roof details, sandy beaches with shore foam and moving waves, parks and docks, wide streets with lane lines, stop lines and zebra crossings, sidewalks with lamps, moving traffic, pedestrians with walking and panic animations, a main menu, a pause menu (Ctrl+U) with Resume, Restart and Main Menu, 15 guns with tracers, muzzle flash, reload and explosive rounds, cars that knock people into ragdoll physics and debris, boats, 14 enterable buildings with gold doors, a zoomed minimap and a full map (M) where you click to set a waypoint with a 3D beacon and distance counter. Near objects get more detail than far objects to keep the game smooth.

`renderfps = 200` sets the display frame rate (1 to 500). A live 3D game keeps its
game steps at `fps` speed, and the engine draws smooth frames at `renderfps` by
moving the camera a little between game steps. Ocean City uses `fps = 60` and
`renderfps = 200` for smooth 200 fps drawing.

Read `RealScript-Guide.md` section 5 for Studio, and section 8 for the game
engine.

## Make an app (offline)

```
realscript compile hello.rs
realscript compile examples/world3d.rsp
```

This makes a folder `hello_app` (or `world3d_app`) with:

- `hello.exe` - Windows app. For a game or Studio project it runs your game in
  its own window and needs no browser. For a page (`gui = enabled`) it shows the
  page in an app window (no tabs, no address bar).
- `hello_Setup.exe` - Windows installer. Makes Desktop and Start Menu shortcuts.
- `hello-linux.tar.gz` - Linux app. Unpack it, run `sh install.sh`, then type `hello`.
- `hello.apk` - Android app. Copy it to your phone and open it.
- `hello.html` - the page itself. On Linux, games and pages open in a browser window.

The compiler needs no internet and no other tools. It uses the `compiler` folder
that comes with RealScript. Read section 4 of `RealScript-Guide.md` for details.

## Script commands

```
gui = enabled                  make a page
text(1) Hello                  add a text line (number 1-100000 sorts it)
fetchimage(2) https://.../a.png  add an image (number 1-100000 sorts it)
game = enabled                 make a game canvas
mode = "2d"  or  mode = "3d"   choose the game drawing mode
fullapp = true                 show only the game or app (no heading, no badge)
fps = 60                       game steps per second (1 to 500)
renderfps = 200                display frames per second (1 to 500)
every frame ... end            draw each frame:
                                2D: rect, circle, line, pic, label, clear
                                3D: camera, box, block, rbox, sphere, ground, model, label
math and noise                 clamp(x, a, b), lerp(a, b, t), dist(x1, y1, x2, y2),
                                hash(x, y, seed), noise2(x, z, seed), noise3(x, y, z, seed)
input (in a game)              key("left"), keypressed("space"), mousex(), mousey(),
                                mousedown(), clicked(), rightclicked(), rightdown(), wheel()
                                screenwidth(), screenheight() (canvas or window size)
                                lockmouse(), unlockmouse(), locked()
                                movedx(), movedy() (mouse look, in game pixels)
text = readfile("C:/Users/me/Test.txt")   read a local file or an http/https link ("" on error)
readfile("https://example.com/")       read a web page as text
n = writefile("out/notes.txt", text)   write or replace a file, makes folders, gives bytes or -1
writefile("out/log.txt", line, "append")  add a line to the end of a file
out = run("dir", "C:/my/project")      run a terminal command and get its output (alias: shell)
n = fetchfile("http://...", "file")   download a file (http only)
ok = fetchaudio("http://...", "song") download and check a sound file
ok = fetchvideo("http://...", "clip") download and check a video file
savefile("notes.txt", text)    save text as a file (live game window or page)
asktext("File name?", "a.rs")  text box (live game window or page)
openfile()  filedone()         open a file, then check when it is ready (live game)
filetext()  filename()         text and name of the opened file (live game)
clipcopy(text)  pasted()       clipboard copy and paste text (live game)
playsound("coin.wav")          play a WAV/MP3 sound in a live game (path or http/https link)
stopsound()                    stop the sound
webview("page.html", x, y, w, h)  open a small browser view over the game
webviewclose()                 close the small browser view
mobilecontrols = true          touch controls on Android only: joystick, JUMP, SHOOT
mobilebutton("E", 700, 500, 34, "e")  add a round touch button on Android at game point x, y
mobile()                       true on Android, false on other systems
say "Hello"                    print a line
name = ask("Name?")            ask a question
if ... else ... end            choose
repeat 10 times ... end        loop
for i from 1 to 10 ... end     count
command name(a) ... end        make your own command
```

Read `RealScript-Guide.md` for the full language, built-in commands, the game
engine, RealScript Studio, extensions, and RealScript Agent.

## New example games and apps (1.9.0, 1.10.0 and 1.11.0)

Run any of them with `realscript examples/<name>.rs run`. Every one has
`fullapp = true` where it makes sense, is short to read, and is easy to change.

| Kind | Examples |
|---|---|
| 2D games | `snake.rs`, `flappy.rs`, `breakout.rs`, `spaceinvaders.rs`, `dodge.rs`, `tictactoe.rs`, `memorymatch.rs`, `rockpaperscissors.rs`, `hangman.rs`, `simon.rs`, `puzzle15.rs`, `minesweeper.rs`, `soundboard.rs` (new in 1.10.0, plays WAV sounds from `examples/sounds/`) |
| 2D apps and pages | `paint.rs`, `calculator.rs`, `clock.rs`, `todolist.rs`, `quiz.rs`, `weatherpage.rs`, `portfoliopage.rs`, `invitation.rs` |
| 3D games and worlds | `spacerun.rs`, `towerclimb.rs`, `racer.rs`, `blockcraft.rs`, `solar.rs`, `fpsrange.rs`, `roller.rs`, `maze3d.rs`, `flyover.rs`, `island.rs` |
| Castle Realm (new in 1.15.4) | `castle_realm.rs` (voxel castle diorama game: cliffs, waterfalls, round stone tower, castle gate, stone bridge, pines, floating islands, clouds and a walking hero; Esc opens the Main Menu and Settings) |
| 3D sandbox and open city (new in 1.11.0) | `blockverse.rs` (original voxel sandbox: endless seeded terrain, trees, water, mining, building, inventory, day and night), `metro.rs` (original open-world city: cars, carjacking, traffic, pedestrians, shooting, wanted police, delivery jobs, minimap, CityNet browser view from `web/metro_phone.html`) |

These two new games are original games made with RealScript. They are not
one-to-one copies of Minecraft or GTA V. Read section 16 of `RealScript-Guide.md`
for what they can do and their limits.

Try also the older ones: `examples/pong.rs`, `examples/editor.rs`,
`examples/oceancity.rs` and `examples/world3d.rsp`.

## Android notes

The Android app runs single `.rs` files with the same engine, inside a WebView
terminal. It supports `say`, variables, lists, loops, `if`, commands, math, and text
commands. `gui` and `game` pages are skipped on Android, and `ask(...)` returns
empty text. Use **Save .rs** and **Files** to keep and open your scripts, and
**Open .rs** to load a file from your phone. Games inside compiled Android
apps can show touch controls when the script sets `mobilecontrols = true`.
