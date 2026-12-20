# Hello! This script makes a small page and opens it in your web browser.

gui = enabled
title = "Hello from RealScript!"
theme = dark

name = "RealScript fan"

text(1) Hello, world!
text(3) This page was made by a real program that you wrote.
text(5, "Welcome, " + name + "!")
fetchimage(7) https://picsum.photos/seed/realscript/900/400
text(10) The number in ( ) sets the order. Small numbers come first.
