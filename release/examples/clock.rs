# Live Clock: a big friendly analog clock that shows your computer's real time.
# It updates every frame. No setup needed.

game = enabled
mode = "2d"
title = "RealScript Clock"
width = 560
height = 620
background = "#0f1830"
fps = 30

command pad2(n)
  if n < 10
    return "0" + str(n)
  end
  return str(n)
end

every frame
  # Keep the clock live by reading the mouse.
  mx = mousex()
  my = mousey()
  t = now()
  s = t % 60
  m = floor(t / 60) % 60
  h = floor(t / 3600) % 12
  h12 = h
  if h12 == 0
    h12 = 12
  end

  cx = 280
  cy = 280

  # Soft glow.
  circle(cx, cy, 240, "#16254a")
  circle(cx, cy, 215, "#1d3260")

  # Clock face.
  circle(cx, cy, 195, "#f4f7ff")
  circle(cx, cy, 180, "#ffffff")

  # Hour marks.
  for i from 0 to 11
    a = i / 12 * 2 * pi
    r1 = 160
    r2 = 178
    if i % 3 == 0
      r1 = 150
    end
    x1 = cx + sin(a) * r1
    y1 = cy - cos(a) * r1
    x2 = cx + sin(a) * r2
    y2 = cy - cos(a) * r2
    line(x1, y1, x2, y2, "#1e2c4a")
  end

  # Numbers.
  for i from 1 to 12
    a = i / 12 * 2 * pi
    x = cx + sin(a) * 128 - 8
    y = cy - cos(a) * 128 + 8
    label(x, y, str(i), 26, "#1e2c4a")
  end

  # Hour hand (short, thick).
  ah = ((h % 12) + m / 60 + s / 3600) / 12 * 2 * pi
  hx = cx + sin(ah) * 88
  hy = cy - cos(ah) * 88
  line(cx + 4, cy, hx + 4, hy, "#263a63")
  line(cx - 4, cy, hx - 4, hy, "#263a63")
  line(cx, cy + 4, hx, hy + 4, "#263a63")
  line(cx, cy, hx, hy, "#1e2c4a")

  # Minute hand.
  am = (m + s / 60) / 60 * 2 * pi
  mx2 = cx + sin(am) * 128
  my2 = cy - cos(am) * 128
  line(cx + 2, cy, mx2 + 2, my2, "#2c4b87")
  line(cx - 2, cy, mx2 - 2, my2, "#2c4b87")
  line(cx, cy, mx2, my2, "#2c4b87")

  # Second hand (long, red).
  as = s / 60 * 2 * pi
  sx = cx + sin(as) * 150
  sy = cy - cos(as) * 150
  line(cx, cy, sx, sy, "#ef4444")
  circle(cx, cy, 9, "#1e2c4a")
  circle(cx, cy, 5, "#ffe66d")

  # Digital time at the bottom.
  label(180, 528, pad2(h12) + ":" + pad2(m) + ":" + pad2(s), 42, white)
  label(190, 566, "Real time - live", 18, "#9fc7ef")
end
