# RealScript — The Complete Guide

RealScript is a very easy programming language. It makes pages and small games with
plain words. You write a script in a file that ends with `.rs`. Then you run it in
your terminal with one short command.

RealScript has its own engine, written in C. No Python, JavaScript, Ruby or other
language runs your scripts. On Windows, games open in their own real window and
need no browser: the engine draws the 2D and 3D frames itself and reads the
keyboard and mouse itself. Pages (`gui = enabled`) and RealScript Studio still
open in an app window that shows a little HTML and JavaScript.

---

## 1. Install RealScript

### Windows

1. Open the `release` folder.
2. Double-click **RealScriptInstaller.exe**.
3. Close the window when it says "RealScript is ready".
4. Open a **new** terminal (Command Prompt or PowerShell).
5. Type `realscript help` and press Enter.

The installer copies RealScript to `%LOCALAPPDATA%\RealScript` and adds it to your
PATH. After that, the command `realscript` works in every folder.

The installer also copies the game engine and the RealScript Studio editor (the
`engine` folder). Open the editor with `realscript studio`.

You can also skip the installer. Open a terminal in the `release` folder and type
`.\realscript.exe help`.

### Linux and macOS

1. Open a terminal in the `release` folder.
2. Type `sh install.sh`.
3. Open a new terminal.
4. Type `realscript help`.

Or run it in place: `./realscript help`.

### Android

1. Copy `Realscript.apk` to your phone.
2. Tap it and allow install from this source.
3. Open **RealScript**. Type code in the box and tap **Run**.
4. Use **Open .rs** to load a `.rs` file and **Save .rs** to keep your code.

---

## 2. Your first script

Make a file called `hello.rs`:

```
say "Hello, world!"
gui = enabled
title = "My first page"
text(1) Hello from RealScript!
```

Run it:

```
realscript hello.rs run
```

You see `Hello, world!` in the terminal. A page opens in an app window (Edge or
Chrome, with no tabs and no address bar) with the
title and the text line. The page is also saved as `hello.html` next to your script.

A game is different. On Windows, a game opens in its own native RealScript
window with no browser. See section 8.

---

## 3. Terminal commands

| Command | What it does |
|---|---|
| `realscript filename.rs run` | Run a `.rs` script. A game opens in its own window on Windows (no browser). A page opens in an app window. |
| `realscript run filename.rs` | The same as above. |
| `realscript check filename.rs` | Only check for mistakes. Does not run the script. |
| `realscript repl` | Chat mode. Type one line of code and see the result at once. |
| `realscript new mygame` | Make a new starter file `mygame.rs`. |
| `realscript help` | List all terminal commands and all script commands. |
| `realscript version` | Show the version. |
| `realscript examples` | List the example scripts that come with RealScript. |
| `realscript compile filename.rs` | Make an app from your script: Windows .exe + Setup, Linux tar.gz, Android .apk. See section 4. |
| `realscript addcompiler` | Copy the RealScript `compiler` folder into the folder you are in, so `realscript compile` works there (new in 1.13.0). |
| `realscript studio` | Open RealScript Studio, the game editor: build a 3D scene, import `.obj` models, write game code, save a `.rsp` project. See section 5. |
| `realscript engine [file.rse]` | Open RealScript Engine v2.4.0 (updated in 1.15.4), the Kotlin 3D game editor: Scene Hierarchy, 3D Scene View, Inspector, Project & Asset Manager, Console and Script Editor with Tab autocomplete. Each object can have its own RealScript script. Press F5 to run the preview in the RealScript engine. Open loads `.rse` and `.rsp` projects. Drag the colored arrows to move, rotate or scale along one axis. Make many scripts with the + button on the Script Editor tab row. Run .rse projects with `realscript game.rse run`. Needs Java 17 or newer. |
| `realscript agent [folder]` | Open RealScript Agent, the AI helper. Give a folder to set the project at once. The alias `realscript ai` does the same. See section 14. |
| `realscript usb` | Open RealUSB, the bootable USB and disk image maker. It works offline and makes MBR, GPT or super floppy FAT32 images and drives. See section 15. |
| `realscript file.rsp run` | Run a RealScript Studio project (a 2D or 3D game). |
| `realscript game.rse run` | Run a RealScript Engine project. The command `realscript run game.rse` works too. |
| `realscript compile file.rsp` | Make apps from a Studio project. It makes the same files as for a `.rs` script. |
| `realscript ext list` | List all commands: built-in ones and the ones from your extensions. |
| `realscript ext new boom` | Make a new extension file `extensions/boom.rsx`. |
| `realscript ext install myext.rsx` | Install an extension so it works in every folder. |

Tip: set the environment variable `REALSCRIPT_NO_OPEN=1` to stop a page from
opening its app window or browser. The page is still saved as a `.html` file.
Games on Windows ignore this and open their own native window.

---

## 4. Make an app: `realscript compile`

`realscript compile filename.rs` turns your page, game or Studio project (`.rsp`)
into real app files.
It works **offline**. You do not need Python, Android Studio, or any other tool.
Everything it needs is in the `compiler` folder next to `realscript`.

If `compile` says it can not find the compiler part, run this in your project
folder (new in 1.13.0):

```
realscript addcompiler
```

It copies the compiler folder from `%LOCALAPPDATA%\RealScript\compiler` into a
`compiler` folder in the folder you are in. On Linux it copies from
`~/.realscript/compiler` or `~/.local/bin/compiler`. Then `realscript compile`
finds the compiler there. Run it again in another folder if you need it there
too.

```
realscript compile hello.rs
```

It makes a folder `hello_app` next to `hello.rs` with these files:

| File | What it is |
|---|---|
| `hello.exe` | Windows app. Double-click it. A game runs in its own window with no browser. A page shows in an app window (no tabs, no address bar). |
| `hello_Setup.exe` | Windows installer for the app. It copies the app to `%LOCALAPPDATA%\Programs\hello` and makes a Desktop shortcut and a Start Menu shortcut. |
| `hello-linux.tar.gz` | Linux app. Unpack it with `tar xzf hello-linux.tar.gz`, then run `sh install.sh`. Start it from the app menu or type `hello`. |
| `hello.apk` | Android app. Copy it to your phone and open it. It shows your page full screen. |
| `hello.html` | The page itself. |

When compile starts, it asks two questions in the terminal:

```
App name [hello]: My Game
Android package name [com.example.hello]: com.example.myapp
```

- **App name** is the name shown for the app on Android. Press Enter to use the
  file name.
- **Android package name** is the app ID on Android, like `com.example.test`. Use
  letters, digits and dots. Press Enter to use `com.example.<filename>`.

The file names come from the script name: `mygame.rs` (or `mygame.rsp`) makes
`mygame.exe`, `mygame_Setup.exe`, `mygame-linux.tar.gz` and `mygame.apk`.

### What the game app is

A game (`game = enabled`), or a Studio project with 3D scene objects, is a
native Windows app. Double-click `mygame.exe`: it opens its own real window and
runs your game there. The RealScript engine draws the 2D or 3D frames in the
window itself. It reads the keyboard and mouse itself. No browser, no Edge and
no WebView is used, so it works on a PC without Edge.

The same native window opens when you run `realscript mygame.rs run` or
`realscript mygame.rsp run` for a game.

In a native game window, `savefile`, `asktext`, `openfile`, `filetext`,
`filename`, `clipcopy`, `pasted` and `ask` work with normal Windows boxes. `pic`
images from `fetchimage` are not drawn in the native window.

The native game window can be resized by dragging its edge and maximized with
its maximize button. Press F11 or Alt+Enter to switch between fullscreen and a
window. The picture keeps its shape and scales to fit the window; mouse clicks
still land on the right place. Since 1.12.0 the engine draws at the real window
size, so the picture stays sharp when the window is maximized or fullscreen.

### What the page app window is

A page (`gui = enabled`) and RealScript Studio still open in an **Edge app
window** (or Chrome, if Edge is not there). It has no tabs, no bookmarks and no
address bar. Windows 10 and Windows 11 already have Edge, so this works without
an install.

The Linux app tries Chromium, Chrome, and Microsoft Edge as an app window. If
none is found, it opens the page in the normal browser. Games on Linux use the
page in a browser window. The Android app uses a WebView.

