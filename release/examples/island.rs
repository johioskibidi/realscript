# Palm Island: walk around a sunny island in third person.
# W/S or Up/Down = walk, A/D or Left/Right = turn, Shift is not needed.
# Explore the beach, palm trees, huts and the lighthouse.

game = enabled
mode = "3d"
title = "Palm Island"
width = 1000
height = 600
background = "#8fd0ff"
fps = 60
fullapp = true

px = 0
pz = 6
yaw = 0
walked = 0
palms = [[-9, 2], [-13, 8], [8, -4], [14, 4], [-5, 14], [10, 14], [-16, -4], [5, -14]]
huts = [[-10, -8, "#e07a5f"], [7, -9, "#3d8bcd"], [11, 8, "#81b29a"]]

every frame
  if key("left") or key("a")
    yaw = yaw - 0.05
  end
  if key("right") or key("d")
    yaw = yaw + 0.05
  end
  moving = false
  if key("up") or key("w")
    px = px + sin(yaw) * 0.2
    pz = pz + cos(yaw) * 0.2
    moving = true
  end
  if key("down") or key("s")
    px = px - sin(yaw) * 0.16
    pz = pz - cos(yaw) * 0.16
    moving = true
  end
  if px < -24
    px = -24
  end
  if px > 24
    px = 24
  end
  if pz < -24
    pz = -24
  end
  if pz > 24
    pz = 24
  end
  if moving
    walked = walked + 1
  end

  # Third-person camera behind the player.
  camera(px - sin(yaw) * 8, 4.6, pz - cos(yaw) * 8, px + sin(yaw) * 2, 1.3, pz + cos(yaw) * 2)

  # Sea, beach and grass.
  ground(-70, -70, 70, 70, -0.6, "#2f6ea5")
  ground(-27, -27, 27, 27, -0.2, "#e4cf8a")
  ground(-21, -21, 21, 21, 0, "#4c9a4c")
  ground(-1.8, -24, 1.8, 24, 0.02, "#c2a370")

  # Palm trees.
  for p in palms
    box(p[1], 2.2, p[2], 0.7, 4.4, 0.7, "#8a6a3a")
    box(p[1] + 0.5, 4.5, p[2], 0.5, 2.2, 0.5, "#7a5a2f")
    box(p[1], 6.0, p[2], 5.4, 0.35, 1.4, "#2f9a4c")
    box(p[1], 6.0, p[2], 1.4, 0.35, 5.4, "#2f9a4c")
    rbox(p[1], 6.0, p[2], 4.4, 0.32, 1.1, 0.785, "#3cb45b")
    rbox(p[1], 6.0, p[2], 4.4, 0.32, 1.1, -0.785, "#3cb45b")
    sphere(p[1] + 0.3, 5.5, p[2] + 0.3, 0.35, "#7a4a22")
  end

  # Huts.
  for h in huts
    box(h[1], 1.8, h[2], 5, 3.6, 5, h[3])
    rbox(h[1], 4.4, h[2], 6.2, 1.3, 6.2, 0.785, "#a14a3a")
    box(h[1], 1.1, h[2] + 2.52, 1.2, 2.2, 0.14, "#6b3f26")
    box(h[1] - 1.5, 2.2, h[2] + 2.52, 1.1, 1, 0.12, "#bfe9ff")
    box(h[1] + 1.5, 2.2, h[2] + 2.52, 1.1, 1, 0.12, "#bfe9ff")
  end

  # Lighthouse on the rocks.
  box(-16, 1, -15, 8, 2, 8, "#8d99ae")
  box(-16, 4, -15, 4.6, 4, 4.6, "#e2e8f0")
  box(-16, 7, -15, 4.0, 2.4, 4.0, "#ef4444")
  box(-16, 9, -15, 3.4, 1.6, 3.4, "#ffe66d")
  sphere(-16, 10.2, -15, 1.6, "#fff3b0")
  rbox(-16, 11.4, -15, 5.6, 1.4, 5.6, 0.785, "#b93a3a")

  # Campfire and rocks.
  sphere(2, 0.5, 9, 0.8, "#ff8a3d")
  sphere(2, 1.0, 9, 0.45, "#ffe66d")
  box(1.3, 0.2, 9, 0.5, 0.4, 2.2, "#7a5230")
  box(2.7, 0.2, 9, 0.5, 0.4, 2.2, "#7a5230")
  sphere(-6, 0.4, 6, 0.9, "#9aa3b5")
  sphere(6, 0.35, 4, 0.7, "#8d99ae")
  sphere(-3, 0.3, 16, 0.8, "#9aa3b5")

  # A small boat on the beach.
  rbox(15, 0.3, -16, 3, 0.9, 6.5, 0.2, "#e07a5f")
  box(15, 1.1, -16, 1.4, 1.1, 2, "#f4f4f4")
  box(15, 2.8, -15.2, 0.16, 3.8, 0.16, "#7a5230")
  box(16, 3.2, -15.2, 1.8, 1.5, 0.1, "#ffe66d")

  # The player.
  bob = 0
  if moving
    bob = abs(sin(walked / 4)) * 0.25
  end
  rbox(px, 0.9 + bob, pz, 1.2, 1.4, 0.9, 0, "#3b82f6")
  box(px, 1.85 + bob, pz, 0.85, 0.85, 0.85, "#ffd9a0")
  box(px - 0.2, 1.95 + bob, pz + 0.42, 0.16, 0.16, 0.08, "#1e293b")
  box(px + 0.2, 1.95 + bob, pz + 0.42, 0.16, 0.16, 0.08, "#1e293b")

  rect(16, 16, 330, 74, "#0b2a4a")
  label(28, 46, "Palm Island", 26, white)
  label(28, 74, "W/S walk  A/D turn", 15, "#9fc7ef")
  label(760, 46, "Steps: " + str(walked), 18, "#0b2a4a")
end
