# Ocean City - an open-world 3D city game made in RealScript.
# An original game, not a GTA game. Explore a big island on foot, drive cars,
# sail boats, walk into buildings, deliver parcels, and set your own waypoints.
# Click the game to lock the mouse. Esc frees the mouse.
# Keys: WASD move or drive. Shift run or brake. Space jump.
#       F enter or leave a car or boat. M map (click the map to set a waypoint).
#       C clear waypoint. R reset. Esc free mouse.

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
wayx = 0
wayz = 0
wayon = 0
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
msc = 1.05
bs = 1.0667
bcx = 0
bcy = 0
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
bxlist = []
bzlist = []
roomcells = []
parkcells = []
beachcells = []
pcolors = []
hroads = []
vroads = []
treepark = []
palms = []
bx = 0
bz = 0
bi9 = 0
near = 0
h1 = 0
h2 = 0
c1 = ""
c2 = ""
rc = []
pk = []
bc = []
tp = []
useb = false
hr = 0
vr = 0
skipc = 0
ddx = 0
ddz = 0
dd = 0
lim = 0
bp = []
wp = []
wdist = 0
mmx = 0
mmy = 0
wxw = 0
wzw = 0
roadc = "#3b4250"
linec = "#e8c34a"
grassc = "#4f8f45"
sandc = "#e9d8a6"

# ------------------------------- world data -------------------------------
# The island is 400 by 400. Roads sit every 60 units, with a ring road at the edge.
hroads = [0 - 180, 0 - 120, 0 - 60, 0, 60, 120, 180]
vroads = [0 - 180, 0 - 120, 0 - 60, 0, 60, 120, 180]

# Buildings: [center x, center z, width, depth, height, color]
plan = []
# Blocks with an enterable room, a park or the beach do not get tall buildings.
roomcells = [[0 - 30, 30], [30, 30], [0 - 30, 0 - 30], [90, 0 - 30]]
parkcells = [[0 - 150, 0 - 90], [150, 0 - 90], [0 - 150, 150], [90, 0 - 150]]
beachcells = [[150, 0 - 30], [150, 30], [150, 90]]
pcolors = ["#6b7280", "#7c8594", "#8b8d98", "#a1887f", "#b08968", "#9aa0ad", "#64748b", "#8d6e63"]
bzlist = [0 - 150, 0 - 90, 0 - 30, 30, 90, 150]
bxlist = [0 - 150, 0 - 90, 0 - 30, 30, 90, 150]
bi9 = 0
for bz in bzlist
  for bx in bxlist
    bi9 = bi9 + 1
    useb = true
    for rc in roomcells
      if abs(bx - rc[1]) < 1 and abs(bz - rc[2]) < 1
        useb = false
      end
    end
    for pk in parkcells
      if abs(bx - pk[1]) < 1 and abs(bz - pk[2]) < 1
        useb = false
      end
    end
    for bc in beachcells
      if abs(bx - bc[1]) < 1 and abs(bz - bc[2]) < 1
        useb = false
      end
    end
    if useb
      near = abs(bx) + abs(bz)
      h1 = 6 + (bi9 * 7) % 4
      h2 = 5 + (bi9 * 5) % 3
      c1 = pcolors[((bi9 * 3) % 8) + 1]
      c2 = pcolors[((bi9 * 5 + 3) % 8) + 1]
      if near <= 60
        # downtown towers
        h1 = 20 + (bi9 * 7) % 22
        h2 = 16 + (bi9 * 11) % 20
      else if near <= 120
        # mid town
        h1 = 9 + (bi9 * 7) % 8
        h2 = 8 + (bi9 * 5) % 7
      end
      plan = put(plan, [bx - 10, bz, 17, 26, h1, c1])
      plan = put(plan, [bx + 10, bz, 17, 26, h2, c2])
    end
  end
end

