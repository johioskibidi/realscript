# Space Run: fly your ship past the asteroids. Left/Right or A/D to steer.
# Press Space to fly again after a crash.

game = enabled
mode = "3d"
title = "Space Run"
width = 1000
height = 600
background = "#05060f"
fps = 60
fullapp = true

rocks = []
for i from 1 to 14
  rocks = put(rocks, [random(-16, 16), random(-1, 7), -10 - i * 7, random(1, 2)])
end
px = 0
score = 0
dead = false
speed = 0.7
t = 0

command move_rocks(l, sp)
  out = []
  for r in l
    x = r[1]
    y = r[2]
    z = r[3] + sp
    s = r[4]
    if z > 9
      z = -105 - random(0, 25)
      x = random(-17, 17)
      y = random(-1, 8)
    end
    out = put(out, [x, y, z, s])
  end
  return out
end

every frame
  if dead
    label(300, 230, "CRASH!", 56, "#ff8a8a")
    label(330, 284, "Score: " + str(score), 26, white)
    label(300, 336, "Press Space to fly again", 20, "#9fc7ef")
    if keypressed("space")
      rocks = []
      for i from 1 to 14
        rocks = put(rocks, [random(-16, 16), random(-1, 7), -10 - i * 7, random(1, 2)])
      end
      px = 0
      score = 0
      dead = false
      speed = 0.7
    end
  else
    if key("left") or key("a")
      px = px - 0.55
    end
    if key("right") or key("d")
      px = px + 0.55
    end
    if px < -16
      px = -16
    end
    if px > 16
      px = 16
    end
    score = score + 1
    if score % 600 == 0
      speed = speed + 0.12
    end
    rocks = move_rocks(rocks, speed)
    for r in rocks
      if r[3] > 1.5 and r[3] < 6.5 and abs(r[1] - px) < r[4] + 0.9 and r[2] > -0.5 and r[2] < 3.5
        dead = true
      end
    end
  end

  # Moving stars.
  t = t + 0.4
  for i from 1 to 60
    sx = (i * 173) % 180 - 90
    sz = (i * 97 - floor(t) * (i % 3 + 1) * 8) % 320 - 160
    sy = (i * 53) % 80 - 10
    box(sx, sy, sz + 60, 0.14, 0.14, 0.14, "#8fa7ff")
  end

  # Camera follows the ship from behind.
  camera(px * 0.45, 3.4, 11, px * 0.45, 1.6, -30)

  # Asteroids.
  for r in rocks
    rbox(r[1], r[2], r[3], r[4], r[4], r[4], 0.3, "#9aa3b5")
    box(r[1] + r[4] * 0.3, r[2] + r[4] * 0.3, r[3] + r[4] * 0.5, r[4] * 0.35, r[4] * 0.35, r[4] * 0.35, "#c4cbd9")
  end

  # Player ship.
  if dead == false
    rbox(px, 1.6, 4, 1.6, 0.5, 2.6, 0, "#7cc7ff")
    box(px, 2.0, 4.2, 0.8, 0.4, 0.9, "#bfe9ff")
    box(px - 1.0, 1.5, 4.3, 0.25, 0.2, 3.4, "#ff8a5b")
    box(px + 1.0, 1.5, 4.3, 0.25, 0.2, 3.4, "#ff8a5b")
  end

  rect(20, 16, 190, 42, "#0b1224")
  label(32, 45, "Score: " + str(score), 22, white)
  label(40, 82, "Left / Right or A / D to steer", 16, "#9fc7ef")
end
