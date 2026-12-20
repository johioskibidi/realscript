app "Chess" 520 580

sq = 52
bx0 = 52
by0 = 72
board = []
sel = -1
turn = "w"
over = false
msg = "White to move. Click a piece, then a square."
score_txt = ""

command setup_chess()
  board = []
  push(board, "bR")
  push(board, "bN")
  push(board, "bB")
  push(board, "bQ")
  push(board, "bK")
  push(board, "bB")
  push(board, "bN")
  push(board, "bR")
  for i from 0 to 7
    push(board, "bP")
  end
  for i from 0 to 7
    push(board, "")
  end
  for i from 0 to 7
    push(board, "")
  end
  for i from 0 to 7
    push(board, "")
  end
  for i from 0 to 7
    push(board, "")
  end
  for i from 0 to 7
    push(board, "wP")
  end
  push(board, "wR")
  push(board, "wN")
  push(board, "wB")
  push(board, "wQ")
  push(board, "wK")
  push(board, "wB")
  push(board, "wN")
  push(board, "wR")
  sel = -1
  turn = "w"
  over = false
  msg = "White to move. Click a piece, then a square."
end

command can_move(cf, ct, side)
  if cf < 0 or cf > 63 or ct < 0 or ct > 63 or cf == ct then
    return false
  end
  p1 = item(board, cf)
  p2 = item(board, ct)
  if len(p1) < 2 then
    return false
  end
  if sub(p1, 0, 1) != side then
    return false
  end
  if len(p2) >= 2 and sub(p2, 0, 1) == side then
    return false
  end
  pt = sub(p1, 1, 1)
  fc = cf - floor(cf / 8) * 8
  fr = floor(cf / 8)
  tc = ct - floor(ct / 8) * 8
  tr = floor(ct / 8)
  dc = tc - fc
  dr = tr - fr
  adc = abs(dc)
  adr = abs(dr)
  if pt == "P" then
    pd = -1
    startrow = 6
    if side == "b" then
      pd = 1
      startrow = 1
    end
    if dc == 0 and dr == pd and p2 == "" then
      return true
    end
    if dc == 0 and dr == pd * 2 and fr == startrow and p2 == "" and item(board, cf + pd * 8) == "" then
      return true
    end
    if adc == 1 and dr == pd and p2 != "" then
      return true
    end
    return false
  end
  if pt == "N" then
    if (adc == 1 and adr == 2) or (adc == 2 and adr == 1) then
      return true
    end
    return false
  end
  if pt == "K" then
    if adc <= 1 and adr <= 1 then
      return true
    end
    return false
  end
  if pt == "B" or pt == "R" or pt == "Q" then
    okp = false
    if pt == "B" and adc == adr then
      okp = true
    end
    if pt == "R" and (dc == 0 or dr == 0) then
      okp = true
    end
    if pt == "Q" and (adc == adr or dc == 0 or dr == 0) then
      okp = true
    end
    if not okp then
      return false
    end
    sc = 0
    sr = 0
    if tc > fc then
      sc = 1
    end
    if tc < fc then
      sc = -1
    end
    if tr > fr then
      sr = 1
    end
    if tr < fr then
      sr = -1
    end
    cc = fc + sc
    cr = fr + sr
    repeat while cc != tc or cr != tr
      if item(board, cr * 8 + cc) != "" then
        return false
      end
      cc += sc
      cr += sr
    end
    return true
  end
  return false
end

command value_of(pc)
  vt = sub(pc, 1, 1)
  if vt == "P" then
    return 1
  end
  if vt == "N" or vt == "B" then
    return 3
  end
  if vt == "R" then
    return 5
  end
  if vt == "Q" then
    return 9
  end
  if vt == "K" then
    return 50
  end
  return 0
end

