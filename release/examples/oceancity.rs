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
pz = 3.2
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
wc = "#1f76ad"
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
grassc = "#4d8a45"
sandc = "#e9d8a6"
sidec = "#98a3ae"
plazac = "#8b95a1"
crossc = "#e8ecf1"
lanec = "#f1f5f9"
shadowc = "rgba(0,0,0,0.28)"
kind = 0
q = 0
zo = 0
wy = 0
fl = 0
pst = []
dq = []
zq = []
wi = []
lamps = []
blkxy = []
segs = []
zoffs = []
dashes = []
zebras = []
wins = []
traf = []
peds = []
tc = []
txx = 0
tzz = 0
tdd = 0
tax = 0
tsp = 0
tco = ""
tang = 0
nt = []
pd = []
ppx = 0
ppz = 0
pdeg = 0
pbob = 0
hd = 0
posi = 0
np = []
bx0 = 0
bz0 = 0
wood = "#a67c52"

# ------------------------------- world data -------------------------------
# The island is 400 by 400. Wide roads sit every 60 units, with a ring road at the edge.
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

# Block types for ground tiles: 1 city block, 2 sand block, 3 plaza around rooms, 4 park
blkxy = []
for bz in bzlist
  for bx in bxlist
    kind = 1
    for rc in roomcells
      if abs(bx - rc[1]) < 1 and abs(bz - rc[2]) < 1
        kind = 3
      end
    end
    for pk in parkcells
      if abs(bx - pk[1]) < 1 and abs(bz - pk[2]) < 1
        kind = 4
      end
    end
    for bc in beachcells
      if abs(bx - bc[1]) < 1 and abs(bz - bc[2]) < 1
        kind = 2
      end
    end
    blkxy = put(blkxy, [bx, bz, kind])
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
treepark = [[0 - 11, 0 - 11], [10, 0 - 12], [0 - 12, 10], [11, 11], [0, 0]]
palms = [[0 - 11, 0 - 12], [11, 12], [0 - 5, 1]]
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

# Parked cars along the curb: [x, z, heading in radians, color]
cars = []
cars = put(cars, [0 - 32, 5.5, pi / 2, "#e5484d"])
cars = put(cars, [18, 0 - 5.5, 0 - pi / 2, "#3b82f6"])
cars = put(cars, [42, 5.5, pi / 2, "#f5c542"])
cars = put(cars, [0 - 56.2, 0 - 30, 0, "#a855f7"])
cars = put(cars, [56.2, 30, pi, "#22c55e"])
cars = put(cars, [5.6, 0 - 30, pi, "#f97316"])
cars = put(cars, [0 - 90, 5.5, pi / 2, "#06b6d4"])
cars = put(cars, [90, 0 - 5.5, 0 - pi / 2, "#ec4899"])
cars = put(cars, [56.3, 90, pi, "#84cc16"])
cars = put(cars, [0 - 5.6, 0 - 92, 0, "#f43f5e"])

# City traffic: [x, z, dir, axis, speed, color, heading]  axis 0 = along x, axis 1 = along z
traf = []
traf = put(traf, [0 - 160, 61.8, 1, 0, 0.25, "#f97316", pi / 2])
traf = put(traf, [170, 0 - 61.8, 0 - 1, 0, 0.23, "#0ea5e9", 0 - pi / 2])
traf = put(traf, [0 - 90, 1.8, 1, 0, 0.27, "#eab308", pi / 2])
traf = put(traf, [120, 0 - 1.8, 0 - 1, 0, 0.22, "#a855f7", 0 - pi / 2])
traf = put(traf, [0 - 130, 121.8, 1, 0, 0.26, "#ef4444", pi / 2])
traf = put(traf, [60, 118.2, 0 - 1, 0, 0.21, "#14b8a6", 0 - pi / 2])
traf = put(traf, [90, 0 - 118.2, 1, 0, 0.28, "#f8fafc", pi / 2])
traf = put(traf, [0 - 150, 0 - 121.8, 0 - 1, 0, 0.24, "#64748b", 0 - pi / 2])
traf = put(traf, [58.2, 0 - 140, 1, 1, 0.25, "#22c55e", 0])
traf = put(traf, [61.8, 80, 0 - 1, 1, 0.23, "#f43f5e", pi])
traf = put(traf, [0 - 61.8, 150, 1, 1, 0.27, "#facc15", 0])
traf = put(traf, [0 - 58.2, 0 - 70, 0 - 1, 1, 0.22, "#38bdf8", pi])
traf = put(traf, [118.2, 0 - 30, 1, 1, 0.26, "#d946ef", 0])
traf = put(traf, [0 - 178.2, 60, 0 - 1, 1, 0.24, "#fb923c", pi])

