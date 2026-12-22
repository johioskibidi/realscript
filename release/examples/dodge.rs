# Dodge the Rocks: move the mouse or use Left/Right to dodge falling rocks.

game = enabled
mode = "2d"
title = "Dodge the Rocks"
width = 640
height = 480
background = "#121826"
fps = 60

px = 320
rocks = []
spawn = 0
score = 0
dead = false
speed = 2.6

every frame
  if dead
    label(150, 190, "OUCH!", 46, "#ff8a8a")
    label(180, 245, "Score: " + str(score), 24, white)
    label(140, 300, "Press Space to play again", 20, "#9fc7ef")
    if keypressed("space")
      rocks = []
      score = 0
      speed = 2.6
      dead = false
    end
  else
    if key("left") or key("a")
      px = px - 8
    end
    if key("right") or key("d")
      px = px + 8
    end
    mx = mousex()
    if mx > 10 and mx < 630
      px = px * 0.8 + mx * 0.2
    end
    if px < 26
      px = 26
    end
    if px > 614
      px = 614
    end

    score = score + 1
    if score % 500 == 0
      speed = speed + 0.5
    end
    spawn = spawn + 1
    if spawn % 24 == 0
      rocks = put(rocks, [random(30, 610), -20, random(0, 2)])
    end
    nr = []
    for r in rocks
      rx = r[1]
      ry = r[2] + speed + r[3]
      if ry < 520
        if ry > 396 and ry < 460 and abs(rx - px) < 30
          dead = true
        end
        nr = put(nr, [rx, ry, r[3]])
      end
    end
    rocks = nr
  end

  # Ground.
  rect(0, 456, 640, 24, "#1e334a")
  for i from 0 to 19
    rect(i * 34, 462, 20, 4, "#2c4b6d")
  end

  # Falling rocks.
  for r in rocks
    circle(r[1], r[2], 15, "#8d99ae")
    circle(r[1] - 4, r[2] - 4, 5, "#b8c2d3")
  end

  # The player.
  roundrect(px - 20, 420, 40, 36, 10, skyblue)
  circle(px - 8, 432, 5, white)
  circle(px + 8, 432, 5, white)
  label(16, 32, "Score: " + str(floor(score / 10)), 22, white)
  label(440, 32, "Mouse / arrows to dodge", 15, "#9fc7ef")
end
