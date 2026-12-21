# Ocean City - an open-world 3D city game made in RealScript.
# An original game, not a GTA game. Explore a big island on foot, drive cars,
# sail boats, walk into buildings, deliver parcels, and set your own waypoints.
# Click the game to lock the mouse. Ctrl+U pauses the game and frees the mouse.
# F11 or Alt+Enter toggles fullscreen. Drag the window edge or maximize it to resize.
# Keys: WASD move or drive. Shift run or brake. Space jump.
#       F enter or leave a car or boat. M map (click the map to set a waypoint).
#       C clear waypoint. Ctrl+U pause menu. LMB shoot. R reload. 1-0 / Q E / wheel pick gun.

game = enabled
mode = "3d"
title = "Ocean City"
width = 1280
height = 720
background = "#7fc4ef"
fps = 60
renderfps = 200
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

# menu state: 0 = main menu, 1 = playing, 2 = paused
menustate = 0
showctrl = 0
mnx = 0
mny = 0
mhot = 0
cliclock = 0
orbitang = 0

# guns and effects
guni = 1
gammo = 15
gcool = 0
greload = 0
wflash = 0
wflx = 0
wfly = 0
wflz = 0
hitmark = 0
shake = 0
panic9 = 0
hitcount = 0
trig = false
gunsel = 1
mw9 = 0
shots = []
parts = []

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
pwalk = 0
pi = 0
pwave = 0
wt = 0
awnc = ""
waves = []
stops = []
piers = []

# ------------------------------- world data -------------------------------
# The island is 400 by 400. Wide roads sit every 60 units, with a ring road at the edge.
hroads = [0 - 180, 0 - 120, 0 - 60, 0, 60, 120, 180]
vroads = [0 - 180, 0 - 120, 0 - 60, 0, 60, 120, 180]

# Buildings: [center x, center z, width, depth, height, color]
plan = []
# Blocks with an enterable room, a park or the beach do not get tall buildings.
roomcells = [[0 - 30, 30], [30, 30], [0 - 30, 0 - 30], [90, 0 - 30], [0 - 90, 30], [0 - 90, 0 - 30], [90, 30], [0 - 30, 90], [30, 90], [0 - 150, 30], [30, 0 - 90], [0 - 150, 0 - 30], [90, 0 - 90], [0 - 90, 90]]
parkcells = [[0 - 150, 0 - 90], [150, 0 - 90], [0 - 150, 150], [90, 0 - 150]]
beachcells = [[150, 0 - 30], [150, 30], [150, 90]]
pcolors = ["#6b7280", "#7c8594", "#8b8d98", "#a1887f", "#b08968", "#9aa0ad", "#64748b", "#8d6e63", "#8a99ad", "#b9a48f", "#77828f", "#a3918a"]
awns = ["#b45309", "#0f766e", "#b91c1c", "#1d4ed8", "#7c3aed", "#475569"]
pantset = ["#1f2937", "#334155", "#3f4a5c", "#4b5563", "#1e3a5f", "#44403c"]
skins = ["#f2c9a0", "#d9a47a", "#b97a56", "#8d5c40", "#f5d6b8", "#a86b4a"]
hairs = ["#1c1917", "#3b2a1e", "#6b4a2f", "#111827", "#8a6a4a"]
sleeves = ["#be123c", "#1d4ed8", "#15803d", "#b45309", "#6d28d9", "#0e7490", "#9d174d", "#3f6212", "#92400e", "#1e40af", "#115e59", "#9a3412"]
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
      c1 = pcolors[((bi9 * 3) % 12) + 1]
      c2 = pcolors[((bi9 * 5 + 3) % 12) + 1]
      awnc = awns[((bi9 * 5 + 1) % 6) + 1]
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
rooms = put(rooms, [0 - 90, 28, 18, 14, 5.2, "#f1d4b4", "#9a3412", "#d9c7b8"])
rooms = put(rooms, [0 - 90, 0 - 28, 16, 12, 4.8, "#94a3b8", "#1f2937", "#b8c2cc"])
rooms = put(rooms, [90, 30, 18, 14, 6.0, "#e2e8f0", "#991b1b", "#cfd8e3"])
rooms = put(rooms, [0 - 30, 90, 18, 12, 5.5, "#d6c3a5", "#334155", "#c9c2b2"])
rooms = put(rooms, [30, 90, 16, 14, 4.6, "#f3c6d3", "#831843", "#e3d5db"])
rooms = put(rooms, [0 - 150, 30, 20, 14, 5.8, "#9ca3af", "#7c2d12", "#b7bcc4"])
rooms = put(rooms, [30, 0 - 90, 18, 12, 4.8, "#fca5a5", "#7f1d1d", "#d6c7c2"])
rooms = put(rooms, [0 - 150, 0 - 28, 14, 12, 4.4, "#c4b5fd", "#3730a3", "#cbc7e3"])
rooms = put(rooms, [90, 0 - 90, 20, 14, 6.4, "#67e8f9", "#155e75", "#bfe3ea"])
rooms = put(rooms, [0 - 90, 90, 16, 12, 4.6, "#fcd34d", "#78350f", "#d9cdb8"])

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

# People on the street: [block x, block z, loop pos, step, shirt, x, z, heading,
#   state, vx, vz, vy, lift, spin, timer].  state 0 walks, state 1 is ragdoll physics.
peds = []
peds = put(peds, [0 - 30, 30, 12, 0.05, "#e11d48", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0])
peds = put(peds, [0 - 30, 30, 25, 0.05, "#f97316", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0])
peds = put(peds, [30, 30, 64, 0.045, "#2563eb", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0])
peds = put(peds, [0 - 30, 0 - 30, 118, 0.055, "#16a34a", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0])
peds = put(peds, [0 - 90, 30, 150, 0.04, "#d97706", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0])
peds = put(peds, [30, 0 - 90, 30, 0.05, "#7c3aed", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0])
peds = put(peds, [0 - 90, 0 - 90, 96, 0.042, "#0891b2", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0])
peds = put(peds, [90, 90, 70, 0.05, "#be185d", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0])
peds = put(peds, [0 - 150, 0 - 30, 15, 0.048, "#4d7c0f", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0])
peds = put(peds, [150, 90, 100, 0.044, "#b45309", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0])
peds = put(peds, [90, 0 - 30, 134, 0.052, "#1d4ed8", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0])
peds = put(peds, [0 - 90, 90, 46, 0.047, "#0f766e", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0])
peds = put(peds, [150, 0 - 30, 86, 0.043, "#c2410c", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0])
peds = put(peds, [30, 0 - 30, 20, 0.05, "#dc2626", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0])
peds = put(peds, [0 - 90, 0 - 30, 80, 0.046, "#0ea5e9", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0])
peds = put(peds, [90, 30, 40, 0.052, "#f59e0b", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0])
peds = put(peds, [30, 90, 120, 0.048, "#10b981", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0])
peds = put(peds, [0 - 150, 30, 60, 0.044, "#f472b6", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0])
peds = put(peds, [0 - 90, 90, 100, 0.05, "#6366f1", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0])

