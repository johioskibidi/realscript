package rsengine

import java.awt.Color
import java.util.Locale

/** Turns an editor scene into a real RealScript 3D game script.
 *  The world geometry matches the 3D view of the engine, so the exported game
 *  looks like the preview: island, water tiles, foam, pine trees, rocks, bridge,
 *  arch, spinning coins, player and enemy. */
object PreviewExport {
    private val SUN = Vec3(0.45, 0.8, 0.35).let { it * (1.0 / it.length()) }

    private fun dot3(a: Vec3, b: Vec3) = a.x * b.x + a.y * b.y + a.z * b.z
    private fun cross3(a: Vec3, b: Vec3) = Vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x)
    private fun rotYs(p: Vec3, deg: Double): Vec3 {
        val a = Math.toRadians(deg); val c = Math.cos(a); val s = Math.sin(a)
        return Vec3(p.x * c + p.z * s, p.y, -p.x * s + p.z * c)
    }
    private fun rotXs(p: Vec3, deg: Double): Vec3 {
        val a = Math.toRadians(deg); val c = Math.cos(a); val s = Math.sin(a)
        return Vec3(p.x, p.y * c - p.z * s, p.y * s + p.z * c)
    }
    private fun rotZs(p: Vec3, deg: Double): Vec3 {
        val a = Math.toRadians(deg); val c = Math.cos(a); val s = Math.sin(a)
        return Vec3(p.x * c - p.y * s, p.x * s + p.y * c, p.z)
    }
    private fun rotAlls(p: Vec3, r: Vec3) = rotYs(rotXs(rotZs(p, r.z), r.x), r.y)

    private fun Color.darken(f: Double) = Color((red * f).toInt().coerceIn(0, 255), (green * f).toInt().coerceIn(0, 255), (blue * f).toInt().coerceIn(0, 255), alpha)
    private fun Color.lighten(f: Double) = Color((red * f).toInt().coerceIn(0, 255), (green * f).toInt().coerceIn(0, 255), (blue * f).toInt().coerceIn(0, 255), alpha)
    private fun blend(a: Color, b: Color, t0: Double): Color {
        val k = t0.coerceIn(0.0, 1.0)
        return Color((a.red + (b.red - a.red) * k).toInt(), (a.green + (b.green - a.green) * k).toInt(), (a.blue + (b.blue - a.blue) * k).toInt())
    }

    private fun hex(c: Color): String = String.format(Locale.US, "#%06x", c.rgb and 0xffffff)
    private fun fmt(v: Double): String {
        val s = String.format(Locale.US, "%.3f", v).trimEnd('0').trimEnd('.')
        return if (s.isEmpty() || s == "-0") "0" else s
    }

    /** Collects faces for the static world. Each face becomes a tri() or quad() command.
     *  Colors are adjusted so the runtime shading gives the same result as the engine preview. */
    private class Mesh {
        val sb = StringBuilder()
        fun tri(a: Vec3, b: Vec3, c: Vec3, col: Color, two: Boolean = false, em: Boolean = false) {
            val pts = arrayOf(a, b, c)
            sb.append("tri(").append(coords(pts)).append(", \"").append(shadeColor(pts, col, two, em)).append("\")\n")
        }
        fun quad(a: Vec3, b: Vec3, c: Vec3, d: Vec3, col: Color, two: Boolean = false, em: Boolean = false) {
            val pts = arrayOf(a, b, c, d)
            sb.append("quad(").append(coords(pts)).append(", \"").append(shadeColor(pts, col, two, em)).append("\")\n")
        }
        fun face(pts: Array<Vec3>, col: Color, two: Boolean, em: Boolean) {
            if (pts.size == 3) tri(pts[0], pts[1], pts[2], col, two, em) else quad(pts[0], pts[1], pts[2], pts[3], col, two, em)
        }
        private fun coords(pts: Array<Vec3>): String = pts.joinToString(", ") { "${fmt(it.x)}, ${fmt(it.y)}, ${fmt(it.z)}" }
        private fun shadeColor(pts: Array<Vec3>, col: Color, two: Boolean, em: Boolean): String {
            val nRaw = cross3(pts[1] - pts[0], pts[2] - pts[0])
            val l = nRaw.length()
            val nl = if (l < 1e-9) 0.0 else dot3(nRaw * (1.0 / l), SUN)
            val rt = 0.62 + 0.48 * Math.abs(nl)
            val en = if (em) 1.0 else if (two) 0.62 + 0.48 * Math.abs(nl) else 0.62 + 0.48 * Math.max(0.0, nl)
            val k = if (rt < 1e-6) 1.0 else en / rt
            return hex(Color((col.red * k).toInt().coerceIn(0, 255), (col.green * k).toInt().coerceIn(0, 255), (col.blue * k).toInt().coerceIn(0, 255)))
        }
    }

    fun build(p: Project): String {
        if (CastleDiorama.isDioramaProject(p)) return buildCastleRealm(p)
        val static = Mesh()
        val grounds = StringBuilder()
        val world = World(p)

        // water tiles (same colors and wave shape as the engine view)
        world.water(grounds)
        val terr = p.find("Terrain_Island")
        if (terr != null) world.foam(static, terr)

        val coins = ArrayList<SceneObject>()
        var player: SceneObject? = null
        var enemy: SceneObject? = null
        for (o in p.all()) {
            if (!o.active) continue
            when (o.kind) {
                "terrain" -> world.terrain(static, o)
                "rocks" -> world.rocks(static, o)
                "trees" -> world.trees(static, o)
                "coin" -> coins.add(o)
                "player" -> if (player == null) player = o
                "enemy" -> if (enemy == null) enemy = o
                "cube" -> world.boxFaces(static, o.pos, Vec3(o.scale.x, o.scale.y, o.scale.z), o.rot, o.color)
                "sphere" -> world.sphere(static, o)
                "model" -> world.model(static, o)
            }
        }
        if (terr != null) { world.bridge(static, terr); world.arch(static, terr) }

        val px0 = player?.pos?.x ?: 0.0
        val pz0 = player?.pos?.z ?: 0.6
        val sb = StringBuilder()
        sb.append("# Generated by RealScript Engine v2.4.0 for project ").append(p.name).append(" (").append(p.sceneName).append(")\n")
        sb.append("title = \"").append(p.name.replace("\"", "'")).append("\"\n")
        sb.append("width = 1280\nheight = 720\ngame = enabled\nmode = \"3d\"\nfullapp = true\nbackground = \"#6db7e8\"\n")
        sb.append("px = ").append(fmt(px0)).append("\npz = ").append(fmt(pz0)).append("\npy = 1.2\nscore = 0\nspin = 0\n")
        for (i in coins.indices) sb.append("c").append(i + 1).append(" = 0\n")
        sb.append("when game starts\n  say \"Scene '").append(p.sceneName).append("' loaded successfully.\"\n  say \"Player initialized using RealScript\"\nend\n")
        sb.append("every frame\n")
        if (player != null) {
            sb.append("  if key(\"a\") or key(\"left\") then px = px - 0.15\n")
            sb.append("  if key(\"d\") or key(\"right\") then px = px + 0.15\n")
            sb.append("  if key(\"w\") or key(\"up\") then pz = pz - 0.15\n")
            sb.append("  if key(\"s\") or key(\"down\") then pz = pz + 0.15\n")
        }
        sb.append("  spin = spin + 0.01\n")
        sb.append("  camera(").append(cameraArgs()).append(")\n")
        appendBlock(sb, grounds.toString(), "  ")

        // collect coins, then draw the coins that are still there
        for ((idx, c) in coins.withIndex()) {
            val cn = "c" + (idx + 1)
            sb.append("  if ").append(cn).append(" == 0 and dist(px, 0, pz, ").append(fmt(c.pos.x)).append(", 0, ").append(fmt(c.pos.z)).append(") < 1.15 then\n")
            sb.append("    ").append(cn).append(" = 1\n    score = score + 1\n  end\n")
            val cm = Mesh(); world.coin(cm, c)
            sb.append("  if ").append(cn).append(" == 0 then\n")
            appendBlock(sb, cm.sb.toString(), "    ")
            sb.append("  end\n")
        }
        appendBlock(sb, static.sb.toString(), "  ")
        if (player != null) appendBlock(sb, bodyOps(player, "px", "py", "pz", player.rot.y + 180.0, true, "  ", null), "")
        if (enemy != null) {
            val by = enemy.pos.y; val bz = enemy.pos.z
            val ex = "ox"
            sb.append("  ").append(ex).append(" = ").append(fmt(enemy.pos.x)).append(" + sin(spin * 1.5) * 1.2\n")
            val oyExpr = "(" + fmt(by) + ")"
            appendBlock(sb, bodyOps(enemy, ex, oyExpr, fmt(bz), enemy.rot.y, false, "  ", null), "")
        }
        sb.append("  label(20, 30, \"Coins: \" + str(score), 22, \"#ffd35e\")\n")
        sb.append("  label(20, 58, \"WASD to walk on the island\", 15, \"white\")\n")
        sb.append("end\n")
        return sb.toString()
    }

    private val FRAME_LOGIC = """  if menu == 0 then
    moving = 0
    if key("a") or key("left") then
      px = px - 0.105
      moving = 1
    end
    if key("d") or key("right") then
      px = px + 0.105
      moving = 1
    end
    if key("w") or key("up") then
      pz = pz - 0.105
      moving = 1
    end
    if key("s") or key("down") then
      pz = pz + 0.105
      moving = 1
    end
    if moving == 1 then
      walked = walked + 1
    end
    if pz < 3.1 then
      if px > -4.2 then
        px = -4.2
      end
    else
      if px > -1.3 then
        px = -1.3
      end
    end
    if px < -11.8 then
      px = -11.8
    end
    if pz < 0.6 then
      pz = 0.6
    end
    if pz > 9.6 then
      pz = 9.6
    end
    if keypressed("escape") then
      menu = 1
      settings = 0
    end
  else
    if clicked() then
      if settings == 0 then
        if mousex() > 350 and mousex() < 650 and mousey() > 400 and mousey() < 452 then
          menu = 0
          hint = 240
        end
        if mousex() > 350 and mousex() < 650 and mousey() > 468 and mousey() < 520 then
          settings = 1
        end
      else
        if mousex() > 350 and mousex() < 650 and mousey() > 400 and mousey() < 452 then
          if hints == 1 then
            hints = 0
          else
            hints = 1
          end
        end
        if mousex() > 400 and mousex() < 600 and mousey() > 560 and mousey() < 602 then
          settings = 0
        end
      end
    end
    if keypressed("escape") then
      menu = 0
    end
  end
  if hint > 0 then
    hint = hint - 1
  end
  if moving == 1 then
    bob = abs(sin(walked * 0.28)) * 0.08
  else
    bob = bob * 0.8
  end
"""

    private val UI_DRAW = """  if menu == 1 then
    roundrect(302, 292, 400, 340, 18, "#08101a")
    roundrect(300, 290, 400, 340, 18, "#1b2536")
    roundrect(310, 300, 380, 50, 10, "#2b3a55")
    if settings == 0 then
      label(430, 333, "MAIN MENU", 24, "#ffd35e")
      label(436, 378, "Castle Realm", 16, "#9fb3cc")
      pc = "#3a4d70"
      pt = "white"
      if mousex() > 350 and mousex() < 650 and mousey() > 400 and mousey() < 452 then
        pc = "#ffd35e"
        pt = "#141a24"
      end
      rect(350, 400, 300, 52, pc)
      label(444, 434, "Play Game", 22, pt)
      sc = "#3a4d70"
      st = "white"
      if mousex() > 350 and mousex() < 650 and mousey() > 468 and mousey() < 520 then
        sc = "#ffd35e"
        st = "#141a24"
      end
      rect(350, 468, 300, 52, sc)
      label(456, 502, "Settings", 22, st)
      label(384, 592, "WASD walk  -  F11 full screen", 14, "#8fa3bd")
    else
      label(444, 333, "SETTINGS", 24, "#ffd35e")
      ht = "Off"
      if hints == 1 then
        ht = "On"
      end
      tc = "#3a4d70"
      tt = "white"
      if mousex() > 350 and mousex() < 650 and mousey() > 400 and mousey() < 452 then
        tc = "#ffd35e"
        tt = "#141a24"
      end
      rect(350, 400, 300, 52, tc)
      label(378, 434, "Show hint: " + ht, 20, tt)
      label(346, 486, "WASD or arrow keys: walk", 16, "#c8d6e8")
      label(346, 512, "Esc: open and close the menu", 16, "#c8d6e8")
      label(346, 538, "F11 or Alt and Enter: full screen", 16, "#c8d6e8")
      bc = "#3a4d70"
      bt = "white"
      if mousex() > 400 and mousex() < 600 and mousey() > 560 and mousey() < 602 then
        bc = "#ffd35e"
        bt = "#141a24"
      end
      rect(400, 560, 200, 42, bc)
      label(474, 588, "Back", 20, bt)
    end
  end
  if menu == 0 and hints == 1 and hint > 0 then
    roundrect(20, 846, 340, 38, 10, "#142335")
    label(34, 872, "WASD or arrows: walk   Esc: menu", 15, "#e8f1fb")
  end
"""

    private fun appendBlock(sb: StringBuilder, block: String, indent: String) {
        for (ln in block.lineSequence()) if (ln.isNotEmpty()) sb.append(indent).append(ln).append('\n')
    }

    /** Exports the Castle Realm diorama as a playable example game with a menu, settings and a walking hero. */
    private fun buildCastleRealm(p: Project): String {
        val player = p.all().firstOrNull { it.kind == "player" && it.active }
        val start = player?.pos ?: CastleDiorama.PLAYER_START
        val m = Mesh()
        for (f in CastleDiorama.faces()) m.face(f.pts, f.col, f.two, f.em)
        val sb = StringBuilder()
        sb.append("# Generated by RealScript Engine v2.4.0 for project ").append(p.name).append(" (").append(p.sceneName).append(")\n")
        sb.append("# Castle Realm: terraced cliffs, waterfalls, a stone tower, a castle gate, a stone bridge,\n")
        sb.append("# floating islands, pines, clouds and a hero with a sword.\n")
        sb.append("# WASD or arrows: walk. Esc: Main Menu with Play Game and Settings.\n")
        sb.append("title = \"Castle Realm\"\n")
        sb.append("width = 1000\nheight = 900\ngame = enabled\nmode = \"3d\"\nfullapp = true\nfps = 60\n")
        sb.append("background = \"#9ccfeb\"\nskytop = \"#9ccfeb\"\nskyhorizon = \"#cfe9f6\"\n\n")
        sb.append("px = ").append(fmt(start.x)).append("\npz = ").append(fmt(start.z)).append("\npy = ").append(fmt(CastleDiorama.GROUND_Y)).append("\n")
        sb.append("menu = 0\nsettings = 0\nhints = 1\nhint = 600\nbob = 0\nwalked = 0\nmoving = 0\n\n")
        sb.append("when game starts\n")
        sb.append("  say \"Castle Realm loaded.\"\n")
        sb.append("  say \"WASD or arrow keys to walk. Esc opens the menu.\"\n")
        sb.append("end\n\n")
        sb.append("every frame\n")
        sb.append(FRAME_LOGIC)
        sb.append("  camera(").append(castleCameraArgs()).append(")\n")
        appendBlock(sb, m.sb.toString(), "  ")
        val ry = (player?.rot?.y ?: 0.0) + 180.0
        appendBlock(sb, bodyOps(player ?: SceneObject("Player", "player"), "px", "py + bob", "pz", ry, true, "  ", null), "")
        sb.append(UI_DRAW)
        sb.append("end\n")
        return sb.toString()
    }

    /** Camera with the same view as the engine 3D view for the Castle diorama. */
    private fun castleCameraArgs(): String {
        val yaw = Math.toRadians(CastleDiorama.CAM_YAW); val pitch = Math.toRadians(CastleDiorama.CAM_PITCH)
        val fovScale = 0.866 / (0.5 / Math.tan(Math.toRadians(46.0 / 2.0)))
        val dist = CastleDiorama.CAM_DIST * fovScale
        val dir = Vec3(Math.sin(yaw) * Math.cos(pitch), Math.sin(pitch), Math.cos(yaw) * Math.cos(pitch))
        val target = CastleDiorama.CAM_TARGET
        val eye = target + dir * dist
        return "${fmt(eye.x)}, ${fmt(eye.y)}, ${fmt(eye.z)}, ${fmt(target.x)}, ${fmt(target.y)}, ${fmt(target.z)}"
    }

    /** Camera that gives the same view as the engine 3D view (fov 46 here, 60 in the game window). */
    private fun cameraArgs(): String {
        val yaw = Math.toRadians(21.0); val pitch = Math.toRadians(24.0)
        val fovScale = 0.866 / (0.5 / Math.tan(Math.toRadians(46.0 / 2.0)))
        // a little wider than the exact match so the whole island and bridge fit a 16:9 window
        val dist = 16.5 * fovScale * 1.24
        val dir = Vec3(Math.sin(yaw) * Math.cos(pitch), Math.sin(pitch), Math.cos(yaw) * Math.cos(pitch))
        val target = Vec3(0.0, 1.3, 0.5)
        val eye = target + dir * dist
        return "${fmt(eye.x)}, ${fmt(eye.y)}, ${fmt(eye.z)}, ${fmt(target.x)}, ${fmt(target.y)}, ${fmt(target.z)}"
    }

    /** Player and enemy body parts as rbox() commands, using the same part sizes as the engine view. */
    private fun bodyOps(o: SceneObject, xExpr: String, yExpr: String, zExpr: String, ry: Double, isPlayer: Boolean, indent: String, unused: String?): String {
        data class Part(val x: Double, val y: Double, val z: Double, val w: Double, val h: Double, val d: Double, val col: Color)
        val parts = ArrayList<Part>()
        fun add(x: Double, y: Double, z: Double, w: Double, h: Double, d: Double, col: Color) { parts.add(Part(x, y, z, w, h, d, col)) }
        if (isPlayer) {
            for (pt in HeroModel.PARTS) add(pt.x, pt.y, pt.z, pt.w, pt.h, pt.d, Color(pt.col))
        } else {
            val c = o.color
            add(-0.17, 0.32, 0.0, 0.24, 0.64, 0.26, Color(0x5d4a32))
            add(0.17, 0.32, 0.0, 0.24, 0.64, 0.26, Color(0x5d4a32))
            add(0.0, 0.9, 0.0, 0.64, 0.66, 0.4, c)
            add(0.0, 0.64, 0.02, 0.68, 0.14, 0.42, Color(0x6b4a2f))
            add(-0.42, 0.92, 0.0, 0.2, 0.56, 0.22, c.darken(0.9))
            add(0.42, 0.92, 0.04, 0.2, 0.56, 0.22, c.darken(0.9))
            add(0.0, 1.4, 0.02, 0.46, 0.44, 0.42, Color(0x74a85a))
            add(-0.12, 1.28, 0.22, 0.07, 0.16, 0.07, Color(0xf0ead6))
            add(0.12, 1.28, 0.22, 0.07, 0.16, 0.07, Color(0xf0ead6))
            add(0.6, 1.0, 0.2, 0.08, 1.2, 0.08, Color(0x6b4a2f))
            add(0.66, 1.5, 0.2, 0.35, 0.32, 0.1, Color(0x9aa3ad))
        }
        val sb = StringBuilder()
        val turn = fmt(((ry % 360.0) + 540.0) % 360.0 - 180.0)
        for (pt in parts) {
            val off = rotYs(Vec3(pt.x, pt.y, pt.z), ry)
            sb.append(indent).append("rbox(").append(addTo(xExpr, off.x)).append(", ").append(addTo(yExpr, off.y)).append(", ").append(addTo(zExpr, off.z))
                .append(", ").append(fmt(pt.w)).append(", ").append(fmt(pt.h)).append(", ").append(fmt(pt.d)).append(", ").append(turn)
                .append(", \"").append(hex(pt.col)).append("\")\n")
        }
        return sb.toString()
    }
    private fun addTo(expr: String, off: Double): String = when {
        off > 0.0005 -> "$expr + ${fmt(off)}"
        off < -0.0005 -> "$expr - ${fmt(-off)}"
        else -> expr
    }

    /** The geometry rules of the engine 3D view, written out as tri() and quad() commands. */
    private class World(val p: Project) {
        private val sun = SUN

        fun water(grounds: StringBuilder) {
            val wy = p.find("Water_Plane")?.pos?.y ?: -0.45
            val extent = 46.0; val n = 10
            val wc0 = Color(0x1d5f9a); val wc1 = Color(0x3a95cf)
            for (i in 0 until n) for (j in 0 until n) {
                val x0 = -extent + i * 2 * extent / n; val x1 = x0 + 2 * extent / n
                val z0 = -extent + j * 2 * extent / n; val z1 = z0 + 2 * extent / n
                val wave = 0.06 * Math.sin(x0 * 0.35 + z0 * 0.28)
                val far = ((i + j) / (2.0 * n)).coerceIn(0.0, 1.0)
                val base = Color(
                    (wc1.red + (wc0.red - wc1.red) * far).toInt().coerceIn(0, 255),
                    (wc1.green + (wc0.green - wc1.green) * far).toInt().coerceIn(0, 255),
                    (wc1.blue + (wc0.blue - wc1.blue) * far).toInt().coerceIn(0, 255))
                grounds.append("ground(${fmt(x0)}, ${fmt(z0)}, ${fmt(x1)}, ${fmt(z1)}, ${fmt(wy + wave)}, \"${hex(base)}\")\n")
            }
        }

        fun foam(m: Mesh, terr: SceneObject) {
            val wy = p.find("Water_Plane")?.pos?.y ?: -0.45
            val segs = 56
            var prevOuter: Vec3? = null; var prevInner: Vec3? = null
            for (i in 0..segs) {
                val ang = i.toDouble() / segs * Math.PI * 2
                val wob = 1.0 + 0.13 * Math.sin(3 * ang + 0.7) + 0.07 * Math.sin(5 * ang + 2.0) + 0.04 * Math.sin(8 * ang + 4.0)
                val rx = terr.scale.x; val rz = terr.scale.z
                val inner = Vec3(terr.pos.x + Math.cos(ang) * rx * wob * 0.95, wy + 0.02 + 0.02 * Math.sin(ang * 8), terr.pos.z + Math.sin(ang) * rz * wob * 0.95)
                val outer = Vec3(terr.pos.x + Math.cos(ang) * rx * wob * 1.06, wy + 0.03 + 0.02 * Math.sin(ang * 8), terr.pos.z + Math.sin(ang) * rz * wob * 1.06)
                if (prevOuter != null && prevInner != null) m.quad(prevInner, inner, outer, prevOuter, Color(0xbfe6fa), true, true)
                prevInner = inner; prevOuter = outer
            }
        }

        private fun terrainHeight(obj: SceneObject, u: Double, v: Double): Double {
            val ang = Math.atan2(v, u)
            val rd = Math.sqrt(u * u + v * v) * (1.0 + 0.13 * Math.sin(3 * ang + 0.7) + 0.07 * Math.sin(5 * ang + 2.0) + 0.04 * Math.sin(8 * ang + 4.0))
            if (rd >= 1.0) return 0.0
            val base = Math.pow(1.0 - rd * rd, 0.55) * 0.72
            val hills = 0.10 * Math.sin(u * 5.1 + 0.5) * Math.cos(v * 4.3) + 0.05 * Math.sin(u * 9 + v * 7)
            return (base + hills * (1.0 - rd)) * obj.scale.y
        }

        fun terrain(m: Mesh, o: SceneObject) {
            val n = 22
            fun wp(i: Int, j: Int): Vec3 {
                val u = -1.0 + 2.0 * i / n; val vv = -1.0 + 2.0 * j / n
                return Vec3(o.pos.x + u * o.scale.x, o.pos.y + terrainHeight(o, u, vv), o.pos.z + vv * o.scale.z)
            }
            fun inside(u: Double, vv: Double): Boolean {
                val ang = Math.atan2(vv, u)
                val rd = Math.sqrt(u * u + vv * vv) * (1.0 + 0.13 * Math.sin(3 * ang + 0.7) + 0.07 * Math.sin(5 * ang + 2.0) + 0.04 * Math.sin(8 * ang + 4.0))
                return rd < 1.0
            }
            val sand = Color(0xe3cf93); val grass = Color(0x7dbd58); val grassDark = Color(0x5fa348); val cliff = Color(0xa08a6e)
            for (i in 0 until n) for (j in 0 until n) {
                val u0 = -1.0 + 2.0 * i / n; val v0 = -1.0 + 2.0 * j / n
                val u1 = -1.0 + 2.0 * (i + 1) / n; val v1 = -1.0 + 2.0 * (j + 1) / n
                if (!(inside(u0, v0) && inside(u0, v1) && inside(u1, v1) && inside(u1, v0))) continue
                val a = wp(i, j); val b = wp(i, j + 1); val c = wp(i + 1, j + 1); val d = wp(i + 1, j)
                val u = -1.0 + 2.0 * (i + 0.5) / n; val vv = -1.0 + 2.0 * (j + 0.5) / n
                val ang = Math.atan2(vv, u)
                val rd = Math.sqrt(u * u + vv * vv) * (1.0 + 0.13 * Math.sin(3 * ang + 0.7) + 0.07 * Math.sin(5 * ang + 2.0) + 0.04 * Math.sin(8 * ang + 4.0))
                val nrm = cross3(b - a, d - a); val l = nrm.length()
                val shadeN = if (l < 1e-9) 1.0 else Math.abs(nrm.y / l)
                var base = if (rd > 0.80) sand else if (rd > 0.66) blend(grass, sand, (rd - 0.66) / 0.14) else blend(grassDark, grass, (Math.sin(u * 3.1 + vv * 2.3) + 1) / 2)
                if (shadeN < 0.62) base = blend(base, cliff, 0.7)
                m.quad(a, b, c, d, base, true)
            }
            val segs = 72
            var prev: Vec3? = null
            for (i in 0..segs) {
                val ang = i.toDouble() / segs * Math.PI * 2
                val wob = 1.0 + 0.13 * Math.sin(3 * ang + 0.7) + 0.07 * Math.sin(5 * ang + 2.0) + 0.04 * Math.sin(8 * ang + 4.0)
                val top = Vec3(o.pos.x + Math.cos(ang) * o.scale.x * wob * 0.985, o.pos.y + 0.02, o.pos.z + Math.sin(ang) * o.scale.z * wob * 0.985)
                val bot = Vec3(top.x, -0.6, top.z)
                if (prev != null) m.quad(prev, Vec3(prev.x, -0.6, prev.z), bot, top, Color(0xc9b282), true)
                prev = top
            }
        }

        fun boxFaces(m: Mesh, center: Vec3, size: Vec3, rot: Vec3, col: Color, two: Boolean = false) {
            val hx = size.x / 2; val hy = size.y / 2; val hz = size.z / 2
            fun pt(x: Double, y: Double, z: Double): Vec3 = center + rotAlls(Vec3(x * hx, y * hy, z * hz), rot)
            val p000 = pt(-1.0, -1.0, -1.0); val p100 = pt(1.0, -1.0, -1.0); val p110 = pt(1.0, 1.0, -1.0); val p010 = pt(-1.0, 1.0, -1.0)
            val p001 = pt(-1.0, -1.0, 1.0); val p101 = pt(1.0, -1.0, 1.0); val p111 = pt(1.0, 1.0, 1.0); val p011 = pt(-1.0, 1.0, 1.0)
            m.quad(p001, p101, p111, p011, col.lighten(1.06), two)
            m.quad(p100, p000, p010, p110, col.darken(0.86), two)
            m.quad(p101, p100, p110, p111, col.darken(0.92), two)
            m.quad(p000, p001, p011, p010, col.darken(0.80), two)
            m.quad(p011, p111, p110, p010, col.lighten(1.16), two)
            m.quad(p000, p100, p101, p001, col.darken(0.7), two)
        }

        private fun cone(m: Mesh, base: Vec3, radius: Double, height: Double, seg: Int, col: Color, rotY: Double = 0.0) {
            val apex = base + Vec3(0.0, height, 0.0)
            var prev: Vec3? = null
            for (i in 0..seg) {
                val a = i.toDouble() / seg * Math.PI * 2 + Math.toDegrees(rotY)
                val pt = base + rotYs(Vec3(Math.cos(a) * radius, 0.0, Math.sin(a) * radius), rotY)
                if (prev != null) m.tri(prev, pt, apex, col, true)
                prev = pt
            }
        }

        fun rocks(m: Mesh, o: SceneObject) {
            val base = o.pos; val s = o.scale
            val spots = listOf(Triple(-0.5, 0.0, 0.8), Triple(0.6, 0.3, 0.55), Triple(0.0, -0.5, 0.7), Triple(0.9, -0.4, 0.4))
            for ((idx, sp) in spots.withIndex()) {
                val c = Vec3(base.x + sp.first * s.x * 1.6, base.y + sp.third * s.y * 0.55, base.z + sp.second * s.z * 1.8)
                boxFaces(m, c, Vec3(sp.third * 1.2 * s.x, sp.third * 1.3 * s.y, sp.third * 1.1 * s.z), Vec3(12.0 * idx, 30.0 * idx, 8.0), o.color.lighten(0.95 + idx * 0.06))
                boxFaces(m, c + Vec3(0.0, 0.02, 0.0), Vec3(sp.third * 0.8 * s.x, sp.third * 1.5 * s.y, sp.third * 0.75 * s.z), Vec3(20.0, 15.0 + idx * 20, 14.0), o.color.lighten(1.12))
            }
        }

        fun trees(m: Mesh, o: SceneObject) {
            val s = o.scale
            val spots = listOf(Pair(-1.4, -0.4), Pair(-0.5, -1.0), Pair(0.6, -0.5), Pair(1.5, 0.1), Pair(-0.8, 0.6), Pair(0.4, 0.7), Pair(2.4, -0.7), Pair(-2.2, 0.2))
            for ((i, sp) in spots.withIndex()) {
                val base = Vec3(o.pos.x + sp.first * s.x, o.pos.y, o.pos.z + sp.second * s.z)
                boxFaces(m, base + Vec3(0.0, 0.42 * s.y, 0.0), Vec3(0.26 * s.x, 0.85 * s.y, 0.26 * s.z), Vec3(0.0, i * 25.0, 0.0), Color(0x7c5a3a))
                val green = if (i % 2 == 0) Color(0x3f9048) else Color(0x4ca356)
                cone(m, base + Vec3(0.0, 0.75 * s.y, 0.0), 0.82 * s.x, 1.05 * s.y, 8, green, i * 0.4)
                cone(m, base + Vec3(0.0, 1.35 * s.y, 0.0), 0.62 * s.x, 0.95 * s.y, 8, green.lighten(1.1), i * 0.7)
                cone(m, base + Vec3(0.0, 1.9 * s.y, 0.0), 0.4 * s.x, 0.8 * s.y, 8, green.lighten(1.2), i * 1.1)
            }
        }

        fun sphere(m: Mesh, o: SceneObject) {
            val rx = 0.5 * o.scale.x; val ry = 0.5 * o.scale.y; val rz = 0.5 * o.scale.z
            val latN = 7; val lonN = 12
            fun pt(i: Int, j: Int): Vec3 {
                val theta = Math.PI * i / latN; val phi = 2.0 * Math.PI * j / lonN
                val pnt = Vec3(Math.sin(theta) * Math.cos(phi) * rx, Math.cos(theta) * ry, Math.sin(theta) * Math.sin(phi) * rz)
                return o.pos + rotYs(rotXs(rotZs(pnt, o.rot.z), o.rot.x), o.rot.y)
            }
            for (i in 0 until latN) for (j in 0 until lonN) {
                val a = pt(i, j); val b = pt(i + 1, j); val c2 = pt(i + 1, j + 1); val d2 = pt(i, j + 1)
                if (i == 0) m.tri(a, b, c2, o.color, true)
                else if (i == latN - 1) m.tri(a, c2, d2, o.color, true)
                else m.quad(a, b, c2, d2, o.color, true)
            }
        }

        fun model(m: Mesh, o: SceneObject) {
            val def = p.models[o.model]
            if (def == null || def.verts.isEmpty() || def.faces.isEmpty()) {
                boxFaces(m, o.pos, Vec3(o.scale.x.coerceAtLeast(0.4), o.scale.y.coerceAtLeast(0.4), o.scale.z.coerceAtLeast(0.4)), o.rot, o.color)
                return
            }
            val wp = Array(def.verts.size) { i ->
                val v = def.verts[i]
                val sp = Vec3(v.x * o.scale.x, v.y * o.scale.y, v.z * o.scale.z)
                o.pos + rotYs(rotXs(rotZs(sp, o.rot.z), o.rot.x), o.rot.y)
            }
            for (f in def.faces) {
                if (f.size == 3 && f.all { it in wp.indices }) m.tri(wp[f[0]], wp[f[1]], wp[f[2]], o.color, true)
                else if (f.size == 4 && f.all { it in wp.indices }) m.quad(wp[f[0]], wp[f[1]], wp[f[2]], wp[f[3]], o.color, true)
                else if (f.size > 4 && f.all { it in wp.indices }) for (k in 1 until f.size - 1) m.tri(wp[f[0]], wp[f[k]], wp[f[k + 1]], o.color, true)
            }
        }

        fun coin(m: Mesh, o: SceneObject) {
            val r = 0.55 * o.scale.x
            val th = 0.14 * o.scale.x
            val ry = o.rot.y
            val c = o.pos
            val seg = 12
            val gold = o.color
            val bright = Color(0xffd35e); val dark = Color(0xc88f1e)
            val rotPts = Array(seg) { i ->
                val a = i.toDouble() / seg * Math.PI * 2
                rotYs(Vec3(Math.cos(a) * r, Math.sin(a) * r, 0.0), ry)
            }
            val front = Vec3(0.0, 0.0, th / 2); val back = Vec3(0.0, 0.0, -th / 2)
            for (i in 0 until seg) {
                val p0 = rotPts[i]; val p1 = rotPts[(i + 1) % seg]
                m.tri(c + front, c + p0 + front, c + p1 + front, bright, true)
                m.tri(c + back, c + p0 + back, c + p1 + back, gold, true)
                m.quad(c + p0 + back, c + p1 + back, c + p1 + front, c + p0 + front, dark, true)
            }
        }

        fun bridge(m: Mesh, terr: SceneObject) {
            val zc = terr.pos.z + 3.4; val y = 1.15
            val wood = Color(0xa9814f); val woodDark = Color(0x7d5c36)
            var x = terr.scale.x * 0.72
            while (x < terr.scale.x + 3.6) {
                boxFaces(m, Vec3(x, y - 0.25 + 0.02 * Math.sin(x * 2.2), zc), Vec3(0.62, 0.1, 1.25), Vec3(0.0, 0.0, 2.0 * Math.sin(x * 1.7)), if (((x * 10).toInt() % 2) == 0) wood else wood.lighten(1.08))
                x += 0.66
            }
            val endX = terr.scale.x + 3.4
            for (px in listOf(terr.scale.x * 0.78, terr.scale.x * 1.35, endX)) for (pz in listOf(zc - 0.62, zc + 0.62)) {
                boxFaces(m, Vec3(px, y + 0.15, pz), Vec3(0.14, 1.2, 0.14), Vec3(), woodDark)
            }
            for (pz in listOf(zc - 0.62, zc + 0.62)) {
                val a = Vec3(terr.scale.x * 0.78, y + 0.43, pz); val b = Vec3(endX, y + 0.43, pz)
                val n = 12
                for (i in 0 until n) {
                    val t0 = i / n.toDouble(); val t1 = (i + 1) / n.toDouble()
                    val pnt = Vec3(a.x + (b.x - a.x) * (t0 + t1) / 2, a.y, a.z)
                    val py = pnt.y - 0.12 * Math.sin(Math.PI * i / n)
                    m.quad(Vec3(pnt.x - 0.09, py, pz), Vec3(pnt.x + 0.09, py, pz), Vec3(pnt.x + 0.09, py + 0.07, pz), Vec3(pnt.x - 0.09, py + 0.07, pz), Color(0xcbb185), true)
                }
            }
        }

        fun arch(m: Mesh, terr: SceneObject) {
            val bx = terr.pos.x - 3.2; val bz = terr.pos.z - 3.0
            val stone = Color(0x9b978c)
            val y = 1.0
            boxFaces(m, Vec3(bx - 0.85, y + 0.7, bz), Vec3(0.5, 1.5, 0.55), Vec3(), stone)
            boxFaces(m, Vec3(bx + 0.85, y + 0.7, bz), Vec3(0.5, 1.5, 0.55), Vec3(), stone.lighten(1.06))
            boxFaces(m, Vec3(bx, y + 1.62, bz), Vec3(2.4, 0.48, 0.62), Vec3(), stone.lighten(1.12))
            boxFaces(m, Vec3(bx, y + 1.95, bz), Vec3(1.5, 0.24, 0.6), Vec3(), stone.lighten(1.2))
            boxFaces(m, Vec3(bx - 1.05, y + 0.25, bz), Vec3(0.35, 0.5, 0.6), Vec3(), stone.darken(0.92))
            boxFaces(m, Vec3(bx + 1.05, y + 0.25, bz), Vec3(0.35, 0.5, 0.6), Vec3(), stone.darken(0.92))
        }
    }
}
