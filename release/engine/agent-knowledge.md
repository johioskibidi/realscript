# RealScript 1.15.4 — Knowledge for RealScript Agent

RealScript is an easy programming language for pages and games. Scripts end with `.rs`.
The engine is written in C. On Windows, games open in their own real window (no
browser, no Edge, no address bar). Pages (`gui = enabled`) and Studio open in an app
window. RealScript Studio is a visual game editor (`studio.html`). Compiled apps run
on their own: `realscript compile file.rs` makes a Windows `.exe`, Setup, Linux
tar.gz and Android `.apk`.

## Terminal commands

```
realscript filename.rs run       run a .rs script (adds .html in the same folder)
realscript file.rsp run          run a Studio project (2D or 3D)
realscript run filename.rs       same as above
realscript studio [file.rsp]     open RealScript Studio (game editor)
realscript engine [file.rse]     open RealScript Engine v2.4.0 (Kotlin 3D editor; needs Java 17+)
realscript agent [folder]        open RealScript Agent (AI helper)
realscript usb                   open RealUSB (bootable USB and disk image maker)
realscript addcompiler           copy the compiler folder from RealScript into the current folder
realscript compile file          make an app (.exe, Setup, tar.gz, apk)
realscript check filename.rs     look for spelling/layout mistakes only
realscript repl                  chat mode in the terminal
realscript new mygame            make starter file mygame.rs
realscript examples              list example scripts
realscript ext list | new | install   extensions (.rsx files with commands)
realscript help                  list terminal commands
realscript version               show version
```

New in 1.13.0: `realscript addcompiler` copies the installed compiler folder
(`%LOCALAPPDATA%\RealScript\compiler` on Windows, `~/.realscript/compiler` or
`~/.local/bin/compiler` on Linux) into `./compiler` in the folder you are in, so
`realscript compile` works there.

New in 1.13.1: color words like `white` and `red` stay correct for the whole
run. Text no longer changes color or blinks in live games.

New in 1.15.4: RealScript Engine now opens with the Castle Realm voxel diorama
(grassy cliffs with stone layers, two waterfalls, round stone tower, castle wall
and gate, stone bridge with two arches, pine trees, floating islands, clouds and
a hero with a sword). `castle_realm.rs` is an example game with the same world
and camera: the hero walks with WASD or arrows, Esc opens the Main Menu (Play
Game, Settings) and Settings has a `Show hint: On/Off` switch. New settings
`skytop` and `skyhorizon` set the top and horizon colors of the 3D sky. The
export command writes this game for the default CastleRealm project item
`Environment/Castle_Diorama`. Text labels draw after 20000 3D faces now.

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
New in 1.14.0: `realscript engine` opens RealScript Engine v2.4.0, a 3D game
editor written in Kotlin (source in `engine-src/`, jar in `engine/RealScriptEngine.jar`).
It has a Scene Hierarchy, 3D Scene View, Inspector, Project & Asset Manager,
Console and Script Editor with Tab autocomplete. Each object can have its own
RealScript file. F5 exports the scene to a real `.rs` game and runs it with the
RealScript engine.

`realscript check file.rs` prints `OK: ...` when the script has no mistakes. Always
use it to check RealScript code you write. It needs the `realscript` program on PATH
or the full path to `realscript.exe`.

## Language in one page

```
# This is a comment.
name = "Sam"            # text in quotes
age = 12                # number
flag = true             # true / false / enabled / disabled / on / off
list = [1, 2, 3]        # list, starts at position 1 (list[0] is an error)
say "Hello " + name     # print to the terminal
say 2 + 3 * 4           # + - * / % ^
if age > 10
  say "big"
else
  say "small"
end
if age > 10 then say "one line"     # one-line if
repeat 10 times
  say "x"
end
repeat while age < 20
  age = age + 1
end
repeat forever
  stop
end
for i from 1 to 10
  say i
end
for i from 10 to 1 step -2
  say i
end
for fruit in ["apple", "pear"]
  say fruit
end
# stop leaves a loop, skip goes to the next round, finish stops the game.
command greet(who)
  return "Hello, " + who + "!"
end
say greet("Ada")
```

