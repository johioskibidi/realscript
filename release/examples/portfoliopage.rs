# My Portfolio Page: a clean personal page made with RealScript.
# Change the name, the words, and the links to make it yours.

gui = enabled
title = "Mia Rivera - Portfolio"
theme = dark
color = "#e2e8f0"

name = "Mia Rivera"
job = "Game Maker and RealScript Learner"
mail = "mia@example.com"

say "Portfolio page for " + name + " is ready!"

fetchimage(1) https://picsum.photos/seed/miahero/1100/380
text(2) name
text(3) job + " - I build small games and friendly tools with RealScript."
text(5) "About me"
text(6) "I started making games at 12 years old. My first game was a ball that bounced. Now I make worlds, races, and apps. I love simple code and bright colors."
text(8) "What I make"
text(10) "Snake and arcade games - fast, small and fun to play."
text(11) "3D worlds - towers, tracks and little planets made with boxes and spheres."
text(12) "Helpful apps - clocks, lists, painters and more."
fetchimage(14) https://picsum.photos/seed/miawork/1000/300
text(16) "Projects"
text(17) "Puzzle 15 - a sliding tile game. Built in one evening with RealScript."
text(18) "Tower Climb - jump up nine platforms in a 3D world."
text(19) "Sky Report - a weather page that anyone can read."
text(21) "Say hello"
text(22) "Send a note to " + mail + " and tell me what I should build next."
text(24) "Made with RealScript Agent. Run: realscript run portfoliopage.rs"