command do_move(cf, ct)
  mv_piece = item(board, cf)
  mv_cap = item(board, ct)
  if mv_cap != "" then
    score_txt += " x" + sub(mv_cap, 1, 1)
  end
  setitem(board, cf, "")
  if sub(mv_piece, 1, 1) == "P" then
    mv_tr = floor(ct / 8)
    if sub(mv_piece, 0, 1) == "w" and mv_tr == 0 then
      mv_piece = "wQ"
    end
    if sub(mv_piece, 0, 1) == "b" and mv_tr == 7 then
      mv_piece = "bQ"
    end
  end
  setitem(board, ct, mv_piece)
  if mv_cap != "" and sub(mv_cap, 1, 1) == "K" then
    over = true
    if sub(mv_piece, 0, 1) == "w" then
      msg = "White wins! Press R for a new game."
    else
      msg = "Black wins! Press R for a new game."
    end
  end
end

command computer_move()
  cm_bi = -1
  cm_bj = -1
  cm_bs = -1
  for i from 0 to 63
    if len(item(board, i)) >= 2 and sub(item(board, i), 0, 1) == "b" then
      for j from 0 to 63
        if can_move(i, j, "b") then
          cm_sc = 0
          cm_tgt = item(board, j)
          if cm_tgt != "" then
            cm_sc = value_of(cm_tgt) * 10
          end
          cm_sc += random(0, 3)
          if cm_sc > cm_bs then
            cm_bs = cm_sc
            cm_bi = i
            cm_bj = j
          end
        end
      end
    end
  end
  if cm_bi >= 0 then
    do_move(cm_bi, cm_bj)
    if not over then
      sel = -1
      turn = "w"
      msg = "White to move. Click a piece, then a square."
    end
  else
    over = true
    msg = "Black has no move. White wins! Press R."
  end
end

setup_chess()

every frame
  clear(rgb(13, 19, 36))
  if keypressed("r") then
    score_txt = ""
    setup_chess()
  end
  for r from 0 to 7
    for c from 0 to 7
      x = bx0 + c * sq
      y = by0 + r * sq
      light = (r + c) - floor((r + c) / 2) * 2
      sqc = rgb(214, 222, 238)
      if light == 0 then
        sqc = rgb(96, 118, 158)
      end
      rect(x, y, sq, sq, sqc)
      idx = r * 8 + c
      if idx == sel then
        outline(x + 1, y + 1, sq - 2, sq - 2, 6, rgb(255, 210, 90))
      end
      p = item(board, idx)
      if p != "" then
        ps = sub(p, 0, 2)
        gc = rgb(24, 28, 44)
        if sub(p, 0, 1) == "b" then
          circle(x + 26, y + 26, 20, rgb(30, 36, 54))
          ring(x + 26, y + 26, 20, rgb(235, 240, 252))
          gc = rgb(240, 244, 255)
        else
          circle(x + 26, y + 26, 20, rgb(250, 250, 252))
          ring(x + 26, y + 26, 20, rgb(30, 36, 54))
        end
        label(x + 22, y + 18, sub(p, 1, 1), 16, gc)
      end
    end
  end
  label(52, 16, "Chess", 16, rgb(236, 242, 255))
  label(116, 16, score_txt, 16, rgb(150, 230, 170))
  label(24, 504, msg, 16, rgb(220, 230, 248))
  label(24, 530, "Click a white piece, then click a square. R = new game.", 16, rgb(140, 160, 200))
  if not over and turn == "w" and clicked() then
    mx = mousex()
    my = mousey()
    if mx >= bx0 and mx < bx0 + 8 * sq and my >= by0 and my < by0 + 8 * sq then
      c2 = floor((mx - bx0) / sq)
      r2 = floor((my - by0) / sq)
      idx2 = r2 * 8 + c2
      if sel < 0 then
        if len(item(board, idx2)) >= 2 and sub(item(board, idx2), 0, 1) == "w" then
          sel = idx2
          msg = "Pick a square for the white piece."
        end
      else
        if can_move(sel, idx2, "w") then
          do_move(sel, idx2)
          sel = -1
          if not over then
            turn = "b"
            computer_move()
          end
        else if len(item(board, idx2)) >= 2 and sub(item(board, idx2), 0, 1) == "w" then
          sel = idx2
        else
          msg = "That move is not allowed. Click the piece again."
          sel = -1
        end
      end
    end
  end
end