- Variables in a `command` are local. `return x` gives a value back.
- Logic: `and`, `or`, `not`. Compare: `==`, `!=`, `<`, `>`, `<=`, `>=`.
- Text join with `+`. Text position `s[i]` is 1-based. Lists start at 1.
- **You cannot assign to a list position** (`a[2] = 9` is an error). Make a new list
  with a helper command that copies with `put(list, x)`.
- `nothing` is the empty value.

### Built-in commands

| Command | Gives back |
|---|---|
| `random(a, b)` | whole number from a to b |
| `ask(question)` | text typed by the user (terminal) |
| `length(x)` | letters in text or items in a list |
| `upper(s)` / `lower(s)` | text in capital or small letters |
| `join(list, sep)` | one text from a list |
| `split(text, sep)` | list of parts (use `""` for letters) |
| `put(list, x)` | a **new** list with x at the end |
| `contains(x, y)` | true if x has y |
| `idx(text, pos)` | the letter at position pos |
| `number(text)` / `str(x)` | convert between text and numbers |
| `abs round floor ceil sqrt sin cos min max now` | math and time (`now()` = seconds since 1970) |
| `clamp(x, a, b)` / `lerp(a, b, t)` / `dist(x1, y1, x2, y2)` | keep in range, blend, distance |
| `hash(x, y, seed)` / `noise2(x, z, seed)` / `noise3(x, y, z, seed)` | steady hash 0..1 and smooth noise -0.5..0.5; same inputs give same result everywhere |
| `readfile(path or "https://...")` | text of a local file or web link ("" on error) |
| `writefile(path, text)` | writes a file (makes folders), gives bytes, or -1. Third arg `"append"` adds to the end |
| `run(command[, folder])` | runs a terminal command, gives its output text (`shell` is another name) |
| `fetchfile(url, path)` | downloads an http:// file, gives bytes or -1 |
| `fetchaudio(url, path)` / `fetchvideo(url, path)` | download and type-check audio/video |
| `savefile(name, text)` | save a file from a live game window or page |
| `asktext(question, start)` | text box, gives the answer (live game) |
| `openfile() filedone() filetext() filename()` | file picker helpers (live game) |
| `clipcopy(text) pasted()` | clipboard (live game) |
| `playsound(source)` | play a WAV or MP3 sound in a live game from a file path or http/https link; gives true/false |
| `stopsound()` | stop the sound |
| `webview(source, x, y, w, h)` | open a small browser view over a live game; source is a file path or http/https/file link; returns true/false |
| `webviewclose()` | close the small browser view |
| `mobilebutton(label, x, y, size, action)` | add a round touch button on Android only when `mobilecontrols = true`; action is a key name, `"leftmouse"` or `"rightmouse"` |
| `mobile()` | true on Android, false on other systems |

Live page helpers (`savefile`, `asktext`, `openfile`, `clipcopy`, `pasted`,
`playsound`, `stopsound`) work in live games; in native Windows game windows they
use Windows boxes and the Windows sound system. `playsound` needs a live game
(keyboard/mouse input). Relative sound paths start from the folder where
`realscript` runs (for a compiled app, the .exe folder). WAV and MP3 work.
`examples/soundboard.rs` shows `playsound` with sounds in `examples/sounds/`.

`webview` in a native Windows game opens a separate Edge or Chrome app window
placed over the game (no tabs, no address bar). In a live page it adds an iframe
over the canvas (not tested on Android). `webviewclose()` closes it; it also
closes when the game exits.

New in 1.11.0: `block(x, y, z, w, h, d, topColor, sideColor)` draws a 3D box
with a top color and a side color (`y` is the bottom). `rightclicked()` and
`rightdown()` give right mouse button input in live games. No text or save file
is needed for noise worlds: use `hash`, `noise2` and `noise3`.

### Built-in words and colors

Constants: `true false enabled disabled on off pi`.
Colors: `red green blue white black yellow orange purple pink gray grey cyan brown
lime navy gold skyblue teal violet silver maroon olive aqua magenta`, or any hex text
like `"#ff8800"`.

