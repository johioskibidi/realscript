# Blockverse - an original unlimited voxel sandbox built with RealScript.
# Explore endless hills, deserts and mountains. Mine blocks, build with them,
# fly, look around and walk as far as you like. Every area is made from a seed,
# so the world has no edge and no loading screen.
#
# Mouse: click the window to lock the mouse and look around.
# Keys: W A S D walk, Shift sprint, Space jump (or fly up), F fly on/off,
#       Left mouse mine, Right mouse place, 1-8 pick block (or mouse wheel),
#       C creative mode, [ and ] change view distance, Escape free mouse.
# The world is original. It is not a copy of Minecraft.

game = enabled
mode = "3d"
title = "Blockverse"
width = 1100
height = 640
background = "#7ec8ff"
fps = 30
renderfps = 60
fullapp = true

# ------------------------------ player state ------------------------------
seed = 4271
t = 0
px = 0.5
py = 12
pz = 0.5
vy = 0
yaw = 0
pitch = 0
on_ground = 0
fly = 0
sel = 1
creative = 0
ready = 30
radius = 10
msg = "Click to look. WASD walk. Space jump. LMB mine. RMB place. F fly. 1-8 blocks."
msgtime = 300
skycol = "#7ec8ff"
target = [0, 0, 0, 0, 0, 0, 0]

# edits: [x, z, height, type]. They sit on top of the seeded base world.
ed = []

# The eight block types. Type 0 is air. 1-indexed lists.
names = ["Grass", "Dirt", "Stone", "Sand", "Wood", "Leaves", "Planks", "Brick"]
topc = ["#57b33c", "#946235", "#9299a1", "#e5d49a", "#c29253", "#3f9632", "#d6a968", "#c85d4b"]
sidec = ["#7b5738", "#7b4f2a", "#7f868e", "#d2bf83", "#8a6234", "#2f7a27", "#b98a4a", "#a94839"]
inv = [24, 24, 24, 24, 16, 24, 16, 8]

# ------------------------------ world helpers ------------------------------
command setat(l, p, v)
  nl = []
  i = 1
  for it in l
    if i == p
      nl = put(nl, v)
    else
      nl = put(nl, it)
    end
    i = i + 1
  end
  return nl
end

command base_h(x, z)
  a = noise2(x * 0.035, z * 0.035, seed * 0.017)
  b = noise2(x * 0.085 + 31, z * 0.085 - 17, seed * 0.031 + 5)
  c = noise2(x * 0.21, z * 0.21, seed * 0.013 + 11)
  h = floor(7 + a * 8.5 + b * 3.2 + c * 1.1)
  if h < 2
    h = 2
  end
  if h > 26
    h = 26
  end
  return h
end

command base_top(x, z, h)
  if h <= 5
    return 4
  end
  if h >= 17
    return 3
  end
  m = noise2(x * 0.014 + 51, z * 0.014 - 23, seed * 0.05 + 9)
  if m > 0.38
    return 4
  end
  if m < -0.52
    return 3
  end
  return 1
end

command layer_type(x, z, y)
  bh = base_h(x, z)
  if y >= bh
    return 2
  end
  if y == bh - 1
    return base_top(x, z, bh)
  end
  if y == bh - 2
    bt = base_top(x, z, bh)
    if bt == 4
      return 4
    end
    return 2
  end
  return 3
end

command col_h(x, z)
  for e in ed
    if e[1] == x and e[2] == z
      return e[3]
    end
  end
  return base_h(x, z)
end

command col_type(x, z)
  for e in ed
    if e[1] == x and e[2] == z
      return e[4]
    end
  end
  return base_top(x, z, base_h(x, z))
end

command apply_edit(x, z, h, type)
  ne = []
  found = 0
  for e in ed
    if e[1] == x and e[2] == z
      ne = put(ne, [x, z, h, type])
      found = 1
    else
      ne = put(ne, e)
    end
  end
  if found == 0
    ne = put(ne, [x, z, h, type])
  end
  return ne
end

# A heightmap tree: a wood trunk and a leaf crown. Trees come from the seed.
command draw_tree(ix, iz, h)
  block(ix, h + 2, iz, 0.82, 4, 0.82, "#c29253", "#8a6234")
  block(ix, h + 4.7, iz, 3.0, 1.7, 3.0, "#3f9632", "#2f7a27")
  block(ix + 0.7, h + 5.9, iz - 0.5, 1.6, 0.9, 1.6, "#4aa83c", "#35812b")
  block(ix - 0.8, h + 5.5, iz + 0.7, 1.4, 0.9, 1.4, "#3f9632", "#2f7a27")
