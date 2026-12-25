app "Web Browser" 760 540

page = "/system/web/home.html"
lkinds = []
ltexts = []
links = []
linknames = []
scroll = 0
history = []
status = "Ready"
msg = ""

command trim_str(s)
  ta = 0
  tb = len(s)
  repeat while ta < tb and (sub(s, ta, 1) == " " or sub(s, ta, 1) == chr(9) or sub(s, ta, 1) == chr(13))
    ta += 1
  end
  repeat while tb > ta and (sub(s, tb - 1, 1) == " " or sub(s, tb - 1, 1) == chr(9) or sub(s, tb - 1, 1) == chr(13))
    tb -= 1
  end
  return sub(s, ta, tb - ta)
end

command strip_tags(s)
  so = ""
  si = 0
  sn = len(s)
  repeat while si < sn
    sc = sub(s, si, 1)
    if sc == "<" then
      repeat while si < sn and sub(s, si, 1) != ">"
        si += 1
      end
    else
      so += sc
    end
    si += 1
  end
  return so
end

command load_page(p, addhist)
  if addhist then
    push(history, page)
  end
  page = p
  scroll = 0
  msg = ""
  if not exists(page) then
    status = "Page not found: " + page
    return
  end
  lkinds = []
  ltexts = []
  links = []
  linknames = []
  src = readfile(page)
  raw = split(src, chr(10))
  for ln in raw
    s = trim_str(ln)
    kind = -1
    tx = ""
    if sub(s, 0, 3) == "<h1" then
      kind = 2
      tx = strip_tags(s)
    else if sub(s, 0, 3) == "<h2" then
      kind = 1
      tx = strip_tags(s)
    else if sub(s, 0, 3) == "<li" then
      kind = 0
      tx = "- " + strip_tags(s)
    else if sub(s, 0, 2) == "<p" then
      kind = 0
      tx = strip_tags(s)
    else if sub(s, 0, 2) == "<a " then
      kind = 3
      tx = strip_tags(s)
    end
    if tx != "" then
      push(lkinds, kind)
      push(ltexts, tx)
    end
    li = find(s, "href='")
    if li >= 0 then
      rest = sub(s, li + 6, len(s) - li - 6)
      q = find(rest, "'")
      if q >= 0 then
        push(links, sub(rest, 0, q))
        push(linknames, strip_tags(s))
      end
    end
  end
  status = "Page: " + page
end

if arg() != "" then
  page = arg()
end
load_page(page, false)

every frame
  clear(rgb(13, 19, 36))
  rect(0, 0, 760, 44, rgb(24, 36, 64))
  roundrect(12, 8, 70, 28, 8, rgb(40, 58, 98))
  label(25, 14, "Back", 16, rgb(230, 238, 252))
  roundrect(92, 8, 80, 28, 8, rgb(40, 58, 98))
  label(103, 14, "Home", 16, rgb(230, 238, 252))
  label(186, 14, page, 16, rgb(190, 206, 236))
  y = 56
  rows = len(ltexts)
  for i from scroll to rows - 1
    k = item(lkinds, i)
    tx = item(ltexts, i)
    if k == 2 then
      if y + 26 < 440 then
        label(24, y, sub(tx, 0, 40), 32, rgb(240, 245, 255))
      end
      y += 42
    else
      if k == 1 then
        if y + 22 < 440 then
          label(24, y + 8, sub(tx, 0, 80), 16, rgb(124, 200, 255))
        end
        y += 36
      else
        if k == 3 then
          y += 0
        else
          if y + 18 < 440 then
            label(28, y, sub(tx, 0, 86), 16, rgb(214, 224, 244))
          end
          y += 24
        end
      end
    end
  end
  if msg != "" then
    label(24, 450, msg, 16, rgb(250, 190, 90))
  else
    label(24, 450, status, 16, rgb(120, 140, 178))
  end
  rect(0, 476, 760, 64, rgb(18, 28, 52))
  lx = 14
  for i from 0 to len(linknames) - 1
    nm = item(linknames, i)
    lw = len(nm) * 8 + 22
    if lx + lw < 748 then
      roundrect(lx, 490, lw, 30, 8, rgb(52, 74, 128))
      label(lx + 11, 497, nm, 16, rgb(232, 240, 255))
    end
    lx += lw + 8
  end
  if keypressed("down") then
    scroll += 1
  end
  if keypressed("up") then
    scroll -= 1
  end
  if scroll < 0 then
    scroll = 0
  end
  if scroll > rows - 1 then
    scroll = rows - 1
  end
  if scroll < 0 then
    scroll = 0
  end
  if clicked() then
    mx = mousex()
    my = mousey()
    if my < 44 then
      if mx >= 12 and mx < 82 then
        if len(history) > 0 then
          prev = item(history, len(history) - 1)
          nh = []
          for j from 0 to len(history) - 2
            push(nh, item(history, j))
          end
          history = nh
          load_page(prev, false)
        end
      else
        if mx >= 92 and mx < 172 then
          load_page("/system/web/home.html", true)
        end
      end
    else
      if my >= 476 then
        cx = 14
        for i from 0 to len(linknames) - 1
          nm = item(linknames, i)
          lw = len(nm) * 8 + 22
          if cx + lw < 748 and mx >= cx and mx < cx + lw then
            target = item(links, i)
            if sub(target, 0, 4) == "http" then
              msg = "Use the terminal startbrowser command for real http:// pages."
            else
              load_page(target, true)
            end
            stop
          end
          cx += lw + 8
        end
      end
    end
  end
end