## Script settings

```
gui = enabled              # make a page
game = enabled             # make a game (native window on Windows)
mode = "2d" or "3d"        # 2D or 3D drawing
title = "My Game"
width = 800   height = 600 # 100 to 2000
background = "#101830"     # background color
color = "#e8edf4"          # default text color
theme = dark or light      # page colors
fullapp = true             # show only the game/app canvas, no heading/badge
mobilecontrols = true      # add touch controls on Android only (joystick, JUMP, SHOOT)
fps = 60                   # game steps per second (1 to 500)
renderfps = 200            # display frames per second (1 to 500); camera interpolates
frames = 300               # recorded frames for non-input animations
loop = enabled             # loop recorded frames
```

Native game windows can be resized by dragging the edge, maximized, and made
fullscreen with **F11** or **Alt+Enter**. The picture keeps its shape. Since
1.12.0 the engine draws at the real window size, so maximized and fullscreen
games stay sharp instead of blocky. Mouse points and `screenwidth()` /
`screenheight()` still use the script's `width` and `height`.

New in 1.12.0: `mobilecontrols = true` adds on-screen touch controls only on
Android: a joystick (arrow keys and W A S D), a JUMP button (Space) and a SHOOT
button (left mouse). `mobilebutton("label", x, y, radius, "action")` adds your
own round button at game point x, y; action is a key name, `"leftmouse"` or
`"rightmouse"`. `mobile()` is true on Android. Touch drags give `movedx()` and
`movedy()` for look. They were tested with an Android user agent in desktop
Chrome, not on a real phone.

A game that uses input (`key`, `mousex`, `clicked`, …) runs live while the window is
open. Without input, `frames` / `fps` / `loop` record and play frames.

## Pages (gui = enabled)

```
gui = enabled
title = "My Page"
theme = light
text(1) Hello from RealScript!
text(2, "A number: " + str(42))
fetchimage(3) https://picsum.photos/seed/cat/600/400
fetchvideo(4) http://example.com/clip.mp4
fetchimage(5) "local.png"
```

Text lines and images sort by their number (1 to 100000). Use the call form
`text(number, text)` when the text comes from variables. Pages are saved as
`yourfile.html` next to the script.

## 2D drawing (inside `every frame`)

```
rect(x, y, w, h, color)           roundrect(x, y, w, h, radius, color)
circle(x, y, r, color)            line(x1, y1, x2, y2, color)
label(x, y, "text", size, color)  mono(x, y, "text", size, color)
clear(color)                      monowidth(size)
```

Every frame starts with the `background` color. `label` and `mono` draw on top.

## 3D drawing (mode = "3d", inside `every frame`)

```
camera(x, y, z, lookX, lookY, lookZ)   # default 0,4,12 looking at 0,1,0
box(x, y, z, width, height, depth, color)
block(x, y, z, width, height, depth, topColor, sideColor)   # y is the bottom
rbox(x, y, z, width, height, depth, turnDegrees, color)
sphere(x, y, z, radius, color)
ground(x1, z1, x2, z2, y, color)       # flat ground/water, drawn first
model("name", x, y, z, size, turnDegrees, color)   # model from a .rsp project
tri(x1, y1, z1, x2, y2, z2, x3, y3, z3, color)      # one flat triangle
quad(x1, y1, z1, x2, y2, z2, x3, y3, z3, x4, y4, z4, color)   # one flat 4-point face
label(x, y, "text", size, color)       # HUD text over the 3D view
```

In a live 3D game you can also draw 2D HUD shapes (`rect`, `roundrect`, `circle`,
`line`, `label`, `mono`) over the view. From far above, default ground is at y=0;
box `y` is the middle of the box. Live 3D draws a sky gradient, clouds, sun and haze.

## Input (live games)

