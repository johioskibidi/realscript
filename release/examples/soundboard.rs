# Soundboard: click a box or press 1-4 to play a sound.
# Run it from the RealScript folder:  realscript examples/soundboard.rs run
# The sound files are in examples/sounds/ and play offline.

game = enabled
mode = "2d"
title = "Soundboard"
width = 640
height = 380
background = "#101a24"
fps = 60

sounds = ["examples/sounds/coin.wav", "examples/sounds/jump.wav", "examples/sounds/hit.wav", "examples/sounds/win.wav"]
names = ["Coin", "Jump", "Hit", "Win"]
colors = ["#ffc83d", "#56b6f7", "#e5484d", "#30a46c"]
last = "Click a box or press 1, 2, 3 or 4"

every frame
  rect(0, 0, 640, 380, "#101a24")
  label(24, 46, "Soundboard", 30, white)
  label(24, 76, "Click a box or press 1-4. playsound() plays WAV or MP3 from a path or link.", 14, "#9fc7ef")

  for i from 1 to 4
    x = 24 + (i - 1) * 152
    y = 122
    roundrect(x, y, 138, 140, 16, colors[i])
    label(x + 16, y + 50, names[i], 24, "#101a24")
    label(x + 16, y + 88, str(i), 26, "#101a24")
    if clicked() and mousex() >= x and mousex() <= x + 138 and mousey() >= y and mousey() <= y + 140
      playsound(sounds[i])
      last = "Playing: " + names[i]
    end
  end

  if keypressed("1")
    playsound(sounds[1])
    last = "Playing: Coin"
  end
  if keypressed("2")
    playsound(sounds[2])
    last = "Playing: Jump"
  end
  if keypressed("3")
    playsound(sounds[3])
    last = "Playing: Hit"
  end
  if keypressed("4")
    playsound(sounds[4])
    last = "Playing: Win"
  end

  label(24, 316, last, 20, white)
  rect(24, 336, 592, 10, "#213547")
end
