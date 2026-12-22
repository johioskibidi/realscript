# Paint Pad: hold the mouse to draw. Click a color at the top to change color.
# Click Clear to wipe the canvas.

game = enabled
mode = "2d"
title = "Paint Pad"
width = 800
height = 560
background = "#f2f5fb"
fps = 60

palette = ["#111827", "#ef4444", "#f97316", "#facc15", "#22c55e", "#3b82f6", "#a855f7", "#ffffff"]
color = "#111827"
strokes = []
lastx = -1
lasty = -1

every frame
  mx = mousex()
  my = mousey()

  if clicked()
    # Color palette on the top left.
    if my < 56
      for i from 0 to 7
        px = 16 + i * 54
        if mx >= px and mx < px + 46
          color = palette[i + 1]
        end
      end
      # Clear button on the top right.
      if mx >= 690 and mx < 784 and my >= 8 and my < 50
        strokes = []
        lastx = -1
      end
    end
  end

  if mousedown()
    if my >= 64
      if lastx >= 0
        if abs(mx - lastx) > 1 or abs(my - lasty) > 1
          strokes = put(strokes, [lastx, lasty, mx, my, color])
          if length(strokes) > 2500
            # drop the oldest strokes to stay fast
            ns = []
            cut = 0
            for s in strokes
              cut = cut + 1
              if cut > 1
                ns = put(ns, s)
              end
            end
            strokes = ns
          end
        end
      end
      lastx = mx
      lasty = my
    else
      lastx = -1
    end
  else
    lastx = -1
    lasty = -1
  end

  # Top bar.
  rect(0, 0, 800, 60, "#ffffff")
  rect(0, 60, 800, 4, "#d7deea")
  for i from 0 to 7
    px = 16 + i * 54
    roundrect(px, 8, 46, 42, 8, palette[i + 1])
    if palette[i + 1] == color
      roundrect(px - 3, 5, 52, 48, 10, "#2563eb")
      roundrect(px, 8, 46, 42, 8, palette[i + 1])
    end
  end
  roundrect(690, 8, 94, 42, 10, "#ef4444")
  label(708, 36, "Clear", 20, white)
  label(500, 34, "Hold mouse to draw", 14, "#6b7280")

  # Saved brush strokes.
  for s in strokes
    line(s[1], s[2], s[3], s[4], s[5])
  end

  # Show a brush dot under the mouse.
  if my >= 64
    circle(mx, my, 3, color)
  end
end
