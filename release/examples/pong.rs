# Pong! A playable game made with RealScript.
# Left paddle: W/S or Up/Down keys. Right paddle: move the mouse.
# Space: new ball. The game reads the keyboard and mouse while it plays.

game = enabled
title = "Pong"
mode = "2d"
width = 800
height = 600
background = "#101830"
fps = 60
loop = enabled

px = 300
py = 300
py2 = 300
bx = 400
by = 300
vx = 6
vy = 4
score1 = 0
score2 = 0

every frame
  # The left paddle follows W/S and Up/Down.
  if key("w") or key("up")
    py = py - 9
  end
  if key("s") or key("down")
    py = py + 9
  end
  if py < 70
    py = 70
  end
  if py > 530
    py = 530
  end

  # The right paddle follows the mouse.
  py2 = mousey()
  if py2 < 70
    py2 = 70
  end
  if py2 > 530
    py2 = 530
  end

  # Space puts the ball back in the middle.
  if keypressed("space")
    bx = 400
    by = 300
    if vx > 0
      vx = 0 - 6
    else
      vx = 6
    end
    vy = 4
  end

  # Move the ball and bounce it off the top and bottom walls.
  bx = bx + vx
  by = by + vy
  if by < 20
    by = 20
    vy = 0 - vy
  end
  if by > 580
    by = 580
    vy = 0 - vy
  end

  # Hit the left paddle?
  if bx < 72 and bx > 40 and vx < 0
    if by > py - 80 and by < py + 80
      bx = 72
      vx = 0 - vx + 0.5
      if vx > 15
        vx = 15
      end
    end
  end

  # Hit the right paddle?
  if bx > 728 and bx < 760 and vx > 0
    if by > py2 - 80 and by < py2 + 80
      bx = 728
      vx = 0 - vx - 0.5
      if vx < 0 - 15
        vx = 0 - 15
      end
    end
  end

  # Score a point when the ball passes a paddle.
  if bx < 20
    score2 = score2 + 1
    bx = 400
    by = 300
    vx = 6
    if random(0, 1) == 0
      vy = 4
    else
      vy = 0 - 4
    end
  end
  if bx > 780
    score1 = score1 + 1
    bx = 400
    by = 300
    vx = 0 - 6
    if random(0, 1) == 0
      vy = 4
    else
      vy = 0 - 4
    end
  end

  # Draw the court, paddles, ball and score.
  for i from 0 to 14
    rect(398, i * 40 + 10, 4, 20, "#2b3a5c")
  end
  rect(40, py - 70, 20, 140, skyblue)
  rect(740, py2 - 70, 20, 140, gold)
  circle(bx, by, 10, white)
  label(290, 90, str(score1), 52, white)
  label(480, 90, str(score2), 52, gold)
  label(20, 30, "W/S or Up/Down: left paddle", 16, "#8fa3c8")
  label(20, 575, "Mouse: right paddle    Space: new ball", 16, "#8fa3c8")
end
