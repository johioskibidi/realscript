# Ocean City - an open-world 3D city game made in RealScript.
# An original game, not a GTA game. Explore the island on foot, drive cars,
# sail boats, walk into buildings, and deliver parcels for cash.
# Click the game to lock the mouse. Esc frees the mouse.
# Keys: WASD move or drive. Shift run or brake. Space jump.
#       F enter or leave a car or boat. M big map. R reset. Esc free mouse.

game = enabled
mode = "3d"
title = "Ocean City"
width = 1280
height = 720
background = "#7fc4ef"
fps = 60
fullapp = true

# ------------------------------- game state -------------------------------
t = 0
px = -34
py = 0
pz = 0
pvy = 0
pang = 0
cyaw = pi / 2
cpitch = 0.24
vmode = 0
veh = 0
speed = 0
cash = 0
score = 0
spoti = 1
mkx = 20
mkz = 2
msg = ""
msgframes = 0
mapon = 0
sw = 1280
sh = 720
up = 0

fw = 0
st = 0
spd = 0
vx = 0
vz = 0
vl = 0
foff = 0
cd = 0
nx = 0
nz = 0
ox = 0
oz = 0
ci = 0
bi = 0
mdx = 0
mdy = 0
bob = 0
headx = 0
headz = 0
dist = 0
tx = 0
ty = 0
tz = 0
fx = 0
fy = 0
fz = 0
camx = 0
camy = 0
camz = 0
cp = 0
sp = 0
wc = "#1d6ba3"
deg = 0
bi2 = 0
nc = []
nb = []
vi = 0
c = []
s = []
b = []
r = []
tr = []
g = []
mx0 = 0
my0 = 0
mcx = 0
mcy = 0
msc = 0.7636
bs = 2.1
bcx = 0
bcy = 0
kx = 0
kz = 0
kmh = 0
stat = ""
helptext = ""
camblocks = []
cdist = 0
cstep = 0
tdist = 0
tcx = 0
tcy = 0
tcz = 0
blk = []
cb = []

# ------------------------------- world data -------------------------------
# Buildings: [center x, center z, width, depth, height, color]
plan = []
plan = put(plan, [16, -34, 12, 14, 26, "#6b7280"])
plan = put(plan, [32, -34, 14, 14, 36, "#55606f"])
plan = put(plan, [16, -16, 12, 10, 16, "#7c8594"])
plan = put(plan, [34, -16, 12, 12, 28, "#64748b"])
plan = put(plan, [-14, -34, 10, 12, 20, "#7a8494"])
plan = put(plan, [-14, -16, 12, 10, 12, "#8b8d98"])
plan = put(plan, [-14, 16, 8, 10, 10, "#a1887f"])
plan = put(plan, [-14, 34, 10, 14, 18, "#7f8c8d"])
plan = put(plan, [13, 16, 8, 10, 10, "#9aa0ad"])
plan = put(plan, [12, 34, 6, 12, 14, "#8d6e63"])
plan = put(plan, [41, 20, 6, 18, 12, "#7c8594"])
plan = put(plan, [-72, -30, 14, 12, 8, "#c9a227"])
plan = put(plan, [-88, -30, 10, 12, 7, "#a67c52"])
plan = put(plan, [-70, -14, 12, 10, 9, "#b08968"])
plan = put(plan, [64, -32, 14, 14, 10, "#8b8d98"])
plan = put(plan, [82, -30, 12, 12, 7, "#a67c52"])
plan = put(plan, [64, -14, 12, 8, 6, "#b08968"])
plan = put(plan, [-84, 34, 12, 10, 7, "#b08968"])
plan = put(plan, [64, 18, 14, 16, 12, "#6b7280"])
plan = put(plan, [84, 20, 12, 18, 9, "#7a7a7a"])
plan = put(plan, [-32, -76, 16, 12, 8, "#a67c52"])
plan = put(plan, [-8, -78, 14, 12, 9, "#b08968"])
plan = put(plan, [16, -76, 16, 12, 8, "#a67c52"])
plan = put(plan, [38, -78, 12, 12, 7, "#8d6e63"])
plan = put(plan, [-30, 76, 18, 14, 9, "#6b7280"])
plan = put(plan, [4, 78, 16, 12, 8, "#7a8494"])
plan = put(plan, [32, 76, 14, 14, 10, "#64748b"])
plan = put(plan, [-78, -76, 14, 12, 8, "#b08968"])
plan = put(plan, [78, -76, 14, 12, 8, "#b08968"])
plan = put(plan, [-78, 76, 14, 12, 8, "#8d6e63"])
plan = put(plan, [78, 76, 14, 12, 8, "#a67c52"])

