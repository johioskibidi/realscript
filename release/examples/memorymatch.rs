# Memory Match: click two cards to find pairs. Match all 8 pairs to win!

game = enabled
mode = "2d"
title = "Memory Match"
width = 480
height = 560
background = "#142033"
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

values = [3, 1, 5, 7, 2, 8, 4, 6, 6, 4, 8, 2, 7, 5, 1, 3]
colors = ["", "#7dff8a", "#ffb347", "#7cc7ff", "#ff8ab3", "#ffe66d", "#c39bff", "#6ee7b7", "#ff7a7a"]

states = []
for i from 1 to 16
  states = put(states, 0)
end

first = 0
second = 0
wait = 0
moves = 0
pairs = 0
won = false

every frame
  if won
    label(120, 240, "YOU WIN!", 46, gold)
    label(150, 290, "Moves: " + str(moves), 24, white)
    label(120, 336, "Click to play again", 18, "#9fc7ef")
    if clicked()
      states = []
      for i from 1 to 16
        states = put(states, 0)
      end
      first = 0
      second = 0
      moves = 0
      pairs = 0
      won = false
    end
  else if wait > 0
    wait = wait - 1
    if wait == 0
      states = setat(states, first, 0)
      states = setat(states, second, 0)
      first = 0
      second = 0
    end
  else if clicked()
    mx = mousex()
    my = mousey()
    if mx >= 46 and mx < 434 and my >= 88 and my < 476
      col = floor((mx - 46) / 97)
      row = floor((my - 88) / 97)
      idx = row * 4 + col + 1
      if states[idx] == 0
        states = setat(states, idx, 1)
        if first == 0
          first = idx
        else
          second = idx
          moves = moves + 1
          if values[first] == values[second]
            states = setat(states, first, 2)
            states = setat(states, second, 2)
            pairs = pairs + 1
            first = 0
            second = 0
            if pairs == 8
              won = true
            end
          else
            wait = 40
          end
        end
      end
    end
  end

  # Draw the cards.
  for r from 0 to 3
    for c from 0 to 3
      idx = r * 4 + c + 1
      x = 46 + c * 97
      y = 88 + r * 97
      if states[idx] == 0
        roundrect(x, y, 88, 88, 12, "#24365a")
        rect(x + 30, y + 34, 28, 20, "#3b5687")
      else
        roundrect(x, y, 88, 88, 12, "#f3f6ff")
        label(x + 30, y + 56, str(values[idx]), 40, colors[values[idx]])
      end
    end
  end

  label(30, 42, "Memory Match", 30, white)
  label(30, 72, "Pairs: " + str(pairs) + " / 8", 16, "#9fc7ef")
  label(300, 72, "Moves: " + str(moves), 16, "#9fc7ef")
  label(150, 530, "Find all 8 pairs!", 18, "#6f86a3")
end
