# Solar System: a little model of the Sun, six planets and a moon.
# Left / Right arrows orbit the camera around the planets.

game = enabled
mode = "3d"
title = "Solar System"
width = 1000
height = 600
background = "#04050d"
fps = 60
fullapp = true

ang = 0.4
t = 0
planets = [[5, 0.55, 2.2, "#b0b6c3", 0], [7.5, 0.8, 1.5, "#ffb347", 1], [10.2, 0.9, 1.1, "#3b82f6", 2], [13, 0.7, 0.85, "#ef4444", 3], [17, 1.8, 0.6, "#d9a066", 4], [22, 1.5, 0.45, "#e8d27a", 5]]

every frame
  if key("left") or key("a")
    ang = ang - 0.02
  end
  if key("right") or key("d")
    ang = ang + 0.02
  end
  t = t + 0.016

  # Orbit camera around the Sun.
  camera(sin(ang) * 36, 17, cos(ang) * 36, 0, 0, 0)

  # Stars in the far sky.
  for i from 1 to 70
    box(((i * 173) % 190) - 95, ((i * 97) % 90) - 25, ((i * 53) % 190) - 95, 0.22, 0.22, 0.22, "#8fa7ff")
  end

  # The Sun.
  sphere(0, 0, 0, 3.4, "#ffd93b")
  sphere(0, 0, 0, 4.1, "#ffb02e")

  # The planets.
  for p in planets
    a = t * p[3] + p[5] * 1.3
    sphere(cos(a) * p[1], 0, sin(a) * p[1], p[2], p[4])
  end

  # A little moon that circles the blue planet.
  ea = t * 1.1 + 2.6
  ex = cos(ea) * 10.2
  ez = sin(ea) * 10.2
  sphere(ex + cos(t * 9) * 1.7, 0.2, ez + sin(t * 9) * 1.7, 0.3, "#d7dde8")

  # Orbit rings drawn as dots.
  ri = 0
  for p in planets
    ri = ri + 1
    for k from 0 to 23
      oa = k / 24 * 2 * pi
      box(cos(oa) * p[1], -0.35, sin(oa) * p[1], 0.16, 0.08, 0.16, "#334066")
    end
  end

  rect(20, 16, 230, 70, "#0b1224")
  label(32, 48, "Solar System", 28, white)
  label(32, 74, "Left / Right arrows to orbit", 15, "#9fc7ef")
end