# Weapons: [name, pellets, mag, cooldown, spread, speed, auto, blast, barrel,
#   body color, tracer color, knock]
guns = []
guns = put(guns, ["Pistol 9mm", 1, 15, 12, 0.012, 3.6, 0, 0, 0.32, "#475569", "#fde68a", 0.7])
guns = put(guns, ["Desert Eagle", 1, 8, 24, 0.008, 4.0, 0, 0, 0.42, "#cbd5e1", "#fde68a", 1.1])
guns = put(guns, ["Revolver .44", 1, 6, 30, 0.008, 3.8, 0, 0, 0.46, "#78716c", "#fbbf24", 1.3])
guns = put(guns, ["SMG-9", 1, 30, 5, 0.035, 3.8, 1, 0, 0.5, "#334155", "#fef08a", 0.6])
guns = put(guns, ["TEC-9", 1, 24, 4, 0.045, 3.7, 1, 0, 0.45, "#1f2937", "#fef08a", 0.55])
guns = put(guns, ["Assault Rifle", 1, 30, 5, 0.022, 4.4, 1, 0, 0.85, "#374151", "#fde68a", 0.8])
guns = put(guns, ["AK-74", 1, 30, 5, 0.026, 4.3, 1, 0, 0.9, "#78350f", "#fcd34d", 0.85])
guns = put(guns, ["Bullpup", 1, 30, 5, 0.018, 4.5, 1, 0, 0.75, "#0f766e", "#ccfbf1", 0.75])
guns = put(guns, ["Combat Shotgun", 7, 8, 28, 0.09, 4.0, 0, 0, 0.95, "#7c2d12", "#fdba74", 1.2])
guns = put(guns, ["Pump Shotgun", 8, 6, 42, 0.11, 4.0, 0, 0, 1.05, "#451a03", "#fdba74", 1.4])
guns = put(guns, ["Sniper Rifle", 1, 5, 55, 0.002, 5.0, 0, 0, 1.35, "#14532d", "#a7f3d0", 1.6])
guns = put(guns, ["LMG", 1, 80, 3, 0.04, 4.6, 1, 0, 1.0, "#3f3f46", "#fde68a", 0.7])
guns = put(guns, ["Minigun", 1, 150, 2, 0.055, 4.8, 1, 0, 1.1, "#27272a", "#fef9c3", 0.6])
guns = put(guns, ["Rocket Launcher", 1, 1, 70, 0.008, 2.2, 0, 6.5, 1.3, "#365314", "#fb923c", 1.6])
guns = put(guns, ["Grenade Launcher", 1, 2, 48, 0.015, 2.0, 0, 5.0, 0.95, "#1e3a8a", "#fdba74", 1.3])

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
# white stop lines just before each crossing: [x1, z1, x2, z2]
stops = []
for hr in hroads
  for vr in vroads
    stops = put(stops, [vr - 12.6, hr + 0.6, vr - 12.22, hr + 6.4])
    stops = put(stops, [vr + 12.22, hr - 6.4, vr + 12.6, hr - 0.6])
    stops = put(stops, [vr + 0.6, hr - 12.6, vr + 6.4, hr - 12.22])
    stops = put(stops, [vr - 6.4, hr + 12.22, vr - 0.6, hr + 12.6])
  end
end

# moving ocean wave lines: [x, z, length, along (0 = x, 1 = z), phase, color]
waves = []
for wz9 in [0 - 150, 0 - 120, 0 - 90, 0 - 60, 0 - 30, 0, 30, 60, 90, 120, 150]
  waves = put(waves, [203.5, wz9, 18, 1, wz9 * 0.045, "rgba(255,255,255,0.38)"])
  waves = put(waves, [wz9, 203.5, 18, 0, wz9 * 0.045 + 1.4, "rgba(255,255,255,0.38)"])
  waves = put(waves, [0 - 203.5, wz9, 18, 1, wz9 * 0.045 + 2.7, "rgba(255,255,255,0.34)"])
  waves = put(waves, [wz9, 0 - 203.5, 18, 0, wz9 * 0.045 + 3.1, "rgba(255,255,255,0.34)"])
end
for wz9 in [0 - 120, 0 - 40, 40, 120]
  waves = put(waves, [214, wz9 + 20, 11, 1, wz9 * 0.05 + 0.8, "rgba(255,255,255,0.22)"])
  waves = put(waves, [wz9 + 20, 214, 11, 0, wz9 * 0.05 + 2.1, "rgba(255,255,255,0.22)"])
  waves = put(waves, [0 - 214, wz9 + 20, 11, 1, wz9 * 0.05 + 3.3, "rgba(255,255,255,0.22)"])
  waves = put(waves, [wz9 + 20, 0 - 214, 11, 0, wz9 * 0.05 + 4.2, "rgba(255,255,255,0.22)"])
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
  # light cornice band under the roof of taller buildings
  if b[5] > 12
    solids = put(solids, [b[1], b[5] - 0.42, b[2], b[3] + 0.34, 0.5, b[4] + 0.34, 0, "#d6dde8"])
  end
  # rooftop details on towers
  if b[5] > 14
    solids = put(solids, [b[1] - b[3] * 0.22, b[5] + 0.95, b[2] - b[4] * 0.2, 2.6, 1.1, 2.4, 0, "#6b7280"])
    solids = put(solids, [b[1] + b[3] * 0.2, b[5] + 0.8, b[2] + b[4] * 0.22, 2.2, 0.8, 2.0, 0, "#9ca3af"])
    solids = put(solids, [b[1] + b[3] * 0.1, b[5] + 3.1, b[2] - b[4] * 0.25, 0.16, 5.2, 0.16, 0, "#374151"])
  end
  # ground floor glass storefront with a colored awning strip above it
  wins = put(wins, [b[1], 1.7, b[2], b[3] + 0.16, 2.5, b[4] + 0.16, 0, "#274766", b[5]])
  solids = put(solids, [b[1], 3.24, b[2], b[3] + 0.5, 0.34, b[4] + 0.5, 0, awnc])
  # wide ribbon windows every second floor
  wy = 5.0
  fl = 0
  repeat while wy < b[5] - 1.4
    if fl % 2 == 0
      wins = put(wins, [b[1], wy, b[2], b[3] + 0.14, 1.5, b[4] + 0.14, 0, "#4a6a8e", b[5]])
    else
      wins = put(wins, [b[1], wy, b[2], b[3] + 0.14, 1.5, b[4] + 0.14, 0, "#34506c", b[5]])
    end
    wy = wy + 5.6
    fl = fl + 1
  end
  # vertical wall piers cut the ribbon windows into panels on near buildings
  if b[5] > 7.5
    ph9 = b[5] - 4.0
    py9 = 4.0 + ph9 / 2
    piers = put(piers, [b[1], py9, b[2], 0.8, ph9, b[4] + 0.22, 0, b[6], b[5]])
    piers = put(piers, [b[1] - b[3] * 0.27, py9, b[2], 0.8, ph9, b[4] + 0.22, 0, b[6], b[5]])
    piers = put(piers, [b[1] + b[3] * 0.27, py9, b[2], 0.8, ph9, b[4] + 0.22, 0, b[6], b[5]])
    piers = put(piers, [b[1], py9, b[2], b[3] + 0.22, ph9, 0.8, 0, b[6], b[5]])
    piers = put(piers, [b[1], py9, b[2] - b[4] * 0.27, b[3] + 0.22, ph9, 0.8, 0, b[6], b[5]])
    piers = put(piers, [b[1], py9, b[2] + b[4] * 0.27, b[3] + 0.22, ph9, 0.8, 0, b[6], b[5]])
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
  # warm ceiling light and a door mat just inside the gold door
  solids = put(solids, [rx, rh - 0.16, rz, rw * 0.42, 0.14, rd * 0.24, 0, "#fde68a"])
  floors = put(floors, [rx - 1.5, rz + hd - 2.0, rx + 1.5, rz + hd - 0.5, 0.108, "#b45309"])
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