# People on the street: [block x, block z, start on the loop, step, shirt color]
peds = []
peds = put(peds, [0 - 30, 30, 12, 0.05, "#e11d48"])
peds = put(peds, [30, 30, 64, 0.045, "#2563eb"])
peds = put(peds, [0 - 30, 0 - 30, 118, 0.055, "#16a34a"])
peds = put(peds, [0 - 90, 30, 150, 0.04, "#d97706"])
peds = put(peds, [30, 0 - 90, 30, 0.05, "#7c3aed"])
peds = put(peds, [0 - 90, 0 - 90, 96, 0.042, "#0891b2"])
peds = put(peds, [90, 90, 70, 0.05, "#be185d"])
peds = put(peds, [0 - 150, 0 - 30, 15, 0.048, "#4d7c0f"])
peds = put(peds, [150, 90, 100, 0.044, "#b45309"])
peds = put(peds, [90, 0 - 30, 134, 0.052, "#1d4ed8"])
peds = put(peds, [0 - 90, 90, 46, 0.047, "#0f766e"])
peds = put(peds, [150, 0 - 30, 86, 0.043, "#c2410c"])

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
wins = []

# road markings: dashed white lane lines and white zebra crossings
segs = [[0 - 180, 0 - 120], [0 - 120, 0 - 60], [0 - 60, 0], [0, 60], [60, 120], [120, 180]]
dashes = []
for hr in hroads
  for seg in segs
    q = seg[1] + 13
    repeat while q <= seg[2] - 17
      dashes = put(dashes, [q, hr + 3.38, q + 3.6, hr + 3.62])
      dashes = put(dashes, [q, hr - 3.62, q + 3.6, hr - 3.38])
      q = q + 10
    end
  end
end
for vr in vroads
  for seg in segs
    q = seg[1] + 13
    repeat while q <= seg[2] - 17
      dashes = put(dashes, [vr + 3.38, q, vr + 3.62, q + 3.6])
      dashes = put(dashes, [vr - 3.62, q, vr - 3.38, q + 3.6])
      q = q + 10
    end
  end
end
zoffs = [0 - 11.4, 0 - 10.05, 0 - 8.7, 7.8, 9.15, 10.5]
zebras = []
for hr in hroads
  for vr in vroads
    for zo in zoffs
      zebras = put(zebras, [vr + zo, hr - 6.2, vr + zo + 0.75, hr + 6.2])
      zebras = put(zebras, [vr - 6.2, hr + zo, vr + 6.2, hr + zo + 0.75])
    end
  end
end

# street lamps on sidewalk corners: [x, z]
post = []
for blk in blkxy
  if blk[3] != 2
    lamps = put(lamps, [blk[1] - 22.4, blk[2] - 22.4])
    lamps = put(lamps, [blk[1] + 22.4, blk[2] + 22.4])
  end
end

for b in plan
  solids = put(solids, [b[1], b[5] / 2, b[2], b[3], b[5], b[4], 0, b[6]])
  blocks = put(blocks, [b[1] - b[3] / 2, b[1] + b[3] / 2, b[2] - b[4] / 2, b[2] + b[4] / 2, b[5]])
  # roof slab with overhang
  solids = put(solids, [b[1], b[5] + 0.22, b[2], b[3] + 0.9, 0.44, b[4] + 0.9, 0, "#4b5563"])
  # rooftop details on towers
  if b[5] > 14
    solids = put(solids, [b[1] - b[3] * 0.22, b[5] + 0.95, b[2] - b[4] * 0.2, 2.6, 1.1, 2.4, 0, "#6b7280"])
    solids = put(solids, [b[1] + b[3] * 0.2, b[5] + 0.8, b[2] + b[4] * 0.22, 2.2, 0.8, 2.0, 0, "#9ca3af"])
    solids = put(solids, [b[1] + b[3] * 0.1, b[5] + 3.1, b[2] - b[4] * 0.25, 0.16, 5.2, 0.16, 0, "#374151"])
  end
  # ground floor storefront glass band
  wins = put(wins, [b[1], 1.65, b[2], b[3] + 0.16, 2.7, b[4] + 0.16, 0, "#25364a", b[5]])
  # window bands on each floor
  wy = 4.5
  fl = 0
  repeat while wy < b[5] - 1.1
    if fl % 2 == 0
      wins = put(wins, [b[1], wy, b[2], b[3] + 0.14, 1.3, b[4] + 0.14, 0, "#3b4f66", b[5]])
    else
      wins = put(wins, [b[1], wy, b[2], b[3] + 0.14, 1.3, b[4] + 0.14, 0, "#2e4055", b[5]])
    end
    wy = wy + 3.1
    fl = fl + 1
  end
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

