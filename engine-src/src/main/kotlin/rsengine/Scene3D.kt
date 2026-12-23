package rsengine

import java.awt.*
import java.awt.event.*
import java.awt.geom.*
import javax.swing.JComponent
import javax.swing.SwingUtilities
import javax.swing.Timer

private fun v(x: Double, y: Double, z: Double) = Vec3(x, y, z)
private fun Vec3.dot(o: Vec3) = x * o.x + y * o.y + z * o.z
private fun Vec3.cross(o: Vec3) = Vec3(y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x)
private fun Vec3.norm(): Vec3 { val l = length(); return if (l < 1e-9) Vec3(0.0, 1.0, 0.0) else Vec3(x / l, y / l, z / l) }
private fun Vec3.lerp(o: Vec3, t: Double) = Vec3(x + (o.x - x) * t, y + (o.y - y) * t, z + (o.z - z) * t)

private fun rotY(p: Vec3, deg: Double): Vec3 {
    val a = Math.toRadians(deg); val c = Math.cos(a); val s = Math.sin(a)
    return Vec3(p.x * c + p.z * s, p.y, -p.x * s + p.z * c)
}
private fun rotX(p: Vec3, deg: Double): Vec3 {
    val a = Math.toRadians(deg); val c = Math.cos(a); val s = Math.sin(a)
    return Vec3(p.x, p.y * c - p.z * s, p.y * s + p.z * c)
}
private fun rotZ(p: Vec3, deg: Double): Vec3 {
    val a = Math.toRadians(deg); val c = Math.cos(a); val s = Math.sin(a)
    return Vec3(p.x * c - p.y * s, p.x * s + p.y * c, p.z)
}
private fun rotAll(p: Vec3, r: Vec3) = rotY(rotX(rotZ(p, r.z), r.x), r.y)

private class Face(val pts: Array<Vec3>, val color: Color, val twoSided: Boolean = false, val emissive: Boolean = false)

/** The 3D scene view. Draws the island world with a software renderer and edits the scene. */
class SceneView(val state: AppState) : JComponent() {
    private var yaw = 21.0
    private var pitch = 24.0
    private var dist = 16.5
    private var target = Vec3(0.0, 1.3, 0.5)
    private var dragMode = 0 // 0 none, 1 orbit, 2 pan, 3 2D drag, 4 right-button look, 5 object drag
    private var dragAxis: String? = null
    private var hoverAxis: String? = null
    private var dragAxisScreenX = 1.0
    private var dragAxisScreenY = 0.0
    private var dragAxisPixels = 40.0
    private var dragAxisWorld = 1.5
    private var testHook: ((SceneObject, String) -> Unit)? = null
    private var moved = false
    private var lastX = 0; private var lastY = 0
    private var pressX = 0; private var pressY = 0
    private var velY = 0.0
    private var grounded = true
    private var playerAngle = 0.0
    private val keys = HashSet<Int>()
    private var clock = 0.0
    private var animTimer: Timer? = null
    private var savedScene: List<SceneObject>? = null
    private var savedScore = 0

    // hover / toolbar hit areas
    private var hoverLabel: String? = null
    var onRunPreview: () -> Unit = {}
    var onOpenScript: (String) -> Unit = {}

    init {
        isOpaque = true
        isFocusable = true
        preferredSize = Dimension(760, 360)
        addMouseListener(object : MouseAdapter() {
            override fun mousePressed(e: MouseEvent) {
                requestFocusInWindow()
                lastX = e.x; lastY = e.y; pressX = e.x; pressY = e.y; moved = false
                if (state.mode2d) {
                    handle2DClick(e.x, e.y, false)
                    if (e.button == MouseEvent.BUTTON1) dragMode = 3
                    return
                }
                when (e.button) {
                    MouseEvent.BUTTON3 -> dragMode = 4          // right button: look around with the camera
                    MouseEvent.BUTTON2 -> dragMode = 2          // middle button: pan
                    MouseEvent.BUTTON1 -> {
                        val o = state.selected
                        val ax = if (o != null && state.gizmos && !state.playing) gizmoAxisAt(e.x, e.y) else null
                        if (o != null && ax != null) {
                            val geo = gizmoFor(camera() ?: return, o)
                            val ga = geo?.second?.firstOrNull { it.label == ax }
                            if (geo != null && ga != null) {
                                val vx = ga.screen.x - geo.first.x; val vy = ga.screen.y - geo.first.y
                                val len = Math.hypot(vx, vy).coerceAtLeast(1.0)
                                dragMode = 6
                                dragAxis = ax
                                dragAxisScreenX = vx / len; dragAxisScreenY = vy / len
                                dragAxisPixels = len; dragAxisWorld = ga.worldLen
                                state.select(o)
                            }
                        } else {
                            val hit = pickAt(e.x, e.y)
                            if (hit != null && state.playing.not()) {
                                state.select(hit)
                                dragMode = 5                    // drag the object with the active tool
                            } else dragMode = 1                 // empty space: orbit the camera
                        }
                    }
                    else -> dragMode = 0
                }
            }
            override fun mouseReleased(e: MouseEvent) {
                if (state.mode2d) { dragMode = 0; return }
                if ((dragMode == 5 || dragMode == 6) && moved) state.onProjectChanged()
                else if (dragMode == 1 && !moved) pick(e.x, e.y)
                dragMode = 0; dragAxis = null; moved = false
                repaint()
            }
            override fun mouseClicked(e: MouseEvent) {
                if (e.clickCount == 2 && e.button == MouseEvent.BUTTON1) {
                    val sel = state.selected
                    if (sel != null && sel.script != null && state.project.scripts.containsKey(sel.script)) state.openScript(sel.script!!)
                }
            }
        })
        addMouseMotionListener(object : MouseAdapter() {
            override fun mouseDragged(e: MouseEvent) {
                val dx = e.x - lastX; val dy = e.y - lastY
                lastX = e.x; lastY = e.y
                if (dx != 0 || dy != 0) moved = true
                if (state.mode2d && dragMode == 3) { handle2DClick(e.x, e.y, true); state.onRepaint(); return }
                when (dragMode) {
                    1, 4 -> { // orbit (left on empty) and look around (right button held)
                        yaw -= dx * 0.45
                        pitch = (pitch + dy * 0.35).coerceIn(4.0, 85.0)
                    }
                    5 -> {
                        val sel = state.selected
                        if (sel != null) {
                            when (state.tool) {
                                Tool.MOVE -> {
                                    val s = (dist * 0.0016).coerceIn(0.01, 0.2)
                                    val a = Math.toRadians(yaw)
                                    sel.pos.x += (dx * Math.cos(a) + dy * Math.sin(a)) * s
                                    sel.pos.z += (-dx * Math.sin(a) + dy * Math.cos(a)) * s
                                    if (state.gridSnap) { sel.pos.x = Math.round(sel.pos.x * 2) / 2.0; sel.pos.z = Math.round(sel.pos.z * 2) / 2.0 }
                                }
                                Tool.ROTATE -> sel.rot.y += dx * 0.7
                                Tool.SCALE -> { val f = (1.0 + dx * 0.006).coerceIn(0.5, 1.5); sel.scale.x *= f; sel.scale.y *= f; sel.scale.z *= f }
                            }
                            state.project.dirty = true; state.onRepaint()
                        }
                    }
                    6 -> {
                        // drag along one gizmo axis arrow (X, Y or Z)
                        val sel = state.selected
                        val ax = dragAxis
                        if (sel != null && ax != null) {
                            val proj = dx * dragAxisScreenX + dy * dragAxisScreenY
                            when (state.tool) {
                                Tool.MOVE -> {
                                    val delta = proj / dragAxisPixels * dragAxisWorld
                                    when (ax) {
                                        "X" -> sel.pos.x += delta
                                        "Y" -> sel.pos.y += delta
                                        "Z" -> sel.pos.z += delta
                                    }
                                    if (state.gridSnap) {
                                        when (ax) {
                                            "X" -> sel.pos.x = Math.round(sel.pos.x * 2) / 2.0
                                            "Y" -> sel.pos.y = Math.round(sel.pos.y * 2) / 2.0
                                            "Z" -> sel.pos.z = Math.round(sel.pos.z * 2) / 2.0
                                        }
                                    }
                                }
                                Tool.ROTATE -> {
                                    var d = proj * 0.8
                                    val before = when (ax) { "X" -> sel.rot.x; "Y" -> sel.rot.y; else -> sel.rot.z }
                                    if (state.gridSnap) d = Math.round((before + d) / 15.0) * 15.0 - before
                                    when (ax) {
                                        "X" -> sel.rot.x += d
                                        "Y" -> sel.rot.y += d
                                        "Z" -> sel.rot.z += d
                                    }
                                }
                                Tool.SCALE -> {
                                    val f = (1.0 + proj * 0.012).coerceIn(0.5, 1.5)
                                    when (ax) {
                                        "X" -> sel.scale.x = (sel.scale.x * f).coerceIn(0.1, 10.0)
                                        "Y" -> sel.scale.y = (sel.scale.y * f).coerceIn(0.1, 10.0)
                                        "Z" -> sel.scale.z = (sel.scale.z * f).coerceIn(0.1, 10.0)
                                    }
                                }
                            }
                            testHook?.invoke(sel, ax)
                            state.project.dirty = true; state.onRepaint()
                        }
                    }
                    2 -> {
                        val a = Math.toRadians(yaw)
                        target.x -= (Math.cos(a) * dx - Math.sin(a) * dy * 0.6) * dist * 0.0016
                        target.z += (Math.sin(a) * dx + Math.cos(a) * dy * 0.6) * dist * 0.0016
                        target.y = target.y.coerceIn(-2.0, 12.0)
                    }
                }
                repaint()
            }
        })
        addMouseMotionListener(object : MouseAdapter() {
            override fun mouseMoved(e: MouseEvent) {
                if (state.mode2d || state.playing) { if (hoverAxis != null) { hoverAxis = null; cursor = Cursor.getDefaultCursor() }; return }
                val ax = if (state.gizmos && state.selected != null) gizmoAxisAt(e.x, e.y) else null
                if (ax != hoverAxis) {
                    hoverAxis = ax
                    cursor = if (ax != null) Cursor.getPredefinedCursor(Cursor.HAND_CURSOR) else Cursor.getDefaultCursor()
                    repaint()
                }
            }
        })
        addMouseWheelListener { e ->
            dist = (dist * (1.0 + e.preciseWheelRotation * 0.09)).coerceIn(6.0, 70.0)
            repaint()
        }
        addKeyListener(object : KeyAdapter() {
            override fun keyPressed(e: KeyEvent) {
                keys.add(e.keyCode)
                if (state.playing) {
                    if (e.keyCode == KeyEvent.VK_ESCAPE) { stopPlay(); return }
                    if (e.keyCode == KeyEvent.VK_SPACE && grounded && !state.paused) { velY = 6.8; grounded = false }
                } else {
                    when (e.keyCode) {
                        KeyEvent.VK_W, KeyEvent.VK_UP -> target.z -= 0.6
                        KeyEvent.VK_S, KeyEvent.VK_DOWN -> target.z += 0.6
                        KeyEvent.VK_A, KeyEvent.VK_LEFT -> target.x -= 0.6
                        KeyEvent.VK_D, KeyEvent.VK_RIGHT -> target.x += 0.6
                        KeyEvent.VK_Q -> pitch = (pitch + 3).coerceAtMost(78.0)
                        KeyEvent.VK_E -> pitch = (pitch - 3).coerceAtLeast(6.0)
                    }
                    repaint()
                }
            }
            override fun keyReleased(e: KeyEvent) { keys.remove(e.keyCode) }
        })
    }