# A detailed car up close, and a simple shape far away. Has soft shadows, glass, wheels,
# lights, bumpers and mirrors.
command drawcar(cx, cz, ang, col)
  dg = ang * 180 / pi
  c1x = cos(ang)
  s1x = sin(ang)
  if dist2(cx, cz, px, pz) > 4900
    ground(cx - 1.45, cz - 2.4, cx + 1.45, cz + 2.4, 0.082, shadowc)
    rbox(cx, 0.72, cz, 2.16, 0.78, 4.42, dg, col)
    rbox(cx - s1x * 0.22, 1.38, cz - c1x * 0.22, 1.78, 0.66, 2.05, dg, "#1b2a3c")
    rbox(cx - s1x * 0.22, 1.74, cz - c1x * 0.22, 1.56, 0.14, 1.7, dg, col)
    return true
  end
  # soft two-layer shadow
  ground(cx - 1.58, cz - 2.5, cx + 1.58, cz + 2.5, 0.082, "rgba(0,0,0,0.10)")
  ground(cx - 1.14, cz - 2.06, cx + 1.14, cz + 2.06, 0.084, "rgba(0,0,0,0.20)")
  # chassis, painted body, glass cabin, roof
  rbox(cx, 0.42, cz, 2.22, 0.26, 4.46, dg, "#111827")
  rbox(cx, 0.74, cz, 2.16, 0.58, 4.42, dg, col)
  rbox(cx - s1x * 0.22, 1.36, cz - c1x * 0.22, 1.8, 0.62, 2.05, dg, "#1f2e40")
  rbox(cx - s1x * 0.22, 1.72, cz - c1x * 0.22, 1.6, 0.14, 1.7, dg, col)
  # windshield and rear glass
  rbox(cx + s1x * 0.82, 1.4, cz + c1x * 0.82, 1.58, 0.42, 0.08, dg, "#5d81a8")
  rbox(cx - s1x * 1.26, 1.4, cz - c1x * 1.26, 1.52, 0.38, 0.08, dg, "#3d5876")
  # four wheels
  wfx = s1x * 1.42
  wfz = c1x * 1.42
  wsx = c1x * 1.07
  wsz = 0 - s1x * 1.07
  rbox(cx + wfx + wsx, 0.34, cz + wfz + wsz, 0.32, 0.64, 0.78, dg, "#0f172a")
  rbox(cx + wfx - wsx, 0.34, cz + wfz - wsz, 0.32, 0.64, 0.78, dg, "#0f172a")
  rbox(cx - wfx + wsx, 0.34, cz - wfz + wsz, 0.32, 0.64, 0.78, dg, "#0f172a")
  rbox(cx - wfx - wsx, 0.34, cz - wfz - wsz, 0.32, 0.64, 0.78, dg, "#0f172a")
  # headlights and taillights
  hx1 = s1x * 2.23
  hz1 = c1x * 2.23
  hsx = c1x * 0.68
  hsz = 0 - s1x * 0.68
  rbox(cx + hx1 + hsx, 0.86, cz + hz1 + hsz, 0.46, 0.16, 0.12, dg, "#fff7cc")
  rbox(cx + hx1 - hsx, 0.86, cz + hz1 - hsz, 0.46, 0.16, 0.12, dg, "#fff7cc")
  rbox(cx - hx1 + hsx, 0.88, cz - hz1 - hsz, 0.46, 0.14, 0.12, dg, "#ef4444")
  rbox(cx - hx1 - hsx, 0.88, cz - hz1 + hsz, 0.46, 0.14, 0.12, dg, "#ef4444")
  # bumpers and mirrors
  rbox(cx + s1x * 2.22, 0.48, cz + c1x * 2.22, 2.02, 0.22, 0.14, dg, "#1f2937")
  rbox(cx - s1x * 2.22, 0.48, cz - c1x * 2.22, 2.02, 0.22, 0.14, dg, "#1f2937")
  mx1 = c1x * 1.14 + s1x * 0.72
  mz1 = 0 - s1x * 1.14 + c1x * 0.72
  rbox(cx + mx1, 1.3, cz + mz1, 0.22, 0.12, 0.26, dg, col)
  rbox(cx - mx1, 1.3, cz - mz1, 0.22, 0.12, 0.26, dg, col)
end

# Put a walking person into ragdoll physics: [ped, kick x, kick z, lift, spin]
command launchped(pe, kvx, kvz, kvup, kspin)
  return [pe[1], pe[2], pe[3], pe[4], pe[5], pe[6], pe[7], pe[8], 1, kvx, kvz, kvup, 0.03, kspin, 420]
end

# A walking person with moving arms and legs. A simple shape is used far away.
# When glen is above 0 the person holds a gun and aims it forward.
command drawperson(cx, cz, yo, ang, ph, amp, shirt, sleeve, pants, skin, hair, glen, gcol)
  dg = ang * 180 / pi
  p1x = sin(ang)
  p1z = cos(ang)
  sw = sin(ph) * amp
  ground(cx - 0.52, cz - 0.52, cx + 0.52, cz + 0.52, 0.083, "rgba(0,0,0,0.25)")
  if dist2(cx, cz, px, pz) > 3600
    rbox(cx, yo + 0.44, cz, 0.44, 0.86, 0.34, dg, pants)
    rbox(cx, yo + 1.2, cz, 0.64, 0.72, 0.38, dg, shirt)
    rbox(cx, yo + 1.82, cz, 0.4, 0.4, 0.4, dg, skin)
    rbox(cx, yo + 2.04, cz, 0.44, 0.13, 0.44, dg, hair)
    return true
  end
  # legs and shoes swing forward and back
  fx = p1x * 0.18 * sw
  fz = p1z * 0.18 * sw
  sx = p1z * 0.16
  sz = 0 - p1x * 0.16
  rbox(cx + fx + sx, yo + 0.46, cz + fz + sz, 0.23, 0.8, 0.26, dg, pants)
  rbox(cx - fx - sx, yo + 0.46, cz - fz - sz, 0.23, 0.8, 0.26, dg, pants)
  rbox(cx + fx * 0.85 + sx, yo + 0.09, cz + fz * 0.85 + sz, 0.25, 0.16, 0.4, dg, "#111827")
  rbox(cx - fx * 0.85 - sx, yo + 0.09, cz - fz * 0.85 - sz, 0.25, 0.16, 0.4, dg, "#111827")
  # torso, arms, head and hair
  rbox(cx, yo + 1.18, cz, 0.62, 0.7, 0.36, dg, shirt)
  if glen > 0
    # both arms reach forward to hold the gun
    rbox(cx + p1z * 0.3 + p1x * 0.36, yo + 1.28, cz - p1x * 0.3 + p1z * 0.36, 0.18, 0.2, 0.62, dg, sleeve)
    rbox(cx - p1z * 0.3 + p1x * 0.36, yo + 1.28, cz + p1x * 0.3 + p1z * 0.36, 0.18, 0.2, 0.62, dg, sleeve)
  else
    ax = p1x * 0.14 * sw
    az = p1z * 0.14 * sw
    asx = p1z * 0.44
    asz = 0 - p1x * 0.44
    rbox(cx - ax + asx, yo + 1.14, cz - az + asz, 0.18, 0.62, 0.24, dg, sleeve)
    rbox(cx + ax - asx, yo + 1.14, cz + az - asz, 0.18, 0.62, 0.24, dg, sleeve)
  end
  rbox(cx, yo + 1.76, cz, 0.38, 0.4, 0.38, dg, skin)
  rbox(cx, yo + 1.97, cz, 0.42, 0.14, 0.42, dg, hair)
  if glen > 0
    # gun in the right hand: receiver, barrel, magazine and grip
    gx = cx + p1z * 0.38
    gz = cz - p1x * 0.38
    rbox(gx + p1x * 0.62, yo + 1.36, gz + p1z * 0.62, 0.2, 0.24, 0.56, dg, gcol)
    rbox(gx + p1x * (0.86 + glen / 2), yo + 1.39, gz + p1z * (0.86 + glen / 2), 0.1, 0.1, glen, dg, "#111827")
    rbox(gx + p1x * 0.5, yo + 1.15, gz + p1z * 0.5, 0.14, 0.28, 0.18, dg, "#0f172a")
    rbox(gx + p1x * 0.38, yo + 1.2, gz + p1z * 0.38, 0.13, 0.24, 0.15, dg, "#111827")
  end
end

