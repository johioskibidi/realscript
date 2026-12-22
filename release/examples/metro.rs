# Neon Metro - an original open-world city game made with RealScript.
# Explore a city that keeps going in every direction. Walk, drive, steal cars,
# shoot, earn cash in delivery jobs, and outrun the police. Press B to open the
# small CityNet browser with the game guide. This is an original game. It is
# not a copy of GTA and has none of GTA's assets, names or story.
#
# Click the game to lock the mouse.
# On foot: WASD walk, Shift sprint, Space jump, mouse look, LMB shoot, R reload.
# In a car: W/S drive and brake, A/D steer, F get out.
# On foot: F gets into the red car or steals a nearby traffic car.
# B opens and closes the small browser view. Escape frees the mouse.

game = enabled
mode = "3d"
title = "Neon Metro"
width = 1280
height = 720
background = "#7fb8e8"
fps = 30
renderfps = 60
fullapp = true

# ------------------------------- state -------------------------------------
seed = 7331
t = 0
sw = 1280
sh = 720
px = 5.0
pz = -3.2
py = 0.14
vy = 0
yaw = 0
pitch = 0.22
on_ground = 1
driving = 0
carx = 7.5
carz = -3.2
carang = pi / 2
carcol = "#e5484d"
carspeed = 0
health = 100
armor = 50
cash = 0
wanted = 0
wcool = 0
ammo = 12
reload = 0
gcool = 0
flash = 0
hitmark = 0
webopen = 0
ready = 20
msg = "Neon Metro. F enters the red car. LMB shoots. B opens CityNet. Have fun."
msgtime = 300
jobnames = ["Courier run", "Taxi fare", "Parcel drop", "VIP pickup", "Night delivery", "Bank envelope"]
mcount = 0
mx9 = 0
mz9 = 0
mname = "Courier run"
blds = []
parks = []
peds = []
police = []
traf = []
traf = put(traf, [-20, -3.2, pi / 2, 0.42, "#eab308"])
traf = put(traf, [24, -3.2, pi / 2, 0.34, "#0ea5e9"])
traf = put(traf, [12, 3.2, 0 - pi / 2, 0.38, "#a855f7"])
traf = put(traf, [-28, 3.2, 0 - pi / 2, 0.30, "#f97316"])
traf = put(traf, [3.2, 18, pi, 0.36, "#22c55e"])
traf = put(traf, [3.2, -24, pi, 0.33, "#f1f5f9"])
traf = put(traf, [-3.2, -14, 0, 0.40, "#ef4444"])
traf = put(traf, [-3.2, 26, 0, 0.31, "#14b8a6"])
peds = []
peds = put(peds, [10, 12, 0.5, 0.045, "#e11d48"])
peds = put(peds, [-14, 8, 2.1, 0.05, "#0ea5e9"])
peds = put(peds, [20, -10, 0 - 0.7, 0.04, "#16a34a"])
peds = put(peds, [-9, -16, 3.6, 0.055, "#f59e0b"])
peds = put(peds, [15, 18, 1.4, 0.048, "#7c3aed"])
peds = put(peds, [-20, -8, 0 - 1.9, 0.05, "#d97706"])
peds = put(peds, [12, -18, 0.9, 0.042, "#0891b2"])
peds = put(peds, [-15, 20, 4.2, 0.046, "#be185d"])

# Building colors. Lists start at 1.
palette = ["#8b93a1", "#b8a48e", "#7f8fa6", "#a9b4c2", "#c2a878", "#93867d", "#6f7f8c", "#b08968"]
roofpal = ["#c2c8d1", "#d6c5b0", "#b4c2d4", "#d3dbe4", "#dfd0a8", "#c0b5aa", "#a7b4c0", "#d2b592"]

# ------------------------------- helpers -----------------------------------
command at2(y, x)
  # An angle from a vector (x, z): the direction with sin(a) = y and cos(a) = x.
  r = 0
  if x == 0
    if y >= 0
      return pi / 2
    end
    return 0 - pi / 2
  end
  a = y / x
  if a > 1 or a < 0 - 1
    if a > 0
      r = pi / 2 - a / (a * a + 0.28)
    else
      r = 0 - pi / 2 - a / (a * a + 0.28)
    end
    # refine with one more step: atan(a) for |a| > 1 is sign(a)*pi/2 - atan(1/a)
    b = 1 / a
    t2 = b / (1 + 0.28 * b * b)
    if a > 0
      r = pi / 2 - t2
    else
      r = 0 - pi / 2 - t2
    end
  else
    r = a / (1 + 0.28 * a * a)
  end
  if x < 0
    if r > 0
      r = r - pi
    else
      r = r + pi
    end
  end
  return r