    // ---- scene view toolbar: [2D] [3D] ... [Move][Rotate][Scale][Local]  Grid Snap 0.5  Perspective  Shaded  Gizmos ----
    private val tbButtons = ArrayList<Pair<Rectangle, String>>()
    private fun toolbarHit(x: Int, y: Int): Boolean {
        tbButtons.clear()
        return false
    }
    private fun toolbarLabelAt(x: Int, y: Int): String? = null

    fun resetCamera() {
        yaw = 21.0; pitch = 24.0; dist = 16.5; target = Vec3(0.0, 1.3, 0.5); repaint()
    }

    /** Game keys while play mode runs, even if another panel has the focus. */
    fun globalKey(e: KeyEvent): Boolean {
        if (!state.playing) return false
        val c = e.keyCode
        val gameKey = c == KeyEvent.VK_ESCAPE || c == KeyEvent.VK_SPACE || c in intArrayOf(KeyEvent.VK_W, KeyEvent.VK_A, KeyEvent.VK_S, KeyEvent.VK_D, KeyEvent.VK_UP, KeyEvent.VK_DOWN, KeyEvent.VK_LEFT, KeyEvent.VK_RIGHT)
        when (e.id) {
            KeyEvent.KEY_PRESSED -> {
                if (c == KeyEvent.VK_ESCAPE) { stopPlay(); return true }
                keys.add(c)
                if (c == KeyEvent.VK_SPACE && grounded && !state.paused) { velY = 6.8; grounded = false }
            }
            KeyEvent.KEY_RELEASED -> keys.remove(c)
        }
        return gameKey
    }

    fun startPlay() {
        if (state.playing) return
        savedScene = state.project.roots.map { it.copy() }
        savedScore = state.score
        state.playing = true; state.paused = false; state.simTime = 0.0; velY = 0.0; grounded = true
        state.project.find("Player")?.let { it.pos.y = 1.25 }
        state.log("[Engine] Play mode started. WASD to move, Space to jump, Esc to stop.")
        state.onRepaint(); requestFocusInWindow()
        (SwingUtilities.getWindowAncestor(this) as? java.awt.Window)?.toFront()
        if (animTimer == null) {
            animTimer = Timer(16) { tick() }
            animTimer!!.start()
        }
        onSceneChanged()
    }

    fun pausePlay() {
        if (!state.playing) return
        state.paused = !state.paused
        state.log(if (state.paused) "[Engine] Play mode paused." else "[Engine] Play mode resumed.")
        state.onRepaint()
    }

    fun stepPlay() {
        if (!state.playing) { state.paused = true; state.playing = true; state.simTime = 0.0; requestFocusInWindow(); state.onRepaint(); return }
        state.paused = true
        tick(0.016)
        state.onRepaint()
    }

    fun stopPlay() {
        if (!state.playing && savedScene == null) return
        state.playing = false; state.paused = false
        animTimer?.stop()
        savedScene?.let { snap ->
            state.project.roots.clear(); state.project.roots.addAll(snap)
            state.selected = state.project.find(state.selected?.name ?: "")
        }
        savedScene = null
        state.score = savedScore
        state.log("[Engine] Play mode stopped. Scene restored.")
        state.onProjectChanged(); state.onRepaint()
    }

    private fun onSceneChanged() { state.onProjectChanged() }

    private fun tick(dt0: Double = 0.016) {
        if (!state.playing || state.paused) return
        val dt = dt0.coerceAtMost(0.05)
        state.simTime += dt
        val proj = state.project
        val player = proj.find("Player")
        if (player != null) {
            var mx = 0.0; var mz = 0.0
            if (keys.contains(KeyEvent.VK_A) || keys.contains(KeyEvent.VK_LEFT)) mx -= 1.0
            if (keys.contains(KeyEvent.VK_D) || keys.contains(KeyEvent.VK_RIGHT)) mx += 1.0
            if (keys.contains(KeyEvent.VK_W) || keys.contains(KeyEvent.VK_UP)) mz -= 1.0
            if (keys.contains(KeyEvent.VK_S) || keys.contains(KeyEvent.VK_DOWN)) mz += 1.0
            if (mx != 0.0 || mz != 0.0) {
                val a = Math.toRadians(yaw)
                val wx = mx * Math.cos(a) - mz * Math.sin(a)
                val wz = mx * Math.sin(a) + mz * Math.cos(a)
                val l = Math.sqrt(wx * wx + wz * wz).coerceAtLeast(1e-6)
                val sp = if (player.scriptSpeed > 0) player.scriptSpeed else 8.5
                player.pos.x += wx / l * sp * dt
                player.pos.z += wz / l * sp * dt
                playerAngle = Math.toDegrees(Math.atan2(wx, wz))
                player.rot.y = playerAngle
            }
            velY -= 9.81 * dt * 1.6
            player.pos.y += velY * dt
            val ground = 1.25
            if (player.pos.y <= ground) { player.pos.y = ground; velY = 0.0; grounded = true }
            // collect coins
            for (o in proj.all()) {
                if (o.kind == "coin" && o.active) {
                    val d = Math.sqrt((o.pos.x - player.pos.x) * (o.pos.x - player.pos.x) + (o.pos.z - player.pos.z) * (o.pos.z - player.pos.z))
                    if (d < 1.15 && Math.abs(o.pos.y - player.pos.y) < 2.0) {
                        o.active = false; state.score += 1
                        state.log("[Game] Coin collected! Score: ${state.score}")
                        state.onProjectChanged()
                    }
                }
            }
            if (player.pos.y < -1.0) { player.pos.x = 0.0; player.pos.y = 1.25; player.pos.z = 0.6; velY = 0.0 }
        }
        proj.find("Enemy_Orc_01")?.let { orc ->
            orc.pos.x = 4.6 + Math.sin(state.simTime * 0.9) * 1.2
            orc.rot.y = if (Math.cos(state.simTime * 0.9) >= 0) 90.0 else -90.0
        }
        repaint()
    }

