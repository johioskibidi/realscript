# Island Flyover: a calm 3D movie. The camera circles a little island town
# with a beach, a lighthouse, trees and colorful houses. It loops again and again.

game = enabled
mode = "3d"
title = "Island Flyover"
width = 1000
height = 600
background = "#8fd0ff"
frames = 360
fps = 36
loop = enabled
fullapp = true

housecol = ["#e07a5f", "#f2cc8f", "#81b29a", "#3d8bcd", "#c39bd3", "#f4a261"]
houses = [[-8, -6, 0], [-2, -8, 1], [5, -6, 2], [-14, 3, 3], [10, 2, 4], [2, 9, 5], [-7, 11, 1], [15, -9, 0], [-18, -12, 2], [14, 14, 3]]

t = 0
red = true

every frame
  t = t + 1
  ang = t / 60
  camera(cos(ang) * 62, 24 + sin(t / 28) * 5, sin(ang) * 62, 0, 4, 0)

  # Sea, beach and island grass.
  ground(-150, -150, 150, 150, -0.6, "#2f6ea5")
  ground(-46, -46, 46, 46, -0.25, "#e4cf8a")
  ground(-36, -36, 36, 36, 0, "#4c9a4c")
  ground(-12, -34, 4, 34, 0.02, "#c2a370")
  ground(-30, -4, 30, 2, 0.03, "#c2a370")

  # A small hill with trees.
  sphere(-20, -2, 16, 10, "#3f8f4f")
  sphere(-18, -1.5, 14, 7, "#4ca65d")
  for i from 1 to 14
    tx = -30 + (i * 11) % 58
    tz = -28 + (i * 17) % 54
    r = 2
    if abs(tx) < 4 or abs(tz) < 3
      tx = tx + 12
      tz = tz + 12
    end
    box(tx, 1.4, tz, 0.8, 2.8, 0.8, "#7a5230")
    box(tx, 3.8, tz, 3, 2.4, 3, "#2f8f4a")
    box(tx, 5.4, tz, 2, 1.5, 2, "#3cb45b")
  end

  # Colorful town houses.
  idx = 0
  for h in houses
    idx = idx + 1
    x = h[1]
    z = h[2]
    k = h[3]
    box(x + 6, 2.5, z, 6.2, 5, 6.2, "#d8c9a8")
    box(x + 6, 3.4, z, 6.6, 3.2, 6.6, housecol[k + 1])
    rbox(x + 6, 6.1, z, 7.4, 1.6, 7.4, 0.785, "#a14a3a")
    box(x + 6, 1.2, z + 3.4, 1.4, 2.4, 0.2, "#6b3f26")
    box(x + 4.2, 4, z + 3.45, 1.3, 1.2, 0.16, "#bfe9ff")
    box(x + 7.8, 4, z + 3.45, 1.3, 1.2, 0.16, "#bfe9ff")
  end

  # Lighthouse on the north point.
  box(26, 2, -24, 6, 4, 6, "#e2e8f0")
  box(26, 6, -24, 4.4, 4, 4.4, "#ef4444")
  box(26, 9.6, -24, 4.4, 3.2, 4.4, "#e2e8f0")
  box(26, 11.6, -24, 3.2, 1.2, 3.2, "#ffd93b")
  sphere(26, 13, -24, 1.5, "#fff3b0")
  rbox(26, 14.4, -24, 5.4, 1.4, 5.4, 0.785, "#b93a3a")

  # A wooden pier with a small boat.
  box(0, 0.6, -38, 2.6, 0.3, 18, "#9a7446")
  for i from 0 to 4
    box(-1.3, 0.2, -46 + i * 4, 0.35, 1.4, 0.35, "#6b4f2e")
    box(1.3, 0.2, -46 + i * 4, 0.35, 1.4, 0.35, "#6b4f2e")
  end
  rbox(5, 0.2, -40, 3.2, 1, 7, 0.12, "#e07a5f")
  box(5, 1.0, -40, 1.6, 1.2, 2, "#f4f4f4")
  box(5, 3.0, -39, 0.18, 4.2, 0.18, "#7a5230")
  box(6.2, 3.4, -39, 2.1, 1.8, 0.12, "#ffe66d")

  # Clouds passing above.
  for i from 1 to 10
    cx = ((i * 47 + t * 0.25) % 220) - 110
    cz = ((i * 91) % 200) - 100
    box(cx, 30 + (i % 3) * 3, cz, 12, 1.6, 6, "#ffffff")
    box(cx + 3, 31.6, cz + 1, 7, 1.5, 4, "#ffffff")
  end

  label(30, 50, "Island Flyover", 34, white)
  label(30, 82, "A looping RealScript 3D movie", 16, "#0b2a4a")
end
