app "Files" 680 470

dir = "/home/user"
items = []
top = 0
sel = -1
note = ""

command load_files()
  items = files(dir)
  top = 0
  sel = -1
  note = ""
end

command go_up()
  p = dir
  n = len(p)
  if n > 1 then
    if sub(p, n - 1, 1) == "/" then
      p = sub(p, 0, n - 1)
      n = len(p)
    end
    repeat while n > 1 and sub(p, n - 1, 1) != "/"
      p = sub(p, 0, n - 1)
      n = len(p)
    end
    if n > 1 then
      p = sub(p, 0, n - 1)
    end
    if p == "" then
      p = "/"
    end
    dir = p
    load_files()
  end
end

command open_item(i)
  name = item(items, i)
  note = ""
  sel = i
  if len(name) > 0 and sub(name, len(name) - 1, 1) == "/" then
    if dir == "/" then
      dir = "/" + sub(name, 0, len(name) - 1)
    else
      dir = dir + "/" + sub(name, 0, len(name) - 1)
    end
    load_files()
  else
    if dir == "/" then
      launch("editor", "/" + name)
    else
      launch("editor", dir + "/" + name)
    end
    note = "Opened " + name + " in the Text Editor."
  end
end

if arg() != "" then
  dir = arg()
end
load_files()

every frame
  clear(rgb(13, 19, 36))
  rect(0, 0, 680, 42, rgb(24, 36, 64))
  label(14, 13, dir, 16, rgb(226, 234, 250))
  roundrect(530, 7, 66, 28, 8, rgb(40, 58, 98))
  label(546, 13, "Up", 16, rgb(230, 238, 252))
  roundrect(604, 7, 66, 28, 8, rgb(40, 58, 98))
  label(615, 13, "Home", 16, rgb(230, 238, 252))
  if clicked() then
    mx = mousex()
    my = mousey()
    if my < 42 then
      if mx >= 530 and mx < 596 then
        go_up()
      else
        if mx >= 604 and mx < 670 then
          dir = "/home/" + currentuser()
          load_files()
        end
      end
    else
      if my >= 56 and my < 416 then
        idx = top + floor((my - 56) / 30)
        if idx >= 0 and idx < len(items) then
          open_item(idx)
        end
      end
    end
  end
  if keypressed("down") then
    top += 1
  end
  if keypressed("up") then
    top -= 1
  end
  n = len(items)
  rows = 12
  if top > n - rows then
    top = n - rows
  end
  if top < 0 then
    top = 0
  end
  if n == 0 then
    label(24, 72, "This folder is empty.", 16, rgb(150, 166, 200))
  end
  for r from 0 to rows - 1
    idx = top + r
    if idx < n then
      name = item(items, idx)
      y = 58 + r * 30
      if idx == sel then
        rect(8, y - 4, 664, 28, rgb(30, 46, 82))
      end
      if len(name) > 0 and sub(name, len(name) - 1, 1) == "/" then
        roundrect(18, y, 18, 18, 5, rgb(96, 150, 250))
        label(46, y + 1, name, 16, rgb(226, 234, 250))
      else
        roundrect(18, y, 18, 18, 5, rgb(80, 96, 130))
        label(46, y + 1, name, 16, rgb(214, 224, 244))
      end
    end
  end
  rect(0, 440, 680, 30, rgb(18, 28, 52))
  if note != "" then
    label(12, 447, note, 16, rgb(150, 230, 170))
  else
    label(12, 447, "Click a folder to open it. Click a file to edit it. Items: " + str(n), 16, rgb(140, 160, 200))
  end
end