### What is inside the .exe and the .apk

- A game's `.exe` is a small native Windows program. It holds the RealScript
  engine, the native window renderer and your game script (or `.rsp` project)
  at the end of the file. It runs your script live in its own window and starts
  no browser.
- A page's `.exe` is the same host program with your finished HTML page added
  to the end of the file. It shows the page in an Edge or Chrome app window.
- The `.apk` is a small Android WebView app with your finished page in
  `assets/app.html`. It opens the page directly when you start it. The WebView
  is the only browser part; the rest is a normal Android app.
- The `.tar.gz` holds the RealScript engine with your page added to the end,
  plus `install.sh` and `README.txt`. On Linux, games and pages open in a
  browser window.

### Limits of compiled apps

- A page (`gui = enabled`) is recorded when you compile. The app shows the same
  page every time. It does not run `say` or `ask` again; those are terminal
  things.
- On Windows, a game app carries your game script and runs it in its own
  native window. A game that uses keyboard or mouse input (see section 8) runs
  live, so the app reads the keyboard and mouse. A game without input plays
  the frames that were recorded at compile time.
- Inside a game app, `say` has no terminal to print in, and `ask` shows a
  Windows dialog box.
- The Linux package and the Android app play the finished page. Live input
  games keep their game code in the page and run it in the browser or WebView.
- `hello_Setup.exe` works for the current user only. It does not ask for
  administrator rights.
- Images that start with `https://` need the internet. The app itself works
  offline.
- The Android app is signed with the RealScript key. Android 11 and newer
  accept it because it asks for an older target version. If your phone blocks
  the install, allow "install unknown apps" for your file manager.

### If compile says a file is missing

The `compiler` folder must be next to `realscript.exe` (or `realscript`).
The Windows installer and `install.sh` copy it for you. If you move
`realscript.exe` alone, copy the `compiler` folder with it.

## 5. RealScript Studio: the game editor

RealScript comes with a game engine and a visual editor. The editor is called
**RealScript Studio**. It opens in an app window, like your pages and games.

```
realscript studio
```

You can also open a project at once:

```
realscript studio mygame.rsp
```

The Studio window is a page with a little HTML and JavaScript for its buttons
and 3D view. The game code you write and save in a project is still read and
run by the RealScript engine in C.

### What you can do in Studio

- **Import 3D models.** Click **Import 3D model (.obj)**. Pick a Wavefront `.obj`
  file (`.obj` is a common 3D model file type). Studio reads its points and
  triangles and places the model in the scene. It fits the model on the ground
  at size 2. You can then change its **Size**, **Turn**, **Color** and position.
- **Build a scene.** Use **+ Cube**, **+ Sphere** and **+ Model**. Click an
  object in the Scene list to change its numbers. Drag in the 3D view to turn
  the camera, and scroll to zoom.
- **Write game code.** The code box on the right holds normal RealScript code.
  This is where you control the game: movement, rules, camera, and moving
  objects. The scene is drawn first, then your `every frame` code draws on top
  of it each frame.
- **Save a project.** Click **Save .rsp**. A project is one file that ends with
  `.rsp`. It holds the scene, the 3D models, the settings, and the game code.
  Click **Open .rsp** to load it again later.
- **Run the game.**

```
realscript mygame.rsp run
```

  On Windows, the game opens in its own native window with no browser. The same
  project also makes real apps:

```
realscript compile mygame.rsp
```

  That makes `mygame_app/` with the Windows `.exe` and Setup, the Linux
  `tar.gz`, and the Android `.apk`. See section 4.

### Scene objects in a project

A project saves these object types in its scene:

| Object | What it is |
|---|---|
| Cube | A box with X, Y, Z, Width, Height, Depth, Turn (degrees) and Color. |
| Sphere | A ball with X, Y, Z, Radius and Color. |
| Model | An imported `.obj` model with X, Y, Z, Size, Turn (degrees) and Color. |

The 3D world uses these axes: **X** is left and right, **Y** is up, and **Z**
is forward and back. The ground is at Y = 0.

### 2D or 3D: you choose in code

The engine has two drawing modes. You set the mode in your code:

- **2D games** are made with code. Use `mode = "2d"` (or no mode at all) and
  draw with `rect`, `circle`, `line`, `pic`, `label` and `clear`.
- **3D games** use `mode = "3d"`. A Studio project with 3D objects in the scene
  is a 3D game automatically. In code you add and move 3D things with `box`,
  `sphere` and `model`, and you set the view with `camera`.

```
# 3D game code example
game = enabled
mode = "3d"

t = 0
every frame
  t = t + 1
  a = t / 40
  camera(sin(a) * 12, 6, cos(a) * 12, 0, 1, 0)
  sphere(cos(a) * 5, 2, sin(a) * 5, 0.8, gold)
  box(0, 0.8, 4, 1.2, 1.2, 1.2, purple)
end
```

```
# 2D game code example
game = enabled
mode = "2d"
width = 800
height = 600
background = "#101830"
frames = 300
fps = 60
loop = enabled

x = 100
dx = 6

every frame
  x = x + dx
  if x > 700
    dx = 0 - dx
  end
  circle(x, 300, 40, gold)
  label(20, 40, "My 2D game", 28, white)
end
```

Look at `examples/castle_realm.rs` for a Castle Realm voxel diorama game (new in
1.15.4): the same world as the RealScript Engine 3D view, with a round stone
tower, waterfalls, a stone bridge, floating islands, clouds, a walking hero,
a Main Menu (Esc) and Settings. It uses `skytop` and `skyhorizon` to set the sky
colors.

Look at `examples/world3d.rsp` for a full 3D Studio project that uses a model.
Open it with `realscript studio examples/world3d.rsp`, or run it with
`realscript examples/world3d.rsp run`.
Look at `examples/pong.rs` for a playable Pong game that uses the keyboard and
the mouse. Run it with `realscript examples/pong.rs run`.

### Limits of the game engine

- A game that does not use input commands records its frames when you run or
  compile it. On Windows, the app plays those frames in its own native window.
  In a browser page it plays them as an animation.
- A game that uses `key`, `keypressed`, `mousex`, `mousey`, `mousedown` or
  `clicked` runs its game code live: in the native window on Windows, and in
  the page in a browser elsewhere. It reads the keyboard and mouse while it
  plays. See "Keyboard and mouse input" below.
- Sound is simple: `playsound("file.wav")` or `playsound("https://.../sound.mp3")`
  plays a WAV or MP3 file in a live game. `stopsound()` stops it. It needs no
  internet for local files. There is no physics and no collision detection built
  in. You write the game rules in code with numbers, lists, commands and `if`.
- 3D drawing uses flat-shaded triangles in a painter's order. It has no
  shadows, no textures on 3D models, and no transparency.
- Models must be `.obj` files with faces. Studio keeps their points and
  triangles. It does not keep UV maps or materials.

---

## 6. The language in one page

RealScript uses one instruction per line. Many lines are just English words. You do
not need semicolons. Lines that start with `#` are comments for humans.

```
# This is a comment
say "Hi!"                 # print a line
name = "Sam"              # make a variable
age = 7                   # numbers
likes = [1, 2, 3]         # a list
happy = true              # true or false
```

### Text and numbers

- Put text in double quotes: `"hello"`.
- Join text with `+`: `say "Hi " + name`.
- Math: `+ - * / % ^` (`%` is the rest after division, `^` is power).
- Compare with `== != < > <= >=`.
- Combine true/false with `and`, `or`, `not`.
- Lists use `[ ]`. The first item is number **1**: `say likes[1]`.

### Asking questions

```
name = ask("What is your name?")
say "Hello, " + name
```

`ask` prints the question, waits for your answer, and gives the text back.
Use `number(text)` to turn text into a number.

### If

```
if age >= 18
  say "You are a grown up."
else if age >= 13
  say "You are a teenager."
else
  say "You are a child."
end
```

One-line form (no `end` needed):

```
if age > 10 then say "Big kid!"
```

### Loops

```
repeat 5 times
  say "Clap!"
end

repeat while age < 10
  age = age + 1
end

repeat forever
  say "Press Ctrl+C to stop me."
end

for i from 1 to 10
  say i
end

for i from 10 to 1 step -2
  say i
end

for fruit in ["apple", "pear", "plum"]
  say fruit
end
```

