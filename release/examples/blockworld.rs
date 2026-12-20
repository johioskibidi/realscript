# Block World: a small block-style world drawn with the RealScript game engine.

game = enabled
title = "Block World"
width = 800
height = 500
background = "#87ceeb"
frames = 480
fps = 60
loop = enabled

px = 80
py = 320
dir = 1
walking = 0

every frame
  px = px + 3 * dir
  if px > 700
    dir = 0 - dir
  end
  if px < 80
    dir = 0 - dir
  end
  walking = walking + 1

  # sun and clouds
  circle(690, 80, 46, yellow)
  rect(110, 70, 140, 34, white)
  rect(150, 50, 90, 34, white)

  # hills
  circle(180, 480, 170, green)
  circle(560, 520, 210, green)

  # tree made of blocks
  rect(610, 280, 30, 120, brown)
  rect(545, 220, 160, 70, green)
  rect(575, 170, 100, 60, green)

  # ground made of blocks
  for i from 0 to 9
    rect(i * 80, 400, 80, 100, brown)
    rect(i * 80, 400, 80, 16, green)
  end

  # the player, built from blocks
  jump = 8 * abs(sin(walking / 8))
  rect(px, py - jump, 44, 44, skyblue)
  rect(px + 6, py + 12 - jump, 8, 8, white)
  rect(px + 26, py + 12 - jump, 8, 8, white)
  rect(px + 6, py + 28 - jump, 30, 6, navy)

  label(20, 40, "Block World", 30, white)
end