end

# Hit test from the eye along the look direction. Returns:
# [hit, x, z, height, is_top, prev_x, prev_z, prev_y]
command raycast()
  cp = cos(pitch)
  dx = sin(yaw) * cp
  dy = sin(pitch)
  dz = cos(yaw) * cp
  ex = px
  ey = py + 1.62
  ez = pz
  q = 0.35
  prevx = floor(px + 0.5)
  prevz = floor(pz + 0.5)
  prevy = ey
  repeat while q <= 6.2
    wx = ex + dx * q
    wy = ey + dy * q
    wz = ez + dz * q
    ix = floor(wx + 0.5)
    iz = floor(wz + 0.5)
    ch = col_h(ix, iz)
    if wy >= 0 and wy < ch
      istop = 0
      if prevx == ix and prevz == iz and prevy >= ch
        istop = 1
      end
      return [1, ix, iz, ch, istop, prevx, prevz, prevy]
    end
    prevx = ix
    prevz = iz
    prevy = wy
    q = q + 0.07
  end
  return [0, 0, 0, 0, 0, 0, 0, 0]
end

command ground_at(x, z)
  return col_h(floor(x + 0.5), floor(z + 0.5))
end

# Move the player to a free piece of land near the start.
command find_spawn_x()
  x = 0
  repeat while x < 120
    h = base_h(x, 0)
    if h > 8 and base_h(x, 1) <= h and base_h(x, -1) <= h and base_h(x + 1, 0) <= h and base_h(x - 1, 0) <= h and base_h(x + 2, 0) <= h + 1
      return x
    end
    x = x + 1
  end
  return 0
end

# ------------------------------- start -------------------------------------
when game starts
  px = find_spawn_x()
  pz = 0
  py = ground_at(px, pz)
  pitch = 0 - 0.12
  lockmouse()
end