Inside a loop:

- `stop` leaves the loop.
- `skip` goes to the next round.

### Your own commands

```
command greet(who)
  return "Hello, " + who + "!"
end

say greet("Ada")
```

A command can take zero or more inputs. Use `return` to give a value back.
A command without `return` gives `nothing`.

### Built-in commands

| Command | Gives back | Example |
|---|---|---|
| `random(a, b)` | a whole number from a to b | `random(1, 6)` |
| `ask(question)` | the text you typed | `ask("Name?")` |
| `length(x)` | how many letters or list items | `length("cat")` is 3 |
| `upper(s)` / `lower(s)` | text in capital or small letters | `upper("hi")` is `HI` |
| `join(list, sep)` | one text from a list | `join(["a","b"], "-")` is `a-b` |
| `split(text, sep)` | a list of parts | `split("a,b", ",")` |
| `put(list, x)` | a new list with x at the end | `put([1,2], 3)` |
| `contains(x, y)` | true if x has y | `contains("hello", "ell")` |
| `number(text)` | text turned into a number | `number("42")` |
| `str(x)` | any value turned into text | `str(42)` |
| `abs(x)` | the value without a minus | `abs(0 - 5)` is 5 |
| `round(x)`, `floor(x)`, `ceil(x)` | round to a whole number | `round(2.6)` is 3 |
| `sqrt(x)` | square root | `sqrt(9)` is 3 |
| `sin(x)`, `cos(x)` | sine and cosine (radians) | `sin(0)` is 0 |
| `min(a, b)`, `max(a, b)` | the smaller or larger number | `max(2, 9)` is 9 |
| `clamp(x, a, b)` | x kept between a and b | `clamp(12, 0, 10)` is 10 |
| `lerp(a, b, t)` | a blend from a to b; t is a number, 0 gives a and 1 gives b | `lerp(0, 10, 0.5)` is 5 |
| `dist(x1, y1, x2, y2)` | the distance between two 2D points | `dist(0, 0, 3, 4)` is 5 |
| `hash(x, y, seed)` | a steady number from 0 to 1 from the inputs | `hash(4, 7, 1)` gives the same result every time |
| `noise2(x, z, seed)` | smooth steady noise from -0.5 to 0.5 for a 2D point | `noise2(2.5, 1.0, 7)` |
| `noise3(x, y, z, seed)` | smooth steady noise from -0.5 to 0.5 for a 3D point | `noise3(x, y, z, 9)` |
| `now()` | seconds since 1970 | `now()` |
| `readfile(path)` | the text of a local file or an `http://` / `https://` link; `""` on error | `readfile("C:/Users/me/Test.txt")`, `readfile("https://example.com/")` |
| `writefile(path, text)` | write or replace a file. Makes folders if needed. Gives the byte count, or -1 on error. Add `"append"` as a third part to add to the end of the file. | `writefile("out/notes.txt", "Hello")`, `writefile("out/log.txt", line, "append")` |
| `run(command)` | run a terminal command and get its output as text. Give a folder as a second part to run it there. The alias `shell` does the same. | `say run("dir")`, `out = run("ls", "C:/my/project")` |
| `fetchfile(url, path)` | number of saved bytes, or -1 on error | `fetchfile("http://example.com/file.txt", "file.txt")` |
| `fetchaudio(url, path)` | true if an audio file was saved | `fetchaudio("http://example.com/song.mp3", "song.mp3")` |
| `fetchvideo(url, path)` | true if a video file was saved | `fetchvideo("http://example.com/clip.mp4", "clip.mp4")` |
| `fetchvideo(n) url` | adds a video player to the page | `fetchvideo(2) http://example.com/clip.mp4` |
| `savefile(name, text)` | save text as a file (live game) | `savefile("notes.txt", "Hello")` |
| `asktext(question, start)` | show a text box and give the answer (live game) | `name = asktext("File name?", "notes.txt")` |
| `openfile()` | open the file picker (live game) | `openfile()` |
| `filedone()` | `true` one time after a chosen file loads | `if filedone() ... end` |
| `filetext()` | the text of the loaded file | `t = filetext()` |
| `filename()` | the name of the loaded file | `n = filename()` |
| `clipcopy(text)` | copy text to the clipboard | `clipcopy("Hi")` |
| `pasted()` | the text the user pasted, one time | `t = pasted()` |
| `playsound(source)` | play a sound in a live game. `source` is a file path or an `http://` / `https://` link to a WAV or MP3 file. Gives `true` or `false`. | `playsound("examples/sounds/coin.wav")` |
| `stopsound()` | stop the sound that is playing | `stopsound()` |
| `webview(source, x, y, w, h)` | open a small browser view over the game (new in 1.11.0). `source` is a file path or an `http://` / `https://` / `file://` link. Give `x, y, w, h` in game pixels. Without numbers the view fills the canvas. Gives `true` or `false`. | `webview("examples/web/metro_phone.html", 60, 60, 560, 420)` |
| `webviewclose()` | close the small browser view | `webviewclose()` |
| `mobilebutton(label, x, y, size, action)` | add a round touch button on Android (new in 1.12.0) when `mobilecontrols = true`. `x, y` is the button center in game pixels and `size` is its radius. `action` is a key name like `"e"` or `"space"`, or `"leftmouse"` / `"rightmouse"`. | `mobilebutton("E", 700, 500, 34, "e")` |
| `mobile()` | `true` on Android, `false` on other systems (new in 1.12.0) | `if mobile() ... end` |

`savefile`, `asktext`, `openfile`, `filedone`, `filetext`, `filename`, `clipcopy`,
`pasted`, `playsound` and `stopsound` work in a live game (a game that uses
keyboard or mouse input). In the native Windows game window they open normal
Windows boxes: `savefile` opens a Save As box, `openfile` opens a file picker,
`asktext` opens a small text box, and `clipcopy` / `pasted` use the clipboard.
`playsound` plays WAV files with the Windows sound system and MP3 files or
links with the Windows media player (MCI). An http/https link is downloaded to
the temp folder one time, then played. `openfile()` opens the file picker.
Then check `filedone()` in `every frame`: it is `true` one time when the file is
ready. Read its text with `filetext()` and its name with `filename()`. In a live
page these helpers use the browser instead (file download, text box in the page,
Ctrl+V in the page). See `examples/editor.rs` for a full example.

`webview` and `webviewclose` work in live games. On Windows, `webview` opens a
small **Edge or Chrome app window** (no tabs, no address bar) at the game
position and size. It is a separate browser window on top of the game, not a
control inside the game window. The game keeps running behind it. `webviewclose`
closes that window, and the window also closes when the game exits. On a live
page, `webview` shows an iframe over the game canvas instead. `clamp`, `lerp`,
`dist`, `hash`, `noise2` and `noise3` work everywhere; the same inputs always
give the same result, so worlds built with noise stay the same.

`fetchfile`, `fetchaudio` and `fetchvideo` download from `http://` links only (there
is no https). If you leave the path empty, the file name comes from the link.
`fetchaudio` and `fetchvideo` check the first bytes of the file and only save it
when it is really audio or video. They work in the RealScript terminal program on
a computer. They are not available inside a page on Android.

### Built-in words

These words are constants: `true`, `false`, `enabled`, `disabled`, `on`, `off`, `pi`.
These words are colors: `red`, `green`, `blue`, `white`, `black`, `yellow`, `orange`,
`purple`, `pink`, `gray`, `grey`, `cyan`, `brown`, `lime`, `navy`, `gold`, `skyblue`,
`teal`, `violet`, `silver`, `maroon`, `olive`, `aqua`, `magenta`. You can also use any
hex color: `"#ff8800"`.

---

## 7. Pages (the GUI)

Set `gui = enabled` to make a page. RealScript collects your text lines and images,
sorts them by the number in `( )`, saves the page as `yourfile.html` next to your
script, and opens it in an app window (Edge or Chrome). If neither is there, the
normal browser opens it.

