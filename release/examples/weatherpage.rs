# Sky Report: a friendly weather page made with RealScript.
# Run it to open a bright page with today's sky, tips, and a 4-day lookout.

gui = enabled
title = "Sky Report - Weather"
theme = dark
color = "#dbeafe"

city = "Sunny Town"
temp = "21"
sky = "Mostly sunny"
wind = "8 km/h from the west"

say "Sky Report for " + city + " is ready!"

fetchimage(1) https://picsum.photos/seed/skyreport/1000/360
text(2, "Sky Report for " + city)
text(3, "Right now: " + sky + "; " + temp + " degrees; wind " + wind + ".")
text(5) Today's tip: A light jacket is fine. Drink water if you go for a long walk.
text(7) Four-day lookout
text(10) Monday - Bright sun, 23 degrees. Great day for the park.
text(11) Tuesday - A few clouds, 20 degrees. Nice for a bike ride.
text(12) Wednesday - Light rain, 17 degrees. Take an umbrella.
text(13) Thursday - Clear sky, 24 degrees. Warm and calm.
fetchimage(15) https://picsum.photos/seed/forecast/1000/300
text(17) Made with RealScript. Change the words in weatherpage.rs to show your own town!
