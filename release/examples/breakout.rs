# Brick Breakout: move the mouse to bounce the ball and break every brick.
# Space starts a new game.

game = enabled
mode = "2d"
title = "Brick Breakout"
width = 800
height = 600
background = "#0e1622"
fps = 60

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

cols = ["#ff5b5b", "#ffb347", "#ffe66d", "#6ee7b7"]

bricks = []
for i from 1 to 40
  bricks = put(bricks, 1)
end
px = 400
bx = 400
by = 330
vx = 4
vy = -4
lives = 3
left = 40
won = false

every frame
  if won
    label(250, 260, "YOU WIN!", 52, gold)
    label(240, 320, "Press Space to play again", 20, white)
    if keypressed("space")
      bricks = []
      for i from 1 to 40
        bricks = put(bricks, 1)
      end
      left = 40
      lives = 3
      bx = 400
      by = 330
      vx = 4
      vy = -4
      won = false
    end
  else
    px = mousex()
    if px < 90
      px = 90
    end
    if px > 710
      px = 710
    end
    if key("left")
      px = px - 9
    end
    if key("right")
      px = px + 9
    end

    bx = bx + vx
    by = by + vy
    if bx < 26 or bx > 774
      vx = 0 - vx
    end
    if by < 26
      vy = 0 - vy
    end
    if by > 540 and by < 566 and bx > px - 85 and bx < px + 85 and vy > 0
      vy = 0 - abs(vy)
      vx = (bx - px) / 10
      if vx == 0
        vx = random(0, 1) * 8 - 4
      end
    end
    if by > 610
      lives = lives - 1
      bx = 400
      by = 330
      vx = 4
      vy = -4
      if lives < 0
        lives = 3
      end
    end

    idx = 0
    for b in bricks
      idx = idx + 1
      if b == 1
        col = (idx - 1) % 10
        row = floor((idx - 1) / 10)
        x0 = 35 + col * 74
        y0 = 70 + row * 30
        if bx > x0 - 8 and bx < x0 + 74 and by > y0 - 8 and by < y0 + 28
          bricks = setat(bricks, idx, 0)
          left = left - 1
          vy = 0 - vy
          if left <= 0
            won = true
          end
        end
      end
    end
  end

  # Bricks.
  idx = 0
  for b in bricks
    idx = idx + 1
    if b == 1
      col = (idx - 1) % 10
      row = floor((idx - 1) / 10)
      x0 = 35 + col * 74
      y0 = 70 + row * 30
      roundrect(x0, y0, 66, 20, 4, cols[row + 1])
    end
  end

  # Paddle and ball.
  roundrect(px - 85, 540, 170, 18, 9, skyblue)
  circle(bx, by, 11, white)
  label(20, 36, "Score: " + str(40 - left), 22, white)
  label(690, 36, "Lives: " + str(lives), 20, "#9fc7ef")
  label(300, 590, "Mouse or arrows move the paddle", 15, "#6f86a3")
end
