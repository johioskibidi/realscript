# Snake! Use the arrow keys to eat the apples and grow longer.
# Press Space to play again after a game over.

game = enabled
mode = "2d"
title = "Snake"
width = 640
height = 480
background = "#101a24"
fps = 60

command slide(l, head, grow)
  out = [head]
  n = length(l)
  i = 0
  for p in l
    i = i + 1
    if grow > 0
      out = put(out, p)
    else if i < n
      out = put(out, p)
    end
  end
  return out
end

command has(l, v)
  for p in l
    if p == v
      return true
    end
  end
  return false
end

snake = [110, 109, 108]
dx = 1
dy = 0
grow = 0
food = 55
score = 0
tick = 0
dead = false
speed = 7

repeat while has(snake, food)
  food = random(1, 300)
end

every frame
  if dead
    label(150, 190, "GAME OVER", 44, gold)
    label(210, 245, "Score: " + str(score), 24, white)
    label(150, 300, "Press Space to play again", 20, "#9fc7ef")
    if keypressed("space")
      snake = [110, 109, 108]
      dx = 1
      dy = 0
      grow = 0
      score = 0
      food = random(1, 300)
      repeat while has(snake, food)
        food = random(1, 300)
      end
      dead = false
    end
  else
    if key("up") and dy != 1
      dx = 0
      dy = -1
    end
    if key("down") and dy != -1
      dx = 0
      dy = 1
    end
    if key("left") and dx != 1
      dx = -1
      dy = 0
    end
    if key("right") and dx != -1
      dx = 1
      dy = 0
    end

    tick = tick + 1
    if tick % speed == 0
      head = snake[1]
      hx = (head - 1) % 20
      hy = floor((head - 1) / 20)
      nx = hx + dx
      ny = hy + dy
      if nx < 0 or nx > 19 or ny < 0 or ny > 14
        dead = true
      else
        nh = ny * 20 + nx + 1
        if has(snake, nh)
          dead = true
        else
          snake = slide(snake, nh, grow)
          if grow > 0
            grow = grow - 1
          end
          if nh == food
            score = score + 1
            grow = 2
            food = random(1, 300)
            repeat while has(snake, food)
              food = random(1, 300)
            end
          end
        end
      end
    end
  end

  # Draw the checkerboard.
  for row from 0 to 14
    for col from 0 to 19
      c = "#14202c"
      if (row + col) % 2 == 0
        c = "#172631"
      end
      rect(col * 32, row * 32, 32, 32, c)
    end
  end

  # Draw the apple.
  fx = ((food - 1) % 20) * 32 + 16
  fy = floor((food - 1) / 20) * 32 + 16
  circle(fx, fy, 10, "#ff5b5b")

  # Draw the snake.
  for i from 1 to length(snake)
    p = snake[i]
    x = ((p - 1) % 20) * 32
    y = floor((p - 1) / 20) * 32
    if i == 1
      roundrect(x + 3, y + 3, 26, 26, 8, "#7dff8a")
    else
      roundrect(x + 5, y + 5, 22, 22, 6, "#3ecf6b")
    end
  end

  rect(10, 8, 130, 28, "#0b1219")
  label(18, 28, "Score: " + str(score), 17, white)
  label(430, 28, "Arrows to move", 15, "#9fc7ef")
end
