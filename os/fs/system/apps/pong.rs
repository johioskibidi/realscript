app "Pong" 640 420

py1 = 168
py2 = 168
bx = 320
by = 210
vx = 220
vy = 130
s1 = 0
s2 = 0
last = 0
running = true
winner = 0

command serve(dir)
  bx = 320
  by = 150 + random(0, 120)
  vx = dir * (200 + random(0, 80))
  vy = -120 + random(0, 240)
  last = time()
  running = true
  winner = 0
end

when game starts
  last = time()
  serve(1)
end

every frame
  dt = time() - last
  last = time()
  if dt < 0 then
    dt = 0
  end
  if dt > 0.05 then
    dt = 0.05
  end
  clear(rgb(8, 12, 26))
  for y from 0 to 400 step 26
    rect(319, y, 2, 12, rgb(46, 66, 108))
  end
  if key("w") then
    py1 -= 340 * dt
  end
  if key("s") then
    py1 += 340 * dt
  end
  if key("up") then
    py2 -= 340 * dt
  end
  if key("down") then
    py2 += 340 * dt
  end
  if mousedown() then
    py2 = mousey() - 40
  end
  if py1 < 0 then
    py1 = 0
  end
  if py1 > 420 - 84 then
    py1 = 420 - 84
  end
  if py2 < 0 then
    py2 = 0
  end
  if py2 > 420 - 84 then
    py2 = 420 - 84
  end
  if running then
    bx += vx * dt
    by += vy * dt
    if by < 8 then
      by = 8
      vy = abs(vy)
    end
    if by > 412 then
      by = 412
      vy = -abs(vy)
    end
    if vx < 0 and bx < 44 and bx > 24 and by > py1 and by < py1 + 84 then
      vx = abs(vx) + 10
      vy += (by - (py1 + 42)) * 2.2
      bx = 44
    end
    if vx > 0 and bx > 596 and bx < 616 and by > py2 and by < py2 + 84 then
      vx = -abs(vx) - 10
      vy += (by - (py2 + 42)) * 2.2
      bx = 596
    end
    if bx < 10 then
      s2 += 1
      if s2 >= 7 then
        running = false
        winner = 2
      else
        serve(1)
      end
    else if bx > 630 then
      s1 += 1
      if s1 >= 7 then
        running = false
        winner = 1
      else
        serve(-1)
      end
    end
  end
  roundrect(8, py1, 12, 84, 6, rgb(120, 220, 255))
  roundrect(620, py2, 12, 84, 6, rgb(255, 160, 190))
  circle(bx, by, 7, rgb(255, 228, 120))
  label(280, 16, str(s1), 32, rgb(230, 238, 252))
  label(344, 16, str(s2), 32, rgb(230, 238, 252))
  if not running then
    if winner == 1 then
      label(214, 180, "You win!  Press Space to play again", 16, rgb(130, 235, 180))
    else
      label(206, 180, "Computer wins!  Press Space to play again", 16, rgb(255, 170, 170))
    end
  end
  if not running and (keypressed("space") or clicked()) then
    s1 = 0
    s2 = 0
    serve(1)
  end
end