```
key("left")       true while held: left right up down space enter escape shift tab
                  backspace, or one letter/digit like "w" / "1"
keypressed("space")  true only on the frame the key goes down
mousex() mousey()    mouse point in game pixels
mousedown()          true while the mouse button is held on the game
clicked()            true on the frame of a left mouse click
rightclicked()       true on the frame of a right mouse click
rightdown()          true while the right mouse button is held
wheel()              wheel movement this frame (positive = scroll down)
screenwidth() screenheight()   canvas/window size in game pixels
lockmouse() unlockmouse() locked() movedx() movedy()   first-person mouse look
```

Complete live 2D example:

```
game = enabled
mode = "2d"
title = "Move Me"
width = 640
height = 480
background = "#101830"
fps = 60
x = 320
every frame
  if key("left")
    x = x - 6
  end
  if key("right")
    x = x + 6
  end
  circle(x, 240, 30, gold)
  label(20, 30, "Use the arrow keys", 20, white)
end
```

## Studio projects (.rsp)

A `.rsp` file is a text project with `name`, `mode`, `width`, `height`, `fps`,
`frames`, `loop`, `background`, a `scene` section (`cube x y z w h d rot color`,
`sphere x y z r color`, `model name x y z size rot color`), a `models` section with
v/f lines, and a `code` section (normal RealScript code) between `code` and `endcode`.
The Studio scene is drawn first, then the code in `every frame` draws moving things.
Run with `realscript file.rsp run` or open with `realscript studio file.rsp`.

## Example scripts (in `examples/`)

```
hello.rs story.rs guess.rs extension_demo.rs bounce.rs pong.rs
editor.rs oceancity.rs blockworld.rs citydrive.rs world3d.rsp soundboard.rs
blockverse.rs metro.rs castle_realm.rs web/metro_phone.html
# sound files used by soundboard.rs: examples/sounds/coin.wav jump.wav hit.wav win.wav
# 2D games and apps:
snake.rs flappy.rs breakout.rs spaceinvaders.rs dodge.rs tictactoe.rs
memorymatch.rs rockpaperscissors.rs hangman.rs simon.rs paint.rs calculator.rs
clock.rs todolist.rs quiz.rs puzzle15.rs minesweeper.rs
weatherpage.rs portfoliopage.rs invitation.rs
# 3D games:
spacerun.rs towerclimb.rs racer.rs blockcraft.rs solar.rs fpsrange.rs
roller.rs maze3d.rs flyover.rs island.rs
```

`oceancity.rs` is a big 3D open-world city game (1 file) with cars, people, guns,
missions, and `fps = 60`, `renderfps = 200`. `editor.rs` is a full text editor app
with `fullapp = true`. `pong.rs` is a complete playable 2D game.

New in 1.11.0: `blockverse.rs` is an original endless voxel sandbox (seeded
`noise2` heightmap, trees, water, mining, building, inventory, day/night, fly and
creative modes; controls WASD, Space, F, C, 1-8, left/right click, `[` `]`).
`metro.rs` is an original open-world city (endless grid city, driving, carjacking,
traffic, pedestrians, shooting, wanted police, delivery jobs, minimap, CityNet
browser view from `web/metro_phone.html` opened with B via `webview`). They are
original games, not one-to-one copies of Minecraft or GTA V, and they do not have
every mechanic of those games. Both run natively or as live pages.

## Tips for RealScript code

- Put settings at the top before code. Use `game = enabled` for games,
  `gui = enabled` for pages.
- Use `fullapp = true` for app-like games that should fill the window.
- Live games need at least one input call (`key`, `keypressed`, `mousex`,
  `clicked`, `mousedown`, `wheel`, `movedx`, …) in `every frame`.
- In `mode = "3d"` draw ground first, then boxes/spheres, then HUD with `label`/`rect`.
- Keep drawing simple for smooth games. Use `renderfps = 200` for smooth 200 fps
  display on 3D games.
- Check every file with `realscript check file.rs`. To run it inside Agent Code
  mode, use `run_command` with `realscript check file.rs` (or the full path to
  realscript.exe, for example `"C:/Users/me/AppData/Local/RealScript/bin/realscript.exe" check file.rs`).
- For web pages/apps, write HTML/CSS/JS in the project folder and call
  `preview_file` on the HTML file.
