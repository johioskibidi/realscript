app "Text Editor" 620 440

path = ""
text = ""
dirty = false
note = ""

command init_editor()
  path = arg()
  if path == "" then
    path = "untitled.txt"
  end
  if not exists(path) then
    writefile(path, "")
  end
  text = readfile(path)
  dirty = false
end

init_editor()

every frame
  clear(rgb(13, 19, 36))
  rect(0, 0, 620, 34, rgb(24, 36, 64))
  label(12, 9, "File: " + path, 16, rgb(226, 234, 250))
  if dirty then
    label(520, 9, "unsaved", 16, rgb(250, 190, 90))
  end
  lines = split(text, chr(10))
  if len(lines) == 0 then
    push(lines, "")
  end
  n = len(lines)
  start = n - 17
  if start < 0 then
    start = 0
  end
  for i from start to n - 1
    label(14, 44 + (i - start) * 20, sub(item(lines, i), 0, 72), 16, rgb(214, 224, 244))
  end
  lastline = item(lines, n - 1)
  cx = 14 + len(lastline) * 8
  if cx > 602 then
    cx = 602
  end
  cy = 44 + (n - 1 - start) * 20
  if time() - floor(time()) < 0.55 then
    rect(cx, cy, 2, 16, rgb(120, 220, 255))
  end
  rect(0, 416, 620, 24, rgb(18, 28, 52))
  if note != "" then
    label(10, 420, note, 16, rgb(150, 230, 170))
  else
    label(10, 420, "Type to edit. Backspace deletes. Ctrl+S saves. Text is added at the end.", 16, rgb(140, 160, 200))
  end
  ch = keychar()
  if ch != "" then
    if ch == chr(8) then
      if len(text) > 0 then
        text = sub(text, 0, len(text) - 1)
        dirty = true
        note = ""
      end
    else
      if ch == chr(10) then
        text += chr(10)
      else
        if ch == chr(9) then
          text += "  "
        else
          text += ch
        end
      end
      dirty = true
      note = ""
    end
  end
  if ctrl() and keypressed("s") then
    writefile(path, text)
    dirty = false
    note = "Saved " + path
  end
end