# Enterable rooms: [cx, cz, w, d, h, wall color, roof color, floor color]
rooms = []
rooms = put(rooms, [-28, 26, 16, 12, 4.6, "#d9b98a", "#8b3a2a", "#c9c3b6"])
rooms = put(rooms, [28, 28, 18, 14, 5.0, "#9aa5b1", "#475569", "#aab2bd"])
rooms = put(rooms, [-30, -28, 16, 12, 6.0, "#b08968", "#6b4423", "#c2b8a3"])

# Tree spots: [x, z]
trees = []
trees = put(trees, [-72, 20])
trees = put(trees, [-82, 26])
trees = put(trees, [-68, 36])
trees = put(trees, [-86, 38])
trees = put(trees, [-76, 42])
trees = put(trees, [-44, 14])
trees = put(trees, [44, -14])
trees = put(trees, [-16, -44])
trees = put(trees, [14, 44])
trees = put(trees, [62, 40])
trees = put(trees, [-64, -42])
trees = put(trees, [90, 60])

# Delivery spots: [x, z]
spots = []
spots = put(spots, [20, 2])
spots = put(spots, [0, -46])
spots = put(spots, [46, 0])
spots = put(spots, [0, 44])
spots = put(spots, [-46, -20])
spots = put(spots, [46, 46])
spots = put(spots, [-80, 20])
spots = put(spots, [0, 70])

# Cars: [x, z, heading in radians, color]
cars = []
cars = put(cars, [-32, 2.6, pi / 2, "#e5484d"])
cars = put(cars, [18, -2.6, 0 - pi / 2, "#3b82f6"])
cars = put(cars, [42, 2.6, pi / 2, "#f5c542"])
cars = put(cars, [-46, -49, pi / 2, "#a855f7"])
cars = put(cars, [49, 52, 0 - pi / 2, "#22c55e"])
cars = put(cars, [2.6, -36, pi, "#f97316"])

# Boats: [x, z, heading in radians, color]
boats = []
boats = put(boats, [0, 120, 0, "#f8fafc"])
boats = put(boats, [120, 0, pi / 2, "#fde68a"])

# solids: static boxes ready to draw: [x, y, z, w, h, d, turn, color]
# blocks: solid boxes on the ground for crashes: [min x, max x, min z, max z]
solids = []
blocks = []
floors = []

for b in plan
  solids = put(solids, [b[1], b[5] / 2, b[2], b[3], b[5], b[4], 0, b[6]])
  blocks = put(blocks, [b[1] - b[3] / 2, b[1] + b[3] / 2, b[2] - b[4] / 2, b[2] + b[4] / 2, b[5]])
end