# Enterable rooms: [cx, cz, w, d, h, wall color, roof color, floor color]
rooms = []
rooms = put(rooms, [0 - 28, 26, 16, 12, 4.6, "#d9b98a", "#8b3a2a", "#c9c3b6"])
rooms = put(rooms, [28, 28, 18, 14, 5.0, "#9aa5b1", "#475569", "#aab2bd"])
rooms = put(rooms, [0 - 30, 0 - 28, 16, 12, 6.0, "#b08968", "#6b4423", "#c2b8a3"])
rooms = put(rooms, [90, 0 - 30, 22, 16, 7.0, "#cbd5e1", "#334155", "#d6d3d1"])

# Tree spots: [x, z]
trees = []
treepark = [[0 - 12, 0 - 12], [10, 0 - 14], [0 - 14, 10], [12, 12], [0, 0]]
palms = [[0 - 12, 0 - 14], [12, 14], [0 - 6, 2]]
for pc in parkcells
  for tp in treepark
    trees = put(trees, [pc[1] + tp[1], pc[2] + tp[2]])
  end
end
for bc in beachcells
  for tp in palms
    trees = put(trees, [bc[1] + tp[1], bc[2] + tp[2]])
  end
end

# Delivery spots: [x, z]
spots = []
spots = put(spots, [20, 2])
spots = put(spots, [0, 0 - 58])
spots = put(spots, [57, 20])
spots = put(spots, [0, 58])
spots = put(spots, [0 - 58, 0 - 20])
spots = put(spots, [58, 58])
spots = put(spots, [0 - 120, 2])
spots = put(spots, [2, 0 - 120])
spots = put(spots, [120, 0 - 58])
spots = put(spots, [0 - 58, 120])
spots = put(spots, [180, 50])
spots = put(spots, [0, 180])
spots = put(spots, [0 - 180, 0])
spots = put(spots, [120, 120])

# Cars: [x, z, heading in radians, color]
cars = []
cars = put(cars, [0 - 32, 2.6, pi / 2, "#e5484d"])
cars = put(cars, [18, 0 - 2.6, 0 - pi / 2, "#3b82f6"])
cars = put(cars, [42, 2.6, pi / 2, "#f5c542"])
cars = put(cars, [0 - 56, 0 - 49, pi / 2, "#a855f7"])
cars = put(cars, [49, 52, 0 - pi / 2, "#22c55e"])
cars = put(cars, [2.6, 0 - 36, pi, "#f97316"])
cars = put(cars, [0 - 90, 2.6, pi / 2, "#06b6d4"])
cars = put(cars, [90, 0 - 2.6, 0 - pi / 2, "#ec4899"])
cars = put(cars, [57.4, 90, pi, "#84cc16"])
cars = put(cars, [0 - 2.6, 0 - 92, 0 - pi / 2, "#f43f5e"])

# Boats: [x, z, heading in radians, color]
boats = []
boats = put(boats, [0, 220, 0, "#f8fafc"])
boats = put(boats, [220, 0, pi / 2, "#fde68a"])
boats = put(boats, [0 - 220, 0, 0 - pi / 2, "#bfdbfe"])

# solids: static boxes ready to draw: [x, y, z, w, h, d, turn, color]
# blocks: solid boxes on the ground for crashes: [min x, max x, min z, max z, height]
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

# wooden docks: south, east and west
solids = put(solids, [0, -0.12, 206, 6, 0.4, 16, 0, "#9c6b3f"])
solids = put(solids, [206, -0.12, 0, 16, 0.4, 6, 0, "#9c6b3f"])
solids = put(solids, [0 - 206, -0.12, 0, 16, 0.4, 6, 0, "#9c6b3f"])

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
  if abs(x) < 198.5 and abs(z) < 198.5
    return true
  end
  if abs(x) < 2.8 and z > 198 and z < 213.6
    return true
  end
  if abs(z) < 2.8 and x > 198 and x < 213.6
    return true
  end
  if abs(z) < 2.8 and x < 0 - 198 and x > 0 - 213.6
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

