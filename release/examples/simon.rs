# Simon Says: watch the colors flash, then click them in the same order.
# Each round adds one more color. Press Space to start over after a miss.

game = enabled
mode = "2d"
title = "Simon Says"
width = 640
height = 560
background = "#101728"
fps = 60

cols = ["", "#ff5b5b", "#7cc7ff", "#7dff8a", "#ffe66d"]
dark = ["", "#7a2323", "#2b5f87", "#2b7a3c", "#8a7a1e"]

seq = [random(1, 4)]
score = 0
state = 0
showstep = 0
timer = 0
inputpos = 1
flash = 0
flashT = 0
msg = "Watch the colors..."

every frame
  if state == 2
    label(120, 240, "OOPS!", 52, "#ff8a8a")
    label(150, 290, "Score: " + str(score), 24, white)
    label(120, 336, "Press Space to try again", 20, "#9fc7ef")
    if keypressed("space")
      seq = [random(1, 4)]
      score = 0
      state = 0
      showstep = 0
      timer = 0
      inputpos = 1
      msg = "Watch the colors..."
    end
  else if state == 0
    timer = timer + 1
    if timer % 42 == 0
      showstep = showstep + 1
      if showstep > length(seq)
        state = 1
        showstep = 0
        timer = 0
        inputpos = 1
        msg = "Your turn!"
      end
    end
  else
    if flashT > 0
      flashT = flashT - 1
    end
    if clicked()
      mx = mousex()
      my = mousey()
      col = floor((mx - 120) / 220)
      row = floor((my - 100) / 220)
      if mx >= 120 and mx < 540 and my >= 100 and my < 520
        if col >= 0 and col < 2 and row >= 0 and row < 2
          q = row * 2 + col + 1
          flash = q
          flashT = 10
          if q == seq[inputpos]
            inputpos = inputpos + 1
            if inputpos > length(seq)
              score = score + 1
              seq = put(seq, random(1, 4))
              state = 0
              showstep = 0
              timer = 0
              msg = "Great! Watch the next one..."
            end
          else
            state = 2
            msg = ""
          end
        end
      end
    end
  end

  # Draw the 2x2 pads.
  for r from 0 to 1
    for c from 0 to 1
      q = r * 2 + c + 1
      x = 120 + c * 220
      y = 100 + r * 220
      on = false
      if state == 2
        on = false
      else if state == 0
        if showstep >= 1 and showstep <= length(seq)
          if timer % 42 < 24 and seq[showstep] == q
            on = true
          end
        end
      else
        if flashT > 0 and flash == q
          on = true
        end
      end
      c1 = dark[q]
      if on
        c1 = cols[q]
      end
      roundrect(x, y, 190, 190, 26, c1)
      circle(x + 95, y + 95, 34, cols[q])
      if on
        circle(x + 95, y + 95, 46, "#ffffff")
      end
    end
  end

  label(200, 52, "Simon Says", 34, white)
  label(20, 52, "Score: " + str(score), 20, "#9fc7ef")
  label(190, 548, msg, 18, "#9fc7ef")
end