| Setting | Example | Meaning |
|---|---|---|
| `gui = enabled` | | Turn the page on. `gui = disabled` turns it off. |
| `title = "..."` | `title = "My Page"` | Big heading and window title. |
| `theme = dark` | or `theme = light` | Page colors. |
| `fullapp = true` | | Show only the game or app. No page heading and no "Made with RealScript" badge. A live app fills the whole window at its real size. |
| `mobilecontrols = true` | | Add touch controls on Android only (new in 1.12.0): a joystick, a JUMP button (Space) and a SHOOT button (left mouse). Other systems add nothing. |
| `color = "#dbe7f5"` | | Default game text color. |
| `background = "#101830"` | | Game background color. |
| `width = 800` | `height = 600` | Game size. From 100 to 2000. |

### Adding a text line

```
text(1) Hello, world!
text(20) This line comes after line 1.
text(5, "Hello, " + name + "!")     # call form, when you need variables
```

The number is from **1 to 100000**. Small numbers show first. Two lines can have
the same number; they keep the order you wrote them in. Use the call form
`text(number, text)` when the text must be built from variables or commands.

### Adding an image

```
fetchimage(2) https://picsum.photos/seed/cat/600/400
fetchimage(3, "https://example.com/" + fileName)
```

The number is from **1 to 100000**. Images and text lines are sorted together, so
image 2 shows between text 1 and text 5. The browser loads the image from the
internet, so the computer needs internet for web images. A local file works too:
`fetchimage(4) cat.png` (put the image next to the script or the HTML file).

### Adding a video

```
fetchvideo(2) http://example.com/clip.mp4
fetchvideo(3, "http://example.com/" + fileName + ".mp4")
```

Use a number before the link, like `fetchimage`. This adds a video player with
play and pause buttons to the page. Videos and text lines sort together by their
number. A local file works too: `fetchvideo(4) clip.mp4` (put the video next to
the script or the HTML file). The browser plays formats it knows, such as MP4
and WebM.

Note: `fetchvideo("http://...", "file.mp4")` without a number does not add a
player. It only downloads the file to the computer and checks that it is a video.

### A full page example

```
gui = enabled
title = "My Holiday"
theme = dark

fetchimage(1) https://picsum.photos/seed/beach/900/400
text(2) Day 1: We went to the beach.
fetchimage(3) https://picsum.photos/seed/mountain/900/400
text(4) Day 2: We climbed a mountain.
text(5, "Days: " + 2 + "  Rating: " + "*****")
```

---

## 8. The built-in game engine

Set `game = enabled` to make a game. On Windows, RealScript opens its own
native window and draws your `every frame` block in it at `fps` frames per
second. No browser and no Edge is used. On Linux, and for pages, RealScript saves
a page with an HTML canvas player and opens it in a browser window. A game
without input records its frames first. A live game runs each frame while the
window is open.

Add `fullapp = true` for an app that fills the window. On a page it removes the
page heading and the "Made with RealScript" badge. In a live game the window is
`width` by `height` pixels; `screenwidth()` and `screenheight()` give that size
in game pixels. An animated game without input keeps its `width` and `height`.
This is good for apps and editors like `examples/editor.rs`.

`fps` sets how many times per second the `every frame` code runs. On Windows, a
live 3D game can also set `renderfps` for the display frame rate. The engine then
draws extra frames between the game steps, and moves the camera a little between
the last two steps, so the view moves smoothly at up to 500 frames per second.
`examples/oceancity.rs` uses `fps = 60` and `renderfps = 200`.

Use `mode = "2d"` for flat 2D drawing (rectangles, circles, pictures) and
`mode = "3d"` for 3D drawing (boxes, spheres, models, a camera). If you do not
write `mode`, 2D is used.

```
game = enabled
mode = "2d"
title = "Bounce!"
width = 640
height = 480
background = "#101830"
frames = 600      # how many frames to record (1 to 3600). Default 240.
fps = 60          # game steps per second (1 to 500). Default 60.
renderfps = 200   # display frames per second (1 to 500). Default: same as fps.
loop = enabled    # play the frames again and again. Default: enabled.

x = 100
dx = 5

every frame
  x = x + dx
  if x > 600
    dx = 0 - dx
  end
  circle(x, 240, 40, gold)
  label(20, 40, "Bounce!", 28, white)
end
```

`when game starts ... end` runs one time before the first frame. Use it to set up
values.

### Drawing commands

All drawing commands can be used inside `every frame` or `when game starts`.
All of them draw on the **current frame**.

| Command | What it draws |
|---|---|
| `rect(x, y, w, h, color)` | A filled rectangle. `x, y` is the top-left corner. |
| `roundrect(x, y, w, h, radius, color)` | A filled rectangle with rounded corners. |
| `circle(x, y, r, color)` | A filled circle with radius `r`. |
| `line(x1, y1, x2, y2, color)` | A line 2 pixels wide. |
| `pic(image number, x, y, w, h)` | An image added with `fetchimage(...)`, drawn at `x, y` with size `w × h`. |
| `label(x, y, "text", size, color)` | Text. `x, y` is the left end of the text's base line. |
| `mono(x, y, "text", size, color)` | Text in a fixed-width (code) font. Each letter has the same width. |
| `monowidth(size)` | The width of one letter in `mono`, as a number. Use it to place a text cursor. |
| `clear(color)` | Fill the whole canvas with `color`. |

Every frame starts with the `background` color. If you do not draw anything, you
see only the background.

### 3D drawing commands

Use these in `every frame` when `mode = "3d"`. The camera looks at the world
from a point in space, toward another point.

| Command | What it draws |
|---|---|
| `camera(x, y, z, look x, look y, look z)` | Put the camera at `x, y, z` and make it look at the second point. Without this, the camera starts at `0, 4, 12` and looks at `0, 1, 0`. |
| `box(x, y, z, width, height, depth, color)` | A 3D box. `x, y, z` is the middle of the box. |
| `block(x, y, z, width, height, depth, top color, side color)` | A 3D box with one color on the top face and another color on its side faces. `y` is the bottom of the block. Use it for grass blocks, crates and roofs. |
| `rbox(x, y, z, width, height, depth, turn, color)` | A 3D box turned around the up axis by `turn` degrees. Use it for cars, boats and things that face a direction. |
| `sphere(x, y, z, radius, color)` | A 3D ball. `x, y, z` is the middle of the ball. |
| `ground(x1, z1, x2, z2, y, color)` | A flat ground or water rectangle from corner `x1, z1` to corner `x2, z2` at height `y`. Grounds are drawn first, so the 3D boxes stand on them. |
| `model("name", x, y, z, size, turn, color)` | A model imported in RealScript Studio. `size` scales it, `turn` turns it around the up axis in degrees. |
| `tri(x1, y1, z1, x2, y2, z2, x3, y3, z3, color)` | One flat 3D triangle from three points. Use it to draw any shape. |
| `quad(x1, y1, z1, x2, y2, z2, x3, y3, z3, x4, y4, z4, color)` | One flat 3D four-sided face from four points. |
| `label(x, y, "text", size, color)` | Text on top of the 3D view (a HUD). |

In a live 3D game you can also draw 2D HUD shapes (`rect`, `roundrect`, `circle`,
`line`, `label`, `mono`) in `every frame`. They are drawn over the 3D view, in the
order you write them. Use them for a minimap, a speed display and other panels.
Interior faces of boxes are hidden, and shapes that cross the camera are cut
cleanly, so you can walk inside the world.

### Keyboard and mouse input

Add these commands in `every frame` to make a game that you can play. They work
in 2D games and in 3D games.

| Command | What it gives |
|---|---|
| `key("name")` | `true` while the key is held down. Names: `left`, `right`, `up`, `down`, `space`, `enter`, `escape`, `shift`, `tab`, `backspace`, or one letter or digit such as `"w"` or `"1"`. |
| `keypressed("name")` | `true` only on the frame when the key goes down. Use it for a new ball or a jump. |
| `mousex()` | The mouse point across the game, from the left. The number is in game pixels. It starts in the middle. |
| `mousey()` | The mouse point down the game, from the top. The number is in game pixels. It starts in the middle. |
| `mousedown()` | `true` while the mouse button is held down after a press on the game. |
| `clicked()` | `true` only on the frame when the left mouse button goes down on the game. |
| `rightclicked()` | `true` only on the frame when the right mouse button goes down on the game. |
| `rightdown()` | `true` while the right mouse button is held down on the game. |
| `wheel()` | How far the mouse wheel moved this frame. Positive when you scroll down. It is 0 when the wheel did not move. |
| `screenwidth()`, `screenheight()` | The canvas size in game pixels. In a `fullapp` live app this is the real window size. |
| `lockmouse()` | Lock the mouse to the game on the next click. The mouse is then hidden, it can turn forever in every direction, and Esc frees it. Use it for 3D mouse look. |
| `unlockmouse()` | Free the mouse again. |
| `locked()` | `true` while the mouse is locked to the game. Use it to show a "Click to play" note. |
| `movedx()`, `movedy()` | How far the mouse moved this frame, in game pixels. Use it to turn the camera when the mouse is locked. In a game without mouse lock, dragging with the mouse button held also gives movement. |

