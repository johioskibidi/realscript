# Block Craft: walk around a small block world made of boxes.
# W / S or Up / Down = walk forward and back. A / D or Left / Right = turn.
# Q / E = step sideways. Visit the houses, the pond and the campfire.

game = enabled
mode = "3d"
title = "Block Craft"
width = 1000
height = 600
background = "#87ceeb"
fps = 60
fullapp = true

px = 0
pz = 10
yaw = 0

trees = [[-8, 4], [-12, -4], [-6, -12], [6, -8], [11, -14], [-15, 14], [15, 6], [9, 22]]
houses = [[-10, 20, "#d9774a"], [13, 18, "#c9b37e"]]

every frame
  if key("left") or key("a")
    yaw = yaw - 0.045
  end
  if key("right") or key("d")
    yaw = yaw + 0.045
  end
  if key("up") or key("w")
    px = px + sin(yaw) * 0.15
    pz = pz + cos(yaw) * 0.15
  end
  if key("down") or key("s")
    px = px - sin(yaw) * 0.15
    pz = pz - cos(yaw) * 0.15
  end
  if key("q")
    px = px - cos(yaw) * 0.13
    pz = pz + sin(yaw) * 0.13
  end
  if key("e")
    px = px + cos(yaw) * 0.13
    pz = pz - sin(yaw) * 0.13
  end
  if px < -40
    px = -40
  end
  if px > 40
    px = 40
  end
  if pz < -40
    pz = -40
  end
  if pz > 55
    pz = 55
  end

  # First-person camera.
  bob = sin(px * 2 + pz * 2) * 0.04
  camera(px, 2.3 + bob, pz, px + sin(yaw) * 6, 2.1 + bob, pz + cos(yaw) * 6)

  # Ground, path and pond.
  ground(-60, -60, 60, 70, 0, "#4c9a4c")
  ground(-2.2, 30, 2.2, 46, 0.02, "#c2a370")
  ground(-2.2, 12, 2.2, 30, 0.02, "#c2a370")
  ground(7, 9, 16, 17, 0.03, "#3b82c4")
  box(11.5, 0.03, 13, 0.4, 0.04, 9, "#8a6a3a")

  # Sun and clouds.
  sphere(34, 26, 46, 4.2, "#ffe66d")
  for i from 1 to 9
    box(-48 + i * 11, 17 + (i % 3) * 1.4, 6 - (i * 7) % 44, 9, 1.2, 4.5, "#ffffff")
  end

  # Trees.
  for t in trees
    box(t[1], 1.7, t[2], 0.75, 3.4, 0.75, "#7a5230")
    box(t[1], 4.2, t[2], 3.2, 2.2, 3.2, "#2f8f4a")
    box(t[1], 5.6, t[2], 2.1, 1.4, 2.1, "#3cb45b")
  end

  # Houses.
  for h in houses
    box(h[1], 2, h[2], 6, 4, 6, h[3])
    rbox(h[1], 4.8, h[2], 6.8, 1.1, 6.8, 0.785, "#8a3b2f")
    box(h[1], 1.2, h[2] + 3.02, 1.3, 2.4, 0.15, "#6b3f26")
    box(h[1] - 1.8, 2.4, h[2] + 3.02, 1.2, 1.1, 0.12, "#bfe9ff")
    box(h[1] + 1.8, 2.4, h[2] + 3.02, 1.2, 1.1, 0.12, "#bfe9ff")
  end

  # Campfire near the start.
  circle(0, 0, 0, "#000000")
  sphere(3.2, 0.45, 7.5, 0.65, "#ff8a3d")
  sphere(3.2, 0.9, 7.5, 0.4, "#ffe66d")
  box(2.6, 0.2, 7.5, 0.5, 0.4, 2.2, "#7a5230")
  box(3.8, 0.2, 7.5, 0.5, 0.4, 2.2, "#7a5230")

  # Friendly HUD.
  rect(16, 16, 300, 76, "#0b2a4a")
  label(28, 46, "Block Craft", 26, white)
  label(28, 74, "W/S walk  A/D turn  Q/E sideways", 14, "#9fc7ef")
  rect(494, 296, 12, 4, "#ffffff")
  rect(500, 290, 4, 12, "#ffffff")
end
