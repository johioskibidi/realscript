# RealScript Editor - a small, good-looking text editor made in RealScript.
# Type with the keyboard. Tab completes RealScript words, or adds two spaces.
# Keys: letters, digits, symbols, Shift, Enter, Backspace, Delete, Tab,
#       Left, Right, Up, Down, Home, End.
# It runs live in your app window. The text stays in memory while the page is open.

game = enabled
mode = "2d"
title = "RealScript Editor"
width = 960
height = 640
background = "#0b0f14"
fps = 60

buf = split("# Welcome to RealScript Editor\n#\n# Type here. Try typing \"fetchv\" and press Tab.\n# Tab fills the word for you. Tab with no word adds two spaces.\n\nsay \"Hello from RealScript!\"\n\n# Draw a nice page:\ngui = enabled\ntitle = \"My Page\"\ntext(1) Hello!\n\n# Make a live game:\ngame = enabled\nevery frame\n  circle(320, 240, 40, gold)\nend\n", "")
cursor = length(buf) + 1
scroll = 0
word = ""
sug = ""
ln = 1
col = 0
i = 0
idx2 = 0
ch = ""
keych = ""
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
  for kw in ["fetchimage(", "fetchvideo(", "fetchaudio(", "fetchfile(", "keypressed(", "key(", "mousex()", "mousey()", "mousedown()", "clicked()", "roundrect(", "monowidth(", "label(", "mono(", "circle(", "rect(", "line(", "clear(", "random(", "length(", "upper(", "lower(", "join(", "split(", "contains(", "str(", "number(", "every frame", "when game starts", "gui = enabled", "game = enabled", "mode = \"2d\"", "mode = \"3d\"", "title =", "background =", "width =", "height =", "fps =", "frames =", "loop =", "command", "return", "repeat", "times", "for", "from", "to", "step", "if", "else", "end", "say", "fetchimage", "fetchvideo", "enabled", "disabled", "true", "false", "gold", "white", "black"]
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

# ------------------------------------ main loop ------------------------------------

every frame
  # Backspace and Delete
  if keypressed("backspace") and cursor > 1
    cursor = cursor - 1
    buf = delete_at(buf, cursor)
  end
  if keypressed("delete")
    buf = delete_at(buf, cursor)
  end

  # Arrow keys and Home / End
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

  # Enter: new line
  if keypressed("enter")
    buf = insert_at(buf, cursor, "\n")
    cursor = cursor + 1
  end

  # Space
  if keypressed("space")
    buf = insert_at(buf, cursor, " ")
    cursor = cursor + 1
  end

  # Tab: complete the word before the cursor, or add two spaces
  if keypressed("tab")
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
  end

  # Letters (Shift makes capitals)
  for c in split("abcdefghijklmnopqrstuvwxyz", "")
    if keypressed(c)
      keych = c
      if key("shift")
        keych = upper(c)
      end
      buf = insert_at(buf, cursor, keych)
      cursor = cursor + 1
    end
  end

  # Digits and symbols, with Shift versions
  for pair in pairs
    if key("shift")
      keych = idx(pair, 2)
      if keypressed(keych)
        buf = insert_at(buf, cursor, keych)
        cursor = cursor + 1
      end
    else
      keych = idx(pair, 1)
      if keypressed(keych)
        buf = insert_at(buf, cursor, keych)
        cursor = cursor + 1
      end
    end
  end

  # Where is the cursor?
  ln = line_at(buf, cursor)
  col = col_at(buf, cursor)
  word = word_before(buf, cursor)
  sug = suggest(word)

  # Keep the cursor line on screen
  if ln - 1 < scroll
    scroll = ln - 1
  end
  if ln - 1 >= scroll + 21
    scroll = ln - 21
  end
  if scroll < 0
    scroll = 0
  end

  # ------------------------------ draw the window ------------------------------
  rect(0, 0, 960, 640, "#0b0f14")

  # Top bar
  rect(0, 0, 960, 44, "#11161d")
  circle(20, 22, 6, "#ff5f57")
  circle(42, 22, 6, "#febc2e")
  circle(64, 22, 6, "#28c840")
  roundrect(94, 8, 196, 30, 8, "#0b0f14")
  mono(110, 29, "welcome.rs", 15, "#e6edf3")
  mono(268, 29, "x", 13, "#6e7681")
  label(708, 28, "RealScript Editor", 14, "#8b949e")
  rect(0, 43, 960, 1, "#1f2630")

  # Gutter
  rect(0, 44, 62, 546, "#0d121a")
  rect(62, 44, 1, 546, "#1b2330")

  # Text lines
  lines = split(join(buf, ""), "\n")
  y = 82
  num = 0
  nw = monowidth(16)
  mw = monowidth(18)
  for lineText in lines
    num = num + 1
    if num > scroll and num <= scroll + 21
      if num == ln
        roundrect(66, y - 20, 890, 24, 5, "#131c27")
      end
      numtext = str(num)
      mono(52 - length(numtext) * nw, y, numtext, 16, "#56616e")
      linecolor = "#e6edf3"
      if starts_with(lineText, "#")
        linecolor = "#6e7681"
      end
      mono(80, y, lineText, 18, linecolor)
    end
    y = y + 24
  end

  # Cursor
  cy = 82 + (ln - 1 - scroll) * 24
  rect(80 + col * mw, cy - 19, 2, 23, "#58a6ff")

  # Status bar
  rect(0, 590, 960, 50, "#11161d")
  rect(0, 590, 960, 1, "#1f2630")
  mono(20, 622, "Ln " + str(ln) + ", Col " + str(col + 1), 15, "#8b949e")
  if sug != ""
    roundrect(300, 603, 330, 28, 14, "#1f6feb")
    mono(320, 622, "Tab  ->  " + sug, 14, "#ffffff")
  else
    mono(300, 622, "Tab: autocomplete or 2 spaces", 14, "#6e7681")
  end
  mono(800, 622, "UTF-8   RealScript", 14, "#8b949e")
end
