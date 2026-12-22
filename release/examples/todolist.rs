# My To-Do List: click Add, type a task in the small pop-up box, and press OK.
# Click a task to tick it off. Click Clear done to remove finished tasks.

game = enabled
mode = "2d"
title = "My To-Do List"
width = 640
height = 560
background = "#101c30"
fps = 60

command setat(l, p, v)
  out = []
  n = 0
  for x in l
    n = n + 1
    if n == p
      out = put(out, v)
    else
      out = put(out, x)
    end
  end
  return out
end

command donecount(l)
  c = 0
  for t in l
    if t[2]
      c = c + 1
    end
  end
  return c
end

tasks = [["Buy apples", false], ["Feed the cat", false], ["Learn RealScript", false]]
msg = "Click Add to start!"

every frame
  mx = mousex()
  my = mousey()

  if clicked()
    # Add task button.
    if mx >= 380 and mx < 606 and my >= 24 and my < 74
      t = asktext("What do you need to do?", "")
      if t != ""
        tasks = put(tasks, [t, false])
        msg = "Added!"
      end
    end
    # Clear done button.
    if mx >= 380 and mx < 606 and my >= 84 and my < 124
      nb = []
      for task in tasks
        if task[2] == false
          nb = put(nb, task)
        end
      end
      tasks = nb
      msg = "Cleared finished tasks"
    end
    # Task rows.
    if mx >= 36 and mx < 604 and my >= 160 and my < 520
      row = floor((my - 160) / 58)
      idx = row + 1
      if idx <= length(tasks)
        task = tasks[idx]
        tasks = setat(tasks, idx, [task[1], not task[2]])
        msg = "Updated"
      end
    end
  end

  label(36, 56, "My To-Do List", 36, white)
  roundrect(380, 24, 226, 50, 12, "#2f8f5b")
  label(434, 56, "+ Add task", 22, white)
  roundrect(380, 84, 226, 40, 12, "#8a4a4a")
  label(410, 110, "Clear done", 18, white)

  if length(tasks) == 0
    label(180, 300, "Nothing to do yet. Enjoy!", 22, "#9fc7ef")
  end

  shown = 0
  for task in tasks
    shown = shown + 1
    if shown <= 6
      y = 160 + (shown - 1) * 58
      c = "#1b2c4a"
      if task[2]
        c = "#163a2a"
      end
      roundrect(36, y, 568, 48, 12, c)
      roundrect(52, y + 11, 26, 26, 7, "#2c446e")
      if task[2]
        roundrect(52, y + 11, 26, 26, 7, "#35c26f")
        label(57, y + 31, "v", 20, "#0d2a1a")
      end
      tc = white
      if task[2]
        tc = "#8fb8a2"
      end
      label(94, y + 32, task[1], 21, tc)
    end
  end

  label(36, 534, "Tasks: " + str(length(tasks)) + "   Done: " + str(donecount(tasks)), 18, "#9fc7ef")
  label(330, 534, msg, 14, "#6f86a3")
end
