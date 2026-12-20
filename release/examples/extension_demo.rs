# Extension demo.
# 'shout', 'stars' and 'greet' come from extensions/extra.rsx.
# An extension is a .rsx file with 'command' blocks in it.

shout("RealScript is easy")
say greet("Sam")
say "Look: " + stars(12)

gui = enabled
title = "Extension demo"
text(1, "12 stars: " + stars(12))
text(2, greet("RealScript"))
text(3) Edit extensions/extra.rsx to add your own commands.