```
# Move a ball with the arrow keys. Move it up and down with the mouse.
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
  if x < 24
    x = 24
  end
  if x > 616
    x = 616
  end
  if keypressed("space")
    x = 320
  end
  circle(x, mousey(), 24, gold)
  label(20, 30, "Arrow keys: left and right. Mouse: up and down.", 20, white)
end
```

When a game uses any of these commands, RealScript does not record a fixed
number of frames. On Windows, the RealScript engine runs your game code itself
for each new frame in its own window while the window is open. No JavaScript and
no browser are used there. On Linux and Android, and for a page with
`gui = enabled`, the engine in C writes the code into the page as JavaScript so
the page can run it. `frames` and `loop` are not used in a live game. Use
`finish` to stop it.

A game that does not use these commands still records its frames and plays them
as before. Keyboard keys work when the game window is the active window. Click
the game window first if the keys do not move the game.

```
# A 3D game in one file
game = enabled
mode = "3d"
title = "Spinning Ball"
background = "#101830"
frames = 600
fps = 60
loop = enabled

t = 0
every frame
  t = t + 1
  a = t / 60
  camera(sin(a) * 10, 5, cos(a) * 10, 0, 1, 0)
  box(0, 0.5, 0, 2, 2, 2, orange)
  sphere(cos(a * 2) * 4, 2, sin(a * 2) * 4, 0.8, gold)
  label(20, 36, "Spinning Ball", 26, white)
end
```

In a RealScript Studio project (`.rsp`), the scene objects are drawn first and
then your `every frame` code runs on top of them. See section 5.

### What the game engine can and cannot do

RealScript's engine draws **2D shapes and images and 3D boxes, balls and models
frame by frame**: in its own native window on Windows, and in a canvas in a
browser page elsewhere. With it
you can build: bouncing balls, pong-like scenes, top-down driving scenes,
platform scenes, block worlds, simple 3D worlds with imported models, story
scenes with pictures, simple animations, and playable games that read the
keyboard and mouse. Look at `examples/blockworld.rs`, `examples/citydrive.rs`,
`examples/pong.rs` and `examples/world3d.rsp`.

Be honest about the limits: it is a small engine, not a big studio engine. Games
without input are recorded animations. Games with input read the keyboard and the
mouse, but only on the game canvas: there are no built-in buttons, text boxes or
menus. It has simple sound (`playsound` and `stopsound` for WAV/MP3 files or
links in live games), but no physics, no built-in collision detection, no network
play and no textures on 3D models. 3D drawing is flat-shaded polygons in a
painter's order, so very close or very large objects can overlap in the wrong
order. It cannot copy Minecraft or GTA V in full, and it does not try to.
`examples/oceancity.rs` shows how much one RealScript file can do inside these
limits: an original 400 by 400 island city with downtown towers, beaches,
docks, cars, boats, enterable buildings, waypoints, maps, menus, guns and
ragdoll physics written in script. `examples/blockverse.rs` and
`examples/metro.rs` are original RealScript games in the same spirit: a voxel
sandbox with endless noise terrain, and a small open city with cars, people,
jobs and police. They are not exact copies of Minecraft or GTA V and they do not
have every mechanic of those games (no online play, no textured blocks, no
story, no full physics). RealScript gives you the easy first
step: pictures, 3D shapes and playable games made from simple words. If you want
live questions in a terminal, use `ask(...)` in a terminal script (like
`examples/guess.rs`).

---

## 9. Extensions

An extension is a file with the ending `.rsx`. It adds new commands to the
language. Extensions are written in RealScript itself.

### Make an extension

```
realscript ext new boom
```

This makes `extensions/boom.rsx`:

```
extension "boom"

command hello(who)
  say "Hello " + who + "!"
  return who
end
```

Now, in any `.rs` file that is in the same folder as `extensions/`, or in a folder
below it, you can write:

```
hello("Sam")          # prints: Hello Sam!
say hello("Ada")      # prints the value that 'return' gives back
```

### Where RealScript looks for extensions

1. `<folder of realscript.exe>/extensions/*.rsx`
2. `extensions/*.rsx` in the current folder and in folders above it (when you run
   `realscript` from your project folder)
3. Your personal extensions folder:
   - Windows: `%APPDATA%\RealScript\extensions`
   - Linux and macOS: `~/.realscript/extensions`

### Install an extension everywhere

```
realscript ext install myext.rsx
```

This copies the file into your personal extensions folder. After that the commands
work in every folder.

```
realscript ext list
```

lists every command, including your own, with its inputs.

Rules for extensions:

- Use `command name(inputs)` blocks. They work like normal commands.
- Extension commands can call built-in commands and other extension commands.
- Put `extension "name"` at the top. It is a label for people; it does nothing.
- Mistakes in an extension are shown with the file name, and the rest of your
  script still runs.
- You cannot add new `text(...)`-style words with an extension. You add commands.

---

## 10. Example scripts

Run them with `realscript examples/<name>.rs run`. If you installed RealScript, the
examples are also in `%LOCALAPPDATA%\RealScript\examples` (Windows) or
`~/.realscript/examples` (Linux and macOS). Use `realscript examples` to find them.

| File | What it shows |
|---|---|
| `examples/hello.rs` | A page with text, a variable, an image, and sorted lines. |
| `examples/story.rs` | A page with your own commands, a loop, and a picture. |
| `examples/extension_demo.rs` | Using commands from `extensions/extra.rsx`. |
| `examples/guess.rs` | A number guessing game in the terminal with `ask`. |
| `examples/bounce.rs` | A bouncing ball animation with the game engine. |
| `examples/pong.rs` | A playable Pong game. Left paddle: W/S or Up/Down. Right paddle: mouse. Space: new ball. |
| `examples/blockworld.rs` | A block-style world with a walking block player. |
| `examples/citydrive.rs` | A top-down car on a road with buildings. |
| `examples/world3d.rsp` | A RealScript Studio 3D project with a house, a tree model, and moving 3D objects. Run it with `realscript examples/world3d.rsp run`. |
| `examples/editor.rs` | A live text editor that fills the window. It has syntax colors, line numbers, mouse selection, mouse wheel scrolling, Open and Save As, undo and redo, and Tab autocomplete for RealScript words. It uses `fullapp = true`. Run it with `realscript examples/editor.rs run`. |
| `examples/soundboard.rs` | Soundboard (new in 1.10.0): click a box or press 1-4 to play WAV sounds with `playsound`. Offline files are in `examples/sounds/`. Run it with `realscript examples/soundboard.rs run`. |
| `examples/blockverse.rs` | Blockverse (new in 1.11.0): an original endless voxel sandbox in one file. Seeded heightmap terrain made with noise grows forever around you, with grass, dirt, stone, sand, water, trees and flowers. First person mouse look, walking, jumping, flying (F), creative mode (C), mining (left click), building (right click), block reach and radius (`[` and `]`), 8 hotbar blocks with counts, an inventory panel, target outline, sky with sun and clouds, and day and night. Run it with `realscript examples/blockverse.rs run`. |
| `examples/metro.rs` | Neon Metro (new in 1.11.0): an original open-world city game in one file. Endless grid city made with noise, tall buildings with roofs and signs, parks, roads with lane lines and crossings, street lamps, traffic cars, pedestrians, the red car you can drive, carjacking of traffic cars (F near a car), wanted level and police cars that chase you, shooting (left click, R reload), health, armor and cash, delivery jobs with a yellow marker, minimap, and CityNet (`web/metro_phone.html`) opened with B using `webview`. Run it with `realscript examples/metro.rs run`. |
| `examples/oceancity.rs` | Ocean City: a live 3D open-world city game in one file. It fills the window, locks the mouse on click, and has a 400 by 400 island with downtown towers with banded windows, glass storefronts, colored awnings, wall piers and roof details, sandy beaches with shore foam and moving waves, parks and three docks, wide streets with double yellow lines, dashed lane lines, stop lines, zebra crossings, sidewalks and street lamps, moving traffic, pedestrians with walking, panic and ragdoll physics animations, detailed cars with glass, mirrors, lights and soft shadows, boats you can sail, 14 enterable buildings with gold doors, ceiling lights and door mats, a main menu with a controls panel, a pause menu (Ctrl+U) with Resume, Restart and Main Menu, 15 guns with tracers, muzzle flash, reload, recoil and explosive rounds, cars that run people over and send them flying with physics, a zoomed minimap that tracks your car and waypoint, a full map (M) where you click to set a waypoint, a 3D waypoint beacon with a distance counter (C clears it), delivery parcels for cash, a weapon and speed display, and a third-person character holding the chosen gun. Near objects get more detail than far objects. Run it with `realscript examples/oceancity.rs run`. |