# Draw a map rectangle only where it is inside the minimap box.
command clamprect(x, y, w, h, x0, y0, x1, y1, col)
  ax = x
  ay = y
  ex = x + w
  ey = y + h
  if ax < x0
    ax = x0
  end
  if ay < y0
    ay = y0
  end
  if ex > x1
    ex = x1
  end
  if ey > y1
    ey = y1
  end
  if ex > ax and ey > ay
    rect(ax, ay, ex - ax, ey - ay, col)
  end
end

# Keep a map marker on the minimap edge so you can always see its direction.
command blip(cx, cy, ox, oy, half)
  l = sqrt(ox * ox + oy * oy)
  if l > half
    ox = ox / l * half
    oy = oy / l * half
  end
  return [cx + ox, cy + oy]
end

# ------------------------------- every frame -------------------------------
every frame
  t = t + 1
  sw = screenwidth()
  sh = screenheight()
  bcx = sw / 2
  bcy = sh / 2
  bs = 240 / 225

  if mapon == 0
    lockmouse()
  else
    unlockmouse()
  end

  # mouse look (not while the map is open)
  mdx = movedx()
  mdy = movedy()
  if mapon == 0
    cyaw = cyaw - mdx * 0.0032
    cpitch = cpitch - mdy * 0.0026
  end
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

  # clear the waypoint with C
  if keypressed("c") and wayon > 0
    wayon = 0
    msg = "Waypoint cleared"
    msgframes = 100
  end

  # click the open map to set a waypoint
  if mapon > 0 and clicked()
    mmx = mousex()
    mmy = mousey()
    if abs(mmx - bcx) < 240 and abs(mmy - bcy) < 240
      wxw = (mmx - bcx) / bs
      wzw = (mmy - bcy) / bs
      if abs(wxw) < 212 and abs(wzw) < 212
        wayx = wxw
        wayz = wzw
        wayon = 1
        msg = "Waypoint set"
        msgframes = 100
      end
    end
  end

  if keypressed("r")
    vmode = 0
    veh = 0
    speed = 0
    px = 0 - 34
    py = 0
    pz = 0
    pvy = 0
    pang = 0
    cyaw = pi / 2
    cpitch = 0.24
    msg = "Back at the start"
    msgframes = 90
  end

  if mapon == 0 and vmode == 0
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
    spd = 0.25
    if key("shift")
      spd = 0.42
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

  else if mapon == 0 and vmode == 1
    # ------------------------- car driving -------------------------
    if key("w") or key("up")
      speed = speed + 0.2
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
    if speed > 0.7
      speed = 0.7
    end
    if speed < -0.3
      speed = -0.3
    end
    if key("a") or key("left")
      pang = pang + 0.045 * (speed / 0.7)
    end
    if key("d") or key("right")
      pang = pang - 0.045 * (speed / 0.7)
    end
    if abs(speed) > 0.03
      cd = angdiff(pang, cyaw)
      cyaw = cyaw + cd * 0.05
    end
    nx = px + sin(pang) * speed
    nz = pz + cos(pang) * speed
    if (not hits(nx, nz, 2.25)) and abs(nx) < 196 and abs(nz) < 196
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

  else if mapon == 0 and vmode == 2
    # ------------------------- boat driving -------------------------
    if key("w") or key("up")
      speed = speed + 0.14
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
    if speed > 0.56
      speed = 0.56
    end
    if speed < -0.22
      speed = -0.22
    end
    if key("a") or key("left")
      pang = pang + 0.035 * (speed / 0.56)
    end
    if key("d") or key("right")
      pang = pang - 0.035 * (speed / 0.56)
    end
    if abs(speed) > 0.03
      cd = angdiff(pang, cyaw)
      cyaw = cyaw + cd * 0.04
    end
    nx = px + sin(pang) * speed
    nz = pz + cos(pang) * speed
    if abs(nx) < 460 and abs(nz) < 460 and (abs(nx) > 205 or abs(nz) > 205)
      px = nx
      pz = nz
    else
      speed = 0 - speed * 0.1
    end
    if keypressed("f")
      if abs(px) < 10 and pz > 212 and pz < 232
        px = 0
        pz = 211
        vmode = 0
        speed = 0
        msg = "On the dock"
        msgframes = 80
      else if abs(pz) < 10 and px > 212 and px < 232
        px = 211
        pz = 0
        vmode = 0
        speed = 0
        msg = "On the dock"
        msgframes = 80
      else if abs(pz) < 10 and px < 0 - 212 and px > 0 - 232
        px = 0 - 211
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
  ground(0 - 520, 0 - 520, 520, 0 - 200, -1.0, wc)
  ground(0 - 520, 200, 520, 520, -1.0, wc)
  ground(0 - 520, 0 - 200, 0 - 200, 200, -1.0, wc)
  ground(200, 0 - 200, 520, 200, -1.0, wc)
  # island grass and sand beaches
  ground(0 - 200, 0 - 200, 200, 200, 0, grassc)
  ground(176, 0 - 195, 200, 195, 0.02, sandc)
  ground(0 - 195, 176, 195, 200, 0.02, sandc)
  # roads
  for hr in hroads
    ground(0 - 195, hr - 5, 195, hr + 5, 0.06, roadc)
  end
  for vr in vroads
    ground(vr - 5, 0 - 195, vr + 5, 195, 0.06, roadc)
  end
  # road center lines
  for hr in hroads
    ground(0 - 193, hr - 0.3, 193, hr + 0.3, 0.07, linec)
  end
  for vr in vroads
    ground(vr - 0.3, 0 - 193, vr + 0.3, 193, 0.07, linec)
  end
  # room floors
  for g in floors
    ground(g[1], g[2], g[3], g[4], g[5], g[6])
  end

  # ------------------------- static world -------------------------
  for s in solids
    ddx = s[1] - px
    ddz = s[3] - pz
    dd = ddx * ddx + ddz * ddz
    lim = 110 * 110
    if s[5] > 14
      lim = 210 * 210
    end
    if dd < lim
      rbox(s[1], s[2], s[3], s[4], s[5], s[6], s[7], s[8])
    end
  end

  # delivery marker
  sphere(mkx, 1.6 + sin(t / 16) * 0.35, mkz, 0.7, "#ffd60a")

  # waypoint beacon
  if wayon > 0
    rbox(wayx, 3.2, wayz, 0.35, 6.4, 0.35, 0, "#c084fc")
    sphere(wayx, 6.8 + sin(t / 14) * 0.3, wayz, 0.6, "#e9d5ff")
  end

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

  # ------------------------- HUD: money and waypoint -------------------------
  roundrect(14, 14, 300, 94, 12, "#0e1726")
  label(28, 40, "OCEAN CITY", 22, "#fbbf24")
  label(28, 64, "$" + str(cash) + "   Deliveries " + str(score), 16, "#4ade80")
  if wayon > 0
    wdist = sqrt((wayx - px) * (wayx - px) + (wayz - pz) * (wayz - pz))
    label(28, 88, "Waypoint  " + str(round(wdist)) + " m", 16, "#c084fc")
  else
    label(28, 88, "M: map   Click map: waypoint", 15, "#9fb0c8")
  end

  # ------------------------- HUD: minimap (zoomed near you) -------------------------
  mx0 = sw - 190
  my0 = 18
  mcx = mx0 + 84
  mcy = my0 + 84
  msc = 1.05
  roundrect(mx0 - 6, my0 - 6, 180, 180, 12, "#0e1726")
  rect(mx0, my0, 168, 168, wc)
  # island, sand, roads and docks (clipped to the minimap box)
  clamprect(mcx + (0 - 200 - px) * msc, mcy + (0 - 200 - pz) * msc, 400 * msc, 400 * msc, mx0, my0, mx0 + 168, my0 + 168, grassc)
  clamprect(mcx + (176 - px) * msc, mcy + (0 - 195 - pz) * msc, 24 * msc, 390 * msc, mx0, my0, mx0 + 168, my0 + 168, sandc)
  clamprect(mcx + (0 - 195 - px) * msc, mcy + (176 - pz) * msc, 390 * msc, 24 * msc, mx0, my0, mx0 + 168, my0 + 168, sandc)
  for hr in hroads
    clamprect(mcx + (0 - 195 - px) * msc, mcy + (hr - 5 - pz) * msc, 390 * msc, 10 * msc, mx0, my0, mx0 + 168, my0 + 168, roadc)
  end
  for vr in vroads
    clamprect(mcx + (vr - 5 - px) * msc, mcy + (0 - 195 - pz) * msc, 10 * msc, 390 * msc, mx0, my0, mx0 + 168, my0 + 168, roadc)
  end
  clamprect(mcx + (0 - 3 - px) * msc, mcy + (198 - pz) * msc, 6 * msc, 16 * msc, mx0, my0, mx0 + 168, my0 + 168, "#9c6b3f")
  clamprect(mcx + (198 - px) * msc, mcy + (0 - 3 - pz) * msc, 16 * msc, 6 * msc, mx0, my0, mx0 + 168, my0 + 168, "#9c6b3f")
  clamprect(mcx + (0 - 214 - px) * msc, mcy + (0 - 3 - pz) * msc, 16 * msc, 6 * msc, mx0, my0, mx0 + 168, my0 + 168, "#9c6b3f")
  for b in plan
    clamprect(mcx + (b[1] - b[3] / 2 - px) * msc, mcy + (b[2] - b[4] / 2 - pz) * msc, b[3] * msc, b[4] * msc, mx0, my0, mx0 + 168, my0 + 168, "#cbd5e1")
  end
  for r in rooms
    clamprect(mcx + (r[1] - r[3] / 2 - px) * msc, mcy + (r[2] - r[4] / 2 - pz) * msc, r[3] * msc, r[4] * msc, mx0, my0, mx0 + 168, my0 + 168, "#fbbf24")
  end
  # nearby cars and boats
  for cc in cars
    kx = mcx + (cc[1] - px) * msc
    kz = mcy + (cc[2] - pz) * msc
    if kx > mx0 + 3 and kx < mx0 + 165 and kz > my0 + 3 and kz < my0 + 165
      circle(kx, kz, 2.4, "#ef4444")
    end
  end
  for bb in boats
    kx = mcx + (bb[1] - px) * msc
    kz = mcy + (bb[2] - pz) * msc
    if kx > mx0 + 3 and kx < mx0 + 165 and kz > my0 + 3 and kz < my0 + 165
      circle(kx, kz, 2.4, "#f8fafc")
    end
  end
  # delivery and waypoint blips clamp to the minimap edge
  bp = blip(mcx, mcy, (mkx - px) * msc, (mkz - pz) * msc, 72)
  line(mcx, mcy, bp[1], bp[2], "#e8c34a")
  circle(bp[1], bp[2], 4.5, "#ffd60a")
  if wayon > 0
    wp = blip(mcx, mcy, (wayx - px) * msc, (wayz - pz) * msc, 70)
    line(mcx, mcy, wp[1], wp[2], "#c084fc")
    circle(wp[1], wp[2], 5.2, "#ffffff")
    circle(wp[1], wp[2], 4.0, "#c084fc")
  end
  # you are the dot in the middle
  circle(mcx, mcy, 4.6, "#ffffff")
  circle(mcx, mcy, 3.0, "#38bdf8")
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
  roundrect(14, sh - 96, 660, 80, 12, "#0e1726")
  if vmode == 1
    helptext = "W/S: drive   A/D: steer   Shift: brake   F: leave car"
  else if vmode == 2
    helptext = "W/S: throttle   A/D: steer   F: leave boat near a dock"
  else
    helptext = "WASD: move   Shift: run   Space: jump   F: enter car or boat"
  end
  label(28, sh - 66, helptext, 16, "#dbe7f5")
  label(28, sh - 40, "Mouse: look   M: map   C: clear waypoint   R: reset   Esc: free mouse", 16, "#9fb0c8")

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
    roundrect(bcx - 280, bcy - 300, 560, 600, 18, "#0b1220")
    label(bcx - 258, bcy - 270, "OCEAN CITY  -  MAP", 22, "#fbbf24")
    # water and the 400 by 400 island (the map shows 450 by 450)
    rect(bcx - 240, bcy - 240, 480, 480, wc)
    rect(bcx - 200 * bs, bcy - 200 * bs, 400 * bs, 400 * bs, grassc)
    rect(bcx + 176 * bs, bcy - 200 * bs, 24 * bs, 400 * bs, sandc)
    rect(bcx - 200 * bs, bcy + 176 * bs, 400 * bs, 24 * bs, sandc)
    # roads
    for hr in hroads
      rect(bcx - 195 * bs, bcy + (hr - 5) * bs, 390 * bs, 10 * bs, roadc)
    end
    for vr in vroads
      rect(bcx + (vr - 5) * bs, bcy - 195 * bs, 10 * bs, 390 * bs, roadc)
    end
    # docks
    rect(bcx - 3 * bs, bcy + 198 * bs, 6 * bs, 16 * bs, "#9c6b3f")
    rect(bcx + 198 * bs, bcy - 3 * bs, 16 * bs, 6 * bs, "#9c6b3f")
    rect(bcx - 214 * bs, bcy - 3 * bs, 16 * bs, 6 * bs, "#9c6b3f")
    # buildings and enterable rooms
    for b in plan
      rect(bcx + (b[1] - b[3] / 2) * bs, bcy + (b[2] - b[4] / 2) * bs, b[3] * bs, b[4] * bs, "#cbd5e1")
    end
    for r in rooms
      rect(bcx + (r[1] - r[3] / 2) * bs, bcy + (r[2] - r[4] / 2) * bs, r[3] * bs, r[4] * bs, "#fbbf24")
    end
    # delivery marker
    circle(bcx + mkx * bs, bcy + mkz * bs, 5, "#ffd60a")
    # waypoint and a line to it
    if wayon > 0
      line(bcx + px * bs, bcy + pz * bs, bcx + wayx * bs, bcy + wayz * bs, "#c084fc")
      circle(bcx + wayx * bs, bcy + wayz * bs, 7, "#ffffff")
      circle(bcx + wayx * bs, bcy + wayz * bs, 5, "#c084fc")
    end
    for cc in cars
      circle(bcx + cc[1] * bs, bcy + cc[2] * bs, 2.5, "#ef4444")
    end
    for bb in boats
      circle(bcx + bb[1] * bs, bcy + bb[2] * bs, 2.5, "#f8fafc")
    end
    # you
    circle(bcx + px * bs, bcy + pz * bs, 6.5, "#ffffff")
    circle(bcx + px * bs, bcy + pz * bs, 4.2, "#38bdf8")
    # labels
    rect(bcx - 52, bcy - 86, 104, 22, "#0b1220")
    label(bcx - 44, bcy - 70, "DOWNTOWN", 14, "#f8fafc")
    rect(bcx + 146 * bs, bcy - 178 * bs, 62, 20, "#0b1220")
    label(bcx + 152 * bs, bcy - 163 * bs, "BEACH", 13, "#f8fafc")
    rect(bcx - 28, bcy + 218, 56, 17, "#0b1220")
    label(bcx - 22, bcy + 231, "DOCK", 12, "#f8fafc")
    label(bcx - 258, bcy + 282, "Click the map: set waypoint   C: clear   M: close", 16, "#9fb0c8")
  end
end
