# RealScript Editor - a small, good-looking text editor made in RealScript.
# Type with the keyboard. Tab completes RealScript words, or adds two spaces.
# Drag with the left mouse button to select text. Shift + arrows also select.
# Top bar buttons: New, Open, Save As.
# Shortcuts: Ctrl+S save, Ctrl+O open, Ctrl+A select all, Ctrl+C copy, Ctrl+X cut,
#            Ctrl+V paste, Ctrl+Z undo, Ctrl+Y redo.
# It runs live in the app window. The text stays in memory while the page is open.

game = enabled
mode = "2d"
title = "RealScript Editor"
width = 960
height = 640
background = "#0b0f14"
fps = 60
fullapp = true

welcome = "# Welcome to RealScript Editor\n#\n# Type here. Try typing \"fetchv\" and press Tab.\n# Drag with the mouse to select text.\n# Use Open and Save As in the top bar. Ctrl+Z undoes.\n\nsay \"Hello from RealScript!\"\n\n# Draw a nice page:\ngui = enabled\ntitle = \"My Page\"\ntext(1) Hello!\n\n# Make a live game:\ngame = enabled\nevery frame\n  circle(320, 240, 40, gold)\nend\n"

buf = split(welcome, "")
cur = ""
cursor = length(buf) + 1
anchor = cursor
scroll = 0
word = ""
sug = ""
ln = 1
col = 0
fname = "welcome.rs"
savedtext = welcome
prevtext = welcome
undo = []
redo = []
msg = ""
msgframes = 0
keych = ""
pchar = ""
mw = 10
mx = 0
my = 0
dragging = false
wheelacc = 0
sw = 960
sh = 640
rows = 21
lastrows = 21
statusy = 590
trackh = 530
nx = 696
ox = 768
sx = 848
bw = 8
pillx = 300
w = 0
wstep = 0
textchanged = false
forcefollow = false
lastln = 1
total = 1
maxscroll = 0
thumbh = 0
thumby = 0
lo = 1
hi = 1
has = false
ctrl = false
shiftdown = false
cur = ""
modified = false
tabname = ""
newbg = "#1b2330"
openbg = "#1b2330"
savebg = "#1b2330"
shortmsg = ""
statustext = ""
lines = []
lineStart = 1
lineLen = 0
num = 0
numcol = "#56616e"
numtext = ""
seg = []
s1 = 0
s2 = 0
cy = 0
x = 0
y = 82
nw = 8
start = 1
typed = ""
snap = ""
wantSave = false
saveAs = false
txt = ""
ptext = ""
lines = []
pairs = [["1", "!"], ["2", "@"], ["3", "#"], ["4", "$"], ["5", "%"], ["6", "^"], ["7", "&"], ["8", "*"], ["9", "("], ["0", ")"], [".", ">"], [",", "<"], [";", ":"], ["'", "\""], ["/", "?"], ["-", "_"], ["=", "+"], ["[", "{"], ["]", "}"], ["\\", "|"], ["`", "~"]]

# ------------- small helper commands (they only read inputs and return values) -------------

command starts_with(s, p)
  if length(p) > length(s)
    return false
  end
  k = 1
  ok = true
  for c in p
    if idx(s, k) != c
      ok = false
    end
    k = k + 1
  end
  return ok
end

command insert_at(chars, pos, c)
  out = []
  n = 0
  done = false
  for old in chars
    n = n + 1
    if n == pos and done == false
      out = put(out, c)
      done = true
    end
    out = put(out, old)
  end
  if done == false
    out = put(out, c)
  end
  return out
end

command insert_str(chars, pos, s)
  out = chars
  p = pos
  for c in s
    out = insert_at(out, p, c)
    p = p + 1
  end
  return out
end

command delete_at(chars, pos)
  if pos < 1
    return chars
  end
  out = []
  n = 0
  for old in chars
    n = n + 1
    if n != pos
      out = put(out, old)
    end
  end
  return out
end

command delete_range(chars, lo, hi)
  out = []
  n = 0
  for old in chars
    n = n + 1
    if (n < lo) or (n >= hi)
      out = put(out, old)
    end
  end
  return out
end