# A person lying on the ground after a hit, sliding with physics.
command drawdowned(cx, cz, lift, ang, shirt, sleeve, pants, skin, hair)
  dg = ang * 180 / pi
  p1x = sin(ang)
  p1z = cos(ang)
  ground(cx - 0.7, cz - 0.7, cx + 0.7, cz + 0.7, 0.083, "rgba(0,0,0,0.18)")
  # torso and head flat on the ground
  rbox(cx, lift + 0.26, cz, 0.68, 0.36, 0.74, dg, shirt)
  rbox(cx + p1x * 0.6, lift + 0.24, cz + p1z * 0.6, 0.4, 0.34, 0.4, dg, skin)
  rbox(cx + p1x * 0.64, lift + 0.42, cz + p1z * 0.64, 0.42, 0.12, 0.32, dg, hair)
  # arms spread out to both sides
  rbox(cx + p1z * 0.66 + p1x * 0.14, lift + 0.17, cz - p1x * 0.66 + p1z * 0.14, 0.62, 0.2, 0.22, dg, sleeve)
  rbox(cx - p1z * 0.66 + p1x * 0.14, lift + 0.17, cz + p1x * 0.66 + p1z * 0.14, 0.62, 0.2, 0.22, dg, sleeve)
  # legs and shoes stretched out behind
  rbox(cx + p1z * 0.18 - p1x * 0.66, lift + 0.17, cz - p1x * 0.18 - p1z * 0.66, 0.24, 0.28, 0.8, dg, pants)
  rbox(cx - p1z * 0.18 - p1x * 0.66, lift + 0.17, cz + p1x * 0.18 - p1z * 0.66, 0.24, 0.28, 0.8, dg, pants)
  rbox(cx + p1z * 0.18 - p1x * 1.12, lift + 0.13, cz - p1x * 0.18 - p1z * 1.12, 0.26, 0.2, 0.38, dg, "#111827")
  rbox(cx - p1z * 0.18 - p1x * 1.12, lift + 0.13, cz + p1x * 0.18 - p1z * 1.12, 0.26, 0.2, 0.38, dg, "#111827")
end

# A menu button that glows gold when the mouse is over it.
command button(x, y, w, h, txt, hot)
  tw = length(txt) * 14
  tx9 = x + (w - tw) / 2
  if hot > 0
    roundrect(x, y, w, h, 14, "rgba(254,240,138,0.5)")
    roundrect(x + 2, y + 2, w - 4, h - 4, 12, "#fbbf24")
    label(tx9, y + h / 2 + 9, txt, 24, "#111827")
  else
    panel(x, y, w, h, 14)
    label(tx9, y + h / 2 + 9, txt, 24, "#f8fafc")
  end
end

# A glassy HUD panel with a thin light border.
command panel(x, y, w, h, r)
  roundrect(x, y, w, h, r, "rgba(148,163,184,0.38)")
  roundrect(x + 1.5, y + 1.5, w - 3, h - 3, r - 1, "rgba(9,16,30,0.84)")
end