end

command blocked(x, z, r)
  for b in blds
    if x + r > b[1] - b[3] / 2 and x - r < b[1] + b[3] / 2 and z + r > b[2] - b[4] / 2 and z - r < b[2] + b[4] / 2
      return true
    end
  end
  return false
end

command maprect(x, y, w, h, x0, y0, x1, y1, col)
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

command drawcar(cx, cz, ang, col, sirens)
  dg = ang * 180 / pi
  s1 = sin(ang)
  c1 = cos(ang)
  ground(cx - 2.5, cz - 2.5, cx + 2.5, cz + 2.5, 0.085, "rgba(0,0,0,0.22)")
  rbox(cx, 0.56, cz, 2.0, 0.44, 4.35, dg, "#15181d")
  rbox(cx, 1.02, cz, 2.0, 0.54, 4.25, dg, col)
  rbox(cx - s1 * 0.16, 1.63, cz - c1 * 0.16, 1.72, 0.62, 2.12, dg, "#22384d")
  rbox(cx - s1 * 0.16, 2.02, cz - c1 * 0.16, 1.55, 0.16, 1.78, dg, col)
  rbox(cx + s1 * 0.78, 1.67, cz + c1 * 0.78, 1.5, 0.42, 0.1, dg, "#6f9bc4")
  rbox(cx - s1 * 1.1, 1.67, cz - c1 * 1.1, 1.45, 0.38, 0.1, dg, "#46698f")
  wfx = s1 * 1.36
  wfz = c1 * 1.36
  wsx = c1 * 1.02
  wsz = 0 - s1 * 1.02
  rbox(cx + wfx + wsx, 0.4, cz + wfz + wsz, 0.3, 0.62, 0.8, dg, "#0c0e12")
  rbox(cx + wfx - wsx, 0.4, cz + wfz - wsz, 0.3, 0.62, 0.8, dg, "#0c0e12")
  rbox(cx - wfx + wsx, 0.4, cz - wfz + wsz, 0.3, 0.62, 0.8, dg, "#0c0e12")
  rbox(cx - wfx - wsx, 0.4, cz - wfz - wsz, 0.3, 0.62, 0.8, dg, "#0c0e12")
  rbox(cx + s1 * 2.16 + c1 * 0.6, 0.94, cz + c1 * 2.16 - s1 * 0.6, 0.42, 0.2, 0.14, dg, "#fff7c2")
  rbox(cx + s1 * 2.16 - c1 * 0.6, 0.94, cz + c1 * 2.16 + s1 * 0.6, 0.42, 0.2, 0.14, dg, "#fff7c2")
  rbox(cx - s1 * 2.16 + c1 * 0.6, 0.94, cz - c1 * 2.16 - s1 * 0.6, 0.42, 0.18, 0.14, dg, "#e5484d")
  rbox(cx - s1 * 2.16 - c1 * 0.6, 0.94, cz - c1 * 2.16 + s1 * 0.6, 0.42, 0.18, 0.14, dg, "#e5484d")
  if sirens == 1
    if floor(t / 8) % 2 == 0
      sphere(cx, 2.42, cz, 0.36, "#3b82f6")
    else
      sphere(cx, 2.42, cz, 0.36, "#ef4444")
    end
  end
end

