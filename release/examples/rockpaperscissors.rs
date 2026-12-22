# Rock, Paper, Scissors: click a button and try to beat the computer.

game = enabled
mode = "2d"
title = "Rock Paper Scissors"
width = 640
height = 480
background = "#1b2238"
fps = 60

names = ["", "ROCK", "PAPER", "SCISSORS"]
icons = ["", "O", "#", "X"]
colors = ["", "#9aa7bd", "#ffe66d", "#7cc7ff"]
you = 0
cpu = 0
draws = 0
msg = "Pick one!"
youshow = 0
cpushow = 0

every frame
  mx = mousex()
  my = mousey()

  if clicked()
    pick = 0
    for i from 0 to 2
      bx = 55 + i * 185
      if mx >= bx and mx < bx + 170 and my >= 340 and my < 420
        pick = i + 1
      end
    end
    if pick > 0
      youshow = pick
      cpushow = random(1, 3)
      if youshow == cpushow
        draws = draws + 1
        msg = "It is a draw!"
      else if (youshow == 1 and cpushow == 3) or (youshow == 2 and cpushow == 1) or (youshow == 3 and cpushow == 2)
        you = you + 1
        msg = "You win this round!"
      else
        cpu = cpu + 1
        msg = "Computer wins this round!"
      end
    end
  end

  label(170, 50, "Rock Paper Scissors", 32, white)

  # Score board.
  roundrect(60, 78, 240, 84, 14, "#243356")
  roundrect(340, 78, 240, 84, 14, "#243356")
  label(78, 108, "YOU", 18, "#9fc7ef")
  label(330, 108, "COMPUTER", 18, "#9fc7ef")
  label(108, 150, str(you), 40, "#7dff8a")
  label(388, 150, str(cpu), 40, "#ff8a8a")

  # Choices.
  if youshow > 0
    roundrect(100, 190, 180, 110, 16, "#2a3a60")
    label(120, 232, names[youshow], 22, white)
    label(158, 280, icons[youshow], 40, colors[youshow])
    roundrect(360, 190, 180, 110, 16, "#2a3a60")
    label(386, 232, names[cpushow], 22, white)
    label(418, 280, icons[cpushow], 40, colors[cpushow])
  else
    label(250, 250, "VS", 32, "#6f86a3")
  end

  label(180, 326, msg, 22, gold)

  # Buttons.
  for i from 0 to 2
    bx = 55 + i * 185
    c = "#2b3d66"
    if mx >= bx and mx < bx + 170 and my >= 340 and my < 420
      c = "#3b5794"
    end
    roundrect(bx, 340, 170, 80, 14, c)
    label(bx + 52, 390, names[i + 1], 22, white)
  end

  label(180, 456, "Draws: " + str(draws), 18, "#9fc7ef")
end