    private fun pickAt(sx: Int, sy: Int): SceneObject? {
        val cam = camera() ?: return null
        var best: SceneObject? = null; var bestD = Double.MAX_VALUE
        for (o in state.project.all()) {
            if (o.kind == "folder" || !o.active) continue
            val p = project(cam, o.pos) ?: continue
            val r = Math.hypot((p.x - sx).toDouble(), (p.y - sy).toDouble())
            val hitR = when (o.kind) { "player", "enemy" -> 34.0; "coin", "sphere" -> 22.0; "camera", "light", "spawn" -> 26.0; "terrain", "water" -> 28.0; else -> 30.0 }
            if (r < hitR && p.z < bestD) { best = o; bestD = p.z }
        }
        return best
    }
    private fun pick(sx: Int, sy: Int) {
        val best = pickAt(sx, sy)
        state.select(best)
        if (best != null) state.onStatus("Selected: ${best.name}")
    }

    private class Cam(val eye: Vec3, val right: Vec3, val up: Vec3, val fwd: Vec3, val focal: Double, val cx: Double, val cy: Double)
    private class P(val x: Double, val y: Double, val z: Double)
    private fun camera(): Cam? {
        if (width < 20 || height < 20) return null
        val a = Math.toRadians(yaw); val b = Math.toRadians(pitch)
        val dir = Vec3(Math.sin(a) * Math.cos(b), Math.sin(b), Math.cos(a) * Math.cos(b))
        val eye = target + dir * dist
        val fwd = (target - eye).norm()
        val right = fwd.cross(Vec3(0.0, 1.0, 0.0)).norm()
        val up = right.cross(fwd).norm()
        val fov = Math.toRadians(46.0)
        val focal = (height / 2.0) / Math.tan(fov / 2)
        return Cam(eye, right, up, fwd, focal, width / 2.0, height / 2.0 + 12)
    }
    private fun project(c: Cam, p: Vec3): P? {
        val d = p - c.eye
        val cz = d.dot(c.fwd)
        if (cz < 0.15) return null
        val cx = d.dot(c.right); val cy = d.dot(c.up)
        return P(c.cx + cx * c.focal / cz, c.cy - cy * c.focal / cz, cz)
    }

    // ---- geometry helpers ----
    private val faces = ArrayList<Face>()
    private val sun = Vec3(0.45, 0.8, 0.35).norm()
    private val horizon = Color(0xcfe6f7)

    private fun addQuad(a: Vec3, b: Vec3, c: Vec3, d: Vec3, col: Color, two: Boolean = false, emissive: Boolean = false) {
        faces.add(Face(arrayOf(a, b, c, d), col, two, emissive))
    }
    private fun addTri(a: Vec3, b: Vec3, c: Vec3, col: Color, two: Boolean = false, emissive: Boolean = false) {
        faces.add(Face(arrayOf(a, b, c), col, two, emissive))
    }
    private fun boxFaces(center: Vec3, size: Vec3, rot: Vec3, col: Color, two: Boolean = false) {
        val hx = size.x / 2; val hy = size.y / 2; val hz = size.z / 2
        fun pt(x: Double, y: Double, z: Double): Vec3 = center + rotAll(Vec3(x * hx, y * hy, z * hz), rot)
        val p000 = pt(-1.0, -1.0, -1.0); val p100 = pt(1.0, -1.0, -1.0); val p110 = pt(1.0, 1.0, -1.0); val p010 = pt(-1.0, 1.0, -1.0)
        val p001 = pt(-1.0, -1.0, 1.0); val p101 = pt(1.0, -1.0, 1.0); val p111 = pt(1.0, 1.0, 1.0); val p011 = pt(-1.0, 1.0, 1.0)
        addQuad(p001, p101, p111, p011, col.lighten(1.06), two)   // +z
        addQuad(p100, p000, p010, p110, col.darken(0.86), two)    // -z
        addQuad(p101, p100, p110, p111, col.darken(0.92), two)    // +x
        addQuad(p000, p001, p011, p010, col.darken(0.80), two)    // -x
        addQuad(p011, p111, p110, p010, col.lighten(1.16), two)   // +y top
        addQuad(p000, p100, p101, p001, col.darken(0.7), two)     // -y
    }
    private fun Color.darken(f: Double) = Color((red * f).toInt().coerceIn(0, 255), (green * f).toInt().coerceIn(0, 255), (blue * f).toInt().coerceIn(0, 255), alpha)
    private fun Color.lighten(f: Double) = Color((red * f).toInt().coerceIn(0, 255), (green * f).toInt().coerceIn(0, 255), (blue * f).toInt().coerceIn(0, 255), alpha)