command slice_chars(chars, lo, hi)
  out = ""
  n = 0
  for old in chars
    n = n + 1
    if (n >= lo) and (n < hi)
      out = out + old
    end
  end
  return out
end

command left_text(s, n)
  out = ""
  if n > length(s)
    n = length(s)
  end
  for i from 1 to n
    out = out + idx(s, i)
  end
  return out
end

command drop_last(list)
  out = []
  n = 0
  for item in list
    n = n + 1
    if n < length(list)
      out = put(out, item)
    end
  end
  return out
end

command drop_first(list)
  out = []
  n = 0
  for item in list
    n = n + 1
    if n > 1
      out = put(out, item)
    end
  end
  return out
end

command clean_text(s)
  out = ""
  for c in s
    if c != "\r"
      out = out + c
    end
  end
  return out
end

command word_before(chars, pos)
  w = ""
  n = 0
  for c in chars
    n = n + 1
    if n < pos
      if contains("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_", c)
        w = w + c
      else
        w = ""
      end
    end
  end
  return w
end

command suggest(w)
  if length(w) == 0
    return ""
  end
  for kw in ["fetchimage(", "fetchvideo(", "fetchaudio(", "fetchfile(", "keypressed(", "key(", "mousex()", "mousey()", "mousedown()", "clicked()", "savefile(", "openfile(", "filetext()", "filename()", "filedone()", "asktext(", "clipcopy(", "pasted()", "roundrect(", "monowidth(", "label(", "mono(", "circle(", "rect(", "line(", "clear(", "random(", "length(", "upper(", "lower(", "join(", "split(", "contains(", "str(", "number(", "every frame", "when game starts", "gui = enabled", "game = enabled", "mode = \"2d\"", "mode = \"3d\"", "fullapp = true", "title =", "background =", "width =", "height =", "fps =", "frames =", "loop =", "command", "return", "repeat while", "repeat", "times", "for", "from", "to", "step", "if", "else", "end", "say", "stop", "skip", "fetchimage", "fetchvideo", "enabled", "disabled", "true", "false", "gold", "white", "black"]
    if kw == w
      return w + " "
    end
    if starts_with(kw, w)
      return kw
    end
  end
  return ""
end

command line_at(chars, pos)
  l = 1
  n = 0
  for c in chars
    n = n + 1
    if n < pos
      if c == "\n"
        l = l + 1
      end
    end
  end
  return l
end

command col_at(chars, pos)
  c0 = 0
  n = 0
  for c in chars
    n = n + 1
    if n < pos
      if c == "\n"
        c0 = 0
      else
        c0 = c0 + 1
      end
    end
  end
  return c0
end

command line_start(chars, target)
  l = 1
  pos = 1
  n = 0
  for c in chars
    if l == target
      return pos
    end
    n = n + 1
    if c == "\n"
      l = l + 1
      pos = n + 1
    end
  end
  return pos
end

command line_length(chars, target)
  l = 1
  len = 0
  for c in chars
    if l == target
      if c == "\n"
        return len
      end
      len = len + 1
    else
      if c == "\n"
        l = l + 1
      end
    end
  end
  return len
end

command shift_y(chars, pos, dir)
  cur = line_at(chars, pos)
  target = cur + dir
  total = line_at(chars, length(chars) + 1)
  if target < 1 or target > total
    return pos
  end
  c0 = col_at(chars, pos)
  start = line_start(chars, target)
  len = line_length(chars, target)
  if c0 > len
    c0 = len
  end
  return start + c0
end

command pos_at(chars, mx, my, top)
  lines = split(join(chars, ""), "\n")
  total = length(lines)
  step = monowidth(18)
  row = floor((my - 58) / 24) + 1 + top
  if row < 1
    row = 1
  end
  if row > total
    row = total
  end
  lineText = idx(lines, row)
  c = round((mx - 80) / step)
  if c < 0
    c = 0
  end
  if c > length(lineText)
    c = length(lineText)
  end
  return line_start(chars, row) + c
end

command is_word_char(c)
  if contains("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_", c)
    return true
  end
  return false
end

command is_digit(c)
  if contains("0123456789", c)
    return true
  end
  return false
end

