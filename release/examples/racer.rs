# Highway Racer: steer your blue car between the traffic.
# Left/Right or A/D to change lane. Space starts a new race.

game = enabled
mode = "3d"
title = "Highway Racer"
width = 1000
height = 600
background = "#7fc4ef"
fps = 60
fullapp = true

colors = ["", "#ff5b5b", "#ffe66d", "#7dff8a", "#c39bff", "#ffa94d"]
traffic = []
for i from 1 to 12
  traffic = put(traffic, [-4.5 + random(0, 4) * 3, 30 + i * 14, random(1, 5)])
end
carx = 0
speed = 1.1
scroll = 0
score = 0
dead = false

command shift_traffic(l, sp)
  out = []
  for c in l
    x = c[1]
    z = c[2] - sp
    k = c[3]
    if z < -18
      z = 170 + random(0, 90)
      x = -4.5 + random(0, 4) * 3
      k = k + 1
      if k > 5
        k = 1
      end
    end
    out = put(out, [x, z, k])
  end
  return out
end

command newrace()
  traffic = []
  for i from 1 to 12
    traffic = put(traffic, [-4.5 + random(0, 4) * 3, 30 + i * 14, random(1, 5)])
  end
  return 0
end

every frame
  if dead
    label(290, 220, "CRASH!", 58, "#ff8a8a")
    label(340, 276, "Score: " + str(score), 26, white)
    label(300, 328, "Press Space to race again", 20, "#ffffff")
    if keypressed("space")
      nothing = newrace()
      carx = 0
      speed = 1.1
      score = 0
      dead = false
    end
  else
    if key("left") or key("a")
      carx = carx - 0.17
    end
    if key("right") or key("d")
      carx = carx + 0.17
    end
    if carx < -4.5
      carx = -4.5
    end
    if carx > 4.5
      carx = 4.5
    end
    score = score + 1
    if score % 700 == 0
      speed = speed + 0.15
    end
    scroll = scroll + speed
    traffic = shift_traffic(traffic, speed)
    for c in traffic
      if c[2] > -2.8 and c[2] < 3.4 and abs(c[1] - carx) < 1.75
        dead = true
      end
    end
  end

  # Grass and road.
  ground(-40, -60, -5.5, 230, 0, "#3f8f4f")
  ground(5.5, -60, 40, 230, 0, "#3f8f4f")
  ground(-5.5, -60, 5.5, 230, 0, "#2e333d")

  # Lane dashes.
  for i from 0 to 28
    z = 200 - ((i * 12 + scroll) % 348)
    box(-1.75, 0.03, z, 0.16, 0.05, 4, "#f4f4f4")
    box(1.75, 0.03, z, 0.16, 0.05, 4, "#f4f4f4")
  end

  # Side posts.
  for i from 0 to 22
    z2 = 230 - ((i * 22 + scroll) % 484)
    box(-6.3, 1.2, z2, 0.3, 2.4, 0.3, "#ffffff")
    box(6.3, 1.2, z2, 0.3, 2.4, 0.3, "#ff5b5b")
  end

  # Camera sits behind the player car.
  camera(carx * 0.5, 4.4, -9.5, carx * 0.5, 1.0, 22)

  # Traffic cars.
  for c in traffic
    rbox(c[1], 0.55, c[2], 1.7, 0.7, 3.4, 0, colors[c[3]])
    box(c[1], 1.05, c[2] - 0.1, 1.35, 0.5, 1.6, "#bfe9ff")
    box(c[1] - 0.7, 0.42, c[2] - 1.1, 0.3, 0.36, 0.7, "#1e293b")
    box(c[1] + 0.7, 0.42, c[2] - 1.1, 0.3, 0.36, 0.7, "#1e293b")
  end

  # Player car.
  if dead == false
    rbox(carx, 0.55, 0, 1.75, 0.7, 3.5, 0, "#3b82f6")
    box(carx, 1.06, 0.2, 1.4, 0.5, 1.7, "#bfe9ff")
    box(carx - 0.72, 0.42, -1.1, 0.3, 0.36, 0.7, "#1e293b")
    box(carx + 0.72, 0.42, -1.1, 0.3, 0.36, 0.7, "#1e293b")
  end

  rect(20, 16, 200, 42, "#0b2a4a")
  label(32, 45, "Score: " + str(score), 22, white)
  label(620, 42, "Left / Right or A / D to steer", 16, "#0b2a4a")
end
