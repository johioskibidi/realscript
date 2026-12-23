app "Calculator" 360 450

disp = "0"
acc = 0
op = ""
fresh = true

command reset_calc()
  disp = "0"
  acc = 0
  op = ""
  fresh = true
end

command press(k)
  if k == "C" then
    reset_calc()
    return
  end
  if k == "=" then
    if op != "" then
      if fresh then
        disp = str(acc)
        op = ""
        return
      end
      v = number(disp)
      if op == "+" then
        disp = str(acc + v)
      else if op == "-" then
        disp = str(acc - v)
      else if op == "*" then
        disp = str(acc * v)
      else if op == "/" then
        if v == 0 then
          disp = "Cannot divide by 0"
        else
          disp = str(acc / v)
        end
      end
      acc = 0
      op = ""
      fresh = true
    end
    return
  end
  if k == "+" or k == "-" or k == "*" or k == "/" then
    if op != "" and fresh == false then
      v = number(disp)
      if op == "+" then
        acc = acc + v
      else if op == "-" then
        acc = acc - v
      else if op == "*" then
        acc = acc * v
      else if op == "/" then
        if v == 0 then
          disp = "Cannot divide by 0"
          acc = 0
          op = ""
          fresh = true
          return
        else
          acc = acc / v
        end
      end
      disp = str(acc)
    else if op == "" then
      acc = number(disp)
      disp = str(acc)
    end
    op = k
    fresh = true
    return
  end
  if fresh then
    if k == "." then
      disp = "0."
    else
      disp = k
    end
    fresh = false
  else
    if len(disp) < 16 then
      if disp == "0" and k != "." then
        disp = k
      else
        disp = disp + k
      end
    end
  end
end

every frame
  clear(rgb(13, 19, 36))
  roundrect(16, 16, 328, 86, 12, rgb(8, 14, 28))
  label(30, 42, sub(disp, 0, 24), 32, rgb(236, 244, 255))
  keys = ["7", "8", "9", "/", "4", "5", "6", "*", "1", "2", "3", "-", "0", ".", "C", "+"]
  for i from 0 to 15
    col = i - floor(i / 4) * 4
    row = floor(i / 4)
    x = 16 + col * 84
    y = 118 + row * 64
    bc = rgb(28, 42, 74)
    k = item(keys, i)
    if k == "/" or k == "*" or k == "-" or k == "+" then
      bc = rgb(70, 62, 190)
    end
    if k == "C" then
      bc = rgb(170, 60, 80)
    end
    roundrect(x, y, 76, 56, 10, bc)
    label(x + 30, y + 16, k, 32, rgb(236, 244, 255))
  end
  roundrect(16, 374, 328, 56, 10, rgb(40, 150, 110))
  label(166, 390, "=", 32, rgb(240, 255, 248))
  if clicked() then
    mx = mousex()
    my = mousey()
    if my >= 118 and my < 118 + 4 * 64 and mx >= 16 and mx < 16 + 4 * 84 then
      col = floor((mx - 16) / 84)
      row = floor((my - 118) / 64)
      press(item(keys, row * 4 + col))
    else if my >= 374 and my < 430 and mx >= 16 and mx < 344 then
      press("=")
    end
  end
end