command keyword_color(word)
  padded = " " + word + " "
  if contains(" if else end for in from to step repeat times while forever command return every frame when game starts and or not true false enabled disabled say stop skip finish ", padded)
    return "#ff7b72"
  end
  if contains(" gui game mode title theme background color width height frames fps loop fullapp ", padded)
    return "#7ee787"
  end
  if contains(" text key keypressed mousex mousey mousedown clicked savefile openfile filetext filename filedone asktext pasted clipcopy random length upper lower join split put contains number str now abs round floor ceil sqrt sin cos min max fetchfile fetchaudio fetchvideo fetchimage rect circle line pic label mono monowidth roundrect clear camera box sphere model ", padded)
    return "#d2a8ff"
  end
  return ""
end

# Split one line of code into [text, color] parts for syntax colors.
command hl(line)
  out = []
  chars = split(line, "")
  n = length(chars)
  i = 1
  repeat while i <= n
    c = idx(chars, i)
    if c == "#"
      rest = ""
      for j from i to n
        rest = rest + idx(chars, j)
      end
      out = put(out, [rest, "#6e7681"])
      stop
    else if c == "\""
      tok = "\""
      j = i + 1
      repeat while j <= n
        ch = idx(chars, j)
        tok = tok + ch
        if ch == "\""
          stop
        end
        j = j + 1
      end
      i = i + length(tok)
      out = put(out, [tok, "#a5d6ff"])
    else if is_word_char(c)
      word = ""
      repeat while i <= n
        cc = idx(chars, i)
        if is_word_char(cc)
          word = word + cc
          i = i + 1
        else
          stop
        end
      end
      nxt = ""
      if i <= n
        nxt = idx(chars, i)
      end
      col = keyword_color(word)
      if is_digit(c)
        col = "#79c0ff"
      else if col == "" and nxt == "("
        col = "#d2a8ff"
      end
      if col == ""
        col = "#e6edf3"
      end
      out = put(out, [word, col])
    else
      tok = ""
      repeat while i <= n
        cc = idx(chars, i)
        if is_word_char(cc) or cc == "\"" or cc == "#"
          stop
        end
        tok = tok + cc
        i = i + 1
      end
      if length(tok) > 0
        out = put(out, [tok, "#8b949e"])
      else
        out = put(out, [c, "#8b949e"])
        i = i + 1
      end
    end
  end
  return out
end

# ------------------------------------ main loop ------------------------------------

