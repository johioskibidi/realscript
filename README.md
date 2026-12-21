# RealScript 1.8.8

RealScript is an easy programming language for pages and games. Scripts are
files that end with `.rs`. The language has its own game engine, written in C.
On Windows, games open in their own real window: RealScript draws the 2D and 3D
frames itself and reads the keyboard and mouse itself. No browser, Edge or
WebView is needed for a game. Pages (`gui = enabled`) and RealScript Studio still
open in an app window. No Python or other language runs your scripts. RealScript also comes with
**RealScript Studio**, a visual game editor where you can import 3D models,
build a 3D scene, and save a project as a `.rsp` file.

## What is in this folder

| File | What it is |
|---|---|
| `RealScriptInstaller.exe` | Windows installer. Adds `realscript` to PATH so it works in every terminal, and installs the engine and Studio editor. |
| `realscript.exe` | The RealScript engine for Windows (64-bit). Games open in their own window, with no browser. |
| `realscript` | The RealScript engine for Linux (64-bit). |
| `compiler/` | Files the `compile` command needs: native Windows app host (`stub-win.exe`), Linux engine copy, APK template. Keep it next to `realscript`. |
| `engine/` | The RealScript Studio editor (`studio.html`). It comes with RealScript. Do not delete it. |
| `install.sh` | Linux and macOS installer. Copies the engine, compiler and Studio editor to `~/.local/bin` and `~/.realscript`. |
| `Realscript.apk` | Android app. Type `.rs` code in the terminal and tap Run. |
| `RealScript-Guide.md` | The full guide: every command, pages, 2D and 3D games, Studio, extensions. |
| `examples/` | Example `.rs` scripts, a playable Pong game (`pong.rs`) and a 3D Studio project (`world3d.rsp`). |
| `extensions/` | An example extension (`extra.rsx`) with new commands. |
| `RealScript-Release.zip` | All of these files in one zip. |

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
realscript studio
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
realscript run filename.rs     the same
realscript studio [file.rsp]   open the game editor: import 3D models, make projects
realscript compile file        make apps from a .rs file or .rsp project:
                               Windows .exe + Setup, Linux tar.gz, Android .apk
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
flat ground or water rectangle drawn under everything. `lockmouse()` locks the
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
                                3D: camera, box, rbox, sphere, ground, model, label
input (in a game)              key("left"), keypressed("space"), mousex(), mousey(),
                                mousedown(), clicked(), wheel()
                                screenwidth(), screenheight() (canvas or window size)
                                lockmouse(), unlockmouse(), locked()
                                movedx(), movedy() (mouse look, in game pixels)
n = fetchfile("http://...", "file")   download a file (http only)
ok = fetchaudio("http://...", "song") download and check a sound file
ok = fetchvideo("http://...", "clip") download and check a video file
savefile("notes.txt", text)    save text as a file (live game window or page)
asktext("File name?", "a.rs")  text box (live game window or page)
openfile()  filedone()         open a file, then check when it is ready (live game)
filetext()  filename()         text and name of the opened file (live game)
clipcopy(text)  pasted()       clipboard copy and paste text (live game)
say "Hello"                    print a line
name = ask("Name?")            ask a question
if ... else ... end            choose
repeat 10 times ... end        loop
for i from 1 to 10 ... end     count
command name(a) ... end        make your own command
```

Read `RealScript-Guide.md` for the full language, built-in commands, the game
engine, RealScript Studio, and extensions.

## Android notes

The Android app runs single `.rs` files with the same engine, inside a WebView
terminal. It supports `say`, variables, lists, loops, `if`, commands, math, and text
commands. `gui` and `game` pages are skipped on Android, and `ask(...)` returns
empty text. Use **Save .rs** and **Files** to keep and open your scripts, and
**Open .rs** to load a file from your phone.