    private fun cone(base: Vec3, radius: Double, height: Double, seg: Int, col: Color, rotY: Double = 0.0) {
        val apex = base + Vec3(0.0, height, 0.0)
        var prev: Vec3? = null
        for (i in 0..seg) {
            val a = i.toDouble() / seg * Math.PI * 2 + Math.toDegrees(rotY)
            val p = base + rotY(Vec3(Math.cos(a) * radius, 0.0, Math.sin(a) * radius), rotY)
            if (prev != null) addTri(prev, p, apex, col, true)
            prev = p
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

    private fun buildWorld() {
        faces.clear()
        val proj = state.project
        val t = state.simTime
        // Water plane (y = -0.45)
        val waterObj = proj.find("Water_Plane")
        val wy = waterObj?.pos?.y ?: -0.45
        val extent = 46.0
        val N = 10
        val wc0 = Color(0x1d5f9a); val wc1 = Color(0x3a95cf)
        for (i in 0 until N) for (j in 0 until N) {
            val x0 = -extent + i * 2 * extent / N; val x1 = x0 + 2 * extent / N
            val z0 = -extent + j * 2 * extent / N; val z1 = z0 + 2 * extent / N
            val wave = 0.06 * Math.sin(x0 * 0.35 + z0 * 0.28 + t * 1.6)
            val far = ((i + j) / (2.0 * N)).coerceIn(0.0, 1.0)
            val base = Color(
                (wc1.red + (wc0.red - wc1.red) * far).toInt().coerceIn(0, 255),
                (wc1.green + (wc0.green - wc1.green) * far).toInt().coerceIn(0, 255),
                (wc1.blue + (wc0.blue - wc1.blue) * far).toInt().coerceIn(0, 255))
            addQuad(Vec3(x0, wy + wave, z0), Vec3(x0, wy + wave, z1), Vec3(x1, wy + wave, z1), Vec3(x1, wy + wave, z0), base, true)
        }
        // Shore foam ring around the island
        val terr = proj.find("Terrain_Island")
        if (terr != null) {
            val segs = 56
            var prevOuter: Vec3? = null; var prevInner: Vec3? = null
            for (i in 0..segs) {
                val ang = i.toDouble() / segs * Math.PI * 2
                val wob = 1.0 + 0.13 * Math.sin(3 * ang + 0.7) + 0.07 * Math.sin(5 * ang + 2.0) + 0.04 * Math.sin(8 * ang + 4.0)
                val rx = terr.scale.x; val rz = terr.scale.z
                val inner = Vec3(terr.pos.x + Math.cos(ang) * rx * wob * 0.95, wy + 0.02 + 0.02 * Math.sin(ang * 8 + t * 2), terr.pos.z + Math.sin(ang) * rz * wob * 0.95)
                val outer = Vec3(terr.pos.x + Math.cos(ang) * rx * wob * 1.06, wy + 0.03 + 0.02 * Math.sin(ang * 8 + t * 2), terr.pos.z + Math.sin(ang) * rz * wob * 1.06)
                if (prevOuter != null && prevInner != null) addQuad(prevInner, inner, outer, prevOuter, Color(0xbfe6fa), true, true)
                prevInner = inner; prevOuter = outer
            }
        }

        for (o in proj.all()) {
            if (!o.active) continue
            when (o.kind) {
                "terrain" -> drawTerrain(o)
                "rocks" -> drawRocks(o)
                "trees" -> drawTrees(o)
                "coin" -> drawCoin(o)
                "player" -> drawPlayer(o, t)
                "enemy" -> drawOrc(o, t)
                "spawn" -> drawSpawn(o)
                "light" -> drawSunIcon(o)
                "cube" -> boxFaces(o.pos, Vec3(o.scale.x, o.scale.y, o.scale.z), o.rot, o.color)
                "sphere" -> drawSphere(o)
                "model" -> drawModel(o)
            }
        }
        drawBridge(proj)
        drawArch(proj)
    }

    private fun drawTerrain(o: SceneObject) {
        val N = 22
        fun wp(i: Int, j: Int): Vec3 {
            val u = -1.0 + 2.0 * i / N; val vv = -1.0 + 2.0 * j / N
            return Vec3(o.pos.x + u * o.scale.x, o.pos.y + terrainHeight(o, u, vv), o.pos.z + vv * o.scale.z)
        }
        fun isInside(i: Int, j: Int): Boolean {
            val u = -1.0 + 2.0 * i / N; val vv = -1.0 + 2.0 * j / N
            val ang = Math.atan2(vv, u)
            val rd = Math.sqrt(u * u + vv * vv) * (1.0 + 0.13 * Math.sin(3 * ang + 0.7) + 0.07 * Math.sin(5 * ang + 2.0) + 0.04 * Math.sin(8 * ang + 4.0))
            return rd < 1.0
        }
        val sand = Color(0xe3cf93); val grass = Color(0x7dbd58); val grassDark = Color(0x5fa348); val cliff = Color(0xa08a6e)
        for (i in 0 until N) for (j in 0 until N) {
            if (!(isInside(i, j) && isInside(i + 1, j) && isInside(i + 1, j + 1) && isInside(i, j + 1))) continue
            val a = wp(i, j); val b = wp(i, j + 1); val c = wp(i + 1, j + 1); val d = wp(i + 1, j)
            val u = -1.0 + 2.0 * (i + 0.5) / N; val vv = -1.0 + 2.0 * (j + 0.5) / N
            val ang = Math.atan2(vv, u)
            val rd = Math.sqrt(u * u + vv * vv) * (1.0 + 0.13 * Math.sin(3 * ang + 0.7) + 0.07 * Math.sin(5 * ang + 2.0) + 0.04 * Math.sin(8 * ang + 4.0))
            val n = (b - a).cross(d - a).norm()
            val shadeN = Math.abs(n.y)
            var base = if (rd > 0.80) sand else if (rd > 0.66) blend(grass, sand, (rd - 0.66) / 0.14) else blend(grassDark, grass, ((u * 3.1 + vv * 2.3).let { Math.sin(it) } + 1) / 2)
            if (shadeN < 0.62) base = blend(base, cliff, 0.7)
            addQuad(a, b, c, d, base, true)
        }
        // skirt around the coast down to the water
        val segs = 72
        var prev: Vec3? = null
        for (i in 0..segs) {
            val ang = i.toDouble() / segs * Math.PI * 2
            val wob = 1.0 + 0.13 * Math.sin(3 * ang + 0.7) + 0.07 * Math.sin(5 * ang + 2.0) + 0.04 * Math.sin(8 * ang + 4.0)
            val top = Vec3(o.pos.x + Math.cos(ang) * o.scale.x * wob * 0.985, o.pos.y + 0.02, o.pos.z + Math.sin(ang) * o.scale.z * wob * 0.985)
            val bot = Vec3(top.x, -0.6, top.z)
            if (prev != null) addQuad(prev, bottomOf(prev), bot, top, Color(0xc9b282), true)
            prev = top
        }
    }
    private fun bottomOf(p: Vec3) = Vec3(p.x, -0.6, p.z)
    private fun blend(a: Color, b: Color, t0: Double): Color {
        val k = t0.coerceIn(0.0, 1.0)
        return Color((a.red + (b.red - a.red) * k).toInt(), (a.green + (b.green - a.green) * k).toInt(), (a.blue + (b.blue - a.blue) * k).toInt())
    }

    private fun drawRocks(o: SceneObject) {
        val base = o.pos
        val s = o.scale
        val spots = listOf(Triple(-0.5, 0.0, 0.8), Triple(0.6, 0.3, 0.55), Triple(0.0, -0.5, 0.7), Triple(0.9, -0.4, 0.4))
        for ((idx, sp) in spots.withIndex()) {
            val c = Vec3(base.x + sp.first * s.x * 1.6, base.y + sp.third * s.y * 0.55, base.z + sp.second * s.z * 1.8)
            boxFaces(c, Vec3(sp.third * 1.2 * s.x, sp.third * 1.3 * s.y, sp.third * 1.1 * s.z), Vec3(12.0 * idx, 30.0 * idx, 8.0), o.color.lighten(0.95 + idx * 0.06))
            boxFaces(c + Vec3(0.0, 0.02, 0.0), Vec3(sp.third * 0.8 * s.x, sp.third * 1.5 * s.y, sp.third * 0.75 * s.z), Vec3(20.0, 15.0 + idx * 20, 14.0), o.color.lighten(1.12))
        }
    }

    private fun drawTrees(o: SceneObject) {
        val s = o.scale
        val spots = listOf(Pair(-1.4, -0.4), Pair(-0.5, -1.0), Pair(0.6, -0.5), Pair(1.5, 0.1), Pair(-0.8, 0.6), Pair(0.4, 0.7), Pair(2.4, -0.7), Pair(-2.2, 0.2))
        for ((i, sp) in spots.withIndex()) {
            val base = Vec3(o.pos.x + sp.first * s.x, o.pos.y + 0.0, o.pos.z + sp.second * s.z)
            boxFaces(base + Vec3(0.0, 0.42 * s.y, 0.0), Vec3(0.26 * s.x, 0.85 * s.y, 0.26 * s.z), Vec3(0.0, i * 25.0, 0.0), Color(0x7c5a3a))
            val green = if (i % 2 == 0) Color(0x3f9048) else Color(0x4ca356)
            cone(base + Vec3(0.0, 0.75 * s.y, 0.0), 0.82 * s.x, 1.05 * s.y, 8, green, i * 0.4)
            cone(base + Vec3(0.0, 1.35 * s.y, 0.0), 0.62 * s.x, 0.95 * s.y, 8, green.lighten(1.1), i * 0.7)
            cone(base + Vec3(0.0, 1.9 * s.y, 0.0), 0.4 * s.x, 0.8 * s.y, 8, green.lighten(1.2), i * 1.1)
        }
    }

    private fun drawSphere(o: SceneObject) {
        val rx = 0.5 * o.scale.x; val ry = 0.5 * o.scale.y; val rz = 0.5 * o.scale.z
        val latN = 7; val lonN = 12
        fun pt(i: Int, j: Int): Vec3 {
            val theta = Math.PI * i / latN; val phi = 2.0 * Math.PI * j / lonN
            val p = Vec3(Math.sin(theta) * Math.cos(phi) * rx, Math.cos(theta) * ry, Math.sin(theta) * Math.sin(phi) * rz)
            return o.pos + rotY(rotX(rotZ(p, o.rot.z), o.rot.x), o.rot.y)
        }
        for (i in 0 until latN) for (j in 0 until lonN) {
            val a = pt(i, j); val b = pt(i + 1, j); val c2 = pt(i + 1, j + 1); val d2 = pt(i, j + 1)
            if (i == 0) addTri(a, b, c2, o.color, true)
            else if (i == latN - 1) addTri(a, c2, d2, o.color, true)
            else addQuad(a, b, c2, d2, o.color, true)
        }
    }

    private fun drawModel(o: SceneObject) {
        val def = state.project.models[o.model]
        if (def == null || def.verts.isEmpty() || def.faces.isEmpty()) {
            boxFaces(o.pos, Vec3(o.scale.x.coerceAtLeast(0.4), o.scale.y.coerceAtLeast(0.4), o.scale.z.coerceAtLeast(0.4)), o.rot, o.color)
            return
        }
        val wp = Array(def.verts.size) { i ->
            val v = def.verts[i]
            val sp = Vec3(v.x * o.scale.x, v.y * o.scale.y, v.z * o.scale.z)
            o.pos + rotY(rotX(rotZ(sp, o.rot.z), o.rot.x), o.rot.y)
        }
        for (f in def.faces) {
            if (f.size == 3 && f.all { it in wp.indices }) addTri(wp[f[0]], wp[f[1]], wp[f[2]], o.color, true)
            else if (f.size == 4 && f.all { it in wp.indices }) addQuad(wp[f[0]], wp[f[1]], wp[f[2]], wp[f[3]], o.color, true)
            else if (f.size > 4 && f.all { it in wp.indices }) for (k in 1 until f.size - 1) addTri(wp[f[0]], wp[f[k]], wp[f[k + 1]], o.color, true)
        }
    }

    private fun drawCoin(o: SceneObject) {
        val r = 0.55 * o.scale.x
        val th = 0.14 * o.scale.x
        val spin = if (state.playing) state.simTime * 100.0 else clock * 25.0
        val ry = o.rot.y + spin
        val c = o.pos
        val seg = 12
        val gold = o.color
        val bright = Color(0xffd35e); val dark = Color(0xc88f1e)
        val rotPts = Array(seg) { i ->
            val a = i.toDouble() / seg * Math.PI * 2
            rotY(Vec3(Math.cos(a) * r, Math.sin(a) * r, 0.0), ry)
        }
        for (i in 0 until seg) {
            val p0 = rotPts[i]; val p1 = rotPts[(i + 1) % seg]
            addTri(c + Vec3(0.0, 0.0, th / 2), c + p0 + Vec3(0.0, 0.0, th / 2), c + p1 + Vec3(0.0, 0.0, th / 2), bright, true)
            addTri(c - Vec3(0.0, 0.0, th / 2), c + p0 - Vec3(0.0, 0.0, th / 2), c + p1 - Vec3(0.0, 0.0, th / 2), gold, true)
            addQuad(c + p0 - Vec3(0.0, 0.0, th / 2), c + p1 - Vec3(0.0, 0.0, th / 2), c + p1 + Vec3(0.0, 0.0, th / 2), c + p0 + Vec3(0.0, 0.0, th / 2), dark, true)
        }
    }

    private fun drawPlayer(o: SceneObject, t: Double) {
        val moving = state.playing && (keys.contains(KeyEvent.VK_W) || keys.contains(KeyEvent.VK_A) || keys.contains(KeyEvent.VK_S) || keys.contains(KeyEvent.VK_D) || keys.contains(KeyEvent.VK_UP) || keys.contains(KeyEvent.VK_DOWN) || keys.contains(KeyEvent.VK_LEFT) || keys.contains(KeyEvent.VK_RIGHT))
        val bob = if (moving) Math.abs(Math.sin(t * 10)) * 0.12 else Math.sin(t * 2.0) * 0.03
        val base = o.pos + Vec3(0.0, bob, 0.0)
        val ry = o.rot.y + 180.0
        fun wx(x: Double, y: Double, z: Double) = base + rotY(Vec3(x, y, z), ry)
        // legs
        boxFaces(wx(-0.16, 0.34, 0.0), Vec3(0.22, 0.68, 0.24), Vec3(0.0, ry, 0.0), Color(0x6b4a2f))
        boxFaces(wx(0.16, 0.34, 0.0), Vec3(0.22, 0.68, 0.24), Vec3(0.0, ry, 0.0), Color(0x6b4a2f))
        // torso armour
        boxFaces(wx(0.0, 0.93, 0.0), Vec3(0.56, 0.62, 0.34), Vec3(0.0, ry, 0.0), Color(0x3b78c9))
        boxFaces(wx(0.0, 0.92, 0.07), Vec3(0.6, 0.18, 0.38), Vec3(0.0, ry, 0.0), Color(0xb9c4cf))
        // arms
        boxFaces(wx(-0.38, 0.95, 0.0), Vec3(0.18, 0.56, 0.2), Vec3(0.0, ry, 12.0), Color(0x3569b0))
        boxFaces(wx(0.38, 0.95, 0.02), Vec3(0.18, 0.56, 0.2), Vec3(0.0, ry, -18.0), Color(0x3569b0))
        // head + hair
        boxFaces(wx(0.0, 1.42, 0.0), Vec3(0.38, 0.38, 0.36), Vec3(0.0, ry, 0.0), Color(0xd9a77c))
        boxFaces(wx(0.0, 1.6, -0.02), Vec3(0.42, 0.16, 0.4), Vec3(0.0, ry, 0.0), Color(0x4a3324))
        // red cape behind
        val cape = Color(0xc0392b)
        addQuad(wx(-0.32, 1.2, -0.22) + Vec3(0.0, -0.14 * Math.sin(t * 5), 0.0), wx(0.32, 1.2, -0.22) + Vec3(0.0, -0.1 * Math.sin(t * 5), 0.0), wx(0.42, 0.35, -0.42), wx(-0.42, 0.35, -0.42), cape, true)
        addQuad(wx(-0.42, 0.35, -0.42), wx(0.42, 0.35, -0.42), wx(0.34, 0.22, -0.36), wx(-0.34, 0.22, -0.36), cape.darken(0.8), true)
        // sword in right hand
        boxFaces(wx(0.48, 1.05, 0.42), Vec3(0.09, 1.05, 0.09), Vec3(-24.0, ry, -18.0), Color(0x9fd2ff))
        boxFaces(wx(0.46, 0.94, 0.28), Vec3(0.34, 0.09, 0.12), Vec3(0.0, ry, 0.0), Color(0xc9a25a))
        boxFaces(wx(-0.44, 0.86, 0.28), Vec3(0.34, 0.52, 0.08), Vec3(0.0, ry, 8.0), Color(0x3b6fb5))
        boxFaces(wx(-0.44, 0.9, 0.31), Vec3(0.2, 0.2, 0.05), Vec3(0.0, ry, 45.0), Color(0xd8c27a))
    }

    private fun drawOrc(o: SceneObject, t: Double) {
        val base = o.pos + Vec3(0.0, Math.abs(Math.sin(t * 4 + 1)) * 0.04, 0.0)
        val ry = o.rot.y
        fun wx(x: Double, y: Double, z: Double) = base + rotY(Vec3(x, y, z), ry)
        boxFaces(wx(-0.17, 0.32, 0.0), Vec3(0.24, 0.64, 0.26), Vec3(0.0, ry, 0.0), Color(0x5d4a32))
        boxFaces(wx(0.17, 0.32, 0.0), Vec3(0.24, 0.64, 0.26), Vec3(0.0, ry, 0.0), Color(0x5d4a32))
        boxFaces(wx(0.0, 0.9, 0.0), Vec3(0.64, 0.66, 0.4), Vec3(0.0, ry, 0.0), o.color)
        boxFaces(wx(0.0, 0.64, 0.02), Vec3(0.68, 0.14, 0.42), Vec3(0.0, ry, 0.0), Color(0x6b4a2f))
        boxFaces(wx(-0.42, 0.92, 0.0), Vec3(0.2, 0.56, 0.22), Vec3(0.0, ry, 14.0), o.color.darken(0.9))
        boxFaces(wx(0.42, 0.92, 0.04), Vec3(0.2, 0.56, 0.22), Vec3(0.0, ry, -20.0), o.color.darken(0.9))
        boxFaces(wx(0.0, 1.4, 0.02), Vec3(0.46, 0.44, 0.42), Vec3(0.0, ry, 0.0), Color(0x74a85a))
        // tusks
        boxFaces(wx(-0.12, 1.28, 0.22), Vec3(0.07, 0.16, 0.07), Vec3(0.0, ry, 0.0), Color(0xf0ead6))
        boxFaces(wx(0.12, 1.28, 0.22), Vec3(0.07, 0.16, 0.07), Vec3(0.0, ry, 0.0), Color(0xf0ead6))
        // axe
        boxFaces(wx(0.6, 1.0, 0.2), Vec3(0.08, 1.2, 0.08), Vec3(0.0, ry, 0.0), Color(0x6b4a2f))
        boxFaces(wx(0.66, 1.5, 0.2), Vec3(0.35, 0.32, 0.1), Vec3(0.0, ry, 0.0), Color(0x9aa3ad))
    }

    private fun drawSpawn(o: SceneObject) {
        val c = o.pos
        val r = 0.55
        val col = Color(0xe06c75)
        val seg = 20
        for (i in 0 until seg) {
            val a0 = i.toDouble() / seg * Math.PI * 2; val a1 = (i + 1.0) / seg * Math.PI * 2
            val p0 = Vec3(c.x + Math.cos(a0) * r, c.y + 0.02, c.z + Math.sin(a0) * r)
            val p1 = Vec3(c.x + Math.cos(a1) * r, c.y + 0.02, c.z + Math.sin(a1) * r)
            addQuad(p0, p1, Vec3(p1.x, c.y + 0.45, p1.z), Vec3(p0.x, c.y + 0.45, p0.z), Color(col.red, col.green, col.blue, 120), true, true)
        }
    }

    private fun drawSunIcon(o: SceneObject) {
        boxFaces(o.pos, Vec3(0.6, 0.6, 0.6), Vec3(35.0, 35.0, 0.0), Color(0xffd35e), true)
    }

    private fun drawCameraBody(o: SceneObject) {
        val c = o.pos
        boxFaces(c, Vec3(0.7, 0.45, 0.9), o.rot, Color(0x8a949f))
        boxFaces(c + rotY(Vec3(0.0, 0.0, -0.65), o.rot.y), Vec3(0.45, 0.35, 0.45), o.rot, Color(0xb8c2cc))
    }

    private fun drawBridge(proj: Project) {
        val terr = proj.find("Terrain_Island") ?: return
        val zc = terr.pos.z + 3.4; val y = 1.15
        val wood = Color(0xa9814f); val woodDark = Color(0x7d5c36)
        var x = terr.scale.x * 0.72
        while (x < terr.scale.x + 3.6) {
            boxFaces(Vec3(x, y - 0.25 + 0.02 * Math.sin(x * 2.2), zc), Vec3(0.62, 0.1, 1.25), Vec3(0.0, 0.0, 2.0 * Math.sin(x * 1.7)), if (((x * 10).toInt() % 2) == 0) wood else wood.lighten(1.08))
            x += 0.66
        }
        val endX = terr.scale.x + 3.4
        for (px in listOf(terr.scale.x * 0.78, terr.scale.x * 1.35, endX)) for (pz in listOf(zc - 0.62, zc + 0.62)) {
            boxFaces(Vec3(px, y + 0.15, pz), Vec3(0.14, 1.2, 0.14), Vec3(), woodDark)
        }
        for (pz in listOf(zc - 0.62, zc + 0.62)) {
            val a = Vec3(terr.scale.x * 0.78, y + 0.43, pz); val b = Vec3(endX, y + 0.43, pz)
            // rope rail as line of thin boxes
            val n = 12
            for (i in 0 until n) {
                val p = a.lerp(b, i / n.toDouble()).lerp(a.lerp(b, (i + 1) / n.toDouble()), 0.5)
                p.y -= 0.12 * Math.sin(Math.PI * i / n)
                addQuad(p + Vec3(-0.09, 0.0, 0.0), p + Vec3(0.09, 0.0, 0.0), p + Vec3(0.09, 0.07, 0.0), p + Vec3(-0.09, 0.07, 0.0), Color(0xcbb185), true)
            }
        }
    }

    private fun drawArch(proj: Project) {
        val terr = proj.find("Terrain_Island") ?: return
        val bx = terr.pos.x - 3.2; val bz = terr.pos.z - 3.0
        val stone = Color(0x9b978c)
        val y = 1.0
        boxFaces(Vec3(bx - 0.85, y + 0.7, bz), Vec3(0.5, 1.5, 0.55), Vec3(), stone)
        boxFaces(Vec3(bx + 0.85, y + 0.7, bz), Vec3(0.5, 1.5, 0.55), Vec3(), stone.lighten(1.06))
        boxFaces(Vec3(bx, y + 1.62, bz), Vec3(2.4, 0.48, 0.62), Vec3(), stone.lighten(1.12))
        boxFaces(Vec3(bx, y + 1.95, bz), Vec3(1.5, 0.24, 0.6), Vec3(), stone.lighten(1.2))
        boxFaces(Vec3(bx - 1.05, y + 0.25, bz), Vec3(0.35, 0.5, 0.6), Vec3(), stone.darken(0.92))
        boxFaces(Vec3(bx + 1.05, y + 0.25, bz), Vec3(0.35, 0.5, 0.6), Vec3(), stone.darken(0.92))
    }

    // ---- paint ----
    override fun paintComponent(g0: Graphics) {
        super.paintComponent(g0)
        val g = g0.create() as Graphics2D
        g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON)
        g.setRenderingHint(RenderingHints.KEY_STROKE_CONTROL, RenderingHints.VALUE_STROKE_PURE)
        val w = width; val h = height
        if (state.mode2d) { paint2D(g, w, h); g.dispose(); return }
        val cam = camera()
        if (cam == null) { g.color = Theme.editorBg; g.fillRect(0, 0, w, h); g.dispose(); return }

        // sky
        g.paint = GradientPaint(0f, 0f, Color(0x5aa7dd), 0f, h * 0.68f, Color(0xd8ecfb))
        g.fillRect(0, 0, w, h)
        // sun glow
        val sunX = w * 0.74; val sunY = h * 0.2
        g.paint = RadialGradientPaint(Point2D.Double(sunX, sunY), 150f, floatArrayOf(0f, 0.35f, 1f), arrayOf(Color(255, 250, 220, 230), Color(255, 245, 205, 90), Color(255, 245, 205, 0)))
        g.fill(Rectangle2D.Double(0.0, 0.0, w.toDouble(), h.toDouble()))
        // soft clouds
        val cloudT = if (state.playing) state.simTime else clock * 0.2
        val clouds = listOf(Triple(0.12, 0.16, 1.0), Triple(0.34, 0.24, 0.7), Triple(0.56, 0.12, 1.2), Triple(0.86, 0.28, 0.8), Triple(0.05, 0.36, 0.6), Triple(0.46, 0.34, 0.55))
        for ((fx, fy, sc) in clouds) {
            val cx = ((fx + cloudT * 0.004) % 1.15) * w; val cy = fy * h
            g.color = Color(255, 255, 255, (70 * sc).toInt().coerceIn(0, 120))
            for (k in 0 until 4) g.fill(Ellipse2D.Double(cx + k * 26 * sc - 62 * sc, cy + Math.sin(k * 1.7) * 7 * sc, 70 * sc, 26 * sc))
        }
        // haze at horizon
        g.paint = GradientPaint(0f, h * 0.42f, Color(220, 238, 250, 0), 0f, h * 0.58f, Color(214, 235, 249, 190))
        g.fill(Rectangle2D.Double(0.0, h * 0.38, w.toDouble(), h * 0.3))

        buildWorld()
        // grid + water sparkles
        if (state.gizmos) drawGrid(g, cam)
        if (state.gizmos) drawGlows(g, cam)

        // sort and draw faces
        class Drawable(val face: Face, val depth: Double, val pts: Array<P>)
        val list = ArrayList<Drawable>(faces.size)
        for (f in faces) {
            val pts = arrayOfNulls<P>(f.pts.size)
            var ok = true; var depth = 0.0
            for (i in f.pts.indices) {
                val p = project(cam, f.pts[i])
                if (p == null) { ok = false; break }
                pts[i] = p; depth += p.z
            }
            if (!ok) continue
            list.add(Drawable(f, depth / f.pts.size, Array(f.pts.size) { pts[it]!! }))
        }
        list.sortByDescending { it.depth }
        val horizonRgb = horizon
        for (d in list) {
            val f = d.face
            var col = f.color
            if (!f.emissive && state.shaded && f.pts.size >= 3) {
                val n = (f.pts[1] - f.pts[0]).cross(f.pts[2] - f.pts[0]).norm()
                var nl = n.dot(sun)
                if (f.twoSided) nl = Math.abs(nl)
                val bright = 0.62 + 0.48 * Math.max(0.0, nl)
                col = Color((col.red * bright).toInt().coerceIn(0, 255), (col.green * bright).toInt().coerceIn(0, 255), (col.blue * bright).toInt().coerceIn(0, 255), col.alpha)
            } else if (!state.shaded) {
                col = if (((d.depth * 4).toInt() % 2) == 0) col else col.darken(0.92)
            }
            if (!f.emissive) {
                val fog = ((d.depth - 16.0) / 75.0).coerceIn(0.0, 0.55)
                if (fog > 0.01) col = Color((col.red + (horizonRgb.red - col.red) * fog).toInt(), (col.green + (horizonRgb.green - col.green) * fog).toInt(), (col.blue + (horizonRgb.blue - col.blue) * fog).toInt(), col.alpha)
            }
            val path = Path2D.Double()
            path.moveTo(d.pts[0].x, d.pts[0].y)
            for (i in 1 until d.pts.size) path.lineTo(d.pts[i].x, d.pts[i].y)
            path.closePath()
            g.color = col
            g.fill(path)
        }
        // water wave sparkles
        drawSparkles(g, cam, w, h)
        // selection outline + gizmo
        state.selected?.let { drawSelection(g, cam, it) }
        // axis gizmo top right
        drawAxisGizmo(g, cam, w, h)
        // HUD in play mode
        if (state.playing) drawHud(g, w, h)
        // overlay labels
        g.font = Theme.uiFont.deriveFont(12f)
        g.color = Color(255, 255, 255, 210)
        val selName = state.selected?.name
        if (selName != null) {
            val selText = "Selected: $selName"
            val sw = g.fontMetrics.stringWidth(selText)
            g.color = Color(20, 24, 30, 160); Theme.rrect(g, 12.0, h - 34.0, sw + 20.0, 24.0, 6.0, Color(20, 24, 30, 160))
            g.color = Color(255, 255, 255, 225)
            g.drawString(selText, 22, h - 18)
        }
        g.dispose()
    }

    private fun drawGrid(g: Graphics2D, cam: Cam) {
        val y = 0.02
        g.stroke = BasicStroke(1f)
        for (i in -8..8) {
            val alpha = if (i % 4 == 0) 30 else 14
            g.color = Color(255, 255, 255, alpha)
            val e = 8.5
            val p1 = project(cam, Vec3(i.toDouble(), y, -e)); val p2 = project(cam, Vec3(i.toDouble(), y, e))
            if (p1 != null && p2 != null) g.draw(Line2D.Double(p1.x, p1.y, p2.x, p2.y))
            val p3 = project(cam, Vec3(-e, y, i.toDouble())); val p4 = project(cam, Vec3(e, y, i.toDouble()))
            if (p3 != null && p4 != null) g.draw(Line2D.Double(p3.x, p3.y, p4.x, p4.y))
        }
    }

    private fun drawGlows(g: Graphics2D, cam: Cam) {
        for (o in state.project.all()) {
            if (o.kind == "coin" && o.active) {
                val p = project(cam, o.pos) ?: continue
                val r = (38 * o.scale.x).coerceIn(14.0, 44.0) * (16.0 / p.z).coerceIn(0.55, 1.6)
                g.paint = RadialGradientPaint(Point2D.Double(p.x, p.y), (r * 2).toFloat(), floatArrayOf(0f, 0.4f, 1f), arrayOf(Color(255, 222, 110, 150), Color(255, 208, 80, 70), Color(255, 200, 60, 0)))
                g.fill(Ellipse2D.Double(p.x - r * 2, p.y - r * 2, r * 4, r * 4))
            }
        }
    }

    private fun drawSparkles(g: Graphics2D, cam: Cam, w: Int, h: Int) {
        val t = if (state.playing) state.simTime else clock
        g.stroke = BasicStroke(1.2f)
        var seed = 12345L
        for (i in 0 until 90) {
            seed = seed * 6364136223846793005L + 1442695040888963407L
            val fx = ((seed ushr 33) % 4000) / 1000.0 - 2.0
            val fz = (((seed ushr 13) % 4000) / 1000.0 - 2.0)
            val x = fx * 22.0; val z = fz * 22.0
            val wave = Math.sin(x * 0.5 + z * 0.4 + t * 1.8 + i) * 0.5 + 0.5
            if (wave < 0.45) continue
            val p = project(cam, Vec3(x, -0.4 + 0.05, z)) ?: continue
            if (p.x < 0 || p.x > w || p.y < 0 || p.y > h) continue
            g.color = Color(235, 248, 255, (60 + 90 * (wave - 0.45)).toInt().coerceIn(0, 160))
            val len = 3.0 + 9.0 * wave * (12.0 / p.z).coerceIn(0.4, 1.4)
            g.draw(Line2D.Double(p.x - len, p.y, p.x + len, p.y))
        }
    }

    private fun boundsRadius(o: SceneObject): Vec3 = when (o.kind) {
        "player" -> Vec3(0.55 * o.scale.x, 0.95 * o.scale.y, 0.45 * o.scale.z)
        "enemy" -> Vec3(0.5 * o.scale.x, 0.95 * o.scale.y, 0.4 * o.scale.z)
        "coin" -> Vec3(0.55 * o.scale.x, 0.55 * o.scale.x, 0.12 * o.scale.x)
        "trees" -> Vec3(1.3 * o.scale.x, 1.4 * o.scale.y, 1.3 * o.scale.z)
        "cube" -> Vec3(0.5 * o.scale.x, 0.5 * o.scale.y, 0.5 * o.scale.z)
        "sphere" -> Vec3(0.5 * o.scale.x, 0.5 * o.scale.y, 0.5 * o.scale.z)
        "model" -> Vec3(0.7 * o.scale.x, 1.1 * o.scale.y, 0.7 * o.scale.z)
        else -> if (o.hasCollider) Vec3(o.colliderSize.x * o.scale.x / 2, o.colliderSize.y * o.scale.y / 2, o.colliderSize.z * o.scale.z / 2) else Vec3(0.6 * o.scale.x, 0.6 * o.scale.y, 0.6 * o.scale.z)
    }

    private data class GizmoAxis(val label: String, val screen: P, val worldLen: Double)
    private fun gizmoCenter(o: SceneObject): Vec3 {
        val r = boundsRadius(o)
        return if (o.kind == "player" || o.kind == "enemy") o.pos + Vec3(0.0, r.y * 0.9, 0.0) else o.pos
    }
    private fun gizmoFor(cam: Cam, o: SceneObject): Pair<P, List<GizmoAxis>>? {
        val r = boundsRadius(o)
        val center = gizmoCenter(o)
        val c = project(cam, center) ?: return null
        val axisLen = (dist * 0.11).coerceIn(1.0, 3.0)
        val worldLen = axisLen * (1.0 + 0.35 * r.length())
        val dirs = listOf("X" to Vec3(1.0, 0.0, 0.0), "Y" to Vec3(0.0, 1.0, 0.0), "Z" to Vec3(0.0, 0.0, 1.0))
        val list = dirs.mapNotNull { (label, dir) ->
            val end = project(cam, center + dir * worldLen) ?: return@mapNotNull null
            GizmoAxis(label, end, worldLen)
        }
        return Pair(c, list)
    }
    private fun distToArrow(px: Double, py: Double, ax: Double, ay: Double, bx: Double, by: Double, minT: Double): Double {
        val vx = bx - ax; val vy = by - ay
        val l2 = vx * vx + vy * vy
        val t = if (l2 < 1e-9) 0.0 else (((px - ax) * vx + (py - ay) * vy) / l2).coerceIn(minT, 1.0)
        val qx = ax + t * vx; val qy = ay + t * vy
        return Math.hypot(px - qx, py - qy)
    }
    private fun gizmoAxisAt(sx: Int, sy: Int): String? {
        val o = state.selected ?: return null
        if (!state.gizmos || state.playing) return null
        val cam = camera() ?: return null
        val geo = gizmoFor(cam, o) ?: return null
        var best: String? = null; var bestD = 13.0
        for (a in geo.second) {
            val d = distToArrow(sx.toDouble(), sy.toDouble(), geo.first.x, geo.first.y, a.screen.x, a.screen.y, 0.22)
            if (d < bestD) { bestD = d; best = a.label }
        }
        return best
    }

    /** Test hook: press one gizmo arrow, drag it by pixels along its own screen direction, and release. */
    fun simulateAxisDrag(axis: String, pixels: Double): Boolean {
        val o = state.selected ?: return false
        val cam = camera() ?: return false
        val geo = gizmoFor(cam, o) ?: return false
        val a = geo.second.firstOrNull { it.label == axis } ?: return false
        val sx = geo.first.x + (a.screen.x - geo.first.x) * 0.7
        val sy = geo.first.y + (a.screen.y - geo.first.y) * 0.7
        val vx = a.screen.x - geo.first.x; val vy = a.screen.y - geo.first.y
        val len = Math.hypot(vx, vy).coerceAtLeast(1.0)
        val ex = sx + vx / len * pixels; val ey = sy + vy / len * pixels
        val before = listOf(o.pos.x, o.pos.y, o.pos.z, o.rot.x, o.rot.y, o.rot.z, o.scale.x, o.scale.y, o.scale.z)
        dispatchEvent(MouseEvent(this, MouseEvent.MOUSE_PRESSED, System.currentTimeMillis(), 0, sx.toInt(), sy.toInt(), 1, false, MouseEvent.BUTTON1))
        dispatchEvent(MouseEvent(this, MouseEvent.MOUSE_DRAGGED, System.currentTimeMillis(), MouseEvent.BUTTON1_DOWN_MASK, ex.toInt(), ey.toInt(), 0, false, MouseEvent.BUTTON1))
        dispatchEvent(MouseEvent(this, MouseEvent.MOUSE_RELEASED, System.currentTimeMillis(), 0, ex.toInt(), ey.toInt(), 1, false, MouseEvent.BUTTON1))
        val after = listOf(o.pos.x, o.pos.y, o.pos.z, o.rot.x, o.rot.y, o.rot.z, o.scale.x, o.scale.y, o.scale.z)
        return before != after
    }

    private fun drawSelection(g: Graphics2D, cam: Cam, o: SceneObject) {
        val r = boundsRadius(o)
        val center = if (o.kind == "player" || o.kind == "enemy") o.pos + Vec3(0.0, r.y * 0.9, 0.0) else if (o.kind == "coin") o.pos else o.pos
        val corners = ArrayList<P>()
        var ok = true
        for (sx in listOf(-1.0, 1.0)) for (sy in listOf(-1.0, 1.0)) for (sz in listOf(-1.0, 1.0)) {
            val p = project(cam, center + rotY(Vec3(sx * r.x, sy * r.y, sz * r.z), o.rot.y))
            if (p == null) { ok = false; break }
            corners.add(p)
        }
        if (ok) {
            val edges = listOf(0 to 1, 1 to 3, 3 to 2, 2 to 0, 4 to 5, 5 to 7, 7 to 6, 6 to 4, 0 to 4, 1 to 5, 2 to 6, 3 to 7)
            g.stroke = BasicStroke(1.4f)
            g.color = Color(255, 166, 66, 215)
            for ((a, b) in edges) g.draw(Line2D.Double(corners[a].x, corners[a].y, corners[b].x, corners[b].y))
        }
        if (!state.gizmos) return
        val geo = gizmoFor(cam, o) ?: return
        val c = geo.first
        val cols = mapOf("X" to Color(0xe5484d), "Y" to Color(0x4ec97a), "Z" to Color(0x3b82f6))
        g.font = Theme.uiFont.deriveFont(Font.BOLD, 11f)
        for (a in geo.second) {
            val active = dragMode == 6 && dragAxis == a.label
            val hot = hoverAxis == a.label || active
            val base = cols[a.label] ?: Color.WHITE
            g.stroke = BasicStroke(if (hot) 3.6f else 2.2f, BasicStroke.CAP_ROUND, BasicStroke.JOIN_ROUND)
            g.color = if (active) Color(0xffd35e) else if (hot) base.brighter() else base
            val end = a.screen
            g.draw(Line2D.Double(c.x, c.y, end.x, end.y))
            val ang = Math.atan2(end.y - c.y, end.x - c.x)
            val hs = if (hot) 11.0 else 9.0
            val head = Path2D.Double()
            head.moveTo(end.x + Math.cos(ang) * hs, end.y + Math.sin(ang) * hs)
            head.lineTo(end.x + Math.cos(ang + 2.5) * hs, end.y + Math.sin(ang + 2.5) * hs)
            head.lineTo(end.x + Math.cos(ang - 2.5) * hs, end.y + Math.sin(ang - 2.5) * hs)
            head.closePath(); g.fill(head)
            g.drawString(a.label, (end.x + Math.cos(ang) * 14).toInt() - 3, (end.y + Math.sin(ang) * 14).toInt() + 4)
        }
        g.stroke = BasicStroke(1f)
        g.color = Color(255, 255, 255, 220)
        g.fill(Ellipse2D.Double(c.x - 4, c.y - 4, 8.0, 8.0))
    }

    private fun drawAxisGizmo(g: Graphics2D, cam: Cam, w: Int, h: Int) {
        val cx = w - 58.0; val cy = 58.0
        g.color = Color(255, 255, 255, 28); g.fill(Ellipse2D.Double(cx - 34, cy - 34, 68.0, 68.0))
        val axes = listOf(Triple(Vec3(1.0, 0.0, 0.0), Color(0xe5484d), "X"), Triple(Vec3(0.0, 1.0, 0.0), Color(0x4ec97a), "Y"), Triple(Vec3(0.0, 0.0, 1.0), Color(0x3b82f6), "Z"))
        val projList = axes.map { (ax, col, label) -> Triple(Vec3(ax.dot(cam.right), ax.dot(cam.up), 0.0), col, label) }.sortedBy { it.first.z }
        g.stroke = BasicStroke(2.6f, BasicStroke.CAP_ROUND, BasicStroke.JOIN_ROUND)
        g.font = Theme.uiFont.deriveFont(Font.BOLD, 10f)
        for ((v3, col, label) in projList) {
            val ex = cx + v3.x * 24; val ey = cy - v3.y * 24
            g.color = col; g.draw(Line2D.Double(cx, cy, ex, ey))
            g.fill(Ellipse2D.Double(ex - 7, ey - 7, 14.0, 14.0))
            g.color = Color.WHITE
            val fm = g.fontMetrics
            g.drawString(label, (ex - fm.stringWidth(label) / 2).toInt(), (ey + fm.ascent / 2 - 1).toInt())
        }
    }

    private fun drawHud(g: Graphics2D, w: Int, h: Int) {
        g.color = Color(12, 18, 28, 130); Theme.rrect(g, 14.0, 14.0, 210.0, 72.0, 10.0, Color(12, 18, 28, 130))
        g.font = Theme.uiFont.deriveFont(Font.BOLD, 20f); g.color = Color(255, 225, 120)
        g.drawString("Coins: ${state.score}", 28, 46)
        g.font = Theme.uiFont.deriveFont(14f)
        g.color = Color(255, 255, 255, 220)
        g.drawString("WASD move  •  Space jump  •  Esc stop", 28, 72)
        // health bar
        val bx = w - 190; val by = h - 34
        g.color = Color(12, 18, 28, 140); Theme.rrect(g, bx - 8.0, by - 8.0, 176.0, 26.0, 8.0, Color(12, 18, 28, 140))
        g.color = Color(0x33363c); Theme.rrect(g, bx.toDouble(), by.toDouble(), 160.0, 10.0, 5.0, Color(0x33363c))
        g.color = Color(0xe06c75); Theme.rrect(g, bx.toDouble(), by.toDouble(), 160.0 * state.health / 100.0, 10.0, 5.0, Color(0xe06c75))
    }

    private fun paint2D(g: Graphics2D, w: Int, h: Int) {
        g.color = Color(0x14171c); g.fillRect(0, 0, w, h)
        val s = Math.min(w, h) / 30.0
        val cx = w / 2.0 - target.x * s; val cy = h / 2.0 - target.z * s
        g.stroke = BasicStroke(1f)
        for (i in -30..30) {
            g.color = if (i % 5 == 0) Color(255, 255, 255, 26) else Color(255, 255, 255, 11)
            g.draw(Line2D.Double(cx + i * s, 0.0, cx + i * s, h.toDouble()))
            g.draw(Line2D.Double(0.0, cy + i * s, w.toDouble(), cy + i * s))
        }
        for (o in state.project.all().filter { it.kind != "folder" && it.active }) {
            val x = cx + o.pos.x * s; val y = cy + o.pos.z * s
            val r = f(o, s)
            when (o.kind) {
                "terrain" -> { g.color = Color(0x3f7a45); g.fill(Ellipse2D.Double(x - r, y - r * 0.8, r * 2, r * 1.6)); g.color = Color(0x6fae4e); g.fill(Ellipse2D.Double(x - r * 0.85, y - r * 0.68, r * 1.7, r * 1.36)); g.color = Color(0xd9c58c); g.draw(Ellipse2D.Double(x - r, y - r * 0.8, r * 2, r * 1.6)) }
                "water" -> { }
                "trees" -> { for (k in 0 until 7) { g.color = Color(0x3f9048); val px = x + (k - 3) * r * 0.42; val py = y + Math.sin(k * 2.1) * r * 0.35; g.fill(Ellipse2D.Double(px - 6, py - 6, 12.0, 12.0)) } }
                "rocks" -> { g.color = Color(0x8a8f96); g.fill(RoundRectangle2D.Double(x - r, y - r * 0.6, r * 1.4, r * 1.2, 6.0, 6.0)); g.fill(RoundRectangle2D.Double(x - r * 0.2, y - r * 0.2, r * 1.3, r * 1.1, 6.0, 6.0)) }
                "coin" -> { g.color = Color(0xe8b33a); g.fill(Ellipse2D.Double(x - r, y - r, r * 2, r * 2)); g.color = Color(0xffd766); g.fill(Ellipse2D.Double(x - r * 0.6, y - r * 0.6, r * 1.2, r * 1.2)) }
                "player" -> { g.color = Color(0x3b82f6); g.fill(Ellipse2D.Double(x - r, y - r, r * 2, r * 2)); g.color = Color(0xc0392b); g.fill(Ellipse2D.Double(x - r * 0.4, y - r * 0.4, r * 0.8, r * 0.8)) }
                "enemy" -> { g.color = Color(0x5b9a47); g.fill(Ellipse2D.Double(x - r, y - r, r * 2, r * 2)); g.color = Color(0x222222); g.fill(Ellipse2D.Double(x - r * 0.5, y - r * 0.2, 4.0, 4.0)); g.fill(Ellipse2D.Double(x + r * 0.2, y - r * 0.2, 4.0, 4.0)) }
                "spawn" -> { g.color = Color(0xe06c75); g.draw(Ellipse2D.Double(x - r, y - r, r * 2, r * 2)) }
                else -> { g.color = o.color; g.fill(Ellipse2D.Double(x - r, y - r, r * 2, r * 2)) }
            }
            if (o === state.selected) { g.color = Color(0xffa642); g.stroke = BasicStroke(2f); g.draw(Ellipse2D.Double(x - r - 5, y - r - 5, r * 2 + 10, r * 2 + 10)); g.stroke = BasicStroke(1f) }
        }
        g.color = Theme.textDim; g.font = Theme.uiFont
        g.drawString("2D Scene View — click an object to select, drag to move", 14, h - 16)
    }
    private fun f(o: SceneObject, s: Double): Double = when (o.kind) {
        "terrain" -> 11.0 * s
        "coin" -> (8 + 5 * o.scale.x)
        "player", "enemy" -> 14.0
        "spawn" -> 10.0
        else -> 16.0
    }

    // mouse handling for 2D mode and play (2D pick/move)
    fun handle2DClick(x: Int, y: Int, drag: Boolean) {
        val s = Math.min(width, height) / 30.0
        val cx = width / 2.0 - target.x * s; val cy = height / 2.0 - target.z * s
        var best: SceneObject? = null; var bestD = Double.MAX_VALUE
        for (o in state.project.all()) {
            if (o.kind == "folder" || o.kind == "terrain" || o.kind == "water") continue
            val px = cx + o.pos.x * s; val py = cy + o.pos.z * s
            val d = Math.hypot(px - x, py - y)
            if (d < 24 && d < bestD) { best = o; bestD = d }
        }
        state.select(best)
        if (drag && best != null) {
            best.pos.x = ((x - cx) / s).coerceIn(-20.0, 20.0); best.pos.z = ((y - cy) / s).coerceIn(-20.0, 20.0)
            if (state.gridSnap) { best.pos.x = Math.round(best.pos.x * 2) / 2.0; best.pos.z = Math.round(best.pos.z * 2) / 2.0 }
            state.project.dirty = true; state.onRepaint()
        }
    }
    fun refresh() { clock += 0.016; repaint() }

    override fun paintChildren(g: Graphics) { }
}
