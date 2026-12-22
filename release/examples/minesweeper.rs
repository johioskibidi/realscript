# Mini Minesweeper: click squares to find the safe ones. Each number tells you
# how many bombs touch that square. Find all 56 safe squares to win! Space = new game.

game = enabled
mode = "2d"
title = "Mini Minesweeper"
width = 568
height = 664
background = "#101c30"
fps = 60

command makebombs()
  b = []
  repeat while length(b) < 8
    p = random(1, 64)
    if contains(b, p) == false
      b = put(b, p)
    end
  end
  return b
end

command countbombs(bombs, cell)
  col = (cell - 1) % 8
  row = floor((cell - 1) / 8)
  c = 0
  for dr from -1 to 1
    for dc from -1 to 1
      if dr != 0 or dc != 0
        rr = row + dr
        cc = col + dc
        if rr >= 0 and rr < 8 and cc >= 0 and cc < 8
          if contains(bombs, rr * 8 + cc + 1)
            c = c + 1
          end
        end
      end
    end
  end
  return c
end

numcol = ["", "#7cc7ff", "#7dff8a", "#ffe66d", "#ffa94d", "#ff7a7a", "#ff8ab3", "#c39bff", "#ffffff"]

command setat(l, p, v)
  out = []
  n = 0
  for x in l
    n = n + 1
    if n == p
      out = put(out, v)
    else
      out = put(out, x)
    end
  end
  return out
end

bombs = makebombs()
open = []
for i from 1 to 64
  open = put(open, 0)
end
state = 0
opened = 0

every frame
  mx = mousex()
  my = mousey()

  if keypressed("space")
    bombs = makebombs()
    open = []
    for i from 1 to 64
      open = put(open, 0)
    end
    state = 0
    opened = 0
  end

  if clicked()
    if state != 0
      if my >= 600
        bombs = makebombs()
        open = []
        for i from 1 to 64
          open = put(open, 0)
        end
        state = 0
        opened = 0
      end
    else if mx >= 60 and mx < 508 and my >= 100 and my < 548
      col = floor((mx - 60) / 56)
      row = floor((my - 100) / 56)
      cell = row * 8 + col + 1
      if open[cell] == 0
        if contains(bombs, cell)
          open = setat(open, cell, 3)
          state = 1
        else
          open = setat(open, cell, 1)
          opened = opened + 1
          if opened >= 56
            state = 2
          end
        end
      end
    end
  end

  label(30, 52, "Mini Minesweeper", 32, white)
  label(30, 82, "Safe squares found: " + str(opened) + " / 56", 18, "#9fc7ef")

  for r from 0 to 7
    for c from 0 to 7
      cell = r * 8 + c + 1
      x = 60 + c * 56
      y = 100 + r * 56
      v = open[cell]
      if v == 0
        roundrect(x + 2, y + 2, 52, 52, 8, "#2c4b87")
      else
        roundrect(x + 2, y + 2, 52, 52, 8, "#1b2c4a")
        if v == 1
          n = countbombs(bombs, cell)
          if n > 0
            label(x + 19, y + 37, str(n), 26, numcol[n + 1])
          end
        else if v == 3
          circle(x + 28, y + 28, 14, "#ff5b5b")
          circle(x + 22, y + 24, 4, "#ffffff")
        end
        if state == 1 and v != 3 and contains(bombs, cell)
          circle(x + 28, y + 28, 14, "#8a3030")
        end
      end
    end
  end

  if state == 1
    label(160, 594, "BOOM! Press Space to try again", 22, "#ff8a8a")
  else if state == 2
    label(190, 594, "YOU WIN! Press Space", 24, "#7dff8a")
  else
    label(190, 594, "Click a square to open it", 18, "#6f86a3")
  end
  label(190, 630, "Space starts a new game", 16, "#6f86a3")
end