# trees: trunk is a solid box, the leaves are drawn as round green spheres
for tr in trees
  solids = put(solids, [tr[1], 2.0, tr[2], 0.6, 4.0, 0.6, 0, "#6b4423"])
  blocks = put(blocks, [tr[1] - 0.9, tr[1] + 0.9, tr[2] - 0.9, tr[2] + 0.9, 3.0])
  camblocks = put(camblocks, [tr[1] - 2.1, tr[1] + 2.1, tr[2] - 2.1, tr[2] + 2.1, 4.6, 8.2])
end

# wooden docks: south, east and west
solids = put(solids, [0, -0.12, 206, 6, 0.4, 16, 0, wood])
solids = put(solids, [206, -0.12, 0, 16, 0.4, 6, 0, wood])
solids = put(solids, [0 - 206, -0.12, 0, 16, 0.4, 6, 0, wood])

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

# A detailed car: body, dark trim, cabin, roof, four wheels, lights, bumpers and a ground shadow.
command drawcar(cx, cz, ang, col)
  dg = ang * 180 / pi
  ground(cx - 1.35, cz - 2.3, cx + 1.35, cz + 2.3, 0.082, shadowc)
  rbox(cx, 0.72, cz, 2.2, 0.82, 4.4, dg, col)
  rbox(cx, 0.34, cz, 2.24, 0.22, 4.44, dg, "#111827")
  rbox(cx - sin(ang) * 0.25, 1.5, cz - cos(ang) * 0.25, 1.7, 0.76, 2.05, dg, "#1b2430")
  rbox(cx - sin(ang) * 0.25, 1.93, cz - cos(ang) * 0.25, 1.45, 0.12, 1.7, dg, col)
  wfx = sin(ang) * 1.35
  wfz = cos(ang) * 1.35
  wsx = cos(ang) * 1.08
  wsz = 0 - sin(ang) * 1.08
  rbox(cx + wfx + wsx, 0.3, cz + wfz + wsz, 0.28, 0.62, 0.72, dg, "#0f172a")
  rbox(cx + wfx - wsx, 0.3, cz + wfz - wsz, 0.28, 0.62, 0.72, dg, "#0f172a")
  rbox(cx - wfx + wsx, 0.3, cz - wfz + wsz, 0.28, 0.62, 0.72, dg, "#0f172a")
  rbox(cx - wfx - wsx, 0.3, cz - wfz - wsz, 0.28, 0.62, 0.72, dg, "#0f172a")
  hx1 = sin(ang) * 2.21
  hz1 = cos(ang) * 2.21
  rbox(cx + hx1 + cos(ang) * 0.72, 0.78, cz + hz1 - sin(ang) * 0.72, 0.44, 0.2, 0.12, dg, "#fff7cc")
  rbox(cx + hx1 - cos(ang) * 0.72, 0.78, cz + hz1 + sin(ang) * 0.72, 0.44, 0.2, 0.12, dg, "#fff7cc")
  rbox(cx - hx1 + cos(ang) * 0.72, 0.8, cz - hz1 - sin(ang) * 0.72, 0.44, 0.18, 0.12, dg, "#dc2626")
  rbox(cx - hx1 - cos(ang) * 0.72, 0.8, cz - hz1 + sin(ang) * 0.72, 0.44, 0.18, 0.12, dg, "#dc2626")
  rbox(cx + sin(ang) * 2.18, 0.44, cz + cos(ang) * 2.18, 2.1, 0.28, 0.2, dg, "#111827")
  rbox(cx - sin(ang) * 2.18, 0.44, cz - cos(ang) * 2.18, 2.1, 0.28, 0.2, dg, "#111827")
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
    pz = 3.2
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

  # city traffic drives along the roads and wraps around the island
  nt = []
  for tc in traf
    txx = tc[1]
    tzz = tc[2]
    tdd = tc[3]
    tax = tc[4]
    tsp = tc[5]
    tco = tc[6]
    tang = tc[7]
    if tax == 0
      txx = txx + tdd * tsp
      if txx > 190
        txx = 0 - 190
      end
      if txx < 0 - 190
        txx = 190
      end
    else
      tzz = tzz + tdd * tsp
      if tzz > 190
        tzz = 0 - 190
      end
      if tzz < 0 - 190
        tzz = 190
      end
    end
    nt = put(nt, [txx, tzz, tdd, tax, tsp, tco, tang])
  end
  traf = nt

  # people walking around the city blocks
  np = []
  for pd in peds
    bx0 = pd[1]
    bz0 = pd[2]
    posi = pd[3] + pd[4]
    if posi >= 164.8
      posi = posi - 164.8
    end
    if posi < 41.2
      ppx = bx0 - 20.6 + posi
      ppz = bz0 - 20.6
      hd = pi / 2
    else if posi < 82.4
      ppx = bx0 + 20.6
      ppz = bz0 - 20.6 + (posi - 41.2)
      hd = 0
    else if posi < 123.6
      ppx = bx0 + 20.6 - (posi - 82.4)
      ppz = bz0 + 20.6
      hd = 0 - pi / 2
    else
      ppx = bx0 - 20.6
      ppz = bz0 + 20.6 - (posi - 123.6)
      hd = pi
    end
    np = put(np, [bx0, bz0, posi, pd[4], pd[5], ppx, ppz, hd])
  end
  peds = np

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

  # ------------------------- sky, sea, land and streets -------------------------
  if floor(t / 45) % 2 == 0
    wc = "#1f76ad"
  else
    wc = "#217aaf"
  end
  # layered sea: pale far water at the horizon, deeper blue near the shore
  ground(0 - 520, 0 - 520, 520, 520, -1.0, "#9fd0e8")
  ground(0 - 300, 0 - 300, 300, 300, -1.0, "#63add4")
  ground(0 - 280, 0 - 280, 0 - 200, 280, -1.0, wc)
  ground(200, 0 - 280, 280, 280, -1.0, wc)
  ground(0 - 200, 0 - 280, 200, 0 - 200, -1.0, wc)
  ground(0 - 200, 200, 200, 280, -1.0, wc)
  # island grass and sand beaches
  ground(0 - 200, 0 - 200, 200, 200, 0, grassc)
  ground(176, 0 - 195, 200, 195, 0.02, sandc)
  ground(0 - 195, 176, 195, 200, 0.02, sandc)
  # city blocks: sidewalk ring, grass yard or plaza, and sand blocks near the beach
  for blk in blkxy
    if blk[3] == 2
      ground(blk[1] - 23, blk[2] - 23, blk[1] + 23, blk[2] + 23, 0.03, sandc)
    else
      ground(blk[1] - 23, blk[2] - 23, blk[1] + 23, blk[2] + 23, 0.03, sidec)
      if blk[3] == 3
        ground(blk[1] - 19.5, blk[2] - 19.5, blk[1] + 19.5, blk[2] + 19.5, 0.035, plazac)
      else
        ground(blk[1] - 19.5, blk[2] - 19.5, blk[1] + 19.5, blk[2] + 19.5, 0.035, grassc)
      end
    end
  end
  # roads (14 wide, two lanes each way)
  for hr in hroads
    ground(0 - 195, hr - 7, 195, hr + 7, 0.06, roadc)
  end
  for vr in vroads
    ground(vr - 7, 0 - 195, vr + 7, 195, 0.06, roadc)
  end
  # double yellow center lines
  for hr in hroads
    ground(0 - 193, hr - 0.42, 193, hr - 0.22, 0.068, linec)
    ground(0 - 193, hr + 0.22, 193, hr + 0.42, 0.068, linec)
  end
  for vr in vroads
    ground(vr - 0.42, 0 - 193, vr - 0.22, 193, 0.068, linec)
    ground(vr + 0.22, 0 - 193, vr + 0.42, 193, 0.068, linec)
  end
  # dashed white lane lines near you
  for dq in dashes
    if abs(dq[1] - px) < 75 and abs(dq[2] - pz) < 75
      ground(dq[1], dq[2], dq[3], dq[4], 0.07, lanec)
    end
  end
  # white zebra crossings near you
  for zq in zebras
    if abs((zq[1] + zq[3]) / 2 - px) < 80 and abs((zq[2] + zq[4]) / 2 - pz) < 80
      ground(zq[1], zq[2], zq[3], zq[4], 0.074, crossc)
    end
  end
  # soft building shadows near you
  for b in plan
    ddx = b[1] - px
    ddz = b[2] - pz
    if ddx * ddx + ddz * ddz < 130 * 130
      ground(b[1] - b[3] / 2 + 2.2, b[2] - b[4] / 2 + 2.2, b[1] + b[3] / 2 + 2.2, b[2] + b[4] / 2 + 2.2, 0.045, "rgba(15,23,42,0.16)")
    end
  end
  # room floors
  for g in floors
    ground(g[1], g[2], g[3], g[4], g[5], g[6])
  end

  # ------------------------- static world (near only) -------------------------
  for s in solids
    ddx = s[1] - px
    ddz = s[3] - pz
    dd = ddx * ddx + ddz * ddz
    lim = 115 * 115
    if s[5] > 14
      lim = 210 * 210
    end
    if dd < lim
      rbox(s[1], s[2], s[3], s[4], s[5], s[6], s[7], s[8])
    end
  end

  # window bands and storefront glass on buildings near you
  for wi in wins
    ddx = wi[1] - px
    ddz = wi[3] - pz
    dd = ddx * ddx + ddz * ddz
    lim = 115 * 115
    if wi[9] > 14
      lim = 210 * 210
    end
    if dd < lim
      rbox(wi[1], wi[2], wi[3], wi[4], wi[5], wi[6], wi[7], wi[8])
    end
  end

  # street lamps near you
  for post in lamps
    ddx = post[1] - px
    ddz = post[2] - pz
    if ddx * ddx + ddz * ddz < 110 * 110
      rbox(post[1], 2.7, post[2], 0.18, 5.4, 0.18, 0, "#2b3440")
      rbox(post[1], 5.52, post[2], 0.72, 0.22, 0.72, 0, "#fde68a")
      ground(post[1] - 0.55, post[2] - 0.55, post[1] + 0.55, post[2] + 0.55, 0.08, "rgba(0,0,0,0.22)")
    end
  end

  # trees: soft shadow and round green leaves near you
  for tr in trees
    ddx = tr[1] - px
    ddz = tr[2] - pz
    if ddx * ddx + ddz * ddz < 115 * 115
      ground(tr[1] - 2.4, tr[2] - 2.4, tr[1] + 2.4, tr[2] + 2.4, 0.05, "rgba(0,0,0,0.20)")
      sphere(tr[1], 5.4, tr[2], 2.5, "#2f8f4f")
      sphere(tr[1] + 1.25, 4.8, tr[2] - 0.65, 1.75, "#3aa35a")
      sphere(tr[1] - 1.05, 5.0, tr[2] + 0.9, 1.85, "#359c54")
    end
  end

  # delivery marker
  sphere(mkx, 1.6 + sin(t / 16) * 0.35, mkz, 0.7, "#ffd60a")

  # waypoint beacon
  if wayon > 0
    rbox(wayx, 3.2, wayz, 0.35, 6.4, 0.35, 0, "#c084fc")
    sphere(wayx, 6.8 + sin(t / 14) * 0.3, wayz, 0.6, "#e9d5ff")
  end

  # parked and driven cars near you
  for cc in cars
    ddx = cc[1] - px
    ddz = cc[2] - pz
    if ddx * ddx + ddz * ddz < 160 * 160
      drawcar(cc[1], cc[2], cc[3], cc[4])
    end
  end

  # moving traffic near you
  for tc in traf
    ddx = tc[1] - px
    ddz = tc[2] - pz
    if ddx * ddx + ddz * ddz < 160 * 160
      drawcar(tc[1], tc[2], tc[7], tc[6])
    end
  end

  # boats
  bi2 = 0
  for bb in boats
    bi2 = bi2 + 1
    deg = bb[3] * 180 / pi
    bob = sin(t / 28 + bi2) * 0.06
    ground(bb[1] - 1.7, bb[2] - 3.2, bb[1] + 1.7, bb[2] + 3.2, -0.85, "rgba(0,0,0,0.18)")
    rbox(bb[1], -0.55 + bob, bb[2], 2.4, 0.8, 5.2, deg, bb[4])
    rbox(bb[1], 0.05 + bob, bb[2], 2.46, 0.16, 5.26, deg, "#0f172a")
    headx = sin(bb[3]) * 0.8
    headz = cos(bb[3]) * 0.8
    rbox(bb[1] - headx, 0.12 + bob, bb[2] - headz, 1.7, 0.5, 1.9, deg, "#334155")
  end

  # people on the sidewalk near you
  for pd in peds
    ppx = pd[6]
    ppz = pd[7]
    hd = pd[8]
    ddx = ppx - px
    ddz = ppz - pz
    if ddx * ddx + ddz * ddz < 110 * 110
      ground(ppx - 0.5, ppz - 0.5, ppx + 0.5, ppz + 0.5, 0.083, "rgba(0,0,0,0.25)")
      pdeg = hd * 180 / pi
      pbob = sin(t * 0.22 + pd[3]) * 0.04
      rbox(ppx, 0.42 + pbob, ppz, 0.52, 0.84, 0.36, pdeg, "#1f2937")
      rbox(ppx, 1.22 + pbob, ppz, 0.68, 0.76, 0.4, pdeg, pd[5])
      rbox(ppx, 1.82 + pbob, ppz, 0.4, 0.4, 0.4, pdeg, "#e8b98f")
    end
  end

  # player on foot
  if vmode == 0
    ground(px - 0.55, pz - 0.55, px + 0.55, pz + 0.55, 0.081, "rgba(0,0,0,0.28)")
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
    clamprect(mcx + (0 - 195 - px) * msc, mcy + (hr - 7 - pz) * msc, 390 * msc, 14 * msc, mx0, my0, mx0 + 168, my0 + 168, roadc)
  end
  for vr in vroads
    clamprect(mcx + (vr - 7 - px) * msc, mcy + (0 - 195 - pz) * msc, 14 * msc, 390 * msc, mx0, my0, mx0 + 168, my0 + 168, roadc)
  end
  clamprect(mcx + (0 - 3 - px) * msc, mcy + (198 - pz) * msc, 6 * msc, 16 * msc, mx0, my0, mx0 + 168, my0 + 168, wood)
  clamprect(mcx + (198 - px) * msc, mcy + (0 - 3 - pz) * msc, 16 * msc, 6 * msc, mx0, my0, mx0 + 168, my0 + 168, wood)
  clamprect(mcx + (0 - 214 - px) * msc, mcy + (0 - 3 - pz) * msc, 16 * msc, 6 * msc, mx0, my0, mx0 + 168, my0 + 168, wood)
  for b in plan
    clamprect(mcx + (b[1] - b[3] / 2 - px) * msc, mcy + (b[2] - b[4] / 2 - pz) * msc, b[3] * msc, b[4] * msc, mx0, my0, mx0 + 168, my0 + 168, "#cbd5e1")
  end
  for r in rooms
    clamprect(mcx + (r[1] - r[3] / 2 - px) * msc, mcy + (r[2] - r[4] / 2 - pz) * msc, r[3] * msc, r[4] * msc, mx0, my0, mx0 + 168, my0 + 168, "#fbbf24")
  end
  # nearby cars, traffic and boats
  for cc in cars
    kx = mcx + (cc[1] - px) * msc
    kz = mcy + (cc[2] - pz) * msc
    if kx > mx0 + 3 and kx < mx0 + 165 and kz > my0 + 3 and kz < my0 + 165
      circle(kx, kz, 2.4, "#ef4444")
    end
  end
  for tc in traf
    kx = mcx + (tc[1] - px) * msc
    kz = mcy + (tc[2] - pz) * msc
    if kx > mx0 + 3 and kx < mx0 + 165 and kz > my0 + 3 and kz < my0 + 165
      circle(kx, kz, 2.2, "#fb923c")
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
      rect(bcx - 195 * bs, bcy + (hr - 7) * bs, 390 * bs, 14 * bs, roadc)
    end
    for vr in vroads
      rect(bcx + (vr - 7) * bs, bcy - 195 * bs, 14 * bs, 390 * bs, roadc)
    end
    # docks
    rect(bcx - 3 * bs, bcy + 198 * bs, 6 * bs, 16 * bs, wood)
    rect(bcx + 198 * bs, bcy - 3 * bs, 16 * bs, 6 * bs, wood)
    rect(bcx - 214 * bs, bcy - 3 * bs, 16 * bs, 6 * bs, wood)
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
    for tc in traf
      circle(bcx + tc[1] * bs, bcy + tc[2] * bs, 2.2, "#fb923c")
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
