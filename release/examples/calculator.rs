# Simple Calculator: click the buttons with the mouse. Big and easy to use.
# You can chain many numbers: 2 + 3 + 4 * 5 = shows the result.

game = enabled
mode = "2d"
title = "Calculator"
width = 420
height = 600
background = "#101a30"
fps = 60

command digit_of(c)
  for i from 1 to 10
    if c == idx("0123456789", i)
      return i - 1
    end
  end
  return 0 - 1
end

command tonum(s)
  n = 0
  frac = 0
  p = 0.1
  neg = false
  for c in split(s, "")
    if c == "-"
      neg = true
    else if c == "."
      frac = 1
    else
      d = digit_of(c)
      if d >= 0
        if frac == 0
          n = n * 10 + d
        else
          n = n + d * p
          p = p * 0.1
        end
      end
    end
  end
  if neg
    n = 0 - n
  end
  return n
end

command apply(a, b, o)
  if o == "+"
    return a + b
  else if o == "-"
    return a - b
  else if o == "*"
    return a * b
  else if o == "/"
    if b == 0
      return 0
    end
    return a / b
  end
  return b
end

labels = ["7", "8", "9", "/", "4", "5", "6", "*", "1", "2", "3", "-", "C", "0", "=", "+"]
cur = ""
total = 0
op = ""
past = ""
started = false
err = false
hint = "Type numbers, then + - * /"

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
          past = ""
          started = false
          err = false
          hint = "Cleared"
        else if b == "+" or b == "-" or b == "*" or b == "/"
          if err
            hint = "Press C first"
          else if cur != ""
            n = tonum(cur)
            if op != "" and op == "/" and n == 0
              err = true
              total = 0
              cur = ""
              op = ""
              past = ""
              hint = "Cannot divide by zero"
            else
              if op != ""
                total = apply(total, n, op)
                past = past + " " + op + " " + cur
              else
                total = n
                past = cur
              end
              op = b
              cur = ""
              started = false
              hint = "Pick another number"
            end
          else if op != ""
            op = b
          else
            hint = "Type a number first"
          end
        else if b == "="
          if err
            hint = "Press C first"
          else if op != "" and cur != ""
            n = tonum(cur)
            if op == "/" and n == 0
              err = true
              total = 0
              cur = ""
              op = ""
              past = ""
              hint = "Cannot divide by zero"
            else
              r = apply(total, n, op)
              hint = past + " " + op + " " + cur + " = " + str(r)
              total = r
              cur = str(r)
              op = ""
              past = ""
              started = true
            end
          else if op != "" and cur == ""
            hint = "Type the next number"
          end
        else
          if err
            hint = "Press C first"
          else
            if started
              cur = ""
              started = false
            end
            if cur == "0"
              cur = b
            else if length(cur) < 10
              cur = cur + b
            end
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
  line = hint
  if op != ""
    line = past + " " + op
  end
  label(40, 164, line, 18, "#7cc7ff")
  if op != "" and cur != ""
    label(300, 164, "= " + str(total), 18, "#9fc7ef")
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
