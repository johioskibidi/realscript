# Birthday Invitation: a bright party page made with RealScript.
# Share it with friends, or edit it for your own party!

gui = enabled
title = "You are Invited!"
theme = light
color = "#1e293b"

who = "Sam"
age = "10"
day = "Saturday, 3 May at 2:00 PM"
place = "The Big Park, near the fountain"
rsvp = "Call or text 555-0142 before 1 May"

say "Invitation for " + who + "'s birthday is ready!"

fetchimage(1) https://picsum.photos/seed/partyday/1100/360
text(2, "You are invited to " + who + "'s " + age + "th Birthday Party!")
text(3) There will be cake, games, and a big treasure hunt.
text(5, "When: " + day)
text(6, "Where: " + place)
text(7, "RSVP: " + rsvp)
text(9) What to bring
text(10) Comfortable shoes for the treasure hunt.
text(11) A water bottle and a big smile.
text(12) A jacket in case the wind gets cool.
text(14) Party plan
text(15) 2:00 PM - Meet at the fountain and say hello.
text(16) 2:30 PM - Team games and races.
text(17) 3:30 PM - Cake and ice cream.
text(18) 4:15 PM - Treasure hunt in the park.
text(19) 5:00 PM - Home time. Thank you for coming!
fetchimage(21) https://picsum.photos/seed/cake/1000/300
text(23) Made with RealScript. Edit the names and times in invitation.rs to make your own!
