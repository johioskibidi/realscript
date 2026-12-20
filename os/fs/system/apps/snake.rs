app "Snake" 520 560

snake = []
hx = 10
hy = 10
dx = 1
dy = 0
fx = 15
fy = 10
score = 0
dead = false
lastmove = 0

command place_food()
  fo = false
  repeat while not fo
    fx = floor(random(0, 20))
    fy = floor(random(0, 20))
    fidx = fy * 20 + fx
    fhit = false
    for c in snake
      if c == fidx then
        fhit = true
      end
    end
    if not fhit then
      fo = true
    end
  end
end

command reset_snake()
  snake = []
  for i from 0 to 3
    push(snake, 10 - i)
  end
  hx = 10
  hy = 10
  dx = 1
  dy = 0
  score = 0
  dead = false
  place_food()
  lastmove = time()
end

when game starts
  reset_snake()
end

command step_snake()
  nhx = hx + dx
  nhy = hy + dy
  if nhx < 0 or nhx >= 20 or nhy < 0 or nhy >= 20 then
    dead = true
    return
  end
  nidx = nhy * 20 + nhx
  for i from 0 to len(snake) - 1
    if item(snake, i) == nidx then
      dead = true
      return
    end
  end
  eat = false
  if nidx == fy * 20 + fx then
    eat = true
  end
  ns = []
  if eat then
    for i from 0 to len(snake) - 1
      push(ns, item(snake, i))
    end
    push(ns, nidx)
    snake = ns
    score += 1
    hx = nhx
    hy = nhy
    place_food()
  else
    for i from 1 to len(snake) - 1
      push(ns, item(snake, i))
    end
    push(ns, nidx)
    snake = ns
    hx = nhx
    hy = nhy
  end
end

every frame
  clear(rgb(10, 16, 30))
  rect(18, 48, 484, 484, rgb(16, 26, 48))
  if not dead and time() - lastmove > 0.13 then
    lastmove = time()
    step_snake()
  end
  if not dead then
    if keypressed("up") or keypressed("w") then
      if dy == 0 then
        dx = 0
        dy = -1
      end
    end
    if keypressed("down") or keypressed("s") then
      if dy == 0 then
        dx = 0
        dy = 1
      end
    end
    if keypressed("left") or keypressed("a") then
      if dx == 0 then
        dx = -1
        dy = 0
      end
    end
    if keypressed("right") or keypressed("d") then
      if dx == 0 then
        dx = 1
        dy = 0
      end
    end
  else
    if keypressed("r") then
      reset_snake()
    end
  end
  for i from 0 to len(snake) - 1
    cell = item(snake, i)
    cc = cell - floor(cell / 20) * 20
    rr = floor(cell / 20)
    col = rgb(60, 200, 120)
    if i == len(snake) - 1 then
      col = rgb(150, 255, 180)
    end
    roundrect(20 + cc * 24, 50 + rr * 24, 20, 20, 5, col)
  end
  circle(20 + fx * 24 + 10, 50 + fy * 24 + 10, 7, rgb(255, 110, 110))
  label(18, 16, "Score: " + str(score), 16, rgb(230, 238, 252))
  label(300, 16, "Arrows or WASD. R = restart", 16, rgb(140, 160, 200))
  if dead then
    roundrect(96, 240, 328, 64, 12, rgb(30, 20, 36))
    label(114, 262, "Game over! Score " + str(score) + ". Press R.", 16, rgb(255, 190, 190))
  end
end