for r in rooms
  rx = r[1]
  rz = r[2]
  rw = r[3]
  rd = r[4]
  rh = r[5]
  wcol = r[6]
  rcol = r[7]
  fcol = r[8]
  hw = rw / 2
  hd = rd / 2
  th = 0.6
  floors = put(floors, [rx - hw, rz - hd, rx + hw, rz + hd, 0.1, fcol])
  # back wall
  bz = rz - hd + th / 2
  solids = put(solids, [rx, rh / 2, bz, rw, rh, th, 0, wcol])
  blocks = put(blocks, [rx - hw, rx + hw, bz - th / 2, bz + th / 2, rh])
  # left wall
  lx = rx - hw + th / 2
  solids = put(solids, [lx, rh / 2, rz, th, rh, rd, 0, wcol])
  blocks = put(blocks, [lx - th / 2, lx + th / 2, rz - hd, rz + hd, rh])
  # right wall
  rxx = rx + hw - th / 2
  solids = put(solids, [rxx, rh / 2, rz, th, rh, rd, 0, wcol])
  blocks = put(blocks, [rxx - th / 2, rxx + th / 2, rz - hd, rz + hd, rh])
  # front wall, two pieces with a 3 wide door gap in the middle
  fz = rz + hd - th / 2
  pw = (rw - 3) / 2
  lfx = rx - hw + pw / 2
  rfx = rx + hw - pw / 2
  solids = put(solids, [lfx, rh / 2, fz, pw, rh, th, 0, wcol])
  blocks = put(blocks, [lfx - pw / 2, lfx + pw / 2, fz - th / 2, fz + th / 2, rh])
  solids = put(solids, [rfx, rh / 2, fz, pw, rh, th, 0, wcol])
  blocks = put(blocks, [rfx - pw / 2, rfx + pw / 2, fz - th / 2, fz + th / 2, rh])
  # gold door top
  solids = put(solids, [rx, rh - 0.45, fz, 3.0, 0.9, th, 0, "#fbbf24"])
  # roof
  solids = put(solids, [rx, rh + 0.25, rz, rw + 0.9, 0.5, rd + 0.9, 0, rcol])
  # counter and shelves inside
  solids = put(solids, [rx - hw + 2.6, 0.65, rz - 1.0, 2.2, 1.1, 4.5, 0, "#7c5a3a"])
  blocks = put(blocks, [rx - hw + 1.5, rx - hw + 3.7, rz - 3.25, rz + 1.25, 1.2])
  solids = put(solids, [rx + hw - 1.6, 0.9, rz, 1.2, 1.8, rd - 4.5, 0, "#5b6472"])
  blocks = put(blocks, [rx + hw - 2.2, rx + hw - 1.0, rz - (rd - 4.5) / 2, rz + (rd - 4.5) / 2, 1.9])
end

for tr in trees
  solids = put(solids, [tr[1], 1.5, tr[2], 0.9, 3.0, 0.9, 0, "#6b4423"])
  solids = put(solids, [tr[1], 5.8, tr[2], 4.0, 2.2, 4.0, 0, "#2f8f4f"])
  solids = put(solids, [tr[1], 7.2, tr[2], 2.6, 1.4, 2.6, 0, "#3fa35c"])
  blocks = put(blocks, [tr[1] - 0.9, tr[1] + 0.9, tr[2] - 0.9, tr[2] + 0.9, 3.0])
  camblocks = put(camblocks, [tr[1] - 2.1, tr[1] + 2.1, tr[2] - 2.1, tr[2] + 2.1, 4.6, 8.0])
end

# wooden docks
solids = put(solids, [0, -0.12, 106, 6, 0.4, 16, 0, "#9c6b3f"])
solids = put(solids, [106, -0.12, 0, 16, 0.4, 6, 0, "#9c6b3f"])

# the camera stays out of walls and buildings too
for blk in blocks
  camblocks = put(camblocks, [blk[1], blk[2], blk[3], blk[4], 0, blk[5]])
end

# ------------------------------- helpers -------------------------------
command hits(x, z, rad)
  for blk in blocks
    if (x + rad > blk[1]) and (x - rad < blk[2]) and (z + rad > blk[3]) and (z - rad < blk[4])
      return true
    end
  end
  return false
end

command blocked3(x, y, z)
  for cb in camblocks
    if x > cb[1] - 0.3 and x < cb[2] + 0.3 and z > cb[3] - 0.3 and z < cb[4] + 0.3 and y > cb[5] and y < cb[6]
      return true
    end
  end
  return false
end

command walkable(x, z)
  if abs(x) < 98.5 and abs(z) < 98.5
    return true
  end
  if abs(x) < 2.8 and z > 98 and z < 113.6
    return true
  end
  if abs(z) < 2.8 and x > 98 and x < 113.6
    return true
  end
  return false
