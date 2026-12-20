# A story page with your own commands, made with RealScript.

gui = enabled
title = "The Little Robot"
theme = dark
color = "#dbe7f5"

command chapter(num, heading, words)
  text(num * 10, "Chapter " + num + ": " + heading)
  text(num * 10 + 1, words)
end

command stars(n)
  line = ""
  repeat n times
    line = line + "*"
  end
  return line
end

text(1) A short story in three chapters.
fetchimage(2) https://picsum.photos/seed/robot/900/380

chapter(1, "A New Friend", "Once a small robot woke up in a big park. It beeped at the sun.")
chapter(2, "The Long Walk", "The robot walked past ten trees and found a red ball. It was happy.")
chapter(3, "Home", "At night the robot went home and told its friend all about the day.")

text(100, "Rating: " + stars(5))