command drawperson(cx, cz, ang, shirt, walking)
  dg = ang * 180 / pi
  s1 = sin(ang)
  c1 = cos(ang)
  ground(cx - 0.72, cz - 0.72, cx + 0.72, cz + 0.72, 0.086, "rgba(0,0,0,0.18)")
  rbox(cx, 0.98, cz, 0.6, 0.74, 0.36, dg, shirt)
  rbox(cx, 1.54, cz, 0.36, 0.38, 0.36, dg, "#e8b98a")
  rbox(cx, 1.77, cz, 0.4, 0.14, 0.4, dg, "#2b2118")
  swing = 0
  if walking == 1
    swing = sin(t * 0.32) * 0.18
  end
  rbox(cx + c1 * 0.17 + s1 * swing, 0.48, cz - s1 * 0.17 + c1 * swing, 0.22, 0.76, 0.24, dg, "#28303d")
  rbox(cx - c1 * 0.17 - s1 * swing, 0.48, cz + s1 * 0.17 - c1 * swing, 0.22, 0.76, 0.24, dg, "#28303d")
  rbox(cx + c1 * 0.43, 1.0, cz - s1 * 0.43, 0.16, 0.6, 0.2, dg, shirt)
  rbox(cx - c1 * 0.43, 1.0, cz + s1 * 0.43, 0.16, 0.6, 0.2, dg, shirt)
end

# ------------------------------- start -------------------------------------
when game starts
  lockmouse()
end

