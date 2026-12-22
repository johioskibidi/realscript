# Maze 3D: walk through a stone maze in first person.
# Up/W = forward, Down/S = back, Left/Right or A/D = turn.
# Find the golden light in the far corner. Press R to start over.

game = enabled
mode = "3d"
title = "Maze 3D"
width = 1000
height = 600
background = "#0c1224"
fps = 60
fullapp = true

rows = ["#########", "#...#...#", "#.#.#.#.#", "#.#...#.#", "#.###.#.#", "#...#...#", "###.#.###", "#...#...#", "#########"]
dirs = [[1, 0], [0, 1], [-1, 0], [0, -1]]

command iswall(rs, c, r)
  if c < 0 or c > 8 or r < 0 or r > 8
    return true
  end
  line = rs[r + 1]
  ch = line[c + 1]
  return ch == "#"
end

col = 1
row = 1
yaw = 0
won = false
steps = 0
t = 0

every frame
  t = t + 1
  if key("r")
    col = 1
    row = 1
    yaw = 0
    won = false
    steps = 0
  end

  if won == false
    if keypressed("right") or keypressed("d")
      yaw = yaw + 1
      if yaw > 3
        yaw = 0
      end
    end
    if keypressed("left") or keypressed("a")
      yaw = yaw - 1
      if yaw < 0
        yaw = 3
      end
    end
    fwd = 0
    if keypressed("up") or keypressed("w")
      fwd = 1
    end
    if keypressed("down") or keypressed("s")
      fwd = -1
    end
    if fwd != 0
      d = dirs[yaw + 1]
      nc = col + d[1] * fwd
      nr = row + d[2] * fwd
      if iswall(rows, nc, nr) == false
        col = nc
        row = nr
        steps = steps + 1
        if col == 7 and row == 7
          won = true
        end
      end
    end
  end

  # Camera in the current cell.
  ex = col * 2 - 8
  ez = row * 2 - 8
  d = dirs[yaw + 1]
  camera(ex, 1.5, ez, ex + d[1] * 4, 1.5, ez + d[2] * 4)

  # Ground and ceiling glow.
  ground(-12, -12, 12, 12, 0, "#131b30")
  ground(-12, -12, 12, 12, 3.1, "#0f1628")

  # Maze walls.
  for r from 0 to 8
    for c from 0 to 8
      if iswall(rows, c, r)
        box(c * 2 - 8, 1.55, r * 2 - 8, 2, 3.1, 2, "#34446b")
        box(c * 2 - 8, 3.12, r * 2 - 8, 2.04, 0.1, 2.04, "#5b76b0")
      end
    end
  end

  # Start marker.
  box(-6, 0.03, -6, 1.2, 0.04, 1.2, "#2f8f5b")

  # The golden exit light.
  if won == false
    sphere(6, 0.5, 6, 0.7, "#ffe66d")
    box(6, 1.6, 6, 0.35, 2.4, 0.35, "#ffb347")
    box(6, 2.9, 6, 0.7, 0.3, 0.7, "#ffd93b")
    sphere(6, 0.8, 6, 0.4 + sin(t / 10) * 0.12, "#fff3b0")
  end

  if won
    rect(300, 220, 400, 150, "#0b1224")
    label(340, 280, "YOU ESCAPED!", 40, gold)
    label(370, 320, "Steps: " + str(steps), 22, white)
    label(350, 352, "Press R to play again", 18, "#9fc7ef")
  end

  rect(16, 16, 320, 74, "#0b1224")
  label(28, 46, "Maze 3D", 26, white)
  label(28, 74, "Arrows / WASD to move and turn", 14, "#9fc7ef")
  label(820, 46, "Steps: " + str(steps), 20, "#9fc7ef")
end
