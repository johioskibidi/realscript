# City Drive: a top-down car on a road with buildings, made with RealScript.

game = enabled
title = "City Drive"
width = 800
height = 500
background = "#2b2f3a"
frames = 720
fps = 60
loop = enabled

cx = -140

every frame
  cx = cx + 6
  if cx > 900
    cx = -160
  end

  # grass and road
  rect(0, 0, 800, 150, "#2f6b3a")
  rect(0, 150, 800, 200, "#3a3f4b")
  rect(0, 350, 800, 150, "#2f6b3a")

  # road dashes
  for i from 0 to 9
    rect(i * 100, 246, 56, 8, yellow)
  end

  # buildings
  rect(60, 40, 110, 90, "#8b8d98")
  rect(300, 30, 150, 100, "#6b7280")
  rect(560, 60, 120, 70, "#9aa0ad")
  rect(80, 370, 130, 100, "#7a7f8c")
  rect(420, 380, 160, 90, "#8b8d98")

  # the car
  rect(cx, 215, 120, 60, red)
  rect(cx + 25, 228, 45, 34, "#bfe3ff")
  circle(cx + 25, 280, 12, black)
  circle(cx + 95, 280, 12, black)

  label(20, 40, "City Drive", 30, white)
end