# ------------------------------- every frame -------------------------------
every frame
  sw = screenwidth()
  sh = screenheight()
  bcx = sw / 2
  bcy = sh / 2
  bs = 240 / 225
  mnx = mousex()
  mny = mousey()
  cliclock = 0
  if menustate != 2
    t = t + 1
  end

  # Ctrl+U pauses or resumes the game and frees or locks the mouse
  if menustate == 1 and key("control") and keypressed("u")
    menustate = 2
    mapon = 0
    unlockmouse()
    msgframes = 0
  else if menustate == 2 and key("control") and keypressed("u")
    menustate = 1
    lockmouse()
  end

  if menustate == 1
    if gcool > 0
      gcool = gcool - 1
    end
    if greload > 0
      greload = greload - 1
    end
    if wflash > 0
      wflash = wflash - 1
    end
    if hitmark > 0
      hitmark = hitmark - 1
    end
    if shake > 0
      shake = shake - 1
    end
    if panic9 > 0
      panic9 = panic9 - 1
    end
  end

  if menustate == 1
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
        unlockmouse()
      else
        mapon = 0
        lockmouse()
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
  else if menustate == 2
    # ------------------------- pause menu buttons -------------------------
    if mnx > bcx - 170 and mnx < bcx + 170 and mny > bcy - 104 and mny < bcy - 44
      lockmouse()
      if clicked()
        menustate = 1
        cliclock = 1
      end
    else
      unlockmouse()
      if clicked()
        if mnx > bcx - 170 and mnx < bcx + 170 and mny > bcy - 32 and mny < bcy + 28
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
          mapon = 0
          hitmark = 0
          shake = 0
          panic9 = 0
          hitcount = 0
          shots = []
          parts = []
          np = []
          for pd in peds
            np = put(np, [pd[1], pd[2], pd[3], pd[4], pd[5], pd[6], pd[7], pd[8], 0, 0, 0, 0, 0, 0, 0])
          end
          peds = np
          menustate = 1
          cliclock = 1
          msg = "Back at the start"
          msgframes = 90
          lockmouse()
        else if mnx > bcx - 170 and mnx < bcx + 170 and mny > bcy + 40 and mny < bcy + 100
          menustate = 0
          showctrl = 0
          mapon = 0
          wayon = 0
          unlockmouse()
          cliclock = 1
        end
      end
    end
  else
    # ------------------------- main menu buttons -------------------------
    if mnx > bcx - 170 and mnx < bcx + 170 and mny > bcy - 4 and mny < bcy + 58
      lockmouse()
      if clicked()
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
        mapon = 0
        wayon = 0
        cash = 0
        score = 0
        spoti = 1
        gammo = guns[guni][3]
        gcool = 0
        greload = 0
        wflash = 0
        hitmark = 0
        shake = 0
        panic9 = 0
        hitcount = 0
        shots = []
        parts = []
        np = []
        for pd in peds
          np = put(np, [pd[1], pd[2], pd[3], pd[4], pd[5], pd[6], pd[7], pd[8], 0, 0, 0, 0, 0, 0, 0])
        end
        peds = np
        menustate = 1
        showctrl = 0
        cliclock = 1
        msg = "Welcome to Ocean City"
        msgframes = 140
        lockmouse()
      end
    else
      unlockmouse()
      if clicked()
        if mnx > bcx - 170 and mnx < bcx + 170 and mny > bcy + 70 and mny < bcy + 120
          if showctrl == 1
            showctrl = 0
          else
            showctrl = 1
          end
        end
      end
    end
  end

  if menustate == 1 and mapon == 0 and vmode == 0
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
    pwalk = 0
    if fw != 0 or st != 0
      pwalk = 1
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
        bob = abs(sin(t * 0.3)) * 0.05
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

  else if menustate == 1 and mapon == 0 and vmode == 1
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
    # run people over: box test in car space, then launch them with physics
    if abs(speed) > 0.08
      np = []
      for pd in peds
        if pd[9] == 0
          ddx = pd[6] - px
          ddz = pd[7] - pz
          if ddx * ddx + ddz * ddz < 16
            carf9 = ddx * sin(pang) + ddz * cos(pang)
            cars9 = ddx * cos(pang) - ddz * sin(pang)
            if abs(carf9) < 2.95 and abs(cars9) < 1.85
              kvx9 = sin(pang) * speed * 1.35 + cos(pang) * cars9 * 0.35
              kvz9 = cos(pang) * speed * 1.35 - sin(pang) * cars9 * 0.35
              kvy9 = 0.24 + abs(speed) * 0.34
              ksp9 = 0.09 + abs(speed) * 0.22
              if cars9 < 0
                ksp9 = 0 - ksp9
              end
              np = put(np, launchped(pd, kvx9, kvz9, kvy9, ksp9))
              speed = speed * 0.82
              hitcount = hitcount + 1
              shake = 10
              hitmark = 12
              panic9 = 240
              msg = "You ran someone over!"
              msgframes = 70
            else
              np = put(np, pd)
            end
          else
            np = put(np, pd)
          end
        else
          np = put(np, pd)
        end
      end
      peds = np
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

  else if menustate == 1 and mapon == 0 and vmode == 2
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

  # ------------------------- weapons -------------------------
  if menustate == 1 and mapon == 0
    gunsel = guni
    if keypressed("1")
      gunsel = 1
    end
    if keypressed("2")
      gunsel = 2
    end
    if keypressed("3")
      gunsel = 3
    end
    if keypressed("4")
      gunsel = 4
    end
    if keypressed("5")
      gunsel = 5
    end
    if keypressed("6")
      gunsel = 6
    end
    if keypressed("7")
      gunsel = 7
    end
    if keypressed("8")
      gunsel = 8
    end
    if keypressed("9")
      gunsel = 9
    end
    if keypressed("0")
      gunsel = 10
    end
    if keypressed("q")
      gunsel = gunsel - 1
      if gunsel < 1
        gunsel = length(guns)
      end
    end
    if keypressed("e")
      gunsel = gunsel + 1
      if gunsel > length(guns)
        gunsel = 1
      end
    end
    mw9 = wheel()
    if mw9 > 0
      gunsel = gunsel + 1
      if gunsel > length(guns)
        gunsel = 1
      end
    end
    if mw9 < 0
      gunsel = gunsel - 1
      if gunsel < 1
        gunsel = length(guns)
      end
    end
    if gunsel < 1
      gunsel = 1
    end
    if gunsel > length(guns)
      gunsel = length(guns)
    end
    if gunsel != guni
      guni = gunsel
      gammo = guns[guni][3]
      greload = 0
      gcool = 6
    end
    if keypressed("r") and greload <= 0
      gammo = guns[guni][3]
      greload = 16
      gcool = 16
    end
    if vmode == 0
      trig = false
      if clicked() and cliclock == 0
        trig = true
      end
      if guns[guni][7] == 1 and mousedown() and cliclock == 0
        trig = true
      end
      if trig and gcool <= 0 and greload <= 0
        if gammo <= 0
          gammo = guns[guni][3]
          greload = 24
          gcool = 24
          msg = "Reloading"
          msgframes = 40
        else
          box9 = px + sin(cyaw) * 0.95 + cos(cyaw) * 0.38
          boz9 = pz + cos(cyaw) * 0.95 - sin(cyaw) * 0.38
          boy9 = py + 1.38
          peli = 0
          repeat while peli < guns[guni][2]
            syaw9 = cyaw + (random(0 - 100, 100) / 100) * guns[guni][5]
            spit9 = cpitch + (random(0 - 100, 100) / 100) * guns[guni][5]
            cpp9 = cos(spit9)
            dirx9 = sin(syaw9) * cpp9
            diry9 = 0 - sin(spit9)
            dirz9 = cos(syaw9) * cpp9
            spd9 = guns[guni][6]
            shots = put(shots, [box9 + dirx9 * 0.3, boy9 + diry9 * 0.3, boz9 + dirz9 * 0.3, dirx9 * spd9, diry9 * spd9, dirz9 * spd9, 48, guns[guni][8], guns[guni][12], guns[guni][11], 0.09])
            peli = peli + 1
          end
          gammo = gammo - 1
          gcool = guns[guni][4]
          wflash = 3
          gld9 = guns[guni][9]
          muzx9 = px + sin(cyaw) * (0.95 + gld9) + cos(cyaw) * 0.38
          muzz9 = pz + cos(cyaw) * (0.95 + gld9) - sin(cyaw) * 0.38
          muzy9 = py + 1.38
          wflx = muzx9
          wfly = muzy9
          wflz = muzz9
          panic9 = 200
          shake = shake + guns[guni][12] * 2
          if guns[guni][8] > 5
            shake = 12
          end
          cpitch = cpitch - guns[guni][12] * 0.004
          if cpitch < 0.03
            cpitch = 0.03
          end
        end
      end
    end
  end

  # keep the driven car or boat in its list
  if menustate == 1 and vmode == 1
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
  if menustate == 1 and vmode == 2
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

  if menustate == 1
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

  # people walking around the city blocks, or sliding as ragdolls after a hit
  np = []
  for pd in peds
    if pd[9] == 0
      ppos9 = pd[3] + pd[4]
      if panic9 > 0
        ppos9 = pd[3] + pd[4] * 2.4
      end
      if ppos9 >= 164.8
        ppos9 = ppos9 - 164.8
      end
      if ppos9 < 0
        ppos9 = ppos9 + 164.8
      end
      bx0 = pd[1]
      bz0 = pd[2]
      if ppos9 < 41.2
        ppx = bx0 - 20.6 + ppos9
        ppz = bz0 - 20.6
        hd = pi / 2
      else if ppos9 < 82.4
        ppx = bx0 + 20.6
        ppz = bz0 - 20.6 + (ppos9 - 41.2)
        hd = 0
      else if ppos9 < 123.6
        ppx = bx0 + 20.6 - (ppos9 - 82.4)
        ppz = bz0 + 20.6
        hd = 0 - pi / 2
      else
        ppx = bx0 - 20.6
        ppz = bz0 + 20.6 - (ppos9 - 123.6)
        hd = pi
      end
      np = put(np, [bx0, bz0, ppos9, pd[4], pd[5], ppx, ppz, hd, 0, 0, 0, 0, 0, 0, 0])
    else
      # ragdoll physics: slide, fly, bounce, spin and then stand back up
      pvx9 = pd[10]
      pvz9 = pd[11]
      pvy9 = pd[12]
      pup9 = pd[13]
      psp9 = pd[14]
      ptm9 = pd[15]
      ppx = pd[6] + pvx9
      ppz = pd[7] + pvz9
      phd9 = pd[8] + psp9
      pup9 = pup9 + pvy9
      pvy9 = pvy9 - 0.05
      if ppx > 197
        ppx = 197
        pvx9 = 0 - pvx9 * 0.3
      end
      if ppx < 0 - 197
        ppx = 0 - 197
        pvx9 = 0 - pvx9 * 0.3
      end
      if ppz > 197
        ppz = 197
        pvz9 = 0 - pvz9 * 0.3
      end
      if ppz < 0 - 197
        ppz = 0 - 197
        pvz9 = 0 - pvz9 * 0.3
      end
      if pup9 <= 0
        pup9 = 0
        if pvy9 < -0.13
          pvy9 = 0 - pvy9 * 0.36
        else
          pvy9 = 0
        end
        pvx9 = pvx9 * 0.82
        pvz9 = pvz9 * 0.82
        psp9 = psp9 * 0.55
        if abs(pvx9) < 0.006
          pvx9 = 0
        end
        if abs(pvz9) < 0.006
          pvz9 = 0
        end
        if abs(psp9) < 0.004
          psp9 = 0
        end
      end
      ptm9 = ptm9 - 1
      if ptm9 <= 0 and pup9 <= 0.01
        np = put(np, [pd[1], pd[2], pd[3], pd[4], pd[5], ppx, ppz, phd9, 0, 0, 0, 0, 0, 0, 0])
      else
        if ptm9 < 0
          ptm9 = 0
        end
        np = put(np, [pd[1], pd[2], pd[3], pd[4], pd[5], ppx, ppz, phd9, 1, pvx9, pvz9, pvy9, pup9, psp9, ptm9])
      end
    end
  end
  peds = np

  # particles: sparks, smoke and debris
  npart = []
  for pt in parts
    ptx = pt[1] + pt[4]
    pty9 = pt[2] + pt[5]
    ptz9 = pt[3] + pt[6]
    ptvx9 = pt[4]
    ptvy9 = pt[5] - 0.028
    ptvz9 = pt[6]
    if pty9 < 0.05
      pty9 = 0.05
      ptvy9 = 0 - ptvy9 * 0.25
      ptvx9 = ptvx9 * 0.7
      ptvz9 = ptvz9 * 0.7
    end
    ptl9 = pt[7] - 1
    if ptl9 > 0
      npart = put(npart, [ptx, pty9, ptz9, ptvx9, ptvy9, ptvz9, ptl9, pt[8], pt[9], pt[10]])
    end
  end
  parts = npart

  # bullets: move in small steps, hit people, walls and the ground
  ns = []
  for sht in shots
    bsx9 = sht[1]
    bsy9 = sht[2]
    bsz9 = sht[3]
    blife9 = sht[7]
    balive9 = 1
    bsub9 = 0
    repeat while bsub9 < 8 and balive9 == 1
      bsx9 = bsx9 + sht[4] / 8
      bsy9 = bsy9 + sht[5] / 8
      bsz9 = bsz9 + sht[6] / 8
      blife9 = blife9 - 0.125
      bkind9 = 0
      if abs(bsx9) > 260 or abs(bsz9) > 260 or bsy9 < 0.05 or blocked3(bsx9, bsy9, bsz9)
        bkind9 = 1
      end
      if bkind9 == 0
        pdi9 = 0
        phit9 = 0
        for pd in peds
          pdi9 = pdi9 + 1
          if phit9 == 0 and pd[9] == 0
            ddx = pd[6] - bsx9
            ddz = pd[7] - bsz9
            if ddx * ddx + ddz * ddz < 0.85 and bsy9 > 0.05 and bsy9 < 2.2
              phit9 = pdi9
            end
          end
        end
        if phit9 > 0
          bkind9 = 2
        end
      end
      bboom9 = 0
      if bkind9 == 1
        if bsy9 < 0.08
          bsy9 = 0.08
        end
        balive9 = 0
        if sht[8] > 0
          bboom9 = 1
        else
          parts = put(parts, [bsx9, bsy9, bsz9, random(0 - 15, 15) / 100, random(4, 16) / 100, random(0 - 15, 15) / 100, 9, 9, "#fde68a", 0.12])
          parts = put(parts, [bsx9, bsy9, bsz9, random(0 - 12, 12) / 100, random(2, 10) / 100, random(0 - 12, 12) / 100, 8, 8, "#cbd5e1", 0.1])
        end
      else if bkind9 == 2
        balive9 = 0
        if sht[8] > 0
          bboom9 = 1
        else
          np = []
          pdi9 = 0
          for pd in peds
            pdi9 = pdi9 + 1
            if pdi9 == phit9
              kvx9 = sht[4] * 0.2 + random(0 - 12, 12) / 100
              kvz9 = sht[6] * 0.2 + random(0 - 12, 12) / 100
              kvy9 = 0.2 + sht[9] * 0.12
              ksp9 = (0.04 + random(0, 10) / 100) * sht[9]
              if random(0, 1) == 0
                ksp9 = 0 - ksp9
              end
              np = put(np, launchped(pd, kvx9, kvz9, kvy9, ksp9))
            else
              np = put(np, pd)
            end
          end
          peds = np
          hitmark = 14
          hitcount = hitcount + 1
          panic9 = 180
          parts = put(parts, [bsx9, bsy9, bsz9, random(0 - 10, 10) / 100, 0.14, random(0 - 10, 10) / 100, 9, 9, "#fecaca", 0.14])
          parts = put(parts, [bsx9, bsy9, bsz9, random(0 - 10, 10) / 100, 0.1, random(0 - 10, 10) / 100, 8, 8, sht[10], 0.1])
        end
      end
      if balive9 == 1 and blife9 <= 0
        balive9 = 0
        if sht[8] > 0
          bboom9 = 1
        end
      end
      if bboom9 == 1
        # explosion knocks over every person near the blast
        brad9 = sht[8]
        np = []
        for pd in peds
          edx9 = pd[6] - bsx9
          edz9 = pd[7] - bsz9
          edist9 = sqrt(edx9 * edx9 + edz9 * edz9)
          if edist9 < brad9
            nd9 = edist9
            if nd9 < 0.7
              nd9 = 0.7
            end
            enx9 = 1 - edist9 / brad9 * 0.55
            kvx9 = edx9 / nd9 * (0.7 + sht[9] * 0.55) * enx9
            kvz9 = edz9 / nd9 * (0.7 + sht[9] * 0.55) * enx9
            kvy9 = 0.22 + (1 - edist9 / brad9) * 0.38
            ksp9 = (0.05 + random(0, 16) / 100) * sht[9]
            if random(0, 1) == 0
              ksp9 = 0 - ksp9
            end
            np = put(np, launchped(pd, kvx9, kvz9, kvy9, ksp9))
            hitcount = hitcount + 1
          else
            np = put(np, pd)
          end
        end
        peds = np
        hitmark = 14
        panic9 = 240
        shake = 18
        epi9 = 0
        repeat while epi9 < 18
          eang9 = random(0, 628) / 100
          eel9 = random(0, 100) / 100
          espd9 = 0.16 + random(0, 100) / 170
          epcol9 = "#fb923c"
          if epi9 % 3 == 0
            epcol9 = "#fde047"
          end
          if epi9 % 4 == 0
            epcol9 = "#94a3b8"
          end
          parts = put(parts, [bsx9, bsy9 + 0.15, bsz9, cos(eang9) * espd9 * (1 - eel9 * 0.45), 0.12 + eel9 * 0.34, sin(eang9) * espd9 * (1 - eel9 * 0.45), 20 + random(0, 14), 34, epcol9, 0.2 + random(0, 20) / 55])
          epi9 = epi9 + 1
        end
      end
      bsub9 = bsub9 + 1
    end
    if balive9 == 1
      ns = put(ns, [bsx9, bsy9, bsz9, sht[4], sht[5], sht[6], blife9, sht[8], sht[9], sht[10], sht[11]])
    end
  end
  shots = ns
  end

  if menustate == 1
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
  end

  # ------------------------- camera -------------------------
  if menustate == 0
    # slow orbit over downtown for the main menu
    orbitang = t * 0.0018
    camx = 0 - 14 + cos(orbitang) * 44
    camz = 12 + sin(orbitang) * 44
    camera(camx, 24, camz, 0 - 14, 11, 12)
    cp = 0
    sp = 0
    fx = 0
    fy = 0
    fz = 0
  else
    if vmode == 0
      dist = 7.5
      ty = py + 1.9 + bob * 0.45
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
    if shake > 0
      camy = camy + sin(t * 1.7) * shake * 0.014
      camx = camx + cos(t * 2.3) * shake * 0.011
    end
    camera(camx, camy, camz, tx, ty, tz)
  end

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
  # thin foam line along the shore and moving wave lines on the open water
  ground(200 + sin(t / 24) * 0.35, 0 - 197, 203.4 + sin(t / 24) * 0.35, 197, 0.04, "rgba(255,255,255,0.42)")
  ground(0 - 197, 200 + sin(t / 24 + 1.2) * 0.35, 197, 203.4 + sin(t / 24 + 1.2) * 0.35, 0.04, "rgba(255,255,255,0.42)")
  ground(0 - 203.4 + sin(t / 24 + 2.0) * 0.35, 0 - 197, 0 - 200 + sin(t / 24 + 2.0) * 0.35, 197, 0.04, "rgba(255,255,255,0.32)")
  ground(0 - 197, 0 - 203.4 + sin(t / 24 + 2.6) * 0.35, 197, 0 - 200 + sin(t / 24 + 2.6) * 0.35, 0.04, "rgba(255,255,255,0.32)")
  ground(204.6 + sin(t / 20 + 1.0) * 0.5, 0 - 197, 205.9 + sin(t / 20 + 1.0) * 0.5, 197, 0.042, "rgba(255,255,255,0.24)")
  ground(0 - 197, 204.6 + sin(t / 20 + 2.2) * 0.5, 197, 205.9 + sin(t / 20 + 2.2) * 0.5, 0.042, "rgba(255,255,255,0.24)")
  ground(0 - 205.9 + sin(t / 20 + 3.0) * 0.5, 0 - 197, 0 - 204.6 + sin(t / 20 + 3.0) * 0.5, 197, 0.042, "rgba(255,255,255,0.20)")
  ground(0 - 197, 0 - 205.9 + sin(t / 20 + 3.6) * 0.5, 197, 0 - 204.6 + sin(t / 20 + 3.6) * 0.5, 0.042, "rgba(255,255,255,0.20)")
  for wv in waves
    wx = wv[1] - px
    wz = wv[2] - pz
    if wx * wx + wz * wz < 150 * 150
      pwave = sin(t / 26 + wv[5]) * 1.3
      if wv[3] > 12
        wt = 0.5
      else
        wt = 0.35
      end
      if wv[4] == 1
        ground(wv[1] + pwave - wt, wv[2] - wv[3] / 2, wv[1] + pwave + wt, wv[2] + wv[3] / 2, -0.84, wv[6])
      else
        ground(wv[1] - wv[3] / 2, wv[2] + pwave - wt, wv[1] + wv[3] / 2, wv[2] + pwave + wt, -0.84, wv[6])
      end
    end
  end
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
    if abs(dq[1] - px) < 55 and abs(dq[2] - pz) < 55
      ground(dq[1], dq[2], dq[3], dq[4], 0.07, lanec)
    end
  end
  # white zebra crossings and stop lines near you
  for zq in zebras
    if abs((zq[1] + zq[3]) / 2 - px) < 58 and abs((zq[2] + zq[4]) / 2 - pz) < 58
      ground(zq[1], zq[2], zq[3], zq[4], 0.074, crossc)
    end
  end
  for sq in stops
    if abs((sq[1] + sq[3]) / 2 - px) < 55 and abs((sq[2] + sq[4]) / 2 - pz) < 55
      ground(sq[1], sq[2], sq[3], sq[4], 0.072, crossc)
    end
  end
  # soft two-layer building shadows near you
  for b in plan
    ddx = b[1] - px
    ddz = b[2] - pz
    if ddx * ddx + ddz * ddz < 120 * 120
      ground(b[1] - b[3] / 2 + 4.2, b[2] - b[4] / 2 + 4.2, b[1] + b[3] / 2 + 4.2, b[2] + b[4] / 2 + 4.2, 0.042, "rgba(15,23,42,0.09)")
      ground(b[1] - b[3] / 2 + 2.2, b[2] - b[4] / 2 + 2.2, b[1] + b[3] / 2 + 2.2, b[2] + b[4] / 2 + 2.2, 0.045, "rgba(15,23,42,0.15)")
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
    if s[2] + s[5] / 2 > 16
      lim = 185 * 185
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
    lim = 105 * 105
    if wi[9] > 16
      lim = 150 * 150
    end
    if dd < lim
      rbox(wi[1], wi[2], wi[3], wi[4], wi[5], wi[6], wi[7], wi[8])
    end
  end

  # wall piers on buildings close to you
  for pc2 in piers
    ddx = pc2[1] - px
    ddz = pc2[3] - pz
    dd = ddx * ddx + ddz * ddz
    lim = 90 * 90
    if pc2[9] > 16
      lim = 105 * 105
    end
    if dd < lim
      rbox(pc2[1], pc2[2], pc2[3], pc2[4], pc2[5], pc2[6], pc2[7], pc2[8])
    end
  end

  # street lamps near you
  for post in lamps
    ddx = post[1] - px
    ddz = post[2] - pz
    if ddx * ddx + ddz * ddz < 90 * 90
      rbox(post[1], 2.7, post[2], 0.18, 5.4, 0.18, 0, "#2b3440")
      rbox(post[1], 5.52, post[2], 0.72, 0.22, 0.72, 0, "#fde68a")
      ground(post[1] - 0.55, post[2] - 0.55, post[1] + 0.55, post[2] + 0.55, 0.08, "rgba(0,0,0,0.22)")
    end
  end

  # trees: soft shadow and round green leaves near you
  for tr in trees
    ddx = tr[1] - px
    ddz = tr[2] - pz
    if ddx * ddx + ddz * ddz < 105 * 105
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

  # bullet tracers and explosion debris
  for sht in shots
    ddx = sht[1] - px
    ddz = sht[3] - pz
    if ddx * ddx + ddz * ddz < 170 * 170
      if sht[8] > 0
        sphere(sht[1], sht[2], sht[3], 0.24, "#fb923c")
        sphere(sht[1], sht[2], sht[3], 0.13, "#fef3c7")
      else
        sphere(sht[1], sht[2], sht[3], sht[11], sht[10])
      end
    end
  end
  for pt in parts
    ddx = pt[1] - px
    ddz = pt[3] - pz
    if ddx * ddx + ddz * ddz < 150 * 150
      r9 = pt[10] * pt[7] / pt[8]
      if r9 > 0.02
        sphere(pt[1], pt[2], pt[3], r9, pt[9])
      end
    end
  end

  # parked and driven cars near you
  for cc in cars
    ddx = cc[1] - px
    ddz = cc[2] - pz
    if ddx * ddx + ddz * ddz < 130 * 130
      drawcar(cc[1], cc[2], cc[3], cc[4])
    end
  end

  # moving traffic near you
  for tc in traf
    ddx = tc[1] - px
    ddz = tc[2] - pz
    if ddx * ddx + ddz * ddz < 130 * 130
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

  # people on the sidewalk near you: walking or lying down after a hit
  pi = 0
  for pd in peds
    ppx = pd[6]
    ppz = pd[7]
    hd = pd[8]
    pi = pi + 1
    ddx = ppx - px
    ddz = ppz - pz
    if pd[9] == 1
      if ddx * ddx + ddz * ddz < 120 * 120
        drawdowned(ppx, ppz, pd[13], hd, pd[5], sleeves[((pi - 1) % 12) + 1], pantset[((pi * 3) % 6) + 1], skins[((pi * 2) % 6) + 1], hairs[((pi * 4) % 5) + 1])
      end
    else if ddx * ddx + ddz * ddz < 95 * 95
      if panic9 > 0
        drawperson(ppx, ppz, 0, hd, t * 0.38 + pd[3], 1.25, pd[5], sleeves[((pi - 1) % 12) + 1], pantset[((pi * 3) % 6) + 1], skins[((pi * 2) % 6) + 1], hairs[((pi * 4) % 5) + 1], 0, "#000000")
      else
        drawperson(ppx, ppz, 0, hd, t * 0.2 + pd[3], 1.0, pd[5], sleeves[((pi - 1) % 12) + 1], pantset[((pi * 3) % 6) + 1], skins[((pi * 2) % 6) + 1], hairs[((pi * 4) % 5) + 1], 0, "#000000")
      end
    end
  end

  # player on foot, holding the selected gun
  if vmode == 0 and menustate != 0
    drawperson(px, pz, py, cyaw, t * 0.3, pwalk, "#e5484d", "#b91c1c", "#1e3a8a", "#f2c9a0", "#2b1d16", guns[guni][9], guns[guni][10])
  end

  # muzzle flash
  if vmode == 0 and wflash > 0 and menustate != 0
    sphere(wflx, wfly, wflz, 0.2 + wflash * 0.06, "#fde047")
    sphere(wflx, wfly, wflz, 0.12 + wflash * 0.04, "#ffffff")
  end

  if menustate == 1 and vmode == 0 and mapon == 0
    # crosshair for shooting on foot
    gap9 = 6 + guns[guni][5] * 140
    if pwalk > 0
      gap9 = gap9 + 3
    end
    line(bcx - gap9 - 8, bcy, bcx - gap9, bcy, "rgba(2,6,23,0.8)")
    line(bcx + gap9, bcy, bcx + gap9 + 8, bcy, "rgba(2,6,23,0.8)")
    line(bcx, bcy - gap9 - 8, bcx, bcy - gap9, "rgba(2,6,23,0.8)")
    line(bcx, bcy + gap9, bcx, bcy + gap9 + 8, "rgba(2,6,23,0.8)")
    line(bcx - gap9 - 6, bcy, bcx - gap9, bcy, "#f8fafc")
    line(bcx + gap9, bcy, bcx + gap9 + 6, bcy, "#f8fafc")
    line(bcx, bcy - gap9 - 6, bcx, bcy - gap9, "#f8fafc")
    line(bcx, bcy + gap9, bcx, bcy + gap9 + 6, "#f8fafc")
    circle(bcx, bcy, 1.8, "#f8fafc")
    if hitmark > 0
      line(bcx - 11, bcy - 11, bcx - 5, bcy - 5, "#ef4444")
      line(bcx + 5, bcy - 5, bcx + 11, bcy - 11, "#ef4444")
      line(bcx - 11, bcy + 11, bcx - 5, bcy + 5, "#ef4444")
      line(bcx + 5, bcy + 5, bcx + 11, bcy + 11, "#ef4444")
    end
  end

  if menustate != 0
  # ------------------------- HUD: money and waypoint -------------------------
  panel(14, 14, 310, 132, 14)
  label(30, 40, "OCEAN CITY", 22, "#fbbf24")
  roundrect(30, 47, 54, 3, 1.5, "#fbbf24")
  label(30, 72, "$" + str(cash) + "   Deliveries " + str(score), 16, "#4ade80")
  if wayon > 0
    wdist = sqrt((wayx - px) * (wayx - px) + (wayz - pz) * (wayz - pz))
    label(30, 98, "Waypoint  " + str(round(wdist)) + " m", 16, "#c084fc")
  else
    label(30, 98, "M: map   Click map: waypoint", 15, "#9fb0c8")
  end
  label(30, 124, "People hit: " + str(hitcount), 14, "#f87171")

  # ------------------------- HUD: minimap (zoomed near you) -------------------------
  mx0 = sw - 190
  my0 = 18
  mcx = mx0 + 84
  mcy = my0 + 84
  msc = 1.05
  roundrect(mx0 - 6, my0 - 6, 180, 180, 12, "rgba(255,255,255,0.30)")
  roundrect(mx0 - 4, my0 - 4, 176, 176, 10, "#0e1726")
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

  # ------------------------- HUD: speed, weapon and help -------------------------
  if vmode == 1
    stat = "CAR"
  else if vmode == 2
    stat = "BOAT"
  else
    stat = ""
  end
  if vmode != 0
    panel(sw - 236, sh - 96, 222, 84, 12)
    label(sw - 220, sh - 64, stat, 15, "#9fb0c8")
    roundrect(sw - 220, sh - 57, 34, 2.5, 1.2, "#4ade80")
    kmh = round(abs(speed) * 130)
    label(sw - 220, sh - 30, str(kmh) + " km/h", 26, "#4ade80")
  else
    panel(sw - 306, sh - 122, 292, 106, 12)
    label(sw - 288, sh - 92, guns[guni][1], 18, "#fbbf24")
    roundrect(sw - 288, sh - 84, 44, 2.5, 1.2, "#fbbf24")
    label(sw - 288, sh - 58, "Gun " + str(guni) + " / " + str(length(guns)), 13, "#9fb0c8")
    if greload > 0
      label(sw - 288, sh - 30, "RELOADING...", 22, "#f87171")
    else
      label(sw - 122, sh - 58, str(gammo) + " / " + str(guns[guni][3]), 26, "#f8fafc")
    end
  end
  panel(14, sh - 112, 720, 96, 12)
  if vmode == 1
    helptext = "W/S: drive   A/D: steer   Shift: brake   F: leave car   Drive into people!"
    label(28, sh - 82, helptext, 16, "#dbe7f5")
    label(28, sh - 55, "Mouse: look   M: map   Ctrl+U: pause menu   (Pause menu restarts the game)", 15, "#9fb0c8")
  else if vmode == 2
    helptext = "W/S: throttle   A/D: steer   F: leave boat near a dock"
    label(28, sh - 82, helptext, 16, "#dbe7f5")
    label(28, sh - 55, "Mouse: look   M: map   Ctrl+U: pause menu   (Pause menu restarts the game)", 15, "#9fb0c8")
  else
    helptext = "WASD: move   Shift: run   Space: jump   F: enter car or boat   LMB: shoot"
    label(28, sh - 82, helptext, 16, "#dbe7f5")
    label(28, sh - 55, "R: reload   1-0 / Q E / wheel: gun   M: map   C: clear waypoint   Ctrl+U: pause", 15, "#9fb0c8")
  end

  # ------------------------- HUD: messages -------------------------
  if msgframes > 0
    panel(sw / 2 - 180, sh - 160, 360, 46, 12)
    label(sw / 2 - 150, sh - 130, msg, 18, "#4ade80")
  end
  if (not locked()) and mapon == 0 and menustate == 1
    roundrect(sw / 2 - 210, 100, 420, 48, 14, "rgba(251,191,36,0.55)")
    roundrect(sw / 2 - 208.5, 101.5, 417, 45, 12.5, "rgba(9,16,30,0.86)")
    label(sw / 2 - 180, 131, "Click the game to lock the mouse", 20, "#fbbf24")
  end

  # ------------------------- HUD: big map -------------------------
  if mapon > 0
    panel(bcx - 280, bcy - 300, 560, 600, 18)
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

  if menustate == 2
    # ------------------------- pause menu -------------------------
    rect(0, 0, sw, sh, "rgba(4,10,24,0.58)")
    label(bcx - 101, bcy - 155, "PAUSED", 54, "rgba(0,0,0,0.5)")
    label(bcx - 104, bcy - 158, "PAUSED", 54, "#fbbf24")
    roundrect(bcx - 60, bcy - 140, 120, 4, 2, "#fbbf24")
    mhot = 0
    if mnx > bcx - 170 and mnx < bcx + 170 and mny > bcy - 104 and mny < bcy - 44
      mhot = 1
    end
    button(bcx - 170, bcy - 104, 340, 60, "RESUME", mhot)
    mhot = 0
    if mnx > bcx - 170 and mnx < bcx + 170 and mny > bcy - 32 and mny < bcy + 28
      mhot = 1
    end
    button(bcx - 170, bcy - 32, 340, 60, "RESTART", mhot)
    mhot = 0
    if mnx > bcx - 170 and mnx < bcx + 170 and mny > bcy + 40 and mny < bcy + 100
      mhot = 1
    end
    button(bcx - 170, bcy + 40, 340, 60, "MAIN MENU", mhot)
    label(bcx - 210, bcy + 142, "Ctrl+U: resume    Click the game to lock the mouse again", 16, "#cbd5e1")
    label(bcx - 210, bcy + 170, "Restart puts you back at the start of the city.", 15, "#9fb0c8")
  end

  if menustate == 0
    # ------------------------- main menu -------------------------
    rect(0, 0, sw, sh, "rgba(4,10,24,0.50)")
    rect(0, 0, sw, 8, "#fbbf24")
    label(bcx - 258, bcy - 114, "OCEAN CITY", 72, "rgba(0,0,0,0.55)")
    label(bcx - 262, bcy - 118, "OCEAN CITY", 72, "#fbbf24")
    label(bcx - 258, bcy - 76, "OPEN WORLD  -  DRIVE  -  SHOOT  -  EXPLORE", 18, "#e2e8f0")
    roundrect(bcx - 258, bcy - 62, 96, 4, 2, "#fbbf24")
    mhot = 0
    if mnx > bcx - 170 and mnx < bcx + 170 and mny > bcy - 4 and mny < bcy + 58
      mhot = 1
    end
    button(bcx - 170, bcy - 4, 340, 62, "PLAY", mhot)
    mhot = 0
    if mnx > bcx - 170 and mnx < bcx + 170 and mny > bcy + 70 and mny < bcy + 120
      mhot = 1
    end
    button(bcx - 170, bcy + 70, 340, 50, "CONTROLS", mhot)
    if showctrl == 1
      panel(bcx - 360, bcy + 132, 720, 188, 14)
      label(bcx - 336, bcy + 164, "WASD move / drive    Shift run or brake    Space jump    F enter or leave car or boat", 15, "#dbe7f5")
      label(bcx - 336, bcy + 194, "Mouse look    LMB shoot    R reload    M map    C clear waypoint    Ctrl+U pause", 15, "#dbe7f5")
      label(bcx - 336, bcy + 224, "Guns: keys 1-9 and 0, Q / E, or mouse wheel. 15 guns, from pistol to rocket launcher.", 15, "#fbbf24")
      label(bcx - 336, bcy + 254, "Run people over with a car or shoot them to see ragdoll physics. Enter the gold doors.", 15, "#9fb0c8")
      label(bcx - 336, bcy + 286, "The pause menu has Resume, Restart and Main Menu. Pause the game with Ctrl+U.", 15, "#9fb0c8")
    else
      label(bcx - 258, bcy + 184, "Press PLAY to start. Click the game to lock the mouse.", 16, "#cbd5e1")
      label(bcx - 258, bcy + 214, "Shoot people, run them over, or explore 14 enterable buildings.", 16, "#9fb0c8")
    end
    label(bcx - 270, sh - 30, "RealScript 3D demo  -  an original open world game", 14, "#94a3b8")
  end
end