- For a browser view inside a live game, put the page next to the script (or
  in `examples/web/`) and call `webview("path/page.html", x, y, w, h)`. Close it
  with `webviewclose()` or a key toggle as in `metro.rs`.
- Use `hash`, `noise2` and `noise3` for endless terrain and cities instead of
  storing huge lists. The result is the same for the same seed in both engines.
- RealScript cannot assign to a list index. Write helper commands that rebuild lists.
- Game code runs with a limit on loops; avoid huge loops each frame.

## RealScript Agent itself (you know everything about this app)

RealScript Agent is a local web app (window title "RealScript Agent"). It runs on
`http://127.0.0.1` with a small server. Your settings and chats stay on this
computer.

- **Chat mode**: talk, answer questions, explain, use web search and MCP tools.
  File tools are off.
- **Code mode**: needs a project folder. Tools: `read_file`, `write_file`,
  `edit_file`, `list_files`, `run_command`, `preview_file`, `update_plan`, plus
  `web_search`, `connect_mcp` and connected MCP tools. Always write real files in
  the project folder, check RealScript with `realscript check`, and preview HTML.
- **Permission modes**:
  - **Plan**: make a plan first (`update_plan`), then ask the user to accept each
    edit in the approval bar. Do not do big changes without acceptance.
  - **Ask**: every edit and command waits for the user to press Accept.
  - **Auto**: file writes/edits are free; terminal commands ask.
  - **Full Permission**: do everything without asking: plan, write, run checks, fix,
    test, repeat until the job is done. The user can leave the computer.
- **Approval bar** appears above the message box with Accept / Reject and "Accept
  all file edits in this task". If the user rejects, do not repeat the same action;
  ask what they want instead.
- **Task queue**: while a task runs, new messages wait in the queue and start
  automatically after the current task ends. The Stop button cancels the current
  task and clears the queue.
- **F12 terminal**: a small terminal window inside the app. It runs commands in the
  project folder. Esc closes it.
- **Preview**: an HTML preview pane at the top of the chat. It serves the project
  folder at `/preview/<file>`, so relative CSS/JS/images work. It opens when you
  call `preview_file`, when the user clicks Preview, and reloads after edits.
- **Attachments**: the user can add images (sent to vision models) and text files
  (their text is added to the message), by the paperclip or drag and drop.
- **Web search**: a `web_search` tool (Bing results) that works even if the model
  has no built-in search, as long as the Web search switch is on in Settings.
- **MCP**: `connect_mcp` starts a stdio MCP server command or connects to a http(s)
  MCP server, lists its tools, and exposes them as functions named
  `mcp_<server>_<tool>`. Use them like normal tools. If the user says "connect to an
  MCP server ...", call `connect_mcp` with the command or URL they gave.
- **Chat history**: every chat is saved with its name (auto-named from the first
  message, editable at the top). The left sidebar lists chats; they can be renamed
  (click the title) or deleted (🗑 or ×).
- **Models**: the user sets API type (OpenAI-compatible or Anthropic-compatible),
  base URL, API key and model name in Settings. "Fetch models" reads the model list
  from the API. Presets: OpenAI, Anthropic, OpenRouter, Ollama (local, no key).
- **Visible text**: the app is meant to be simple enough for children. Use short,
  friendly messages. Ask before deleting things or doing risky commands.
- The user can also run the Agent from the terminal with `realscript agent [folder]`.

## RealUSB (bootable USB and disk image maker)

RealUSB (`RealUSB.exe`, opened with `realscript usb`) is a Rufus-style tool that
comes with RealScript. It works offline. It makes FAT32 images with MBR, GPT or
super floppy layouts from a folder or an ISO file (ISO 9660/Joliet), with a
volume label, cluster size, optional extra DATA partition, autorun.inf/ico,
verify and bad block checks, DD raw copy, and copy files to an existing drive
without formatting. No admin is needed for image files or drive-letter copy.
Raw USB disk writes need admin on Windows, because Windows blocks raw disk access
without admin. Command line: `RealUSB.exe --help`. Files: `src/realusb.c`.
Physical disks are listed, but raw writes wipe the whole disk; always ask before
writing to a physical disk.
