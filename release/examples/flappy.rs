# Flappy Dot: press Space or Up to fly through the gaps. Don't touch the pipes!

game = enabled
mode = "2d"
title = "Flappy Dot"
width = 640
height = 480
background = "#6ec6ff"
fps = 60

birdy = 230
vy = 0
pipes = []
spawn = 0
score = 0
dead = false
speed = 3.2

every frame
  if dead
    label(150, 190, "GAME OVER", 44, white)
    label(215, 245, "Score: " + str(score), 24, gold)
    label(150, 300, "Press Space to try again", 20, "#0b2a4a")
    if keypressed("space")
      birdy = 230
      vy = 0
      pipes = []
      spawn = 0
      score = 0
      dead = false
    end
  else
    if keypressed("space") or keypressed("up")
      vy = -7
    end
    vy = vy + 0.45
    birdy = birdy + vy
    if birdy < 18 or birdy > 438
      dead = true
    end

    spawn = spawn + 1
    if spawn % 70 == 0
      pipes = put(pipes, [650, random(120, 320), 0])
    end
    np = []
    for p in pipes
      px = p[1] - speed
      g = p[2]
      sc = p[3]
      if px > -70
        if px + 70 < 100 and sc == 0
          score = score + 1
          sc = 1
        end
        if px < 130 and px + 70 > 130 and (birdy < g - 65 or birdy > g + 65)
          dead = true
        end
        np = put(np, [px, g, sc])
      end
    end
    pipes = np
  end

  # Clouds and ground.
  circle(100, 70, 34, "#ffffff")
  circle(140, 70, 42, "#ffffff")
  circle(520, 120, 38, "#ffffff")
  rect(60, 110, 120, 24, "#ffffff")
  rect(0, 438, 640, 42, "#59c26f")
  rect(0, 456, 640, 24, "#3ea759")

  # Pipes.
  for p in pipes
    px = p[1]
    g = p[2]
    rect(px, 0, 70, g - 65, "#3cb44b")
    rect(px - 6, g - 75, 82, 16, "#2f9a3d")
    rect(px, g + 65, 70, 438 - (g + 65), "#3cb44b")
    rect(px - 6, g + 59, 82, 16, "#2f9a3d")
  end

  # The bird.
  circle(110, birdy, 17, gold)
  circle(117, birdy - 5, 4, white)
  circle(119, birdy - 5, 2, black)
  rect(122, birdy, 14, 5, orange)

  rect(250, 14, 140, 34, "#0b2a4a")
  label(272, 38, "Score: " + str(score), 22, white)
  label(14, 32, "Space / Up = flap", 16, "#0b2a4a")
end