New in 1.9.0 - more example scripts in `examples/` (also `examples/soundboard.rs` in 1.10.0, `examples/blockverse.rs` and `examples/metro.rs` in 1.11.0):

| File | What it shows |
|---|---|
| `examples/snake.rs` | Snake: arrow keys to eat apples and grow. |
| `examples/flappy.rs` | Flappy Dot: Space or Up to fly through the gaps. |
| `examples/breakout.rs` | Brick Breakout: mouse paddle breaks 40 bricks. |
| `examples/spaceinvaders.rs` | Space Invaders: move, shoot, clear the swarm. |
| `examples/dodge.rs` | Dodge the Rocks: move the mouse to dodge falling rocks. |
| `examples/tictactoe.rs` | Tic Tac Toe for two players on one mouse. |
| `examples/memorymatch.rs` | Memory Match: find all 8 pairs of cards. |
| `examples/rockpaperscissors.rs` | Rock, Paper, Scissors against the computer. |
| `examples/hangman.rs` | Hangman: type letters to guess the word. |
| `examples/simon.rs` | Simon Says: repeat the color pattern. |
| `examples/puzzle15.rs` | Puzzle 15: slide the numbered tiles in order. |
| `examples/minesweeper.rs` | Mini Minesweeper: open all 56 safe squares. |
| `examples/paint.rs` | Paint Pad: draw with the mouse and pick colors. |
| `examples/calculator.rs` | Simple Calculator with big buttons. Chain many numbers, like 7 + 8 + 9 =, and see the full math line. |
| `examples/clock.rs` | Live analog clock with your computer's real time. |
| `examples/todolist.rs` | My To-Do List with Add, tick off and Clear done. |
| `examples/quiz.rs` | Quick Quiz with five questions and a score. |
| `examples/weatherpage.rs` | Sky Report: a friendly weather page. |
| `examples/portfoliopage.rs` | My Portfolio Page: a clean personal page. |
| `examples/invitation.rs` | Birthday Invitation page for a party. |
| `examples/spacerun.rs` | Space Run: 3D ship dodging asteroids. |
| `examples/towerclimb.rs` | Tower Climb: 3D platform jumping game. |
| `examples/racer.rs` | Highway Racer: 3D traffic dodging game. |
| `examples/blockcraft.rs` | Block Craft: first-person walk in a block world. |
| `examples/solar.rs` | Solar System: orbiting 3D Sun and planets. |
| `examples/fpsrange.rs` | Target Range: first-person shooting gallery. |
| `examples/roller.rs` | Roller Rush: 3D ball rolling down a track. |
| `examples/maze3d.rs` | Maze 3D: first-person stone maze. |
| `examples/flyover.rs` | Island Flyover: looping 3D movie over an island town. |
| `examples/island.rs` | Palm Island: third-person walk on a sunny island. |

More commands to try in the REPL (`realscript repl`):

```
say "Hello"
say 2 + 3 * 4
say upper("loud") + lower("QUIET")
say join([1, 2, 3], " + ")
if 5 > 3 then say "yes"
for i from 1 to 3
```
(The REPL runs one line at a time. For `for`, `repeat`, `if` blocks, write a `.rs`
file, or use the one-line `if ... then ...` form.)

---

## 11. Error messages

RealScript explains mistakes in plain words and gives the line number:

```
Error on line 4: I need the word 'end' to close this 'if'.
Error on line 2: I do not know the name 'nme'. Put text in quotes, like "hello".
Error on line 7: I do not know the command 'shout'. Check the spelling, or type 'realscript help'.
Error on line 9: I can only do math with numbers.
Error on line 3: I can not divide by zero.
Error on line 12: This loop ran too long, so I stopped it. Check that it can end.
```

`realscript check file.rs` checks the layout and the spelling of words without
running the script.

---

## 12. Limits and good to know

- Text line and image numbers are from 1 to 100000.
- `frames` is from 1 to 3600. `fps` and `renderfps` are from 1 to 500. `width` and
  `height` are from 100 to 2000.
- `repeat while` and `repeat forever` stop after 5,000,000 rounds with an error, so
  a mistake cannot freeze your computer. `for` stops after 10,000,000 rounds.
- `^` needs a whole-number power from 0 to 1000.
- Lists start at number 1. `list[0]` is an error.
- For a page (`gui = enabled`) or on Linux, the page is saved next to the `.rs`
  file with the same name and the ending `.html`. Running `realscript song.rs run`
  makes `song.html`.
- On Windows, games are drawn by the RealScript engine in a real native window.
  No browser, Edge or WebView is used. The engine runs your script for each frame
  and reads the keyboard and mouse itself. Drag the window edge to resize it, use
  the maximize button, or press F11 or Alt+Enter for fullscreen.
- Pages (`gui = enabled`) and RealScript Studio are made from a little HTML, CSS,
  and JavaScript. That is only the viewer in your browser. Your RealScript code is
  read and checked by the RealScript engine in C. For a live game page on Linux
  or Android, the engine writes the same game code into the page as JavaScript,
  so the page can run it for each frame and read the keyboard and mouse.
- RealScript Studio (the game editor) is also an HTML page with JavaScript for its
  buttons and 3D view. The game code saved in a `.rsp` project is still read and
  checked by the engine in C.
- The Android app runs single `.rs` files without `ask(...)` and without opening a
  browser page. Use `say`, variables, loops, commands, math, text commands, and
  lists. `gui` and `game` pages are skipped on Android.

---

## 13. RealScript in one minute (for very young coders)

| You want to... | Write this |
|---|---|
| Say hello | `say "Hello"` |
| Put words on a page | `gui = enabled` then `text(1) My words` |
| Put a picture on a page | `fetchimage(2) https://.../cat.png` |
| Remember something | `name = "Mia"` |
| Ask something | `name = ask("Name?")` |
| Do something again | `repeat 3 times ... end` |
| Choose | `if age > 5 ... else ... end` |
| Make a moving picture | `game = enabled` then `every frame ... end` |
| Move something with keys | `if key("left")` then change a number, inside `every frame` |
| Move something with the mouse | use `mousex()` or `mousey()` inside `every frame` |
| Play a ready game | `realscript examples/pong.rs run` |
| Make a 3D game | `realscript studio`, then **Save .rsp** and `realscript mygame.rsp run` |
| Make a new word | `command hi(who) ... end` and call `hi("Sam")` |
| Run it | `realscript myfile.rs run` |

That is all of RealScript. Have fun!

---

## 14. RealScript Agent (AI helper), sound and new commands

RealScript Agent is a local app that helps you chat, learn and build RealScript
projects. It opens in its own window and talks to OpenAI, Anthropic or any
compatible API.

### Start the Agent

```
realscript agent                 open the Agent
realscript agent C:/my/project   open the Agent with a project folder
realscript ai                    the same as realscript agent
```

The Agent opens `http://127.0.0.1:48765` in an app window. If that port is busy,
it uses the next free one. Set `REALSCRIPT_NO_OPEN=1` to stop the window from
opening (the address is printed in the terminal). Set `REALSCRIPT_ENGINE` to a
folder that holds `agent.html` and `agent-knowledge.md` if you move them.

