# Puzzle 15: slide the numbered tiles into order from 1 to 15.
# Click a tile next to the empty space to move it. Click New game to mix them again.

game = enabled
mode = "2d"
title = "Puzzle 15"
width = 520
height = 640
background = "#131f38"
fps = 60

command swap(l, i, j)
  out = []
  n = 0
  for x in l
    n = n + 1
    if n == i
      out = put(out, l[j])
    else if n == j
      out = put(out, l[i])
    else
      out = put(out, x)
    end
  end
  return out
end

command neighbors(p)
  col = (p - 1) % 4
  row = floor((p - 1) / 4)
  out = []
  if row > 0
    out = put(out, p - 4)
  end
  if row < 3
    out = put(out, p + 4)
  end
  if col > 0
    out = put(out, p - 1)
  end
  if col < 3
    out = put(out, p + 1)
  end
  return out
end

command blankslot(l)
  i = 0
  for x in l
    i = i + 1
    if x == 0
      return i
    end
  end
  return 16
end

command iswin(l)
  for i from 1 to 15
    if l[i] != i
      return false
    end
  end
  return true
end

command shuffle(l)
  out = l
  for k from 1 to 120
    b = blankslot(out)
    ns = neighbors(b)
    p = ns[random(1, length(ns))]
    out = swap(out, b, p)
  end
  return out
end

tiles = shuffle(shuffle([1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0]))
moves = 0
won = false

every frame
  mx = mousex()
  my = mousey()

  if clicked()
    if won
      tiles = shuffle(shuffle(tiles))
      moves = 0
      won = false
    else if mx >= 350 and mx < 472 and my >= 26 and my < 74
      tiles = shuffle(shuffle(tiles))
      moves = 0
    else if mx >= 44 and mx < 476 and my >= 108 and my < 540
      col = floor((mx - 44) / 108)
      row = floor((my - 108) / 108)
      idx = row * 4 + col + 1
      b = blankslot(tiles)
      if contains(neighbors(idx), b)
        tiles = swap(tiles, idx, b)
        moves = moves + 1
        if iswin(tiles)
          won = true
        end
      end
    end
  end

  label(36, 56, "Puzzle 15", 34, white)
  roundrect(350, 26, 122, 48, 12, "#2c4b87")
  label(376, 57, "New game", 18, white)
  label(36, 90, "Moves: " + str(moves), 18, "#9fc7ef")

  # Draw the board.
  roundrect(36, 100, 448, 448, 16, "#1b2c4a")
  for r from 0 to 3
    for c from 0 to 3
      idx = r * 4 + c + 1
      v = tiles[idx]
      x = 52 + c * 108
      y = 108 + r * 108
      if v == 0
        roundrect(x, y, 92, 92, 12, "#142238")
      else
        c1 = "#2f5ea8"
        if v % 2 == 0
          c1 = "#2a6f8f"
        end
        if v == idx
          c1 = "#23905a"
        end
        roundrect(x, y, 92, 92, 12, c1)
        if v < 10
          label(x + 34, y + 60, str(v), 38, white)
        else
          label(x + 22, y + 60, str(v), 38, white)
        end
      end
    end
  end

  if won
    roundrect(110, 264, 300, 150, 18, "#0e1a2e")
    label(160, 322, "YOU WIN!", 46, gold)
    label(150, 368, "Solved in " + str(moves) + " moves", 20, white)
    label(140, 398, "Click to play again", 17, "#9fc7ef")
  else
    label(160, 588, "Click a tile next to the gap", 18, "#6f86a3")
  end
  label(160, 626, "Get 1 to 15 in order", 16, "#6f86a3")
end
