# Bounce! A small game made with the built-in RealScript game engine.
# The page opens in your browser and plays the frames again and again.

game = enabled
title = "Bounce!"
width = 640
height = 480
background = "#101830"
frames = 600
fps = 60
loop = enabled

ballx = 320
bally = 100
dx = 6
dy = 5
hits = 0

every frame
  ballx = ballx + dx
  bally = bally + dy

  if ballx > 600 or ballx < 40
    dx = 0 - dx
    hits = hits + 1
  end
  if bally > 440 or bally < 40
    dy = 0 - dy
    hits = hits + 1
  end

  circle(ballx, bally, 40, gold)
  rect(260, 440, 120, 20, blue)
  rect(0, 465, 640, 15, navy)
  label(20, 40, "Bounce!", 28, white)
  label(500, 40, "Hits: " + hits, 22, skyblue)
end