# ------------------------------- every frame -------------------------------
every frame
  t = t + 1
  sw = screenwidth()
  sh = screenheight()
  if ready > 0
    ready = ready - 1
  end
  if msgtime > 0
    msgtime = msgtime - 1
  end
  if flash > 0
    flash = flash - 1
  end
  if hitmark > 0
    hitmark = hitmark - 1
  end
  if gcool > 0
    gcool = gcool - 1
  end
  if reload > 0
    reload = reload - 1
    if reload == 0
      ammo = 12
      msg = "Reloaded."
      msgtime = 80
    end
  end

  # Mouse look and mouse lock.
  if locked()
    if driving == 0
      yaw = yaw + movedx() * 0.0026
      pitch = pitch - movedy() * 0.0022
      if pitch < 0 - 0.12
        pitch = 0 - 0.12
      end
      if pitch > 0.8
        pitch = 0.8
      end
    end
  end
  if keypressed("escape")
    unlockmouse()
  end
  if clicked() and not locked() and ready <= 0
    lockmouse()
  end

  # Web browser view.
  if keypressed("b")
    if webopen == 0
      webview("examples/web/metro_phone.html", sw / 2 - 280, 110, 560, 420)
      webopen = 1
      msg = "CityNet opened. Press B in the game to close the small browser."
    else
      webviewclose()
      webopen = 0
      msg = "CityNet closed."
    end
    msgtime = 220
  end

  # Enter or leave a car. On foot, F steals a nearby traffic car too.
  if keypressed("f")
    if driving == 1
      ox = cos(carang) * 2.4
      oz = 0 - sin(carang) * 2.4
      tx = carx + ox
      tz = carz + oz
      if blocked(tx, tz, 0.45)
        tx = carx - ox
        tz = carz - oz
      end
      if not blocked(tx, tz, 0.45)
        px = tx
        pz = tz
        py = 0.14
        driving = 0
        carspeed = 0
        yaw = carang
        msg = "On foot. F enters a car or steals a traffic car."
        msgtime = 140
      end
    else
      dcx = px - carx
      dcz = pz - carz
      if sqrt(dcx * dcx + dcz * dcz) < 3.4
        driving = 1
        carspeed = 0
        px = carx
        pz = carz
        msg = "Driving. W/S drive, A/D steer, F gets out."
        msgtime = 140
      else
        si = 0
        i = 1
        for c in traf
          dx = c[1] - px
          dz = c[2] - pz
          if si == 0 and sqrt(dx * dx + dz * dz) < 3.4
            si = i
          end
          i = i + 1
        end
        if si > 0
          i = 1
          for c in traf
            if i == si
              carx = c[1]
              carz = c[2]
              carang = c[3]
              carcol = c[5]
              carspeed = c[4]
            end
            i = i + 1
          end
          ntraf = []
          i = 1
          for c in traf
            if i != si
              ntraf = put(ntraf, c)
            end
            i = i + 1
          end
          traf = ntraf
          driving = 1
          wanted = max(wanted, 1)
          wcool = 0
          msg = "Carjacked! You are wanted by the police."
          msgtime = 150
        end
      end
    end
  end

  # On foot movement, jumping and gravity.
  if driving == 0
    sp = 0.13
    if key("shift")
      sp = 0.21
    end
    fx = sin(yaw)
    fz = cos(yaw)
    rx = cos(yaw)
    rz = 0 - sin(yaw)
    mxx = 0
    mzz = 0
    if key("w") or key("up")
      mxx = mxx + fx * sp
      mzz = mzz + fz * sp
    end
    if key("s") or key("down")
      mxx = mxx - fx * sp
      mzz = mzz - fz * sp
    end
    if key("d") or key("right")
      mxx = mxx + rx * sp
      mzz = mzz + rz * sp
    end
    if key("a") or key("left")
      mxx = mxx - rx * sp
      mzz = mzz - rz * sp
    end
    if mxx != 0 or mzz != 0
      nx = px + mxx
      if not blocked(nx, pz, 0.46)
        px = nx
      end
      nz = pz + mzz
      if not blocked(px, nz, 0.46)
        pz = nz
      end
    end
    if keypressed("space") and on_ground == 1
      vy = 0.245
      on_ground = 0
    end
    vy = vy - 0.022
    py = py + vy
    if py <= 0.14
      py = 0.14
      vy = 0
      on_ground = 1
    end
  else
    # Driving.
    if key("w") or key("up")
      carspeed = carspeed + 0.048
    end
    if key("s") or key("down")
      carspeed = carspeed - 0.042
    end
    if not key("w") and not key("s") and not key("up") and not key("down")
      carspeed = carspeed * 0.975
    end
    if carspeed > 0.78
      carspeed = 0.78
    end
    if carspeed < 0 - 0.22
      carspeed = 0 - 0.22
    end
    steer = 0
    if key("a") or key("left")
      steer = 0 - 1
    end
    if key("d") or key("right")
      steer = steer + 1
    end
    if steer != 0 and abs(carspeed) > 0.02
      turn = 0.048 * min(1, abs(carspeed) * 2.5)
      if carspeed < 0
        turn = 0 - turn
      end
      carang = carang + steer * turn
    end
    fwx = sin(carang)
    fwz = cos(carang)
    ncx = carx + fwx * carspeed
    ncz = carz + fwz * carspeed
    if blocked(ncx, ncz, 1.35)
      if abs(carspeed) > 0.28
        health = health - 9
        if armor > 0
          armor = max(0, armor - 4)
          health = health + 4
        end
        msg = "Crash!"
        msgtime = 90
      end
      carspeed = 0 - carspeed * 0.16
    else
      carx = ncx
      carz = ncz
    end
    px = carx
    pz = carz
    py = 0.14
    yaw = carang
  end

  # Build and draw the nearby city blocks.
  blds = []
  parks = []
  cix = floor(px / 64)
  ciz = floor(pz / 64)
  gx0 = (cix - 4) * 64
  gx1 = (cix + 5) * 64
  gz0 = (ciz - 4) * 64
  gz1 = (ciz + 5) * 64
  ground(gx0, gz0, gx1, gz1, 0.0, "#3a3e46")
  for k from cix - 4 to cix + 5
    ground(k * 64 - 0.14, gz0, k * 64 + 0.14, gz1, 0.026, "#d9b23a")
    ground(k * 64 - 6.4, gz0, k * 64 - 6.24, gz1, 0.028, "#c9ced6")
    ground(k * 64 + 6.24, gz0, k * 64 + 6.4, gz1, 0.028, "#c9ced6")
  end
  for k from ciz - 4 to ciz + 5
    ground(gx0, k * 64 - 0.14, gx1, k * 64 + 0.14, 0.027, "#d9b23a")
    ground(gx0, k * 64 - 6.4, gx1, k * 64 - 6.24, 0.029, "#c9ced6")
    ground(gx0, k * 64 + 6.24, gx1, k * 64 + 6.4, 0.029, "#c9ced6")
  end
  for cx from cix - 3 to cix + 3
    for cz from ciz - 3 to ciz + 3
      bx = cx * 64 + 32
      bz = cz * 64 + 32
      pn = noise2(cx * 0.19 + 7, cz * 0.19 - 3, 33)
      if pn > 0.56
        parks = put(parks, [bx, bz])
        ground(bx - 25, bz - 25, bx + 25, bz + 25, 0.055, "#3d7a45")
        ground(bx - 18, bz - 18, bx + 18, bz + 18, 0.061, "#4d8f51")
        for k from 1 to 4
          tx = bx - 15 + (k - 1) * 10 + (hash(cx * 9 + k, cz * 5 + k, 91) - 0.5) * 4
          tz = bz - 10 + (hash(cx * 3 - k, cz * 7 + k, 97) - 0.5) * 20
          block(tx, 2.2, tz, 0.65, 4.0, 0.65, "#6b4423", "#5c3a1d")
          sphere(tx, 6.2, tz, 2.4, "#2f8f3a")
        end
        sphere(bx, 1.2, bz, 2.0, "#5aa9e6")
      else
        ground(bx - 25, bz - 25, bx + 25, bz + 25, 0.055, "#868b94")
        ground(bx - 22, bz - 22, bx + 22, bz + 22, 0.06, "#9aa0a8")
        for k from 1 to 4
          hh = hash(cx * 4 + k, cz * 7 - k, 501)
          if hh > 0.15
            ox = 0 - 11
            oz = 0 - 11
            if k == 2 or k == 4
              ox = 11
            end
            if k >= 3
              oz = 11
            end
            dx9 = (noise2(cx * 0.09 + 20, cz * 0.09 - 10, 44) + 1) * 0.5
            h = floor(8 + hash(cx * 4 + k + 3, cz * 7 - k + 1, 503) * 13 + dx9 * 36)
            x = bx + ox + (hash(cx + k, cz + k * 3, 511) - 0.5) * 2
            z = bz + oz + (hash(cx - k, cz + k, 521) - 0.5) * 2
            w = 10 + hash(cx * 3 + k, cz + k * 7, 531) * 8
            d = 10 + hash(cx + k * 7, cz * 3 - k, 541) * 8
            ci = 1 + floor(hash(cx * 4 + k + 5, cz * 5 - k + 2, 801) * 8)
            fc = palette[ci]
            rc = roofpal[ci]
            blds = put(blds, [x, z, w, d, h])
            block(x, h / 2 + 0.08, z, w, h, d, rc, fc)
            block(x, h + 1.0, z, w * 0.42, 2.0, d * 0.42, rc, "#5a616b")
            block(x, 2.1, z + d / 2 + 0.12, w * 0.46, 3.2, 0.24, "#3a2c22", "#2f241d")
            block(x - w * 0.3, 1.4, z + d / 2 + 0.18, w * 0.18, 2.2, 0.12, "#8ecae6", "#5c7d94")
            block(x + w * 0.3, 1.4, z + d / 2 + 0.18, w * 0.18, 2.2, 0.12, "#8ecae6", "#5c7d94")
          end
        end
      end
    end
  end

  # Pick a delivery job marker when there is none, and move to the next job on arrival.
  if mx9 == 0 and mz9 == 0
    side = floor(hash(mcount + 1, 7, 41) * 4)
    distc = 2 + floor(hash(mcount + 2, 9, 43) * 2)
    mx9 = floor(px / 64 + 0.5) * 64
    mz9 = floor(pz / 64 + 0.5) * 64
    if side == 0
      mx9 = mx9 + distc * 64
    else if side == 1
      mx9 = mx9 - distc * 64
    else if side == 2
      mz9 = mz9 + distc * 64
    else
      mz9 = mz9 - distc * 64
    end
    mname = jobnames[1 + floor(hash(mcount + 5, 13, 47) * 6)]
  end
  jdx = mx9 - px
  jdz = mz9 - pz
  jd = sqrt(jdx * jdx + jdz * jdz)
  if jd < 6
    reward = 120 + mcount * 40
    cash = cash + reward
    mcount = mcount + 1
    mx9 = 0
    mz9 = 0
    msg = "Job done! +$" + str(reward) + "  (" + str(mcount) + " jobs)"
    msgtime = 180
    playsound("examples/sounds/coin.wav")
  end
  # The marker: a bright yellow pad and a tall column of light.
  ground(mx9 - 2.6, mz9 - 2.6, mx9 + 2.6, mz9 + 2.6, 0.08, "#facc15")
  for yy9 from 1 to 5
    sphere(mx9, yy9 * 1.7, mz9, 1.4 - yy9 * 0.16, "#fde047")
  end

  # Draw the player's car and, when on foot, the player.
  drawcar(carx, carz, carang, carcol, 0)
  if driving == 0
    drawperson(px, pz, yaw, "#2b6cb0", 0)
  end

  # Update and draw traffic.
  ntraf = []
  i = 0
  for c in traf
    nx = c[1] + sin(c[3]) * c[4]
    nz = c[2] + cos(c[3]) * c[4]
    if abs(nx - px) > 150 or abs(nz - pz) > 150
      rx9 = floor(px / 64 + 0.5) * 64
      rz9 = floor(pz / 64 + 0.5) * 64
      s9 = sin(c[3])
      c9 = cos(c[3])
      if abs(c9) > 0.5
        nx = rx9 + c9 * 3.2
        if c9 > 0
          nz = pz - 75
        else
          nz = pz + 75
        end
      else
        nz = rz9 - s9 * 3.2
        if s9 > 0
          nx = px - 75
        else
          nx = px + 75
        end
      end
    end
    ntraf = put(ntraf, [nx, nz, c[3], c[4], c[5]])
    dcx = nx - px
    dcz = nz - pz
    if dcx * dcx + dcz * dcz < 19000
      drawcar(nx, nz, c[3], c[5], 0)
    end
    i = i + 1
  end
  traf = ntraf

  # Update and draw pedestrians.
  npeds = []
  for pd in peds
    nx = pd[1] + sin(pd[3]) * pd[4]
    nz = pd[2] + cos(pd[3]) * pd[4]
    ang = pd[3]
    if blocked(nx, nz, 0.3)
      ang = ang + pi
      nx = pd[1]
      nz = pd[2]
    end
    if abs(nx - px) > 140 or abs(nz - pz) > 140
      nx = px + (hash(t + pd[4] * 100, 3, 211) - 0.5) * 130
      nz = pz + (hash(t + pd[4] * 100, 7, 223) - 0.5) * 130
    end
    npeds = put(npeds, [nx, nz, ang, pd[4], pd[5]])
    dx = nx - px
    dz = nz - pz
    if dx * dx + dz * dz < 14000
      drawperson(nx, nz, ang, pd[5], 1)
    end
  end
  peds = npeds

  # Shooting (on foot).
  if clicked() and locked() and driving == 0 and ready <= 0 and gcool <= 0 and reload <= 0 and ammo > 0
    ammo = ammo - 1
    gcool = 6
    flash = 5
    best = 99
    bi = 0
    i = 1
    for pd in peds
      dx = pd[1] - px
      dz = pd[2] - pz
      dd = sqrt(dx * dx + dz * dz)
      if dd < 28 and dd > 0.5 and dd < best
        dot = (dx * sin(yaw) + dz * cos(yaw)) / dd
        if dot > 0.982
          best = dd
          bi = i
        end
      end
      i = i + 1
    end
    if bi > 0
      np2 = []
      i = 1
      for pd in peds
        if i != bi
          np2 = put(np2, pd)
        end
        i = i + 1
      end
      peds = np2
      wanted = min(5, wanted + 2)
      wcool = 0
      hitmark = 12
      msg = "Hit! Police wanted level went up."
      msgtime = 120
    end
  end
  if ammo == 0 and reload <= 0 and driving == 0
    if keypressed("r")
      reload = 45
      msg = "Reloading..."
      msgtime = 60
    end
  end
  if keypressed("r") and reload <= 0 and ammo < 12 and ammo > 0
    reload = 45
    msg = "Reloading..."
    msgtime = 60
  end

  # Wanted level cools down when you stay out of trouble.
  if wanted > 0
    wcool = wcool + 1
    if wcool > 900
      wanted = wanted - 1
      wcool = 0
      if wanted == 0
        msg = "You lost the police."
        msgtime = 150
      end
    end
  end

  # Police cars chase you.
  nlimit = 0
  if wanted >= 1
    nlimit = 1
  end
  if wanted >= 3
    nlimit = 2
  end
  if wanted >= 4
    nlimit = 3
  end
  npol = []
  for pc in police
    dx = px - pc[1]
    dz = pz - pc[2]
    dd = sqrt(dx * dx + dz * dz)
    if dd > 3.5 and dd < 170
      ta = at2(dx, dz)
      na = pc[3] + (ta - pc[3]) * 0.12
      sp9 = 0.20 + wanted * 0.035
      nx = pc[1] + sin(na) * sp9
      nz = pc[2] + cos(na) * sp9
      if blocked(nx, nz, 1.35)
        na = pc[3] + 0.6
        nx = pc[1] + sin(na) * sp9 * 0.6
        nz = pc[2] + cos(na) * sp9 * 0.6
        if blocked(nx, nz, 1.35)
          nx = pc[1]
          nz = pc[2]
        end
      end
      npol = put(npol, [nx, nz, na])
      if dd < 5.2
        health = health - 0.55
        if armor > 0
          armor = armor - 0.35
          health = health + 0.35
        end
        msg = "Police are on you! Drive away!"
        msgtime = 60
      end
    else
      npol = put(npol, pc)
    end
    drawcar(pc[1], pc[2], pc[3], "#f1f5f9", 1)
  end
  police = npol
  if wanted >= 1 and length(police) < nlimit and t % 45 == 0
    side = floor(hash(t, wanted + 3, 61) * 4)
    sx9 = floor(px / 64 + 0.5) * 64
    sz9 = floor(pz / 64 + 0.5) * 64
    if side == 0
      sx9 = sx9 + 5 * 64
    else if side == 1
      sx9 = sx9 - 5 * 64
    else if side == 2
      sz9 = sz9 + 5 * 64
    else
      sz9 = sz9 - 5 * 64
    end
    tx9 = px - sx9
    tz9 = pz - sz9
    police = put(police, [sx9, sz9, at2(tx9, tz9)])
    msg = "Police units are closing in!"
    msgtime = 100
  end

  # Wasted: restart at the clinic with less cash.
  if health <= 0
    health = 100
    armor = 50
    wanted = 0
    wcool = 0
    police = []
    driving = 0
    carspeed = 0
    mx9 = 0
    mz9 = 0
    px = 5.0
    pz = -3.2
    py = 0.14
    vy = 0
    yaw = 0
    pitch = 0.22
    carx = 7.5
    carz = -3.2
    carang = pi / 2
    cash = max(0, cash - 100)
    msg = "WASTED. You woke up at the clinic. Cash -$100."
    msgtime = 260
  end

  # Camera: third person on foot, chase camera in a car.
  if driving == 1
    fwx = sin(carang)
    fwz = cos(carang)
    camera(carx - fwx * 9.5, 4.4, carz - fwz * 9.5, carx + fwx * 7, 1.4, carz + fwz * 7)
  else
    cp = cos(pitch)
    lx = px + sin(yaw) * cp * 8
    ly = py + 1.5 - sin(pitch) * 9
    lz = pz + cos(yaw) * cp * 8
    camera(px - sin(yaw) * cp * 5.6, py + 2.0 + sin(pitch) * 5.0, pz - cos(yaw) * cp * 5.6, lx, ly, lz)
  end

  # Muzzle flash.
  if flash > 0
    sphere(px + sin(yaw) * 0.95, py + 1.35, pz + cos(yaw) * 0.95, 0.17, "#fde047")
  end

  # ------------------------------- HUD -------------------------------
  # Crosshair (only on foot).
  if driving == 0
    line(sw / 2 - 8, sh / 2, sw / 2 + 8, sh / 2, "rgba(255,255,255,0.85)")
    line(sw / 2, sh / 2 - 8, sw / 2, sh / 2 + 8, "rgba(255,255,255,0.85)")
    if hitmark > 0
      line(sw / 2 - 12, sh / 2 - 12, sw / 2 - 5, sh / 2 - 5, "#e5484d")
      line(sw / 2 + 5, sh / 2 - 5, sw / 2 + 12, sh / 2 - 12, "#e5484d")
      line(sw / 2 - 12, sh / 2 + 12, sw / 2 - 5, sh / 2 + 5, "#e5484d")
      line(sw / 2 + 5, sh / 2 + 5, sw / 2 + 12, sh / 2 + 12, "#e5484d")
    end
  end

  # Top-left status panel.
  roundrect(16, 16, 390, 128, 14, "rgba(8,14,26,0.70)")
  label(30, 42, "NEON METRO", 22, "#ffffff")
  label(30, 64, "Cash $" + str(cash), 20, "#4ade80")
  label(30, 88, "Health " + str(floor(health)) + "   Armor " + str(floor(armor)), 15, "#f8fafc")
  # Health bar.
  rect(232, 76, 150, 10, "rgba(255,255,255,0.18)")
  rect(232, 76, 150 * clamp(health / 100, 0, 1), 10, "#22c55e")
  rect(232, 90, 150, 8, "rgba(255,255,255,0.18)")
  rect(232, 90, 150 * clamp(armor / 50, 0, 1), 8, "#3b82f6")
  # Wanted stars.
  stars = ""
  for si from 1 to 5
    if si <= wanted
      stars = stars + "* "
    else
      stars = stars + "- "
    end
  end
  label(30, 114, "Wanted " + stars, 16, "#fbbf24")
  if driving == 1
    kmh = floor(abs(carspeed) * 30 * 3.6)
    label(30, 134, "Car " + str(kmh) + " km/h   F get out", 13, "#cfe7ff")
  else
    label(30, 134, "Ammo " + str(ammo) + " / 12   R reload   B CityNet", 13, "#cfe7ff")
  end

  # Job panel.
  roundrect(16, sh - 104, 430, 86, 14, "rgba(8,14,26,0.70)")
  label(30, sh - 78, mname + "  (#" + str(mcount + 1) + ")", 18, "#fef08a")
  label(30, sh - 54, "Go to the yellow marker: " + str(floor(jd)) + " m away", 15, "#f8fafc")
  label(30, sh - 32, "WASD move. Shift run. F car. LMB shoot. B browser.", 12, "#9fc7ef")

  # Message bar.
  if msgtime > 0
    roundrect(sw / 2 - 300, sh - 148, 600, 34, 10, "rgba(8,14,26,0.74)")
    label(sw / 2 - 284, sh - 125, msg, 15, "#fef3c7")
  end

  # Minimap (top right).
  ms = 190
  mx0 = sw - ms - 16
  my0 = 16
  mcx = mx0 + ms / 2
  mcy = my0 + ms / 2
  sc = 0.50
  roundrect(mx0 - 3, my0 - 3, ms + 6, ms + 6, 12, "rgba(148,163,184,0.5)")
  roundrect(mx0, my0, ms, ms, 10, "#1d2a3a")
  # Roads.
  for k from floor((px - 190) / 64) to floor((px + 190) / 64) + 1
    rxmap = mcx + (k * 64 - px) * sc
    maprect(rxmap - 5, my0, 10, ms, mx0, my0, mx0 + ms, my0 + ms, "#566170")
    maprect(rxmap - 0.6, my0, 1.2, ms, mx0, my0, mx0 + ms, my0 + ms, "#d9b23a")
  end
  for k from floor((pz - 190) / 64) to floor((pz + 190) / 64) + 1
    rymap = mcy + (k * 64 - pz) * sc
    maprect(mx0, rymap - 5, ms, 10, mx0, my0, mx0 + ms, my0 + ms, "#566170")
    maprect(mx0, rymap - 0.6, ms, 1.2, mx0, my0, mx0 + ms, my0 + ms, "#d9b23a")
  end
  # Buildings on the map.
  for b in blds
    bmx = mcx + (b[1] - px) * sc
    bmy = mcy + (b[2] - pz) * sc
    bw = b[3] * sc
    bd = b[4] * sc
    maprect(bmx - bw / 2, bmy - bd / 2, bw, bd, mx0 + 2, my0 + 2, mx0 + ms - 2, my0 + ms - 2, "#3b4a5c")
  end
  # Job marker with an arrow when it is off the map.
  jmox = (mx9 - px) * sc
  jmoy = (mz9 - pz) * sc
  jl = sqrt(jmox * jmox + jmoy * jmoy)
  if jl > ms / 2 - 8
    jmox = jmox / jl * (ms / 2 - 8)
    jmoy = jmoy / jl * (ms / 2 - 8)
  end
  circle(mcx + jmox, mcy + jmoy, 5, "#facc15")
  circle(mcx + jmox, mcy + jmoy, 2, "#7c2d12")
  # Player and police.
  circle(mcx, mcy, 4, "#ffffff")
  circle(mcx, mcy, 2, "#2563eb")
  for pc in police
    pmx = mcx + (pc[1] - px) * sc
    pmy = mcy + (pc[2] - pz) * sc
    if pmx > mx0 + 3 and pmx < mx0 + ms - 3 and pmy > my0 + 3 and pmy < my0 + ms - 3
      circle(pmx, pmy, 3, "#ef4444")
    end
  end
  label(mx0 + 6, my0 + 16, "CITY MAP", 11, "#cfe7ff")
end
