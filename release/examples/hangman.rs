# Hangman: type letters to guess the hidden word. You have 6 wrong guesses.
# Press Space for a new word.

game = enabled
mode = "2d"
title = "Hangman"
width = 640
height = 480
background = "#12203a"
fps = 60

words = ["realscript", "computer", "elephant", "guitar", "pizza", "rocket", "sunshine", "keyboard", "dragon", "bicycle"]

command haschar(word, ch)
  for c in split(word, "")
    if c == ch
      return true
    end
  end
  return false
end

command complete(word, guessed)
  for c in split(word, "")
    if contains(guessed, c) == false
      return false
    end
  end
  return true
end

word = words[random(1, 10)]
guessed = []
lives = 6
msg = "Type a letter on your keyboard!"
state = 0

every frame
  if state == 0
    for ch in split("abcdefghijklmnopqrstuvwxyz", "")
      if keypressed(ch)
        if contains(guessed, ch) == false
          guessed = put(guessed, ch)
          if haschar(word, ch) == false
            lives = lives - 1
            if lives <= 0
              state = 2
              msg = "Out of lives! The word was " + word
            end
          else if complete(word, guessed)
            state = 1
            msg = "You found the word!"
          end
        end
      end
    end
  else
    if keypressed("space")
      word = words[random(1, 10)]
      guessed = []
      lives = 6
      state = 0
      msg = "Type a letter on your keyboard!"
    end
  end

  # The gallows.
  rect(80, 80, 12, 330, "#8a6b4a")
  rect(80, 80, 170, 12, "#8a6b4a")
  rect(80, 400, 190, 12, "#8a6b4a")
  line(238, 90, 238, 130, "#e7d7b8")
  lost = 6 - lives
  if lost >= 1
    circle(238, 158, 28, "#ffd9a0")
    circle(228, 152, 4, "#3a2a1a")
    circle(248, 152, 4, "#3a2a1a")
    if lost >= 5
      line(228, 166, 248, 166, "#3a2a1a")
    else
      line(230, 170, 246, 170, "#3a2a1a")
    end
  end
  if lost >= 2
    line(238, 186, 238, 284, "#ffd9a0")
  end
  if lost >= 3
    line(238, 210, 196, 250, "#ffd9a0")
  end
  if lost >= 4
    line(238, 210, 280, 250, "#ffd9a0")
  end
  if lost >= 5
    line(238, 284, 202, 348, "#ffd9a0")
  end
  if lost >= 6
    line(238, 284, 274, 348, "#ffd9a0")
  end

  # The hidden word.
  shown = ""
  for c in split(word, "")
    if contains(guessed, c)
      shown = shown + c + " "
    else
      shown = shown + "_ "
    end
  end
  label(340, 200, shown, 36, white)
  label(340, 250, "Lives: " + str(lives), 20, "#9fc7ef")

  g = ""
  for x in guessed
    g = g + x + " "
  end
  label(40, 440, "Guessed: " + g, 16, "#9fc7ef")

  label(340, 100, "Hangman", 34, gold)
  if state == 1
    label(340, 300, "YOU WIN! Press Space", 20, "#7dff8a")
  else if state == 2
    label(340, 300, "Press Space to retry", 20, "#ff8a8a")
  end
  label(340, 330, msg, 15, "#6f86a3")
end
