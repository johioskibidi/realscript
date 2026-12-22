# Simple Calculator: click the buttons with the mouse. Big and easy to use.

game = enabled
mode = "2d"
title = "Calculator"
width = 420
height = 600
background = "#101a30"
fps = 60

command tonum(s)
  n = 0
  for c in split(s, "")
    p = idx("0123456789", c)
    if p > 0
      n = n * 10 + p - 1
    end
  end
  return n
end

labels = ["7", "8", "9", "/", "4", "5", "6", "*", "1", "2", "3", "-", "C", "0", "=", "+"]
cur = ""
total = 0
op = ""
started = false
hint = "Type a number"

every frame
  mx = mousex()
  my = mousey()

  if clicked()
    col = floor((mx - 20) / 95)
    row = floor((my - 210) / 90)
    if mx >= 20 and mx < 400 and my >= 210 and my < 570
      if col < 4 and row < 4
        b = labels[row * 4 + col + 1]
        if b == "C"
          cur = ""
          total = 0
          op = ""
          started = false
          hint = "Cleared"
        else if b == "+" or b == "-" or b == "*" or b == "/"
          if cur != ""
            total = tonum(cur)
            cur = ""
          end
          op = b
          hint = "Now pick the next number"
        else if b == "="
          if op != "" and cur != ""
            n = tonum(cur)
            if op == "+"
              total = total + n
            else if op == "-"
              total = total - n
            else if op == "*"
              total = total * n
            else if op == "/"
              if n == 0
                hint = "Cannot divide by zero"
                total = 0
              else
                total = total / n
              end
            end
            if op != "/" or n != 0
              cur = str(total)
              hint = "Done!"
            else
              cur = ""
            end
            op = ""
            started = true
          end
        else
          if length(cur) < 10
            if started
              cur = ""
              started = false
            end
            cur = cur + b
            hint = "Keep going"
          end
        end
      end
    end
  end

  # Screen.
  roundrect(20, 24, 380, 160, 18, "#1b2a4a")
  shown = cur
  if shown == ""
    shown = "0"
  end
  label(40, 120, shown, 56, white)
  if op != ""
    label(40, 164, "Next: " + op, 18, "#7cc7ff")
  else
    label(40, 164, hint, 18, "#7cc7ff")
  end
  if op != "" and cur != ""
    label(290, 164, "= " + str(total) + " " + op, 18, "#9fc7ef")
  end

  # Buttons.
  for i from 0 to 15
    col = i % 4
    row = floor(i / 4)
    x = 20 + col * 95
    y = 210 + row * 90
    b = labels[i + 1]
    c = "#24365c"
    tc = white
    if b == "="
      c = "#22a35a"
    end
    if b == "C"
      c = "#b93a3a"
    end
    if b == "/" or b == "*" or b == "-" or b == "+"
      c = "#2f4f87"
      tc = "#ffe66d"
    end
    if mx >= x and mx < x + 86 and my >= y and my < y + 78
      c = "#3b5794"
    end
    roundrect(x, y, 86, 78, 14, c)
    label(x + 30, y + 48, b, 32, tc)
  end
end
