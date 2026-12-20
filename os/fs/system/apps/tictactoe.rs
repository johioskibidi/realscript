app "Tic-Tac-Toe" 420 520

b = []
over = false
msg = "Your turn. You are X."
sx = 0
so = 0

command new_round()
  b = []
  for i from 0 to 8
    push(b, "")
  end
  over = false
  msg = "Your turn. You are X."
end

command w3(a1, a2, a3, who)
  if item(b, a1) == who and item(b, a2) == who and item(b, a3) == who then
    return true
  end
  return false
end

command win_for(who)
  if w3(0, 1, 2, who) then
    return true
  end
  if w3(3, 4, 5, who) then
    return true
  end
  if w3(6, 7, 8, who) then
    return true
  end
  if w3(0, 3, 6, who) then
    return true
  end
  if w3(1, 4, 7, who) then
    return true
  end
  if w3(2, 5, 8, who) then
    return true
  end
  if w3(0, 4, 8, who) then
    return true
  end
  if w3(2, 4, 6, who) then
    return true
  end
  return false
end

command empties()
  n = 0
  for e in b
    if e == "" then
      n += 1
    end
  end
  return n
end

command find_move(who)
  found = -1
  for i from 0 to 8
    if found < 0 and item(b, i) == "" then
      setitem(b, i, who)
      if win_for(who) then
        found = i
      end
      setitem(b, i, "")
    end
  end
  return found
end

command computer_turn()
  m = find_move("O")
  if m < 0 then
    m = find_move("X")
  end
  if m < 0 then
    if item(b, 4) == "" then
      m = 4
    end
  end
  if m < 0 then
    st = floor(random(0, 9))
    for k from 0 to 8
      i = st + k
      if i >= 9 then
        i = i - 9
      end
      if m < 0 and item(b, i) == "" then
        m = i
      end
    end
  end
  if m >= 0 then
    setitem(b, m, "O")
  end
  if win_for("O") then
    over = true
    so += 1
    msg = "Computer wins this round. Click New round."
  else if empties() == 0 then
    over = true
    msg = "It is a draw. Click New round."
  else
    msg = "Your turn. You are X."
  end
end

new_round()

every frame
  clear(rgb(13, 19, 36))
  label(148, 20, "Tic-Tac-Toe", 32, rgb(240, 245, 255))
  label(148, 54, "X: " + str(sx) + "   O: " + str(so), 16, rgb(150, 230, 170))
  rect(48, 84, 324, 3, rgb(70, 92, 140))
  rect(48, 188, 324, 3, rgb(70, 92, 140))
  rect(48, 292, 324, 3, rgb(70, 92, 140))
  rect(48, 84, 3, 312, rgb(70, 92, 140))
  rect(152, 84, 3, 312, rgb(70, 92, 140))
  rect(256, 84, 3, 312, rgb(70, 92, 140))
  for i from 0 to 8
    col = i - floor(i / 3) * 3
    row = floor(i / 3)
    cx = 48 + col * 104 + 52
    cy = 84 + row * 104 + 52
    p = item(b, i)
    if p == "X" then
      line(cx - 26, cy - 26, cx + 26, cy + 26, rgb(120, 220, 255), 5)
      line(cx + 26, cy - 26, cx - 26, cy + 26, rgb(120, 220, 255), 5)
    else if p == "O" then
      ring(cx, cy, 28, rgb(255, 140, 190))
    end
  end
  roundrect(120, 420, 180, 36, 9, rgb(84, 76, 220))
  label(166, 429, "New round", 16, rgb(240, 242, 255))
  label(24, 478, msg, 16, rgb(220, 230, 248))
  if clicked() then
    mx = mousex()
    my = mousey()
    if my >= 420 and my < 456 and mx >= 120 and mx < 300 then
      new_round()
    else if not over and mx >= 48 and mx < 360 and my >= 84 and my < 396 then
      col = floor((mx - 48) / 104)
      row = floor((my - 84) / 104)
      idx = row * 3 + col
      if item(b, idx) == "" then
        setitem(b, idx, "X")
        if win_for("X") then
          over = true
          sx += 1
          msg = "You win! Click New round."
        else
          computer_turn()
        end
      end
    end
  end
end