every frame
  mw = monowidth(18)
  bw = monowidth(14)
  mx = mousex()
  my = mousey()
  sw = screenwidth()
  sh = screenheight()
  statusy = sh - 50
  rows = floor((statusy - 90) / 24) + 1
  if rows < 3
    rows = 3
  end
  trackh = statusy - 60
  nx = sw - 264
  ox = sw - 192
  sx = sw - 112
  ctrl = key("control") or keypressed("control")
  shiftdown = key("shift") or keypressed("shift")

  # Open dialog result (the file picker loads a file in the background)
  if filedone()
    txt = clean_text(filetext())
    if txt == ""
      buf = []
    else
      buf = split(txt, "")
    end
    cursor = 1
    anchor = 1
    scroll = 0
    lastln = 1
    wheelacc = 0
    fname = filename()
    prevtext = txt
    savedtext = txt
    undo = []
    redo = []
    dragging = false
    msg = "Opened " + fname
    msgframes = 120
  end

  # Toolbar buttons
  wantSave = false
  saveAs = false
  if clicked() and my < 44
    if mx >= nx and mx <= nx + 64
      buf = []
      cursor = 1
      anchor = 1
      scroll = 0
      fname = "untitled.rs"
      undo = []
      redo = []
      savedtext = ""
      prevtext = ""
      dragging = false
      msg = "New file"
      msgframes = 90
    else if mx >= ox and mx <= ox + 72
      openfile()
      dragging = false
      msg = "Choose a file..."
      msgframes = 90
    else if mx >= sx and mx <= sx + 96
      wantSave = true
      saveAs = true
      dragging = false
    end
  end

  # Keyboard shortcuts
  if ctrl and keypressed("o")
    openfile()
    dragging = false
    msg = "Choose a file..."
    msgframes = 90
  end
  if ctrl and keypressed("s")
    wantSave = true
  end
  if ctrl and keypressed("a")
    anchor = 1
    cursor = length(buf) + 1
    dragging = false
    msg = "Selected all"
    msgframes = 60
  end
  if ctrl and keypressed("z")
    if length(undo) > 0
      snap = idx(undo, length(undo))
      undo = drop_last(undo)
      redo = put(redo, join(buf, ""))
      if snap == ""
        buf = []
      else
        buf = split(snap, "")
      end
      cursor = length(buf) + 1
      anchor = cursor
      prevtext = snap
      forcefollow = true
      dragging = false
      msg = "Undo"
      msgframes = 60
    end
  end
  if ctrl and keypressed("y")
    if length(redo) > 0
      snap = idx(redo, length(redo))
      redo = drop_last(redo)
      undo = put(undo, join(buf, ""))
      if snap == ""
        buf = []
      else
        buf = split(snap, "")
      end
      cursor = length(buf) + 1
      anchor = cursor
      prevtext = snap
      forcefollow = true
      dragging = false
      msg = "Redo"
      msgframes = 60
    end
  end

  # Save As (button), or Ctrl+S
  if wantSave
    if saveAs or fname == "untitled.rs" or fname == "welcome.rs"
      typed = asktext("Save file as:", fname)
      if typed != ""
        if contains(typed, ".") == false
          typed = typed + ".rs"
        end
        fname = typed
      else
        wantSave = false
      end
    end
    if wantSave
      savefile(fname, join(buf, ""))
      savedtext = join(buf, "")
      msg = "Saved " + fname
      msgframes = 120
    end
  end

  # Mouse: click to move the cursor, hold and drag to select
  if clicked() and my >= 44 and my < statusy
    cursor = pos_at(buf, mx, my, scroll)
    anchor = cursor
    dragging = true
  end
  if dragging
    if mousedown()
      cursor = pos_at(buf, mx, my, scroll)
    else
      dragging = false
    end
  end

  lo = min(anchor, cursor)
  hi = max(anchor, cursor)
  has = anchor != cursor

  # Copy, cut, paste
  if ctrl and keypressed("c")
    if has
      clipcopy(slice_chars(buf, lo, hi))
      msg = "Copied"
      msgframes = 60
    end
  end
  if ctrl and keypressed("x")
    if has
      clipcopy(slice_chars(buf, lo, hi))
      buf = delete_range(buf, lo, hi)
      cursor = lo
      anchor = lo
      has = false
      msg = "Cut"
      msgframes = 60
    end
  end
  if ctrl and keypressed("v")
    ptext = clean_text(pasted())
    if length(ptext) > 0
      if has
        buf = delete_range(buf, lo, hi)
        cursor = lo
      end
      buf = insert_str(buf, cursor, ptext)
      cursor = cursor + length(ptext)
      anchor = cursor
      has = false
      msg = "Pasted"
      msgframes = 60
    end
  end

  # Typing and editing keys (Ctrl combos are shortcuts, not text)
  if ctrl == false
    # Backspace and Delete
    if keypressed("backspace")
      if has
        buf = delete_range(buf, lo, hi)
        cursor = lo
        has = false
      else if cursor > 1
        cursor = cursor - 1
        buf = delete_at(buf, cursor)
      end
      anchor = cursor
    end
    if keypressed("delete")
      if has
        buf = delete_range(buf, lo, hi)
        cursor = lo
        has = false
      else
        buf = delete_at(buf, cursor)
      end
      anchor = cursor
    end

    # Arrow keys and Home / End. Hold Shift to keep the selection.
    if keypressed("left") or keypressed("right") or keypressed("up") or keypressed("down") or keypressed("home") or keypressed("end")
      if keypressed("left") and cursor > 1
        cursor = cursor - 1
      end
      if keypressed("right") and cursor <= length(buf)
        cursor = cursor + 1
      end
      if keypressed("up")
        cursor = shift_y(buf, cursor, -1)
      end
      if keypressed("down")
        cursor = shift_y(buf, cursor, 1)
      end
      if keypressed("home")
        cursor = line_start(buf, line_at(buf, cursor))
      end
      if keypressed("end")
        cursor = line_start(buf, line_at(buf, cursor)) + line_length(buf, line_at(buf, cursor))
      end
      if shiftdown == false
        anchor = cursor
      end
    end

    # Enter: new line (replaces a selection)
    if keypressed("enter")
      if has
        buf = delete_range(buf, lo, hi)
        cursor = lo
        has = false
      end
      buf = insert_at(buf, cursor, "\n")
      cursor = cursor + 1
      anchor = cursor
    end

    # Tab: complete the word before the cursor, or add two spaces
    if keypressed("tab")
      if has
        buf = delete_range(buf, lo, hi)
        cursor = lo
        has = false
      end
      word = word_before(buf, cursor)
      sug = suggest(word)
      if sug != ""
        start = cursor - length(word)
        repeat length(word) times
          buf = delete_at(buf, start)
        end
        buf = insert_str(buf, start, sug)
        cursor = start + length(sug)
      else
        buf = insert_str(buf, cursor, "  ")
        cursor = cursor + 2
      end
      anchor = cursor
    end

    # Space
    if keypressed("space")
      if has
        buf = delete_range(buf, lo, hi)
        cursor = lo
        has = false
      end
      buf = insert_at(buf, cursor, " ")
      cursor = cursor + 1
      anchor = cursor
    end

    # Letters (Shift makes capitals)
    for c in split("abcdefghijklmnopqrstuvwxyz", "")
      if keypressed(c)
        if has
          buf = delete_range(buf, lo, hi)
          cursor = lo
          has = false
        end
        keych = c
        if shiftdown
          keych = upper(c)
        end
        buf = insert_at(buf, cursor, keych)
        cursor = cursor + 1
        anchor = cursor
      end
    end

    # Digits and symbols, with Shift versions
    for pair in pairs
      pchar = ""
      if shiftdown
        pchar = idx(pair, 2)
      else
        pchar = idx(pair, 1)
      end
      if keypressed(pchar)
        if has
          buf = delete_range(buf, lo, hi)
          cursor = lo
          has = false
        end
        buf = insert_at(buf, cursor, pchar)
        cursor = cursor + 1
        anchor = cursor
      end
    end
  end

  # Remember the old text for undo when the text changes
  cur = join(buf, "")
  textchanged = cur != prevtext
  if textchanged
    undo = put(undo, prevtext)
    if length(undo) > 80
      undo = drop_first(undo)
    end
    redo = []
    prevtext = cur
  end
  modified = cur != savedtext

  # Where is the cursor?
  ln = line_at(buf, cursor)
  col = col_at(buf, cursor)
  word = word_before(buf, cursor)
  sug = suggest(word)

  # Mouse wheel: scroll the text up and down
  w = wheel()
  if w != 0
    wheelacc = wheelacc + w
    wstep = round(wheelacc / 100)
    if wstep != 0
      scroll = scroll + wstep
      wheelacc = wheelacc - wstep * 100
    end
  end
  total = line_at(buf, length(buf) + 1)
  maxscroll = total - rows
  if maxscroll < 0
    maxscroll = 0
  end
  if scroll > maxscroll
    scroll = maxscroll
  end
  if scroll < 0
    scroll = 0
  end
  # Auto scroll: keep the cursor line on screen when the cursor moves or text changes
  if ln != lastln or textchanged or forcefollow or rows != lastrows
    if ln - 1 < scroll
      scroll = ln - 1
    end
    if ln - 1 >= scroll + rows
      scroll = ln - rows
    end
    if scroll < 0
      scroll = 0
    end
  end
  lastln = ln
  lastrows = rows
  forcefollow = false
  if msgframes > 0
    msgframes = msgframes - 1
  end

  # ------------------------------ draw the window ------------------------------
  rect(0, 0, sw, sh, "#0b0f14")

  # Top bar
  rect(0, 0, sw, 44, "#11161d")
  roundrect(16, 8, 240, 30, 8, "#0b0f14")
  tabname = fname
  if length(tabname) > 22
    tabname = left_text(tabname, 19) + "..."
  end
  if modified
    tabname = tabname + " *"
  end
  mono(32, 29, tabname, 15, "#e6edf3")

  # Toolbar buttons
  newbg = "#1b2330"
  if mx >= nx and mx <= nx + 64 and my < 44
    newbg = "#263244"
  end
  roundrect(nx, 8, 64, 30, 8, newbg)
  mono(nx + round((64 - 3 * bw) / 2), 28, "New", 14, "#c9d1d9")
  openbg = "#1b2330"
  if mx >= ox and mx <= ox + 72 and my < 44
    openbg = "#263244"
  end
  roundrect(ox, 8, 72, 30, 8, openbg)
  mono(ox + round((72 - 4 * bw) / 2), 28, "Open", 14, "#c9d1d9")
  savebg = "#1b2330"
  if mx >= sx and mx <= sx + 96 and my < 44
    savebg = "#263244"
  end
  roundrect(sx, 8, 96, 30, 8, savebg)
  mono(sx + round((96 - 7 * bw) / 2), 28, "Save As", 14, "#c9d1d9")
  rect(0, 43, sw, 1, "#1f2630")

  # Gutter
  rect(0, 44, 62, statusy - 44, "#0d121a")
  rect(62, 44, 1, statusy - 44, "#1b2330")

  # Text lines, with syntax colors and selection
  lines = split(join(buf, ""), "\n")
  y = 82 - scroll * 24
  num = 0
  nw = monowidth(16)
  lineStart = 1
  for lineText in lines
    num = num + 1
    lineLen = length(lineText)
    if num > scroll and num <= scroll + rows
      if num == ln
        roundrect(66, y - 20, sw - 80, 24, 5, "#131c27")
      end
      if has
        s1 = lo - lineStart
        s2 = hi - lineStart
        if s1 < 0
          s1 = 0
        end
        if s2 > lineLen
          s2 = lineLen
        end
        if s2 > s1
          rect(80 + s1 * mw, y - 20, (s2 - s1) * mw, 24, "#1f3a5f")
        end
        if hi > lineStart + lineLen and lo <= lineStart + lineLen
          rect(80 + lineLen * mw, y - 20, mw, 24, "#1f3a5f")
        end
      end
      numtext = str(num)
      numcol = "#56616e"
      if num == ln
        numcol = "#8b949e"
      end
      mono(52 - length(numtext) * nw, y, numtext, 16, numcol)
      x = 80
      for seg in hl(lineText)
        mono(x, y, idx(seg, 1), 18, idx(seg, 2))
        x = x + length(idx(seg, 1)) * mw
      end
    end
    lineStart = lineStart + lineLen + 1
    y = y + 24
  end

  # Cursor
  if ln > scroll and ln <= scroll + rows
    cy = 82 + (ln - 1 - scroll) * 24
    rect(80 + col * mw, cy - 19, 2, 23, "#58a6ff")
  end

  # Scrollbar
  if total > rows
    roundrect(sw - 16, 52, 6, trackh, 3, "#151e29")
    thumbh = trackh * rows / total
    if thumbh < 32
      thumbh = 32
    end
    if maxscroll < 1
      maxscroll = 1
    end
    thumby = 52 + (trackh - thumbh) * scroll / maxscroll
    roundrect(sw - 16, thumby, 6, thumbh, 3, "#3b4756")
  end

  # Status bar
  rect(0, statusy, sw, 50, "#11161d")
  rect(0, statusy, sw, 1, "#1f2630")
  statustext = "Ln " + str(ln) + ", Col " + str(col + 1)
  if has
    statustext = statustext + "   (" + str(hi - lo) + " selected)"
  end
  mono(20, statusy + 32, statustext, 15, "#8b949e")
  shortmsg = msg
  if length(shortmsg) > 30
    shortmsg = left_text(shortmsg, 27) + "..."
  end
  pillx = round(sw / 2) - 165
  if msgframes > 0
    roundrect(pillx, statusy + 13, 330, 28, 14, "#12351f")
    mono(pillx + 20, statusy + 32, shortmsg, 14, "#7ee787")
  else if sug != ""
    roundrect(pillx, statusy + 13, 330, 28, 14, "#1f6feb")
    mono(pillx + 20, statusy + 32, "Tab  ->  " + sug, 14, "#ffffff")
  else
    mono(pillx + 20, statusy + 32, "Tab: autocomplete or 2 spaces", 14, "#6e7681")
  end
  mono(sw - 160, statusy + 32, "UTF-8   RealScript", 14, "#8b949e")
end
