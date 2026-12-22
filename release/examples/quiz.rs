# Quick Quiz: click the answer you think is right. Have fun and learn something!

game = enabled
mode = "2d"
title = "Quick Quiz"
width = 720
height = 540
background = "#131f38"
fps = 60

questions = [["What is the capital of France?", "London", "Paris", "Rome", 2], ["What color do you get by mixing blue and yellow?", "Green", "Purple", "Orange", 1], ["How many legs does a spider have?", "6", "8", "10", 2], ["Which planet is closest to the Sun?", "Venus", "Earth", "Mercury", 3], ["What does RealScript use to draw a box on screen?", "rect", "paint", "boxfill", 1]]

idx = 1
score = 0
state = 0
picked = 0

every frame
  mx = mousex()
  my = mousey()

  if state == 2
    label(170, 200, "All done!", 52, gold)
    label(200, 260, "Your score: " + str(score) + " / " + str(length(questions)), 28, white)
    label(180, 320, "Click here to play again", 22, "#9fc7ef")
    if clicked()
      idx = 1
      score = 0
      state = 0
      picked = 0
    end
  else
    if clicked()
      if state == 0
        for i from 0 to 2
          by = 270 + i * 76
          if mx >= 70 and mx < 650 and my >= by and my < by + 62
            picked = i + 1
            q = questions[idx]
            if picked == q[5]
              score = score + 1
            end
            state = 1
          end
        end
      else
        idx = idx + 1
        picked = 0
        if idx > length(questions)
          state = 2
        else
          state = 0
        end
      end
    end
  end

  if state < 2
    q = questions[idx]
    label(40, 94, "Question " + str(idx) + " of " + str(length(questions)), 20, "#9fc7ef")
    label(40, 52, "Quick Quiz", 34, white)
    label(40, 152, q[1], 26, white)

    for i from 0 to 2
      by = 270 + i * 76
      c = "#22365c"
      if state == 1
        if i + 1 == q[5]
          c = "#1f7a48"
        else if i + 1 == picked
          c = "#8a3030"
        end
      else if mx >= 70 and mx < 650 and my >= by and my < by + 62
        c = "#334f82"
      end
      roundrect(70, by, 580, 62, 14, c)
      label(96, by + 40, q[i + 2], 24, white)
      label(604, by + 40, ["A", "B", "C"][i + 1], 22, "#9fc7ef")
    end

    if state == 1
      if picked == q[5]
        label(230, 520, "Correct! Click for the next question.", 20, "#7dff8a")
      else
        label(180, 520, "Not quite. Click for the next question.", 20, "#ffb347")
      end
    else
      label(240, 520, "Score: " + str(score), 20, "#9fc7ef")
    end
  end
end