### First steps

1. Click **Settings & API key**.
2. Pick a provider: **OpenAI**, **Anthropic**, **OpenRouter** or **Ollama**.
   For any other OpenAI-compatible API, type its base URL.
3. Type your API key. Ollama on your own computer needs no key.
4. Type a model name, or click **Fetch models** to load the list from the API
   and pick one.
5. Turn **Web search** on or off, then click **Save**.

### Chat mode and Code mode

- **Chat mode** is for questions, ideas and learning. Tools: web search and
  MCP servers.
- **Code mode** is for building. Pick a **project folder** first. Tools:
  `read_file`, `write_file`, `edit_file`, `list_files`, `run_command`,
  `preview_file`, `update_plan`, plus web search and MCP tools.

### Permission modes

| Mode | What the Agent does |
|---|---|
| Plan | Plans first. Asks you before every edit and every command. |
| Ask | Asks you before every change. |
| Auto | Edits files freely. Asks before commands. |
| Full Permission | Does everything without asking. Set it once, write your wish, and leave the computer. |

When the Agent asks, a bar shows what it wants to do. Click **Accept** or
**Reject**. **Accept all edits** lets the rest of the edits run freely.

### More Agent features

- **Preview:** when the Agent writes an HTML page, click **Preview** to test it
  in the app. Use **Reload** and **Open** next to it.
- **F12 terminal:** press F12, or click the terminal button, for a small terminal
  inside the app. The Agent can run terminal commands too.
- **Image and file attachments:** click the paperclip, drag files onto the chat,
  or paste a picture.
- **Task queue:** if the Agent is busy, your new message waits in the queue and
  starts by itself when the current task ends. Click x on a queue chip to remove it.
- **Chat history and names:** every chat is saved with its own name. Click a
  chat to open it, click the name to rename it, click x to delete it.
- **Web search:** when it is on, the Agent searches the web for fresh facts.
  It still works when the model has no web tool of its own.
- **MCP servers:** tell the Agent "connect to this MCP server" and give a
  command (stdio) or an http URL. It connects, lists the server tools, and uses
  them when they help.
- **Trained on RealScript:** the Agent carries a full RealScript guide inside
  (`engine/agent-knowledge.md`), and it knows how to use itself.
- **Settings and chats** are saved in `%APPDATA%\\RealScriptAgent` on Windows.

### New commands: `readfile`, `writefile` and `run`

```
text = readfile("C:/Users/example/Test.txt")     read any local file
text = readfile("https://example.com/")          read a web page
n = writefile("out/notes.txt", "Hello")          write or replace a file (makes folders)
writefile("out/log.txt", line, "append")         add to the end of a file
out = run("dir")                                 run a terminal command, get its output
out = run("ls", "C:/my/project")                 run it in a folder
```

- `readfile(path)` reads the text of a local file (Windows or Linux paths), or
  an `http://` / `https://` link. It gives `""` on error. URL reading uses
  WinHTTP on Windows and `curl` on Linux and macOS.
- `writefile(path, text)` writes a file, replacing the old text. It makes parent
  folders. Add `"append"` as the third part to add to the end. It gives the byte
  count, or -1 on error.
- `run(command)` runs a terminal command and gives its output as text. Give a
  folder as the second part to run the command there. `shell` is another name
  for `run`. It gives `""` on error.

Example:

```
writefile("C:/Users/example/Test.txt", "Hello from RealScript!")
say readfile("C:/Users/example/Test.txt")
say run("echo hi")
```

### New commands: `playsound` and `stopsound`

```
playsound("examples/sounds/coin.wav")              play a local WAV or MP3 file
playsound("https://example.com/music.mp3")        play a WAV or MP3 link
stopsound()                                       stop the sound
```

- `playsound(source)` plays one sound in a live game (a game with keyboard or
  mouse input). In a native Windows game window it uses the Windows sound
  system. In a live page (Linux, or a page game) it uses the browser player.
- `source` can be a local file path or an `http://` / `https://` link. A local
  file needs no internet. Relative paths start from the folder where you run
  `realscript` (for a compiled app, from the `.exe` folder).
- WAV and MP3 files work. It gives `true` when the sound starts, else `false`.
- `stopsound()` stops the sound. A new `playsound` also stops the old sound.
- On the web, the browser may wait for the first click before it plays a sound.
- Try `realscript examples/soundboard.rs run`. Its sounds are in
  `examples/sounds/`.

---

## 15. RealUSB (bootable USB and disk image maker)

RealUSB is a Rufus-style tool that comes with RealScript. It works **offline**
and runs **without admin** for images and file copy.

```
realscript usb
```

You can also open `RealUSB.exe` from the RealScript folder, or use its command
line.

### What it can do

- Pick a **boot selection**: a folder, an ISO file (ISO 9660 and Joliet), or a
  raw disk image (DD mode).
- Pick a **partition scheme**: **MBR**, **GPT**, or **Super floppy** (no
  partition table).
- Pick a **target system**: BIOS (or UEFI-CSM), UEFI (non-CSM), or BIOS or
  UEFI. This sets the active MBR flag and the GPT partition type (EFI System
  Partition or Basic data partition).
- Pick a **file system**: FAT32, with a volume label and cluster size (Auto,
  512 to 32768 bytes).
- **Quick format** or full format (writes zeros to the data area).
- **Extra data partition**: makes a second FAT32 partition called `DATA`.
- **Extended label and icon files**: adds `autorun.inf` and `autorun.ico`.
- **Check for bad blocks** and **Verify after write**: reads the result back and
  checks the boot sector and the two FAT copies.
- **DD mode** writes a raw image byte for byte.
- **Copy to a drive letter**: copies the files to an existing drive without
  formatting and without admin. Files with the same name are replaced; other
  files stay.
- **Raw USB disk write**: writes the finished image straight to a physical disk
  (this wipes the whole disk).
- **SHA-256** hash of the output image.
- A log pane and **Save log**.

### No admin, no internet

- **Image file** mode makes a `.img` file with MBR or GPT. No admin is needed.
- **Drive letter** copy mode copies files to a drive that is already formatted.
  No admin is needed.
- **Raw disk write** needs admin. Windows blocks raw disk access without admin.
  Start RealUSB as admin and pick the disk. This is a Windows rule, so RealUSB
  tells you clearly when admin is needed.
- Everything is done by RealUSB itself. It needs no internet connection.

### Command line

```
RealUSB.exe --list
RealUSB.exe --list --all
RealUSB.exe --build --source C:/myfiles --output myusb.img --scheme mbr --target bios --label MYUSB --quick --verify
RealUSB.exe --build --source C:/images/linux.iso --output linux.img --scheme gpt --target uefi --cluster 4096 --extended --badblocks --sha256
RealUSB.exe --build --source C:/myfiles --disk 2 --scheme gpt --target uefi --label MYUSB
RealUSB.exe --raw --source image.img --output copy.img
RealUSB.exe --raw --source image.img --disk 2
RealUSB.exe --copy --source C:/images/linux.iso --drive E:
RealUSB.exe --copy --source C:/myfiles --dest C:/backup
```

| Option | What it does |
|---|---|
| `--scheme mbr\|gpt\|super` | Partition scheme. |
| `--target bios\|uefi\|both` | Target firmware. |
| `--label NAME` | Volume label (up to 11 letters on FAT32). |
| `--cluster auto\|512\|1024\|2048\|4096\|8192\|16384\|32768` | Cluster size in bytes. |
| `--size MB` | Size of the FAT32 volume (default: fits the files). |
| `--extra MB` | Add a second FAT32 partition called DATA (34 MB or more). |
| `--quick` / `--full` | Quick format (default) or full format. |
| `--extended` | Add `autorun.inf` and `autorun.ico`. |
| `--verify` | Check the boot sector and FAT copies after writing. |
| `--badblocks` | Read every block after writing to look for errors. |
| `--sha256` | Print the SHA-256 hash of the output image. |
| `--dd` | Write the source image as-is (raw copy). |
| `--disk N` | Write to PhysicalDriveN (needs admin, wipes the disk). |
| `--drive E:` / `--dest folder` | Copy files to a drive or folder (no format). |
| `--log file.txt` | Save the log to a file. |

