# Tower Climb: jump from platform to platform up the tower.
# Left/Right or A/D to move. Space to jump. Reach the top to win!

game = enabled
mode = "3d"
title = "Tower Climb"
width = 1000
height = 600
background = "#141a2e"
fps = 60
fullapp = true

plats = [[-5, -2, 5], [-1, 0.5, 5], [3, 3, 5], [-1, 5.5, 5], [-5, 8, 5], [-1, 10.5, 5], [3, 13, 5], [-1, 15.5, 5], [0, 18, 5]]
px = -5
py = -1.45
vy = 0
won = false
jumps = 0

every frame
  if won
    label(300, 220, "YOU MADE IT!", 54, gold)
    label(360, 272, "Jumps: " + str(jumps), 24, white)
    label(320, 320, "Press Space to climb again", 20, "#9fc7ef")
    if keypressed("space")
      px = -5
      py = -1.45
      vy = 0
      jumps = 0
      won = false
    end
  else
    if key("left") or key("a")
      px = px - 0.14
    end
    if key("right") or key("d")
      px = px + 0.14
    end
    if px < -8.5
      px = -8.5
    end
    if px > 8.5
      px = 8.5
    end
    if keypressed("space") and vy == 0
      vy = 0.42
      jumps = jumps + 1
    end

    oldy = py
    vy = vy - 0.014
    py = py + vy
    for p in plats
      top = p[2] + 0.55
      if px > p[1] - p[3] / 2 - 0.35 and px < p[1] + p[3] / 2 + 0.35
        if vy <= 0 and oldy >= top - 0.2 and py <= top
          py = top
          vy = 0
        end
      end
    end
    if py < -7
      px = -5
      py = -1.45
      vy = 0
    end
    if py > 19
      won = true
    end
  end

  # A soft night sky with stars.
  for i from 1 to 40
    box(((i * 173) % 120) - 60, ((i * 97) % 70) - 12, -20, 0.2, 0.2, 0.2, "#5b6ea8")
  end

  # Fixed side camera.
  camera(0, 6, 28, 0, 6, 0)

  # Platforms.
  idx = 0
  for p in plats
    idx = idx + 1
    c = "#3a8f6a"
    if idx % 2 == 0
      c = "#2f7a9a"
    end
    box(p[1], p[2], 0, p[3], 0.3, 3.2, c)
    box(p[1], p[2] + 0.18, 0, p[3] - 0.4, 0.06, 2.4, "#9be3c4")
  end

  # A flag on the top platform.
  box(0, 19.4, 0, 0.12, 2.6, 0.12, "#e2e8f0")
  box(0.7, 20.2, 0, 1.3, 0.8, 0.08, "#ff5b5b")

  # The player.
  if won == false
    rbox(px, py, 0.4, 0.85, 0.85, 0.85, 0, gold)
    box(px - 0.18, py + 0.12, 0.85, 0.16, 0.16, 0.08, "#1e293b")
    box(px + 0.18, py + 0.12, 0.85, 0.16, 0.16, 0.08, "#1e293b")
  end

  label(30, 48, "Tower Climb", 34, white)
  label(30, 80, "Height: " + str(floor(py + 2)) + "   Jumps: " + str(jumps), 18, "#9fc7ef")
  label(640, 48, "Left / Right = move", 16, "#9fc7ef")
  label(640, 74, "Space = jump", 16, "#9fc7ef")
end