end

command dist2(x1, z1, x2, z2)
  dx = x1 - x2
  dz = z1 - z2
  return dx * dx + dz * dz
end

command angdiff(a, b)
  d = a - b
  repeat while d > pi
    d = d - 2 * pi
  end
  repeat while d < 0 - pi
    d = d + 2 * pi
  end
  return d
end

# ------------------------------- every frame -------------------------------
every frame
  t = t + 1
  sw = screenwidth()
  sh = screenheight()
  lockmouse()

  # mouse look
  mdx = movedx()
  mdy = movedy()
  cyaw = cyaw - mdx * 0.0032
  cpitch = cpitch - mdy * 0.0026
  if cpitch < 0.03
    cpitch = 0.03
  end
  if cpitch > 1.05
    cpitch = 1.05
  end

  if keypressed("m")
    if mapon == 0
      mapon = 1
    else
      mapon = 0
    end
  end

  if keypressed("r")
    vmode = 0
    veh = 0
    speed = 0
    px = -34
    py = 0
    pz = 0
    pvy = 0
    pang = 0
    cyaw = pi / 2
    cpitch = 0.24
    msg = "Back at the start"
    msgframes = 90
  end

  if vmode == 0
    # ------------------------- walking -------------------------
    fw = 0
    st = 0
    if key("w") or key("up")
      fw = fw + 1
    end
    if key("s") or key("down")
      fw = fw - 1
    end
    if key("d") or key("right")
      st = st + 1
    end
    if key("a") or key("left")
      st = st - 1
    end
    spd = 0.23
    if key("shift")
      spd = 0.4
    end
    bob = 0
    if fw != 0 or st != 0
      vx = fw * sin(cyaw) - st * cos(cyaw)
      vz = fw * cos(cyaw) + st * sin(cyaw)
      vl = sqrt(vx * vx + vz * vz)
      vx = vx / vl * spd
      vz = vz / vl * spd
      if fw > 0
        foff = 0 - st * pi / 4
      else if fw < 0
        foff = pi + st * pi / 4
      else
        foff = 0 - st * pi / 2
      end
      pang = cyaw + foff
      nx = px + vx
      nz = pz + vz
      if (not hits(nx, pz, 0.55)) and walkable(nx, pz)
        px = nx
      end
      if (not hits(px, nz, 0.55)) and walkable(px, nz)
        pz = nz
      end
      if py == 0
        bob = abs(sin(t * 0.28)) * 0.07
      end
    end
    # jump
    if keypressed("space") and py == 0
      pvy = 0.33
    end
    pvy = pvy - 0.022
    py = py + pvy
    if py < 0
      py = 0
      pvy = 0
    end
    # enter a car or a boat
    if keypressed("f")
      if vmode == 0
        ci = 0
        for cc in cars
          ci = ci + 1
          if vmode == 0 and dist2(px, pz, cc[1], cc[2]) < 14
            vmode = 1
            veh = ci
            pang = cc[3]
            cyaw = cc[3]
            speed = 0
            py = 0
            pvy = 0
            msg = "Car - press F to get out"
            msgframes = 120
          end
        end
      end
      if vmode == 0
        bi = 0
        for bb in boats
          bi = bi + 1
          if vmode == 0 and dist2(px, pz, bb[1], bb[2]) < 95
            vmode = 2
            veh = bi
            pang = bb[3]
            cyaw = bb[3]
            speed = 0
            py = 0
            pvy = 0
            msg = "Boat - press F near a dock to get out"
            msgframes = 150
          end
        end
      end
    end

  else if vmode == 1
    # ------------------------- car driving -------------------------
    if key("w") or key("up")
      speed = speed + 0.18
    end
    if key("s") or key("down")
      speed = speed - 0.13
    end
    if not (key("w") or key("up") or key("s") or key("down"))
      speed = speed * 0.975
      if abs(speed) < 0.015
        speed = 0
      end
    end
    if key("shift")
      speed = speed * 0.9
    end
    if speed > 0.62
      speed = 0.62
    end
    if speed < -0.3
      speed = -0.3
    end
    if key("a") or key("left")
      pang = pang + 0.045 * (speed / 0.62)
    end
    if key("d") or key("right")
      pang = pang - 0.045 * (speed / 0.62)
    end
    if abs(speed) > 0.03
      cd = angdiff(pang, cyaw)
      cyaw = cyaw + cd * 0.05
    end
    nx = px + sin(pang) * speed
    nz = pz + cos(pang) * speed
    if (not hits(nx, nz, 2.25)) and abs(nx) < 96 and abs(nz) < 96
      px = nx
      pz = nz
    else
      speed = 0 - speed * 0.15
    end
    if keypressed("f")
      ox = px + cos(pang) * 2.8
      oz = pz - sin(pang) * 2.8
      if (not hits(ox, oz, 0.55)) and walkable(ox, oz)
        px = ox
        pz = oz
        vmode = 0
        speed = 0
        msg = "On foot"
        msgframes = 80
      else
        ox = px - cos(pang) * 2.8
        oz = pz + sin(pang) * 2.8
        if (not hits(ox, oz, 0.55)) and walkable(ox, oz)
          px = ox
          pz = oz
          vmode = 0
          speed = 0
          msg = "On foot"
          msgframes = 80
        end
      end
    end

  else if vmode == 2
    # ------------------------- boat driving -------------------------
    if key("w") or key("up")
      speed = speed + 0.13
    end
    if key("s") or key("down")
      speed = speed - 0.1
    end
    if not (key("w") or key("up") or key("s") or key("down"))
      speed = speed * 0.985
      if abs(speed) < 0.01
        speed = 0
      end
    end
    if speed > 0.52
      speed = 0.52
    end
    if speed < -0.22
      speed = -0.22
    end
    if key("a") or key("left")
      pang = pang + 0.035 * (speed / 0.52)
    end
    if key("d") or key("right")
      pang = pang - 0.035 * (speed / 0.52)
    end
    if abs(speed) > 0.03
      cd = angdiff(pang, cyaw)
      cyaw = cyaw + cd * 0.04
    end
    nx = px + sin(pang) * speed
    nz = pz + cos(pang) * speed
    if abs(nx) < 242 and abs(nz) < 242 and (abs(nx) > 105 or abs(nz) > 105)
      px = nx
      pz = nz
    else
      speed = 0 - speed * 0.1
    end
    if keypressed("f")
      if abs(px) < 10 and pz > 108 and pz < 132
        px = 0
        pz = 111
        vmode = 0
        speed = 0
        msg = "On the dock"
        msgframes = 80
      else if abs(pz) < 10 and px > 108 and px < 132
        px = 111
        pz = 0
        vmode = 0
        speed = 0
        msg = "On the dock"
        msgframes = 80
      else
        msg = "Move the boat next to a dock first"
        msgframes = 110
      end
    end
  end

  # keep the driven car or boat in its list
  if vmode == 1
    nc = []
    vi = 0
    for cc in cars
      vi = vi + 1
      if vi == veh
        nc = put(nc, [px, pz, pang, cc[4]])
      else
        nc = put(nc, cc)
      end
    end
    cars = nc
  end
  if vmode == 2
    nb = []
    vi = 0
    for bb in boats
      vi = vi + 1
      if vi == veh
        nb = put(nb, [px, pz, pang, bb[4]])
      else
        nb = put(nb, bb)
      end
    end
    boats = nb
  end

  # delivery marker
  mkx = spots[spoti][1]
  mkz = spots[spoti][2]
  if dist2(px, pz, mkx, mkz) < 12
    cash = cash + 100
    score = score + 1
    spoti = spoti + 1
    if spoti > length(spots)
      spoti = 1
    end
    msg = "Delivery done  +$100"
    msgframes = 120
  end
  if msgframes > 0
    msgframes = msgframes - 1
  end

  # ------------------------- camera -------------------------
  if vmode == 0
    dist = 7.5
    ty = py + 1.9
  else if vmode == 1
    dist = 11
    ty = 1.8
  else
    dist = 12
    ty = 1.2
  end
  tx = px
  tz = pz
  cp = cos(cpitch)
  sp = sin(cpitch)
  fx = sin(cyaw) * cp
  fy = 0 - sp
  fz = cos(cyaw) * cp
  # pull the camera in when a wall or tree top is in the way
  cdist = 1.6
  cstep = 1
  repeat while cstep <= 10
    tdist = dist * cstep / 10
    tcx = tx - fx * tdist
    tcy = ty - fy * tdist
    tcz = tz - fz * tdist
    if blocked3(tcx, tcy, tcz)
      stop
    end
    cdist = tdist
    cstep = cstep + 1
  end
  camx = tx - fx * cdist
  camy = ty - fy * cdist
  camz = tz - fz * cdist
  if camy < 1.1
    camy = 1.1
  end
  camera(camx, camy, camz, tx, ty, tz)

  # ------------------------- ground and water -------------------------
  if floor(t / 45) % 2 == 0
    wc = "#1d6ba3"
  else
    wc = "#2073ad"
  end
  ground(-250, -250, 250, -100, -1.0, wc)
  ground(-250, 100, 250, 250, -1.0, wc)
  ground(-250, -100, -100, 100, -1.0, wc)
  ground(100, -100, 250, 100, -1.0, wc)
  ground(-100, -100, 100, 100, 0, "#4f8f45")
  # roads
  ground(-96, -5, 96, 5, 0.06, "#3b4250")
  ground(-5, -96, 5, 96, 0.06, "#3b4250")
  ground(-96, -54, 96, -46, 0.06, "#3b4250")
  ground(-96, 46, 96, 54, 0.06, "#3b4250")
  ground(-54, -96, -46, 96, 0.06, "#3b4250")
  ground(46, -96, 54, 96, 0.06, "#3b4250")
  # road center lines
  ground(-94, -0.3, 94, 0.3, 0.07, "#e8c34a")
  ground(-0.3, -94, 0.3, 94, 0.07, "#e8c34a")
  ground(-94, -50.3, 94, -49.7, 0.07, "#e8c34a")
  ground(-94, 49.7, 94, 50.3, 0.07, "#e8c34a")
  ground(-50.3, -94, -49.7, 94, 0.07, "#e8c34a")
  ground(49.7, -94, 50.3, 94, 0.07, "#e8c34a")
  # room floors
  for g in floors
    ground(g[1], g[2], g[3], g[4], g[5], g[6])
  end

  # ------------------------- static world -------------------------
  for s in solids
    rbox(s[1], s[2], s[3], s[4], s[5], s[6], s[7], s[8])
  end

  # delivery marker
  sphere(mkx, 1.6 + sin(t / 16) * 0.35, mkz, 0.7, "#ffd60a")

  # cars
  for cc in cars
    deg = cc[3] * 180 / pi
    rbox(cc[1], 0.75, cc[2], 2.2, 0.86, 4.4, deg, cc[4])
    headx = sin(cc[3]) * 0.3
    headz = cos(cc[3]) * 0.3
    rbox(cc[1] - headx, 1.56, cc[2] - headz, 1.7, 0.72, 2.0, deg, "#1f2937")
    sidex = cos(cc[3]) * 1.28
    sidez = 0 - sin(cc[3]) * 1.28
    rbox(cc[1] + sidex, 0.32, cc[2] + sidez, 0.3, 0.6, 3.6, deg, "#111827")
    rbox(cc[1] - sidex, 0.32, cc[2] - sidez, 0.3, 0.6, 3.6, deg, "#111827")
  end

  # boats
  bi2 = 0
  for bb in boats
    bi2 = bi2 + 1
    deg = bb[3] * 180 / pi
    bob = sin(t / 28 + bi2) * 0.06
    rbox(bb[1], -0.55 + bob, bb[2], 2.4, 0.8, 5.2, deg, bb[4])
    headx = sin(bb[3]) * 0.8
    headz = cos(bb[3]) * 0.8
    rbox(bb[1] - headx, 0.12 + bob, bb[2] - headz, 1.7, 0.5, 1.9, deg, "#334155")
  end

  # player on foot
  if vmode == 0
    rbox(px, py + 0.45 + bob, pz, 0.6, 0.9, 0.42, pang * 180 / pi, "#1e3a8a")
    rbox(px, py + 1.3 + bob, pz, 0.82, 0.8, 0.46, pang * 180 / pi, "#e5484d")
    rbox(px, py + 1.95 + bob, pz, 0.46, 0.46, 0.46, pang * 180 / pi, "#f2c9a0")
  end

  # ------------------------- HUD: money and title -------------------------
  roundrect(14, 14, 270, 66, 12, "#0e1726")
  label(28, 42, "OCEAN CITY", 22, "#fbbf24")
  label(28, 68, "$" + str(cash) + "   Deliveries " + str(score), 16, "#4ade80")

  # ------------------------- HUD: minimap -------------------------
  mx0 = sw - 190
  my0 = 18
  mcx = mx0 + 84
  mcy = my0 + 84
  roundrect(mx0 - 6, my0 - 6, 180, 180, 12, "#0e1726")
  rect(mx0, my0, 168, 168, wc)
  rect(mcx - 100 * msc, mcy - 100 * msc, 200 * msc, 200 * msc, "#4f8f45")
  rect(mcx - 96 * msc, mcy - 5 * msc, 192 * msc, 10 * msc, "#3b4250")
  rect(mcx - 5 * msc, mcy - 96 * msc, 10 * msc, 192 * msc, "#3b4250")
  rect(mcx - 96 * msc, mcy - 54 * msc, 192 * msc, 8 * msc, "#3b4250")
  rect(mcx - 96 * msc, mcy + 46 * msc, 192 * msc, 8 * msc, "#3b4250")
  rect(mcx - 54 * msc, mcy - 96 * msc, 8 * msc, 192 * msc, "#3b4250")
  rect(mcx + 46 * msc, mcy - 96 * msc, 8 * msc, 192 * msc, "#3b4250")
  # docks on map
  rect(mcx - 3 * msc, mcy + 98 * msc, 6 * msc, 16 * msc, "#9c6b3f")
  rect(mcx + 98 * msc, mcy - 3 * msc, 16 * msc, 6 * msc, "#9c6b3f")
  for b in plan
    rect(mcx + (b[1] - b[3] / 2) * msc, mcy + (b[2] - b[4] / 2) * msc, b[3] * msc, b[4] * msc, "#cbd5e1")
  end
  for r in rooms
    rect(mcx + (r[1] - r[3] / 2) * msc, mcy + (r[2] - r[4] / 2) * msc, r[3] * msc, r[4] * msc, "#fbbf24")
  end
  for cc in cars
    circle(mcx + cc[1] * msc, mcy + cc[2] * msc, 2.4, "#ef4444")
  end
  for bb in boats
    circle(mcx + bb[1] * msc, mcy + bb[2] * msc, 2.4, "#f8fafc")
  end
  circle(mcx + mkx * msc, mcy + mkz * msc, 4.5, "#ffd60a")
  circle(mcx + px * msc, mcy + pz * msc, 4.6, "#ffffff")
  circle(mcx + px * msc, mcy + pz * msc, 3.0, "#38bdf8")
  label(mx0 + 79, my0 + 15, "N", 13, "#f8fafc")

  # ------------------------- HUD: speed and help -------------------------
  if vmode == 1
    stat = "CAR"
  else if vmode == 2
    stat = "BOAT"
  else
    stat = ""
  end
  if vmode != 0
    roundrect(sw - 236, sh - 96, 222, 80, 12, "#0e1726")
    label(sw - 220, sh - 66, stat, 16, "#9fb0c8")
    kmh = round(abs(speed) * 130)
    label(sw - 220, sh - 36, str(kmh) + " km/h", 26, "#4ade80")
  end
  roundrect(14, sh - 96, 640, 80, 12, "#0e1726")
  if vmode == 1
    helptext = "W/S: drive   A/D: steer   Shift: brake   F: leave car"
  else if vmode == 2
    helptext = "W/S: throttle   A/D: steer   F: leave boat near a dock"
  else
    helptext = "WASD: move   Shift: run   Space: jump   F: enter car or boat"
  end
  label(28, sh - 66, helptext, 16, "#dbe7f5")
  label(28, sh - 40, "Mouse: look   Click: lock mouse   M: map   R: reset   Esc: free mouse", 16, "#9fb0c8")

  # ------------------------- HUD: messages -------------------------
  if msgframes > 0
    roundrect(sw / 2 - 180, sh - 160, 360, 46, 12, "#0b1220")
    label(sw / 2 - 150, sh - 130, msg, 18, "#4ade80")
  end
  if (not locked()) and mapon == 0
    roundrect(sw / 2 - 210, 100, 420, 48, 14, "#0b1220")
    label(sw / 2 - 180, 131, "Click the game to lock the mouse", 20, "#fbbf24")
  end

  # ------------------------- HUD: big map -------------------------
  if mapon > 0
    bcx = sw / 2
    bcy = sh / 2
    bs = 2.1
    roundrect(bcx - 270, bcy - 285, 540, 570, 18, "#0b1220")
    label(bcx - 250, bcy - 256, "OCEAN CITY  -  MAP", 22, "#fbbf24")
    rect(bcx - 110 * bs, bcy - 110 * bs, 220 * bs, 220 * bs, wc)
    rect(bcx - 100 * bs, bcy - 100 * bs, 200 * bs, 200 * bs, "#4f8f45")
    rect(bcx - 96 * bs, bcy - 5 * bs, 192 * bs, 10 * bs, "#3b4250")
    rect(bcx - 5 * bs, bcy - 96 * bs, 10 * bs, 192 * bs, "#3b4250")
    rect(bcx - 96 * bs, bcy - 54 * bs, 192 * bs, 8 * bs, "#3b4250")
    rect(bcx - 96 * bs, bcy + 46 * bs, 192 * bs, 8 * bs, "#3b4250")
    rect(bcx - 54 * bs, bcy - 96 * bs, 8 * bs, 192 * bs, "#3b4250")
    rect(bcx + 46 * bs, bcy - 96 * bs, 8 * bs, 192 * bs, "#3b4250")
    rect(bcx - 3 * bs, bcy + 98 * bs, 6 * bs, 16 * bs, "#9c6b3f")
    rect(bcx + 98 * bs, bcy - 3 * bs, 16 * bs, 6 * bs, "#9c6b3f")
    for b in plan
      rect(bcx + (b[1] - b[3] / 2) * bs, bcy + (b[2] - b[4] / 2) * bs, b[3] * bs, b[4] * bs, "#cbd5e1")
    end
    for r in rooms
      rect(bcx + (r[1] - r[3] / 2) * bs, bcy + (r[2] - r[4] / 2) * bs, r[3] * bs, r[4] * bs, "#fbbf24")
    end
    for cc in cars
      circle(bcx + cc[1] * bs, bcy + cc[2] * bs, 3, "#ef4444")
    end
    for bb in boats
      circle(bcx + bb[1] * bs, bcy + bb[2] * bs, 3, "#f8fafc")
    end
    circle(bcx + mkx * bs, bcy + mkz * bs, 7, "#ffd60a")
    circle(bcx + px * bs, bcy + pz * bs, 7, "#ffffff")
    circle(bcx + px * bs, bcy + pz * bs, 4.5, "#38bdf8")
    label(bcx - 36, bcy + 104 * bs, "DOCK", 13, "#f8fafc")
    label(bcx + 84 * bs, bcy + 4, "DOCK", 13, "#f8fafc")
    label(bcx - 150, bcy - 84 * bs, "DOWNTOWN", 15, "#f8fafc")
    label(bcx - 178, bcy + 32, "PARK", 15, "#14532d")
    label(bcx - 250, bcy + 262, "Gold: enterable  Blue: you  Yellow: delivery", 15, "#9fb0c8")
  end
end