### Limits of RealUSB

- File systems: FAT32 only. It does not make NTFS, exFAT, UDF or ext4.
- It copies the files from an ISO and sets up UEFI boot files. It does not
  install BIOS boot loaders like syslinux/GRUB. For UEFI boot, the ISO must
  already hold `EFI/BOOT/BOOTX64.EFI` (or a similar file).
- A FAT32 volume needs at least about 34 MB. Small images are made larger so
  Windows accepts them as FAT32.
- Files larger than 4 GB do not fit on FAT32.
- On Windows, writing raw physical disks needs admin. Images and drive copy do
  not.
- ISO reading supports ISO 9660 and Joliet names. Rock Ridge names are read
  from Joliet when the ISO has it; otherwise names are short 8.3 names.

---

## 16. Blockverse, Neon Metro and new engine commands in 1.11.0

Version 1.11.0 adds tools for bigger 3D games and two full example games.
Both games are **original** RealScript games. They are not one-to-one copies of
Minecraft or GTA V, and they do not contain every mechanic of those games.

### Run them

```
realscript examples/blockverse.rs run
realscript examples/metro.rs run
```

Or start `realscript.exe examples/blockverse.rs run` from the folder that holds
the examples. A live page version also works in the browser or in a compiled
app; the CityNet page for Metro is `examples/web/metro_phone.html`.

### Blockverse (`examples/blockverse.rs`)

An original voxel sandbox. The world is a seeded heightmap built with `noise2`:
it has no edge, so terrain, trees, flowers and water keep coming as you walk.

- **Controls:** click the window to lock the mouse. WASD walks, mouse looks,
  Space jumps, F toggles fly, C toggles creative mode, 1-8 pick a hotbar block,
  left click mines, right click builds, `[` and `]` change the build radius,
  Esc frees the mouse.
- **World:** grass, dirt, stone, sand, water, tree trunks, leaves and flowers.
  Day and night change the sky color, sun position, clouds and fog.
- **Building:** an inventory list with counts, 8 hotbar blocks, a target outline,
  reach checks, mining and building with single blocks or a bigger radius, and
  block changes that stay while you play.
- **Limits:** the world is a heightmap with one block column type per column,
  not a full 3D chunk of caves and overhangs. There are no textures, no mobs,
  no crafting, no survival damage, no save file, and no hills from other seeds
  except the seed set in the script. View distance is 10 blocks by default.

### Neon Metro (`examples/metro.rs`)

An original open-world city. The city is an endless grid made with `hash`: blocks
of tall buildings, roofs, rooftop signs, parks, roads with lane lines, crossings
and street lamps, sidewalks, traffic cars, pedestrians and police.

- **Controls:** click the window to lock the mouse. WASD walks, mouse looks,
  Shift runs, Space jumps, F gets into the red car or steals a nearby traffic
  car, W/S drives or brakes, A/D steers, F gets out, left click shoots, R
  reloads, B opens and closes CityNet, Esc frees the mouse.
- **Gameplay:** driving, carjacking (which gives a wanted level), chasing police
  cars, health, armor, cash, shooting with ammo and reload, delivery jobs with
  a yellow marker and reward cash, a minimap, HUD panels and a respawn when
  health reaches zero.
- **CityNet browser view:** press B to open `examples/web/metro_phone.html` with
  `webview("examples/web/metro_phone.html", sw / 2 - 280, 110, 560, 420)`. The
  page is a local guide, jobs, city and radio panel. It works offline.
- **Limits:** the city is plain boxes and flat ground with no textures, no
  interior buildings, no story missions, no boats or aircraft, no full ragdoll
  physics and no online play. Police and pedestrian logic is simple script
  logic. It is not GTA V or GTA VI.

### New commands

| Command | What it does |
|---|---|
| `block(x, y, z, w, h, d, topColor, sideColor)` | 3D box with a separate top color and side color (`y` is the bottom). |
| `clamp(x, a, b)` | keeps a number between `a` and `b`. |
| `lerp(a, b, t)` | blends from `a` to `b`; `t` from 0 to 1. |
| `dist(x1, y1, x2, y2)` | distance between two points. |
| `hash(x, y, seed)` | steady number from 0 to 1 from the inputs. |
| `noise2(x, z, seed)` | smooth steady 2D noise from -0.5 to 0.5. |
| `noise3(x, y, z, seed)` | smooth steady 3D noise from -0.5 to 0.5. |
| `rightclicked()` | `true` on the frame of a right click. |
| `rightdown()` | `true` while the right mouse button is held. |
| `webview(source, x, y, w, h)` | opens a small browser view over the game. |
| `webviewclose()` | closes the small browser view. |

The noise and hash commands give the same result for the same inputs in the
native window and in the live page. That is why a seeded world looks the same
in both.

### Limits of `webview`

- On Windows, `webview` starts a separate Edge or Chrome app window with its own
temporary profile folder. It is placed over the game, but it is not a child
control inside the game window. If the user moves the game window, the browser
window does not follow it.
- In a live page (browser or compiled page app), `webview` places an iframe over
the canvas. A local file URL may be blocked by the browser's file rules; use an
`http://` or `https://` link there, or serve the file from a local web server.
- The live page iframe and the Android app were not tested in 1.11.0; only the
Windows Edge app window was tested. The Android page app never starts Edge or
Chrome.
- The browser window needs Edge or Chrome installed on Windows. If neither is
found, `webview` returns `false`.

---

## 17. Android touch controls and sharper fullscreen in 1.12.0

Version 1.12.0 adds on-screen touch controls for Android and a sharper picture
when a game window is maximized or made fullscreen.

### Turn the touch controls on

Add `mobilecontrols = true` to a game script:

```
game = enabled
mode = "3d"
mobilecontrols = true

every frame
  key("w")
end
```

- On **Android** (a compiled `.apk` page or a live page in an Android browser),
  the game shows a round joystick at the bottom left, a **JUMP** button that
  presses Space and a **SHOOT** button that presses the left mouse button. The
  joystick holds the arrow keys and W, A, S, D. Drag on the game to look around:
  it gives `movedx()` and `movedy()`. `locked()` is also true on Android after
  the script calls `lockmouse()`.
- On **Windows**, Linux and other computers nothing is added. The controls show
  only when the page detects Android.
- `mobile()` gives `true` on Android and `false` on other systems.

### Add your own buttons

`mobilebutton("label", x, y, size, "action")` adds a round button on Android.
`x` and `y` are the button center in game pixels (the same numbers as `rect`),
and `size` is its radius in game pixels.

| Action | What the button does |
|---|---|
| a key name like `"e"`, `"space"`, `"f"` or `"enter"` | holds that key while pressed (`key(...)`, `keypressed(...)`) |
| `"leftmouse"` (also `"shoot"`, `"fire"`) | presses the left mouse button (`mousedown()`, `clicked()`) |
| `"rightmouse"` (also `"aim"`) | presses the right mouse button (`rightdown()`, `rightclicked()`) |

Example:

```
game = enabled
mobilecontrols = true
mode = "2d"
width = 800
height = 600

mobilebutton("USE", 700, 500, 38, "e")
mobilebutton("ACT", 610, 500, 38, "leftmouse")
mobilebutton("AIM", 655, 410, 32, "rightmouse")
```

### Fullscreen and maximized picture

Before 1.12.0 a native Windows game drew at its `width` by `height` size and
stretched that picture to fill a maximized or fullscreen window, so edges and
text looked blocky. Now the engine draws at the real window size, so the picture
stays sharp. Game code still uses the same game pixels: `screenwidth()` and
`screenheight()` do not change, and mouse clicks land on the same game points.
The picture keeps its shape with black bars where needed, and the pixel count is
capped near 1920 by 1200 so big 3D games stay fast.

### Limits

- The touch controls work in the page player (a compiled `.apk` or a live page
  in an Android browser). The Windows native window never shows them.
- The controls were tested in desktop Chrome with an Android user agent, not on
  a real Android phone. The Android `.apk` files were not tested for 1.12.0.
- The joystick presses the arrow keys and W, A, S, D. A game that uses only the
  mouse for movement cannot be moved with the joystick.
- The fullscreen quality change was tested on Windows with 2D and 3D games.
