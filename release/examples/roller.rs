# Roller Rush: roll the golden ball down the sky track. Dodge the red hurdles.
# Left/Right or A/D to steer. R restarts the run.

game = enabled
mode = "3d"
title = "Roller Rush"
width = 1000
height = 600
background = "#8fd0ff"
fps = 60
fullapp = true

obs = []
for i from 1 to 14
  obs = put(obs, [random(-4, 4), 28 + i * 24, random(2, 3)])
end
ballx = 0
ballz = 0
speed = 0.28
bumps = 0
msgT = 0
msg = ""

every frame
  if key("r")
    ballx = 0
    ballz = 0
    speed = 0.28
    bumps = 0
  end
  if key("left") or key("a")
    ballx = ballx - 0.13
  end
  if key("right") or key("d")
    ballx = ballx + 0.13
  end
  if ballx < -5
    ballx = -5
  end
  if ballx > 5
    ballx = 5
  end

  speed = speed + 0.00022
  ballz = ballz + speed

  # Move hurdles. A light bump slows the ball down.
  no = []
  for o in obs
    x = o[1]
    z = o[2]
    w = o[3]
    if z < ballz - 12
      z = z + 420 + random(0, 40)
      x = random(-4, 4)
      w = random(2, 3)
    end
    if abs(z - ballz) < 1.3 and abs(x - ballx) < w * 0.5 + 0.55
      speed = 0.16
      bumps = bumps + 1
      ballx = ballx + (ballx - x) * 0.35
      msg = "Bump!"
      msgT = 40
    end
    no = put(no, [x, z, w])
  end
  obs = no
  if msgT > 0
    msgT = msgT - 1
  end

  # Camera rolls along behind the ball.
  camera(ballx * 0.5, 5.6, ballz - 11, ballx * 0.5, 0.9, ballz + 10)

  # Sky track with grass sides.
  ground(-6, ballz - 30, 6, ballz + 120, 0, "#2f5f8f")
  ground(-40, ballz - 30, -6, ballz + 120, 0, "#3f8f4f")
  ground(6, ballz - 30, 40, ballz + 120, 0, "#3f8f4f")

  # Rails on both sides.
  base = floor(ballz / 6) * 6
  for i from 0 to 22
    z = base + i * 6
    box(-6.15, 0.55, z, 0.28, 1.1, 0.6, "#e2e8f0")
    box(6.15, 0.55, z, 0.28, 1.1, 0.6, "#e2e8f0")
    box(0, 0.02, z + 3, 0.22, 0.05, 2.2, "#bfe3ff")
  end

  # Trees on the sides.
  for i from 0 to 10
    z2 = base + i * 14
    box(-11, 1.4, z2, 0.8, 2.8, 0.8, "#7a5230")
    box(-11, 3.6, z2, 2.8, 2.2, 2.8, "#2f8f4a")
    box(11, 1.4, z2 + 5, 0.8, 2.8, 0.8, "#7a5230")
    box(11, 3.6, z2 + 5, 2.8, 2.2, 2.8, "#2f8f4a")
  end

  # Hurdles.
  for o in obs
    rbox(o[1], 1.0, o[2], o[3], 2.0, 1.0, 0, "#ff5b5b")
    box(o[1], 2.05, o[2], o[3] + 0.15, 0.18, 1.15, "#ffe66d")
  end

  # The golden ball with a rolling stripe.
  sphere(ballx, 0.92, ballz, 0.92, "#ffe66d")
  box(ballx, 1.74, ballz + 0.35, 0.5, 0.22, 0.6, "#ffb347")
  sphere(ballx, 0.12, ballz, 0.9, "#1b3a5a")

  rect(20, 16, 240, 74, "#0b2a4a")
  label(32, 46, "Roller Rush", 26, white)
  label(32, 74, "Distance: " + str(floor(ballz)) + "   Bumps: " + str(bumps), 17, "#9fc7ef")
  if msgT > 0
    label(450, 100, msg, 30, "#ffb347")
  end
  label(690, 46, "Left / Right or A / D to steer", 16, "#0b2a4a")
end