# ------------------------------- every frame -------------------------------
every frame
  t = t + 1
  if ready > 0
    ready = ready - 1
  end
  if msgtime > 0
    msgtime = msgtime - 1
  end

  # Look around with the locked mouse.
  if locked()
    yaw = yaw + movedx() * 0.0026
    pitch = pitch - movedy() * 0.0026
    if pitch > 1.45
      pitch = 1.45
    end
    if pitch < 0 - 1.45
      pitch = 0 - 1.45
    end
  end
  if keypressed("escape")
    unlockmouse()
  end
  if clicked() and not locked()
    lockmouse()
  end

  # Pick a block from the hotbar.
  if keypressed("1") or keypressed("2") or keypressed("3") or keypressed("4") or keypressed("5") or keypressed("6") or keypressed("7") or keypressed("8")
    if keypressed("1")
      sel = 1
    end
    if keypressed("2")
      sel = 2
    end
    if keypressed("3")
      sel = 3
    end
    if keypressed("4")
      sel = 4
    end
    if keypressed("5")
      sel = 5
    end
    if keypressed("6")
      sel = 6
    end
    if keypressed("7")
      sel = 7
    end
    if keypressed("8")
      sel = 8
    end
  end
  wh = wheel()
  if wh > 1
    sel = sel + 1
    if sel > 8
      sel = 1
    end
  end
  if wh < 0 - 1
    sel = sel - 1
    if sel < 1
      sel = 8
    end
  end
  if keypressed("c")
    if creative == 0
      creative = 1
      msg = "Creative mode: blocks are free."
    else
      creative = 0
      msg = "Survival mode: mined blocks fill your bag."
    end
    msgtime = 180
  end
  if keypressed("f")
    if fly == 0
      fly = 1
      vy = 0
      msg = "Fly on. Space goes up, Shift goes down."
    else
      fly = 0
      msg = "Fly off."
    end
    msgtime = 160
  end
  if keypressed("[")
    radius = radius - 1
    if radius < 5
      radius = 5
    end
  end
  if keypressed("]")
    radius = radius + 1
    if radius > 15
      radius = 15
    end
  end

  # Walk and strafe.
  sp = 0.135
  if key("shift") and not fly
    sp = 0.205
  end
  fx = sin(yaw)
  fz = cos(yaw)
  rx = cos(yaw)
  rz = 0 - sin(yaw)
  mx = 0
  mz = 0
  if key("w") or key("up")
    mx = mx + fx * sp
    mz = mz + fz * sp
  end
  if key("s") or key("down")
    mx = mx - fx * sp
    mz = mz - fz * sp
  end
  if key("d") or key("right")
    mx = mx + rx * sp
    mz = mz + rz * sp
  end
  if key("a") or key("left")
    mx = mx - rx * sp
    mz = mz - rz * sp
  end
  if mx != 0 or mz != 0
    nx = px + mx
    gx = ground_at(nx, pz)
    if gx <= py + 1.05 or fly == 1
      px = nx
    end
    nz = pz + mz
    gz = ground_at(px, nz)
    if gz <= py + 1.05 or fly == 1
      pz = nz
    end
  end

  # Gravity, jumping and flying.
  gnd = ground_at(px, pz)
  if fly == 1
    vy = 0
    if key("space")
      py = py + 0.22
    end
    if key("shift")
      py = py - 0.22
    end
    on_ground = 1
    msgtime = msgtime
  else
    if keypressed("space") and on_ground == 1
      vy = 0.34
      on_ground = 0
    end
    vy = vy - 0.026
    if vy < 0 - 0.9
      vy = 0 - 0.9
    end
    py = py + vy
    gnd = ground_at(px, pz)
    if py <= gnd
      py = gnd
      vy = 0
      on_ground = 1
    else
      on_ground = 0
    end
  end
  if py < 0
    py = 0
    vy = 0
  end

  # Aim at a block.
  target = raycast()
  hit = target[1]
  thx = target[2]
  thz = target[3]
  thh = target[4]
  ttop = target[5]
  tpx = target[6]
  tpz = target[7]
  tpy = target[8]

  # Mine the top block of the aimed column.
  if hit == 1 and clicked() and locked() and ready <= 0
    bt = col_type(thx, thz)
    nh = thh - 1
    if nh < 0
      nh = 0
    end
    nt = layer_type(thx, thz, nh)
    ed = apply_edit(thx, thz, nh, nt)
    if creative == 0 and bt >= 1 and bt <= 8
      inv = setat(inv, bt, inv[bt] + 1)
    end
    msg = "Mined " + names[bt] + "."
    msgtime = 90
  end

  # Place the chosen block.
  if hit == 1 and rightclicked() and locked() and ready <= 0
    place = 0
    nx = thx
    nz = thz
    nh = thh
    if ttop == 1
      nh = thh + 1
      place = 1
    else
      nx = tpx
      nz = tpz
      gh = col_h(nx, nz)
      want = floor(tpy) + 1
      if want > gh
        nh = want
        place = 1
      end
    end
    if place == 1
      if nh < 0
        nh = 0
      end
      if nh <= 48
        if creative == 1 or inv[sel] > 0
          ed = apply_edit(nx, nz, nh, sel)
          if creative == 0
            inv = setat(inv, sel, inv[sel] - 1)
          end
          msg = "Placed " + names[sel] + "."
          msgtime = 90
        else
          msg = "No " + names[sel] + " left. Mine more or press C for creative."
          msgtime = 150
        end
      end
    end
  end

  # Day and night sky colors.
  s = sin(t * 0.0035)
  if s > 0.55
    skycol = "#7ec8ff"
  else if s > 0.05
    skycol = "#f2b27a"
  else
    skycol = "#0c1734"
  end
  clear(skycol)

  # Camera at eye height.
  cp = cos(pitch)
  camera(px, py + 1.62, pz, px + sin(yaw) * cp * 8, py + 1.62 + sin(pitch) * 8, pz + cos(yaw) * cp * 8)

  # Ocean and the land columns around the player.
  ix0 = floor(px + 0.5) - radius
  ix1 = floor(px + 0.5) + radius
  iz0 = floor(pz + 0.5) - radius
  iz1 = floor(pz + 0.5) + radius
  ground(ix0 - 0.55, iz0 - 0.55, ix1 + 0.55, iz1 + 0.55, 4.0, "#2f7fc4")
  wave = floor(t / 8) * 0.35
  wx = ix0 + (wave - floor(wave / 4) * 4)
  repeat while wx < ix1
    ground(wx, iz0, wx + 0.22, iz1, 4.03, "#5fa8de")
    wx = wx + 4
  end

  for cx from ix0 to ix1
    for cz from iz0 to iz1
      ch = col_h(cx, cz)
      if ch > 4
        ct = col_type(cx, cz)
        tc = topc[ct]
        sc = sidec[ct]
        if ct == 1 and ch > 5
          # Different ground tones make the hills easier to read.
          v = floor((noise2(cx * 0.3, cz * 0.3, seed + 3) + 1) * 2)
          if v == 0
            tc = "#4ea836"
          else if v == 3
            tc = "#63bd44"
          end
        end
        block(cx, ch / 2, cz, 1, ch, 1, tc, sc)
        if ch <= 5 and ct == 4
          # A light sand lip at the water line.
          block(cx, 4.12, cz, 1.02, 0.25, 1.02, "#f0e0a8", "#d2bf83")
        end
        if ct == 1 and ch >= 6
          th9 = hash(cx, cz, seed + 77)
          if th9 > 0.986
            draw_tree(cx, cz, ch)
          end
        end
      end
    end
  end

  # A bright outline on the aimed block.
  if hit == 1
    hy = thh
    ground(thx - 0.53, thz - 0.53, thx + 0.53, thz + 0.53, hy + 0.04, "#ffffff")
    ground(thx - 0.56, thz - 0.56, thx + 0.56, thz - 0.48, hy + 0.06, "#fef08a")
    ground(thx - 0.56, thz + 0.48, thx + 0.56, thz + 0.56, hy + 0.06, "#fef08a")
    ground(thx - 0.56, thz - 0.48, thx - 0.48, thz + 0.48, hy + 0.06, "#fef08a")
    ground(thx + 0.48, thz - 0.48, thx + 0.56, thz + 0.48, hy + 0.06, "#fef08a")
  end

  # ------------------------------- HUD -------------------------------
  sw = screenwidth()
  sh = screenheight()
  # Crosshair.
  line(sw / 2 - 10, sh / 2, sw / 2 + 10, sh / 2, "rgba(255,255,255,0.85)")
  line(sw / 2, sh / 2 - 10, sw / 2, sh / 2 + 10, "rgba(255,255,255,0.85)")

  # Top-left status.
  roundrect(16, 16, 408, 92, 12, "rgba(8,16,28,0.62)")
  label(30, 42, "BLOCKVERSE", 22, "#ffffff")
  gm = "Survival"
  if creative == 1
    gm = "Creative"
  end
  fm = "Walk"
  if fly == 1
    fm = "Fly"
  end
  label(30, 66, "X " + str(floor(px)) + "  Y " + str(floor(py)) + "  Z " + str(floor(pz)) + "   " + fm + "  " + gm, 14, "#cfe7ff")
  label(30, 88, "View distance " + str(radius) + " blocks  |  " + str(length(ed)) + " edits  |  F fly, C creative", 13, "#9fc7ef")

  # Hotbar with block colors and counts.
  slot = 48
  total = slot * 8
  hx = sw / 2 - total / 2
  hy9 = sh - 70
  i = 1
  for b in names
    if i >= 1 and i <= 8
      x = hx + (i - 1) * slot
      if i == sel
        roundrect(x - 3, hy9 - 3, slot - 2, slot + 26, 8, "rgba(254,240,138,0.95)")
      end
      roundrect(x, hy9, slot - 8, slot - 8, 5, "rgba(8,16,28,0.78)")
      rect(x + 4, hy9 + 4, slot - 16, slot - 16, topc[i])
      rect(x + 4, hy9 + slot - 24, slot - 16, 12, sidec[i])
      label(x + 4, hy9 - 8, str(i), 12, "#ffffff")
      label(x + 4, hy9 + slot + 6, str(inv[i]), 12, "#ffffff")
    end
    i = i + 1
  end
  label(hx + total + 16, hy9 + 24, names[sel], 18, "#ffffff")
  label(hx + total + 16, hy9 + 46, "Selected", 12, "#9fc7ef")

  # Message bar.
  if msgtime > 0
    roundrect(sw / 2 - 330, 118, 660, 34, 10, "rgba(8,16,28,0.62)")
    label(sw / 2 - 312, 141, msg, 15, "#fef3c7")
  end
end
