# Target Range: a first-person shooting gallery. Move your mouse to aim and
# click to shoot the moving targets. Hit them all to raise your score!

game = enabled
mode = "3d"
title = "Target Range"
width = 1000
height = 600
background = "#1c2740"
fps = 60
fullapp = true

command setat(l, p, v)
  out = []
  n = 0
  for x in l
    n = n + 1
    if n == p
      out = put(out, v)
    else
      out = put(out, x)
    end
  end
  return out
end

tcolors = ["#ff5b5b", "#ffb347", "#7dff8a", "#7cc7ff", "#c39bff", "#ffe66d"]
targets = []
for i from 1 to 6
  x = -4 + ((i - 1) % 3) * 4
  y = 0.45 + floor((i - 1) / 3) * 2.5
  targets = put(targets, [x, y, 1, 0.04 + (i % 3) * 0.014, 1, 0])
end

score = 0
best = 0
combo = 0
shots = 0
hits = 0
msg = "Aim with the mouse and click to shoot!"

every frame
  mx = mousex()
  my = mousey()

  # Move the targets and bring back hit ones.
  nt = []
  for tg in targets
    x = tg[1]
    y = tg[2]
    d = tg[3]
    sp = tg[4]
    al = tg[5]
    tm = tg[6]
    if al == 1
      x = x + d * sp
      if x > 5.2
        x = 5.2
        d = -1
      end
      if x < -5.2
        x = -5.2
        d = 1
      end
    else
      tm = tm - 1
      if tm <= 0
        al = 1
        x = random(-4, 4)
        y = 0.45 + random(0, 1) * 2.5
        d = random(0, 1) * 2 - 1
        sp = 0.035 + random(0, 3) * 0.012
      end
    end
    nt = put(nt, [x, y, d, sp, al, tm])
  end
  targets = nt

  if clicked()
    shots = shots + 1
    hit = false
    idx = 0
    for tg in targets
      idx = idx + 1
      if tg[5] == 1 and hit == false
        sx = 500 + tg[1] * 51.96
        sy = 300 - (tg[2] - 1.7) * 51.96
        if abs(mx - sx) < 48 and abs(my - sy) < 48
          targets = setat(targets, idx, [tg[1], tg[2], tg[3], tg[4], 0, 30])
          hit = true
          hits = hits + 1
          combo = combo + 1
          score = score + 10 + combo * 2
          if score > best
            best = score
          end
          msg = "Hit! Combo x" + str(combo)
        end
      end
    end
    if hit == false
      combo = 0
      msg = "Miss! Keep your eye on the target."
    end
  end

  # First-person camera looking down the range.
  camera(0, 1.7, 0, 0, 1.7, -10)

  # Floor, back wall and side walls.
  ground(-20, -14, 20, 4, 0, "#232c40")
  box(0, 2.2, -12.5, 26, 9, 0.4, "#2a3552")
  box(-11, 2.2, -6, 0.4, 9, 14, "#2a3552")
  box(11, 2.2, -6, 0.4, 9, 14, "#2a3552")
  for i from -5 to 5
    box(i * 2.5, 0.02, -8, 0.12, 0.05, 9, "#3a4766")
  end

  # Targets on the range.
  idx = 0
  for tg in targets
    idx = idx + 1
    if tg[5] == 1
      sphere(tg[1], tg[2], -10, 0.85, tcolors[idx])
      sphere(tg[1], tg[2], -9.7, 0.55, "#ffffff")
      sphere(tg[1], tg[2], -9.35, 0.3, tcolors[idx])
    end
  end

  # Shooting bench in front of the camera.
  box(0, 0.55, -2.2, 3.4, 0.25, 0.8, "#5b4630")
  box(-1.4, 0.3, -2.2, 0.25, 0.6, 0.5, "#3f3021")
  box(1.4, 0.3, -2.2, 0.25, 0.6, 0.5, "#3f3021")
  box(0.2, 0.95, -2.1, 1.3, 0.22, 0.28, "#1e293b")
  box(0.75, 1.07, -2.0, 0.3, 0.14, 0.14, "#334155")

  # Crosshair follows the mouse.
  rect(mx - 22, my - 1, 14, 2, "#7dff8a")
  rect(mx + 8, my - 1, 14, 2, "#7dff8a")
  rect(mx - 1, my - 22, 2, 14, "#7dff8a")
  rect(mx - 1, my + 8, 2, 14, "#7dff8a")
  circle(mx, my, 2, "#ffffff")

  # HUD.
  rect(16, 16, 300, 78, "#0b1224")
  label(28, 46, "Target Range", 26, white)
  label(28, 76, "Score: " + str(score) + "   Best: " + str(best), 17, "#9fc7ef")
  acc = 0
  if shots > 0
    acc = floor(hits * 100 / shots)
  end
  rect(690, 16, 294, 50, "#0b1224")
  label(704, 48, "Accuracy: " + str(acc) + "%   Shots: " + str(shots), 16, "#9fc7ef")
  label(320, 570, msg, 18, "#9fc7ef")
end
