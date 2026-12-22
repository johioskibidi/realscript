# Tic Tac Toe: two players share the mouse. X goes first. Click a square to play.

game = enabled
mode = "2d"
title = "Tic Tac Toe"
width = 480
height = 560
background = "#16213a"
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

command winner(b)
  lines = [[1, 2, 3], [4, 5, 6], [7, 8, 9], [1, 4, 7], [2, 5, 8], [3, 6, 9], [1, 5, 9], [3, 5, 7]]
  for l in lines
    if b[l[1]] == b[l[2]] and b[l[2]] == b[l[3]] and b[l[1]] != ""
      return b[l[1]]
    end
  end
  return ""
end

command full(b)
  for x in b
    if x == ""
      return false
    end
  end
  return true
end

command fresh()
  return ["", "", "", "", "", "", "", "", ""]
end

board = fresh()
turn = "X"
msg = "X starts. Click a square!"
done = false

every frame
  if clicked()
    if done
      board = fresh()
      turn = "X"
      msg = "X starts. Click a square!"
      done = false
    else
      mx = mousex()
      my = mousey()
      col = floor((mx - 60) / 120)
      row = floor((my - 90) / 120)
      if mx >= 60 and mx < 420 and my >= 90 and my < 450
        idx = row * 3 + col + 1
        if board[idx] == ""
          board = setat(board, idx, turn)
          w = winner(board)
          if w != ""
            msg = w + " wins!"
            done = true
          else if full(board)
            msg = "It is a draw!"
            done = true
          else if turn == "X"
            turn = "O"
            msg = "O's turn"
          else
            turn = "X"
            msg = "X's turn"
          end
        end
      end
    end
  end

  # Board squares.
  for r from 0 to 2
    for c from 0 to 2
      roundrect(60 + c * 120, 90 + r * 120, 108, 108, 14, "#1f2f52")
      idx = r * 3 + c + 1
      if board[idx] == "X"
        label(94 + c * 120, 164 + r * 120, "X", 64, "#7dff8a")
      end
      if board[idx] == "O"
        label(94 + c * 120, 164 + r * 120, "O", 64, "#ffb347")
      end
    end
  end

  label(40, 50, "Tic Tac Toe", 34, white)
  label(80, 530, msg, 22, "#9fc7ef")
  if done
    label(160, 498, "Click to play again", 16, "#6f86a3")
  end
end
