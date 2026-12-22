# Space Invaders: move with Left/Right, shoot with Space. Clear every invader!

game = enabled
mode = "2d"
title = "Space Invaders"
width = 800
height = 600
background = "#060914"
fps = 60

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

px = 400
bullets = []
inv = []
dirx = 1
ox = 0
oy = 0
cool = 0
score = 0
state = 0

command fresh()
  return 0
end

# Build the invader grid: each one is [x, y, alive].
for r from 0 to 3
  for c from 0 to 7
    inv = put(inv, [90 + c * 78, 70 + r * 52, 1])
  end
end

every frame
  if state == 2
    label(260, 250, "YOU WIN!", 48, gold)
    label(230, 310, "Press Space to play again", 20, white)
    if keypressed("space")
      inv = []
      for r from 0 to 3
        for c from 0 to 7
          inv = put(inv, [90 + c * 78, 70 + r * 52, 1])
        end
      end
      bullets = []
      ox = 0
      oy = 0
      dirx = 1
      px = 400
      score = 0
      state = 0
    end
  else if state == 1
    label(250, 250, "GAME OVER", 48, "#ff6b6b")
    label(230, 310, "Press Space to play again", 20, white)
    if keypressed("space")
      inv = []
      for r from 0 to 3
        for c from 0 to 7
          inv = put(inv, [90 + c * 78, 70 + r * 52, 1])
        end
      end
      bullets = []
      ox = 0
      oy = 0
      dirx = 1
      px = 400
      score = 0
      state = 0
    end
  else
    if key("left") or key("a")
      px = px - 8
    end
    if key("right") or key("d")
      px = px + 8
    end
    if px < 50
      px = 50
    end
    if px > 750
      px = 750
    end
    if cool > 0
      cool = cool - 1
    end
    if key("space") and cool == 0
      bullets = put(bullets, [px, 505])
      cool = 14
    end

    # Move the swarm.
    ox = ox + dirx * 0.7
    if ox > 150
      dirx = -1
      oy = oy + 18
    end
    if ox < -150
      dirx = 1
      oy = oy + 18
    end

    # Move bullets and check hits.
    nb = []
    alivecount = 0
    for iv in inv
      if iv[3] == 1
        alivecount = alivecount + 1
      end
    end
    for b in bullets
      nbx = b[1]
      nby = b[2] - 11
      hit = false
      idx = 0
      for iv in inv
        idx = idx + 1
        if iv[3] == 1 and hit == false
          ix = iv[1] + ox
          iy = iv[2] + oy
          if nbx > ix - 24 and nbx < ix + 24 and nby > iy - 18 and nby < iy + 18
            inv = setat(inv, idx, [iv[1], iv[2], 0])
            hit = true
            score = score + 10
            alivecount = alivecount - 1
          end
        end
      end
      if hit == false and nby > 10
        nb = put(nb, [nbx, nby])
      end
    end
    bullets = nb

    # Invaders that reach the player line end the game.
    for iv in inv
      if iv[3] == 1 and iv[2] + oy > 440
        state = 1
      end
    end
    if alivecount == 0
      state = 2
    end
  end

  # Stars.
  for i from 1 to 24
    sx = (i * 137) % 790 + 5
    sy = (i * 83) % 400 + 20
    rect(sx, sy, 3, 3, "#3d4b6e")
  end

  # Invaders.
  for iv in inv
    if iv[3] == 1
      ix = iv[1] + ox
      iy = iv[2] + oy
      roundrect(ix - 22, iy - 14, 44, 22, 8, "#7dff8a")
      rect(ix - 26, iy + 4, 12, 8, "#3ecf6b")
      rect(ix + 14, iy + 4, 12, 8, "#3ecf6b")
      circle(ix - 9, iy - 2, 4, "#06110a")
      circle(ix + 9, iy - 2, 4, "#06110a")
    end
  end

  # Player ship and bullets.
  roundrect(px - 34, 512, 68, 22, 8, skyblue)
  rect(px - 8, 496, 16, 20, "#bfe9ff")
  for b in bullets
    rect(b[1] - 3, b[2], 6, 16, gold)
  end

  # Ground line and score.
  rect(0, 560, 800, 40, "#101a2c")
  label(20, 36, "Score: " + str(score), 22, white)
  label(590, 36, "Space = shoot", 16, "#9fc7ef")
end
