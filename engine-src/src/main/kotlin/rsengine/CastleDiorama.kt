package rsengine

import java.awt.Color

/** One coloured flat face of the built-in Castle Realm diorama. */
class DFace(val pts: Array<Vec3>, val col: Color, val two: Boolean, val em: Boolean)

/** One box part of the hero body. */
class HeroPart(val x: Double, val y: Double, val z: Double, val w: Double, val h: Double, val d: Double, val col: Int)

/** The little sword hero of Castle Realm. The engine view and the game use the same parts. */
object HeroModel {
    val PARTS: List<HeroPart> = listOf(
        HeroPart(0.0, 0.98, -0.23, 0.46, 0.5, 0.12, 0x3b6b9c),   // backpack
        HeroPart(0.0, 1.14, -0.3, 0.24, 0.14, 0.05, 0xd8c27a),    // pack strap
        HeroPart(-0.17, 0.3, 0.0, 0.24, 0.6, 0.26, 0x6b4a2f),     // left leg
        HeroPart(0.17, 0.3, 0.0, 0.24, 0.6, 0.26, 0x6b4a2f),      // right leg
        HeroPart(-0.17, 0.07, 0.03, 0.26, 0.16, 0.32, 0x46301e),  // left boot
        HeroPart(0.17, 0.07, 0.03, 0.26, 0.16, 0.32, 0x46301e),   // right boot
        HeroPart(0.0, 0.92, 0.0, 0.64, 0.66, 0.36, 0x7c95aa),     // tunic
        HeroPart(0.0, 1.2, 0.0, 0.68, 0.1, 0.38, 0x9fb2c3),       // tunic trim
        HeroPart(0.41, 0.98, 0.0, 0.2, 0.6, 0.24, 0x3b6ca3),      // left arm
        HeroPart(0.41, 0.64, 0.0, 0.19, 0.16, 0.22, 0xd9a77c),    // left hand
        HeroPart(-0.42, 1.06, 0.02, 0.2, 0.44, 0.24, 0x3b6ca3),   // raised sword arm
        HeroPart(-0.46, 1.33, 0.16, 0.18, 0.24, 0.22, 0x35618f),  // forearm
        HeroPart(-0.5, 1.47, 0.26, 0.19, 0.16, 0.2, 0xd9a77c),    // sword hand
        HeroPart(0.0, 1.5, 0.0, 0.42, 0.4, 0.38, 0xd9a77c),       // head
        HeroPart(0.0, 1.69, -0.02, 0.46, 0.18, 0.44, 0x4a3122),   // hair top
        HeroPart(0.0, 1.52, -0.21, 0.44, 0.34, 0.08, 0x4a3122),   // hair back
        HeroPart(-0.46, 1.52, 0.28, 0.34, 0.09, 0.12, 0xd8b56a),  // sword guard
        HeroPart(-0.49, 1.64, 0.28, 0.1, 0.2, 0.1, 0x7a5a34),     // sword grip
        HeroPart(-0.52, 2.1, 0.28, 0.13, 0.82, 0.08, 0xa8e6f5),   // blade
        HeroPart(-0.52, 2.52, 0.28, 0.07, 0.14, 0.06, 0xd9f6fd)   // blade tip shine
    )
}

/** Castle Realm: a voxel-style diorama made of tri/quad faces.
 *  The engine 3D view and the exported example game use this same geometry,
 *  so both show the same picture: terraced cliffs, waterfalls, a stone tower
 *  with battlements, a castle gate, a stone bridge, pines, floating islands,
 *  clouds and a small hero with a sword. */
object CastleDiorama {
    const val GROUND_Y = 2.26
    val PLAYER_START = Vec3(-2.3, 2.26, 6.5)

    // Engine 3D view camera (field of view 46).
    const val CAM_YAW = -4.0
    const val CAM_PITCH = 16.5
    const val CAM_DIST = 27.0
    val CAM_TARGET = Vec3(0.8, 3.3, -1.0)

    // Sky colours of the reference picture.
    const val SKY_TOP = 0x9ccfeb
    const val SKY_HORIZON = 0xcfe9f6

    private val cached: List<DFace> by lazy { Builder().build() }
    fun faces(): List<DFace> = cached

    private fun landHeight(cx: Double, cz: Double): Double {
        var h = 0.0
        // left massif: highlands at the back, meadow in front (flat steps, no gaps)
        if (cx <= -4.5 && cx >= -21.5 && cz >= -10.5 && cz <= 10.5) {
            if (cz <= -1.5) {
                val tier = Math.floor((-1.5 - cz) / 1.75).coerceIn(0.0, 3.0)
                val xt = Math.floor((-4.5 - cx) / 3.0).coerceIn(0.0, 2.0)
                val wob = if (((cx.toInt() * 7 + cz.toInt() * 13) % 5) == 0) 0.32 else 0.0
                h = Math.max(h, 3.35 + 0.62 * tier + 0.30 * xt + wob)
            } else {
                val xt = Math.floor((-4.5 - cx) / 2.5).coerceIn(0.0, 3.0)
                h = Math.max(h, 2.24 + 0.16 * xt)
            }
        }
        // foreground meadow between x = -4 and x = 0 (where the bridge starts)
        if (cx >= -3.5 && cx <= -0.5 && cz >= 3.5 && cz <= 6.5) h = Math.max(h, 2.24)
        // narrower meadow tail at the bottom so the pool shows at bottom centre
        if (cx >= -3.5 && cx <= -1.5 && cz > 6.5 && cz <= 10.5) h = Math.max(h, 2.24)
        // small cliff ledge in the river (its front face holds the near waterfall)
        if (cx >= -3.5 && cx <= -2.5 && cz >= -2.5 && cz <= -1.5) h = Math.max(h, 3.55)
        // high mesa behind the river (its face holds the far waterfall)
        if (cx >= -4.5 && cx <= -1.5 && cz >= -10.5 && cz <= -5.5) h = Math.max(h, 5.45)
        // tower hill (stepped dome)
        if (cx >= -0.5 && cx <= 3.5 && cz >= -4.5 && cz <= 0.5) {
            val dx = (cx - 1.35) / 2.65
            val dz = (cz + 2.0) / 2.75
            val d = dx * dx + dz * dz
            if (d <= 1.0) {
                val hh = 3.05 - 0.62 * d
                h = Math.max(h, 2.48 + Math.round((hh - 2.48) / 0.16) * 0.16)
            }
        }
        // right castle plateau
        if (cx >= 4.5 && cx <= 21.5 && cz >= -10.5 && cz <= 0.5) h = Math.max(h, 3.25)
        // right front meadow (bridge lands here)
        if (cx >= 4.5 && cx <= 21.5 && cz >= 1.5 && cz <= 3.5) h = Math.max(h, 2.55)
        return h
    }

    fun groundTop(x: Double, z: Double): Double = landHeight(Math.floor(x) + 0.5, Math.floor(z) + 0.5)

    /** True when the project holds the Castle Realm diorama object. */
    fun isDioramaProject(p: Project): Boolean = p.all().any { it.kind == "diorama" && it.active }

    private fun segDist(px: Double, pz: Double, ax: Double, az: Double, bx: Double, bz: Double): Double {
        val vx = bx - ax; val vz = bz - az
        val l2 = vx * vx + vz * vz
        val t = if (l2 < 1e-9) 0.0 else (((px - ax) * vx + (pz - az) * vz) / l2).coerceIn(0.0, 1.0)
        val qx = ax + vx * t; val qz = az + vz * t
        return Math.hypot(px - qx, pz - qz)
    }

    private fun isPath(x: Double, z: Double): Boolean {
        if (segDist(x, z, -7.5, 9.5, -6.5, 7.5) < 0.72) return true
        if (segDist(x, z, -6.5, 7.5, -5.5, 5.5) < 0.72) return true
        if (segDist(x, z, -5.5, 5.5, -4.5, 4.5) < 0.72) return true
        if (segDist(x, z, -4.5, 4.5, -3.5, 3.6) < 0.72) return true
        if (segDist(x, z, -3.5, 3.6, -2.5, 3.6) < 0.72) return true
        if (segDist(x, z, -2.5, 3.6, -1.5, 3.6) < 0.72) return true
        if (segDist(x, z, -1.5, 3.6, -0.5, 3.6) < 0.72) return true
        if (segDist(x, z, 4.5, 1.5, 4.5, -1.6) < 0.6) return true
        return false
    }

    private fun c(hex: Int) = Color(hex and 0xffffff)
    private fun Color.mul(f: Double) = Color((red * f).toInt().coerceIn(0, 255), (green * f).toInt().coerceIn(0, 255), (blue * f).toInt().coerceIn(0, 255))
    private fun mixc(a: Color, b: Color, t: Double): Color {
        val k = t.coerceIn(0.0, 1.0)
        return Color((a.red + (b.red - a.red) * k).toInt().coerceIn(0, 255), (a.green + (b.green - a.green) * k).toInt().coerceIn(0, 255), (a.blue + (b.blue - a.blue) * k).toInt().coerceIn(0, 255))
    }
    private fun hsh(a: Int, b: Int, s: Int): Double {
        var h = a * 374761393 + b * 668265263 + s * 1442695041
        h = (h xor (h ushr 13)) * 1274126177
        h = h xor (h ushr 16)
        return (h and 0x7fffffff) / 2147483647.0
    }

    private val GRASS_A = c(0x5f9744)
    private val GRASS_B = c(0x7eb254)
    private val PATH_A = c(0xc6a273)
    private val PATH_B = c(0xb08c5f)
    private val DIRT_A = c(0xb57a49)
    private val DIRT_B = c(0x9a6740)
    private val STONE_A = c(0xb3aca0)
    private val STONE_B = c(0x9c958a)
    private val STONE_C = c(0xc3bcae)

    private class Builder {
        val out = ArrayList<DFace>()
        fun quad(a: Vec3, b: Vec3, c: Vec3, d: Vec3, col: Color, two: Boolean = false, em: Boolean = false) {
            out.add(DFace(arrayOf(a, b, c, d), col, two, em))
        }
        fun tri(a: Vec3, b: Vec3, c: Vec3, col: Color, two: Boolean = false, em: Boolean = false) {
            out.add(DFace(arrayOf(a, b, c), col, two, em))
        }
        fun v(x: Double, y: Double, z: Double) = Vec3(x, y, z)

        /** Axis aligned block, five faces (no bottom unless asked). */
        fun box(cx: Double, cy: Double, cz: Double, w: Double, h: Double, d: Double, topCol: Color, sideCol: Color, em: Boolean = false, two: Boolean = false, bottom: Boolean = false, bottomCol: Color? = null) {
            val x0 = cx - w / 2; val x1 = cx + w / 2
            val y0 = cy - h / 2; val y1 = cy + h / 2
            val z0 = cz - d / 2; val z1 = cz + d / 2
            quad(v(x0, y1, z0), v(x0, y1, z1), v(x1, y1, z1), v(x1, y1, z0), topCol, two, em)
            quad(v(x0, y0, z1), v(x1, y0, z1), v(x1, y1, z1), v(x0, y1, z1), sideCol.mul(1.04), two, em)
            quad(v(x1, y0, z0), v(x0, y0, z0), v(x0, y1, z0), v(x1, y1, z0), sideCol.mul(0.86), two, em)
            quad(v(x1, y0, z1), v(x1, y0, z0), v(x1, y1, z0), v(x1, y1, z1), sideCol.mul(0.94), two, em)
            quad(v(x0, y0, z0), v(x0, y0, z1), v(x0, y1, z1), v(x0, y1, z0), sideCol.mul(0.82), two, em)
            if (bottom) quad(v(x0, y0, z0), v(x1, y0, z0), v(x1, y0, z1), v(x0, y0, z1), bottomCol ?: sideCol.mul(0.7), two, em)
        }

        /** Block with its own horizontal axes (xAxis = width, zAxis = depth). zAxis x xAxis must point up. */
        fun placedBox(center: Vec3, xAxis: Vec3, zAxis: Vec3, w: Double, h: Double, d: Double, topCol: Color, sideCol: Color, bottom: Boolean = false, em: Boolean = false) {
            fun p(sx: Double, sy: Double, sz: Double): Vec3 {
                val x = center.x + xAxis.x * (sx * w / 2) + zAxis.x * (sz * d / 2)
                val y = center.y + sy * h / 2
                val z = center.z + xAxis.z * (sx * w / 2) + zAxis.z * (sz * d / 2)
                return Vec3(x, y, z)
            }
            quad(p(-1.0, 1.0, -1.0), p(-1.0, 1.0, 1.0), p(1.0, 1.0, 1.0), p(1.0, 1.0, -1.0), topCol, false, em)
            quad(p(-1.0, -1.0, 1.0), p(1.0, -1.0, 1.0), p(1.0, 1.0, 1.0), p(-1.0, 1.0, 1.0), sideCol.mul(1.04), false, em)
            quad(p(1.0, -1.0, -1.0), p(-1.0, -1.0, -1.0), p(-1.0, 1.0, -1.0), p(1.0, 1.0, -1.0), sideCol.mul(0.86), false, em)
            quad(p(1.0, -1.0, 1.0), p(1.0, -1.0, -1.0), p(1.0, 1.0, -1.0), p(1.0, 1.0, 1.0), sideCol.mul(0.94), false, em)
            quad(p(-1.0, -1.0, -1.0), p(-1.0, -1.0, 1.0), p(-1.0, 1.0, 1.0), p(-1.0, 1.0, -1.0), sideCol.mul(0.82), false, em)
            if (bottom) quad(p(-1.0, -1.0, -1.0), p(1.0, -1.0, -1.0), p(1.0, -1.0, 1.0), p(-1.0, -1.0, 1.0), sideCol.mul(0.7), false, em)
        }

        fun build(): List<DFace> {
            water()
            terrain()
            waterfalls()
            bridge()
            tower()
            castle()
            trees()
            sky()
            details()
            return out
        }

        // ------------------------------------------------------------ water
        private fun water() {
            val deep = c(0x2f6f95); val mid = c(0x3f88ae); val lite = c(0x5fa9cc); val hi = c(0x93d3e8); val dark = c(0x285d7e)
            val step = 1.2
            var gx = -24.0
            while (gx < 24.0) {
                var gz = -14.4
                while (gz < 12.0) {
                    val cx = gx + step / 2; val cz = gz + step / 2
                    val ix = Math.floor(gx / step).toInt(); val iz = Math.floor(gz / step).toInt()
                    val landHere = CastleDiorama.landHeight(Math.floor(cx) + 0.5, Math.floor(cz) + 0.5) > 0.0
                    if (!landHere) {
                        val hv = hsh(ix, iz, 5)
                        var wc = mixc(deep, mid, 0.35 + 0.35 * hv)
                        // brighter pool in front of the bridge and river mouth
                        if (cz > 0.6 && cz < 5.0 && cx > -4.2 && cx < 4.4) wc = mixc(wc, lite, 0.3 + 0.22 * hv)
                        // glow near the waterfall bases
                        val dw = Math.min(Math.hypot(cx + 2.4, cz + 4.7), Math.hypot(cx + 3.05, cz + 0.5))
                        if (dw < 2.4) wc = mixc(wc, hi, (1.0 - dw / 2.4) * 0.75)
                        // foreground water on the right with a few light streaks
                        if (cz > 4.2 && cx > 0.5) wc = mixc(wc, if (hv > 0.7) lite else mid, 0.34)
                        // far river darker
                        if (cz < -5.2) wc = mixc(wc, deep, 0.5)
                        val y = 0.02
                        quad(v(gx, y, gz), v(gx, y, gz + step), v(gx + step, y, gz + step), v(gx + step, y, gz), wc)
                    }
                    gz += step
                }
                gx += step
            }
        }

        // ------------------------------------------------------------ terrain
        private fun strata(y: Double, k: Int, j: Int): Color {
            if (y < 0.45) return c(0x756a62).mul(0.92 + 0.12 * hsh(k, j, 17))
            val band = Math.floor(y / 0.66).toInt()
            val base = when (((band % 4) + 4) % 4) {
                0 -> c(0x9e968b)
                1 -> c(0x8d8378)
                2 -> c(0xab9f92)
                else -> c(0x857b72)
            }
            return base.mul(0.94 + 0.12 * hsh(k, j, band + 41))
        }

        private fun terrain() {
            for (k in -22..21) for (j in -12..10) {
                val cx = k + 0.5; val cz = j + 0.5
                val h = CastleDiorama.landHeight(cx, cz)
                if (h <= 0.0) continue
                val x0 = k.toDouble(); val x1 = x0 + 1
                val z0 = j.toDouble(); val z1 = z0 + 1
                val hv = hsh(k, j, 11)
                var top = mixc(GRASS_A, GRASS_B, 0.25 + 0.6 * hv)
                if (CastleDiorama.isPath(cx, cz)) top = mixc(PATH_A, PATH_B, hv)
                quad(v(x0, h, z0), v(x0, h, z1), v(x1, h, z1), v(x1, h, z0), top)

                side(k, j, cx, cz, h, 1, 0)
                side(k, j, cx, cz, h, -1, 0)
                side(k, j, cx, cz, h, 0, 1)
                side(k, j, cx, cz, h, 0, -1)
            }
        }

        private fun side(k: Int, j: Int, cx: Double, cz: Double, h: Double, dx: Int, dz: Int) {
            val hn = CastleDiorama.landHeight(cx + dx, cz + dz)
            val base = if (hn > 0.0) hn else -0.25
            if (h - base < 0.001) return
            val x0 = k.toDouble(); val x1 = x0 + 1
            val z0 = j.toDouble(); val z1 = z0 + 1
            fun face(yb: Double, yt: Double, col: Color) {
                when {
                    dx > 0 -> quad(v(x1, yb, z1), v(x1, yb, z0), v(x1, yt, z0), v(x1, yt, z1), col)
                    dx < 0 -> quad(v(x0, yb, z0), v(x0, yb, z1), v(x0, yt, z1), v(x0, yt, z0), col)
                    dz > 0 -> quad(v(x0, yb, z1), v(x1, yb, z1), v(x1, yt, z1), v(x0, yt, z1), col)
                    else -> quad(v(x1, yb, z0), v(x0, yb, z0), v(x0, yt, z0), v(x1, yt, z0), col)
                }
            }
            val hv = hsh(k, j, 23)
            val dirt = mixc(DIRT_A, DIRT_B, hv)
            val dirtBottom = (h - 0.52).coerceAtLeast(base)
            face(dirtBottom, h, dirt)
            var y = dirtBottom
            var guard = 0
            while (y > base + 0.02 && guard < 14) {
                val yb = (y - 0.66).coerceAtLeast(base)
                face(yb, y, strata((yb + y) / 2, k, j))
                y = yb
                guard++
            }
        }

        // ------------------------------------------------------------ waterfalls
        private fun falls(x: Double, yTop: Double, yBase: Double, z: Double, width: Double, facingZ: Boolean, seed: Int) {
            val cols = intArrayOf(0x8fcfe8, 0xbfe9f7, 0x7cc2e0)
            val bands = 3
            for (b in 0 until bands) {
                val xa = x - width / 2 + width * b / bands; val xb = x - width / 2 + width * (b + 1) / bands
                val cc = c(cols[b % cols.size])
                if (facingZ) quad(v(xa, yBase, z), v(xb, yBase, z), v(xb, yTop, z), v(xa, yTop, z), cc, true)
                else quad(v(x, yBase, xa), v(x, yBase, xb), v(x, yTop, xb), v(x, yTop, xa), cc, true)
            }
            // thin white foam streaks down the fall
            val foam = c(0xe9fafd)
            var y = yBase + 0.55
            var i = 0
            while (y < yTop - 0.25) {
                val w = width * (0.62 + 0.1 * (i % 2))
                val ox = 0.07 * Math.sin(i * 1.9 + seed)
                if (facingZ) quad(v(x - w / 2 + ox, y, z + 0.02), v(x + w / 2 + ox, y, z + 0.02), v(x + w / 2 + ox, y + 0.11, z + 0.02), v(x - w / 2 + ox, y + 0.11, z + 0.02), foam, true)
                else quad(v(x + 0.02, y, x - w / 2 + ox), v(x + 0.02, y, x + w / 2 + ox), v(x + 0.02, y + 0.11, x + w / 2 + ox), v(x + 0.02, y + 0.11, x - w / 2 + ox), foam, true)
                y += 0.62
                i++
            }
        }

        private fun waterfalls() {
            // far waterfall from the mesa into the river
            falls(-2.45, 5.45, 0.05, -4.94, 0.95, true, 1)
            // near waterfall from the cliff ledge into the pool
            falls(-3.05, 3.55, 0.05, -0.94, 1.35, true, 3)
            // foam at the bases
            val foam = c(0xd6f2fb)
            for ((i, p) in listOf(Triple(-2.45, 0.1, -4.55), Triple(-2.05, 0.08, -4.35), Triple(-2.85, 0.08, -4.4), Triple(-3.05, 0.1, -0.55), Triple(-2.55, 0.08, -0.4), Triple(-3.55, 0.08, -0.45), Triple(-3.3, 0.07, -0.3)).withIndex()) {
                box(p.first, p.second, p.third, 0.42 + 0.08 * (i % 2), 0.1, 0.42, foam, foam.mul(0.95), em = false, two = true)
            }
            // white lip at the top of each fall
            box(-2.45, 5.4, -4.9, 1.0, 0.14, 0.22, c(0xe4f7fd), c(0xd0eef8), two = true)
            box(-3.05, 3.5, -0.92, 1.35, 0.14, 0.22, c(0xe4f7fd), c(0xd0eef8), two = true)
        }

        // ------------------------------------------------------------ bridge
        private fun bridge() {
            val p0x = -0.35; val p0z = 3.5
            val dx = 4.8; val dz = -2.05
            val len = Math.sqrt(dx * dx + dz * dz)
            val ux = dx / len; val uz = dz / len
            val px = -uz; val pz = ux // perpendicular (to the left/back)
            fun bp(u: Double, y: Double, w: Double): Vec3 = Vec3(p0x + ux * u + px * w, y, p0z + uz * u + pz * w)
            val stoneTop = c(0xb1ada4); val stoneSide = c(0x96928a); val stoneDark = c(0x7b7872)
            val deckY = { u: Double -> 2.62 + 0.012 * u }
            // deck segments
            val segs = 10
            val segLen = len / segs
            for (i in 0 until segs) {
                val u = (i + 0.5) * segLen
                val cc = if (i % 2 == 0) stoneTop else stoneTop.mul(0.93)
                placedBox(bp(u, deckY(u) - 0.12, 0.0), Vec3(ux, 0.0, uz), Vec3(px, 0.0, pz), segLen + 0.02, 0.24, 1.72, cc, stoneSide.mul(if (i % 2 == 0) 1.0 else 0.93))
            }
            // piers
            val piers = doubleArrayOf(0.35, 2.5, 4.9)
            for (p in piers) {
                val top = deckY(p) - 0.24
                val h = top + 0.35
                placedBox(bp(p, top - h / 2, 0.0), Vec3(ux, 0.0, uz), Vec3(px, 0.0, pz), 0.4, h, 1.9, stoneDark.mul(1.05), stoneDark, bottom = false)
            }
            // arch walls on both sides
            for (span in 0 until piers.size - 1) {
                val ua = piers[span] + 0.2; val ub = piers[span + 1] - 0.2
                val strips = 10
                for (sd in intArrayOf(-1, 1)) {
                    val w = 0.87 * sd
                    val col = if (sd > 0) stoneSide.mul(0.98) else stoneSide.mul(0.8)
                    for (s in 0 until strips) {
                        val t0 = s.toDouble() / strips; val t1 = (s + 1.0) / strips
                        fun curve(t: Double): Double {
                            val q = 2 * t - 1
                            return 0.5 + 1.68 * Math.sqrt((1.0 - q * q).coerceAtLeast(0.0))
                        }
                        val yb = Math.min(curve(t0), curve(t1))
                        val yt = deckY((ua + ub) / 2) - 0.24
                        if (yt - yb < 0.02) continue
                        val a = ua + (ub - ua) * t0; val b = ua + (ub - ua) * t1
                        if (sd > 0) quad(bp(a, yb, w), bp(b, yb, w), bp(b, yt, w), bp(a, yt, w), col)
                        else quad(bp(b, yb, w), bp(a, yb, w), bp(a, yt, w), bp(b, yt, w), col)
                    }
                    // low parapet along the deck edge
                    for (i in 0 until segs) {
                        val u = (i + 0.5) * segLen
                        val col2 = if (i % 3 == 0) stoneTop else stoneSide.mul(0.97)
                        placedBox(bp(u, deckY(u) + 0.13, 0.80 * sd), Vec3(ux, 0.0, uz), Vec3(px, 0.0, pz), segLen - 0.03, 0.26, 0.15, col2, col2.mul(0.92))
                    }
                    for (p in doubleArrayOf(0.12, 2.5, 5.1)) {
                        placedBox(bp(p, deckY(p) + 0.2, 0.80 * sd), Vec3(ux, 0.0, uz), Vec3(px, 0.0, pz), 0.22, 0.54, 0.22, stoneTop, stoneSide.mul(0.94))
                    }
                }
            }
            // ramp stones at the left end
            placedBox(bp(0.05, 2.38, 0.0), Vec3(ux, 0.0, uz), Vec3(px, 0.0, pz), 0.3, 0.2, 1.72, stoneTop.mul(0.96), stoneSide)
        }

        // ------------------------------------------------------------ round tower
        private fun tower() {
            val tcx = 1.35; val tcz = -2.0
            val baseY = 2.86
            val segs = 12
            val rowH = 0.6
            val rows = 9
            val stone = c(0x9d9a92); val stoneLight = c(0xb4b1a7); val stoneDark = c(0x807d76)
            fun ring(r: Double, y0: Double, y1: Double, colBase: Color, seed: Int) {
                for (i in 0 until segs) {
                    val a0 = i.toDouble() / segs * Math.PI * 2
                    val a1 = (i + 1.0) / segs * Math.PI * 2
                    val p0 = v(tcx + Math.cos(a0) * r, 0.0, tcz + Math.sin(a0) * r)
                    val p1 = v(tcx + Math.cos(a1) * r, 0.0, tcz + Math.sin(a1) * r)
                    val cc = colBase.mul(0.90 + 0.18 * hsh(i, seed, 13))
                    quad(v(p1.x, y0, p1.z), v(p0.x, y0, p0.z), v(p0.x, y1, p0.z), v(p1.x, y1, p1.z), cc)
                }
            }
            // plinth (wider at the base)
            ring(1.32, baseY, baseY + 0.7, stoneDark.mul(1.08), 0)
            ring(1.26, baseY + 0.7, baseY + 1.2, stone, 1)
            // shaft
            for (r in 0 until rows - 2) {
                val y0 = baseY + 1.2 + r * rowH
                val col = if (r % 2 == 0) stone else stoneLight.mul(0.96)
                ring(1.13, y0, y0 + rowH, col, 10 + r)
            }
            val topY = baseY + 1.2 + (rows - 2) * rowH
            // flared parapet ring
            ring(1.28, topY, topY + 0.42, stoneLight, 30)
            // dark platform top
            val topY2 = topY + 0.42
            for (i in 0 until segs) {
                val a0 = i.toDouble() / segs * Math.PI * 2
                val a1 = (i + 1.0) / segs * Math.PI * 2
                val p0 = v(tcx + Math.cos(a0) * 1.16, topY2, tcz + Math.sin(a0) * 1.16)
                val p1 = v(tcx + Math.cos(a1) * 1.16, topY2, tcz + Math.sin(a1) * 1.16)
                val ctr = v(tcx, topY2, tcz)
                tri(ctr, p1, p0, stoneDark.mul(0.82))
            }
            // merlons around the top
            for (i in 0 until segs) {
                if (i % 2 != 0) continue
                val a = (i + 0.5) / segs * Math.PI * 2
                val rad = v(Math.cos(a), 0.0, Math.sin(a))
                val tan = v(Math.sin(a), 0.0, -Math.cos(a))
                val ctr = v(tcx + rad.x * 1.13, topY2 + 0.26, tcz + rad.z * 1.13)
                placedBox(ctr, tan, rad, 0.46, 0.52, 0.34, stoneLight, stone.mul(0.98))
            }
            // door on the front (angle 90 deg = +z)
            val da = Math.toRadians(96.0)
            val drad = v(Math.cos(da), 0.0, Math.sin(da)); val dtan = v(-Math.sin(da), 0.0, Math.cos(da))
            fun radialQuad(ang: Double, off: Double, y0: Double, y1: Double, halfW: Double, col: Color, two: Boolean = false) {
                val r = v(Math.cos(ang), 0.0, Math.sin(ang)); val t = v(-Math.sin(ang), 0.0, Math.cos(ang))
                fun q(s: Double, y: Double) = v(tcx + r.x * off + t.x * s, y, tcz + r.z * off + t.z * s)
                quad(q(halfW, y0), q(-halfW, y0), q(-halfW, y1), q(halfW, y1), col, two)
            }
            // door frame and dark opening
            radialQuad(da, 1.34, baseY, baseY + 1.15, 0.46, stoneLight)
            radialQuad(da, 1.35, baseY, baseY + 1.02, 0.33, c(0x35312d))
            radialQuad(da, 1.355, baseY + 0.06, baseY + 0.55, 0.2, c(0xd8a24a))
            // windows
            radialQuad(Math.toRadians(72.0), 1.2, baseY + 3.2, baseY + 4.0, 0.10, c(0x2e2b28))
            radialQuad(Math.toRadians(96.0), 1.2, baseY + 4.35, baseY + 5.15, 0.10, c(0x2e2b28))
            radialQuad(Math.toRadians(120.0), 1.2, baseY + 2.7, baseY + 3.4, 0.10, c(0x2e2b28))
            radialQuad(Math.toRadians(140.0), 1.2, baseY + 4.3, baseY + 5.0, 0.10, c(0x2e2b28))
            // stone steps at the door
            box(tcx, 2.95, tcz + 1.45, 1.0, 0.2, 0.5, stoneLight, stone)
        }

        // ------------------------------------------------------------ castle
        private fun stoneFaceZ(x0: Double, x1: Double, y0: Double, y1: Double, z: Double, face: Boolean, seed: Int) {
            val rows = Math.max(1, Math.round((y1 - y0) / 0.42).toInt())
            val cols = Math.max(1, Math.round((x1 - x0) / 0.5).toInt())
            val base = c(0xa29f97)
            for (r in 0 until rows) for (cc in 0 until cols) {
                val xa = x0 + (x1 - x0) * cc / cols; val xb = x0 + (x1 - x0) * (cc + 1) / cols
                val ya = y0 + (y1 - y0) * r / rows; val yb = y0 + (y1 - y0) * (r + 1) / rows
                val col = base.mul(0.86 + 0.24 * hsh(cc, r, seed))
                if (face) quad(v(xa, ya, z), v(xb, ya, z), v(xb, yb, z), v(xa, yb, z), col)
                else quad(v(xb, ya, z), v(xa, ya, z), v(xa, yb, z), v(xb, yb, z), col)
            }
        }
        private fun stoneFaceX(x: Double, z0: Double, z1: Double, y0: Double, y1: Double, left: Boolean, seed: Int) {
            val rows = Math.max(1, Math.round((y1 - y0) / 0.42).toInt())
            val cols = Math.max(1, Math.round((z1 - z0) / 0.5).toInt())
            val base = c(0x99968e)
            for (r in 0 until rows) for (cc in 0 until cols) {
                val za = z0 + (z1 - z0) * cc / cols; val zb = z0 + (z1 - z0) * (cc + 1) / cols
                val ya = y0 + (y1 - y0) * r / rows; val yb = y0 + (y1 - y0) * (r + 1) / rows
                val col = base.mul(if (left) 0.86 + 0.2 * hsh(cc, r, seed) else 0.94 + 0.2 * hsh(cc, r, seed))
                if (!left) quad(v(x, ya, zb), v(x, ya, za), v(x, yb, za), v(x, yb, zb), col)
                else quad(v(x, ya, za), v(x, ya, zb), v(x, yb, zb), v(x, yb, za), col)
            }
        }

        private fun merlons(x0: Double, x1: Double, yTop: Double, z: Double, depth: Double, acrossZ: Boolean = false, axisAt: Double = 0.0) {
            val stone = c(0xa6a39b)
            val w = 0.34; val gap = 0.28
            var x = x0 + 0.05
            var i = 0
            while (x + w <= x1 + 0.001) {
                val cc = stone.mul(0.94 + 0.12 * hsh(i, 3, 19))
                if (acrossZ) box(axisAt, yTop + 0.19, x + w / 2, depth, 0.38, w, cc.mul(1.06), cc)
                else box(x + w / 2, yTop + 0.19, z, w, 0.38, depth, cc.mul(1.06), cc)
                x += w + gap
                i++
            }
        }

        private fun castle() {
            val baseY = 3.25
            val stoneTop = c(0xaaa79f); val stoneSide = c(0x939088); val stoneDark = c(0x7c7972)
            val wallZ = -2.3; val wallD = 0.72
            // --- left wall with the gate ---
            val wallTop = baseY + 2.35
            // left part of the wall (x 4.2 .. 4.42)
            box(4.31, baseY + 1.175, wallZ, 0.22, 2.35, wallD, stoneTop, stoneSide)
            // gate lintel (x 4.42 .. 5.32, above the gate)
            box(4.87, baseY + 2.35 - 0.35, wallZ, 0.9, 0.7, wallD, stoneTop, stoneSide)
            stoneFaceZ(4.42, 5.32, baseY + 1.75, wallTop - 0.02, wallZ + wallD / 2 + 0.01, true, 4)
            // right part of the wall (x 5.32 .. 5.45 narrow pier next to the big tower)
            box(5.39, baseY + 1.175, wallZ, 0.14, 2.35, wallD, stoneTop, stoneSide)
            // gate opening: dark with warm light inside
            val gz = wallZ + wallD / 2 + 0.02
            quad(v(4.42, baseY, gz), v(5.32, baseY, gz), v(5.32, baseY + 1.8, gz), v(4.42, baseY + 1.8, gz), c(0x2c2723))
            quad(v(4.62, baseY, gz + 0.01), v(5.12, baseY, gz + 0.01), v(5.12, baseY + 1.32, gz + 0.01), v(4.62, baseY + 1.32, gz + 0.01), c(0x8a6a3c))
            quad(v(4.76, baseY, gz + 0.02), v(4.98, baseY, gz + 0.02), v(4.98, baseY + 1.0, gz + 0.02), v(4.76, baseY + 1.0, gz + 0.02), c(0xe7bd62))
            // stone arch corners over the opening
            tri(v(4.42, baseY + 1.45, gz + 0.03), v(4.42, baseY + 1.8, gz + 0.03), v(4.72, baseY + 1.8, gz + 0.03), stoneSide.mul(0.95))
            tri(v(5.32, baseY + 1.45, gz + 0.03), v(5.32, baseY + 1.8, gz + 0.03), v(5.02, baseY + 1.8, gz + 0.03), stoneSide.mul(0.95))
            // lintel blocks above the arch
            box(4.87, baseY + 2.05, wallZ, 1.1, 0.28, wallD + 0.06, stoneTop.mul(1.04), stoneSide.mul(1.04))
            merlons(4.2, 5.32, wallTop, wallZ, wallD - 0.04)
            // small square turret left of the gate
            box(4.22, baseY + 1.5, wallZ - 0.05, 0.78, 3.0, 0.9, stoneTop, stoneSide)
            stoneFaceZ(3.83, 4.61, baseY, baseY + 3.0, wallZ - 0.05 + 0.46, true, 12)
            merlons(3.84, 4.6, baseY + 3.0, wallZ - 0.05, 0.5)
            // --- big square gate tower ---
            val tx0 = 5.45; val tx1 = 7.45; val tz0 = -3.3; val tz1 = -1.3
            val tcx = (tx0 + tx1) / 2; val tcz = (tz0 + tz1) / 2
            val tTop = baseY + 4.15
            box(tcx, baseY + 2.075, tcz, tx1 - tx0, 4.15, tz1 - tz0, c(0x85827b), stoneSide)
            stoneFaceZ(tx0, tx1, baseY, tTop, tz1 + 0.012, true, 21)
            stoneFaceX(tx0 - 0.012, tz0, tz1, baseY, tTop, true, 22)
            stoneFaceX(tx1 + 0.012, tz0, tz1, baseY, tTop, false, 23)
            // dark parapet top
            quad(v(tx0 + 0.22, tTop + 0.012, tz0 + 0.22), v(tx0 + 0.22, tTop + 0.012, tz1 - 0.22), v(tx1 - 0.22, tTop + 0.012, tz1 - 0.22), v(tx1 - 0.22, tTop + 0.012, tz0 + 0.22), stoneDark.mul(0.85))
            // battlement rim
            box(tcx, tTop + 0.07, tz1 - 0.14, tx1 - tx0, 0.14, 0.28, stoneTop, stoneSide)
            box(tcx, tTop + 0.07, tz0 + 0.14, tx1 - tx0, 0.14, 0.28, stoneTop, stoneSide)
            // merlons on all four sides
            merlons(tx0, tx1, tTop + 0.14, tz1 - 0.14, 0.3)
            merlons(tx0, tx1, tTop + 0.14, tz0 + 0.14, 0.3)
            merlons(tz0, tz1, tTop + 0.14, tx0 + 0.14, 0.3, acrossZ = true, axisAt = tx0 + 0.14)
            merlons(tz0, tz1, tTop + 0.14, tx1 - 0.14, 0.3, acrossZ = true, axisAt = tx1 - 0.14)
            // tower windows
            val wz = tz1 + 0.03
            quad(v(6.0, baseY + 2.3, wz), v(6.22, baseY + 2.3, wz), v(6.22, baseY + 3.1, wz), v(6.0, baseY + 3.1, wz), c(0x2f2c29))
            quad(v(6.7, baseY + 2.3, wz), v(6.92, baseY + 2.3, wz), v(6.92, baseY + 3.1, wz), v(6.7, baseY + 3.1, wz), c(0x2f2c29))
            quad(v(6.0, baseY + 0.5, tz1 + 0.03), v(6.32, baseY + 0.5, tz1 + 0.03), v(6.32, baseY + 1.4, tz1 + 0.03), v(6.0, baseY + 1.4, tz1 + 0.03), c(0x3b3027))
            // --- right wall ---
            val rTop = baseY + 2.2
            box(8.85, baseY + 1.1, wallZ, 3.1, 2.2, wallD, stoneTop, stoneSide)
            stoneFaceZ(7.45, 10.4, baseY, rTop, wallZ + wallD / 2 + 0.012, true, 31)
            merlons(7.45, 10.4, rTop, wallZ, wallD - 0.04)
            // end turret on the right
            box(10.45, baseY + 1.35, wallZ - 0.02, 0.7, 2.7, 0.86, stoneTop, stoneSide)
            merlons(10.12, 10.78, baseY + 2.7, wallZ - 0.02, 0.48)
        }

        // ------------------------------------------------------------ pines
        private fun pine(x: Double, gy: Double, z: Double, size: Double, seed: Int) {
            val trunk = c(0x6d4a2d)
            box(x, gy + 0.45 * size, z, 0.28 * size, 0.9 * size, 0.28 * size, trunk.mul(1.05), trunk)
            val cols = intArrayOf(0x2e6a3b, 0x377b43, 0x41894a, 0x4d9a52)
            val widths = doubleArrayOf(0.98, 0.76, 0.56, 0.36)
            for (t in 0..3) {
                val w = widths[t] * size
                val y = gy + (0.72 + t * 0.46) * size
                val cc = c(cols[t]).mul(0.94 + 0.1 * hsh(t, seed, 3))
                box(x + 0.04 * Math.sin(t * 1.7 + seed), y, z, w, 0.44 * size, w, cc.mul(1.06), cc)
                if (t == 0 || t == 1) {
                    box(x + w * 0.42, y - 0.02 * size, z + w * 0.08, w * 0.42, 0.34 * size, w * 0.52, cc.mul(1.02), cc.mul(0.94))
                    box(x - w * 0.08, y - 0.02 * size, z + w * 0.42, w * 0.46, 0.34 * size, w * 0.42, cc.mul(1.02), cc.mul(0.9))
                }
            }
        }

        private fun trees() {
            val spots = listOf(
                // left foreground meadow
                doubleArrayOf(-11.3, 2.2, 1.42), doubleArrayOf(-9.4, 4.9, 1.34), doubleArrayOf(-11.6, 7.5, 1.24),
                doubleArrayOf(-8.2, 1.5, 1.18), doubleArrayOf(-7.0, 7.9, 1.02), doubleArrayOf(-6.2, 4.8, 0.82),
                // left highlands
                doubleArrayOf(-10.4, -2.6, 1.12), doubleArrayOf(-8.4, -4.4, 1.02), doubleArrayOf(-10.8, -6.4, 1.08),
                doubleArrayOf(-6.6, -7.4, 0.95), doubleArrayOf(-7.8, -9.4, 0.95), doubleArrayOf(-5.6, -3.1, 0.9),
                // mesa top
                doubleArrayOf(-3.6, -7.4, 0.98), doubleArrayOf(-2.2, -9.2, 0.9),
                // tower hill and saddle
                doubleArrayOf(-0.3, -0.3, 0.88), doubleArrayOf(3.2, -0.5, 0.84), doubleArrayOf(2.5, -4.7, 0.9),
                // right meadow
                doubleArrayOf(7.1, 2.6, 1.26), doubleArrayOf(10.5, 2.2, 1.38), doubleArrayOf(9.0, 3.4, 1.12),
                doubleArrayOf(5.9, 3.3, 0.92), doubleArrayOf(11.6, -1.5, 1.08),
                // wide side forests for the engine 3D view
                doubleArrayOf(-13.2, 2.6, 1.3), doubleArrayOf(-14.6, 5.2, 1.2), doubleArrayOf(-15.8, -2.8, 1.15),
                doubleArrayOf(-13.6, -5.6, 1.05), doubleArrayOf(-17.4, 0.4, 1.2), doubleArrayOf(-16.2, 6.8, 1.15),
                doubleArrayOf(-18.8, -6.4, 1.1), doubleArrayOf(-15.2, 8.4, 1.1), doubleArrayOf(-20.2, 2.2, 1.2),
                doubleArrayOf(-19.4, -1.8, 1.05), doubleArrayOf(-12.6, -8.4, 1.0), doubleArrayOf(-18.2, -9.2, 1.0),
                doubleArrayOf(13.2, 2.4, 1.25), doubleArrayOf(15.0, -1.6, 1.15), doubleArrayOf(16.4, 2.9, 1.3),
                doubleArrayOf(18.2, 0.1, 1.15), doubleArrayOf(14.6, -6.2, 1.1), doubleArrayOf(19.4, 2.2, 1.2),
                doubleArrayOf(12.6, 3.4, 0.95), doubleArrayOf(20.2, -2.6, 1.1), doubleArrayOf(17.0, -8.4, 1.05)
            )
            for ((i, s) in spots.withIndex()) {
                val gy = CastleDiorama.groundTop(s[0], s[1])
                if (gy > 0.0) pine(s[0], gy, s[1], s[2], i + 1)
            }
        }

        // ------------------------------------------------------------ sky: floating islands and clouds
        private fun floating(cx: Double, cy: Double, cz: Double, w: Double, d: Double, seed: Int, grassy: Boolean, treeSpots: List<DoubleArray>) {
            val grass = Color(0x74a852); val grassTop = Color(0x84b95c)
            val dirt = c(0x93683f); val dirt2 = c(0x7d5836)
            val rock = c(0x8d8780); val rockDark = c(0x77726c)
            if (grassy) {
                box(cx, cy, cz, w, 0.34, d, grassTop, grass)
                box(cx - w * 0.32, cy + 0.1, cz + d * 0.12, w * 0.4, 0.26, d * 0.45, grassTop.mul(1.03), grass.mul(0.98))
                box(cx + w * 0.34, cy + 0.06, cz - d * 0.1, w * 0.36, 0.22, d * 0.5, grassTop, grass.mul(0.95))
            } else {
                box(cx, cy, cz, w, 0.36, d, c(0x99938c), c(0x847e77), bottom = true)
            }
            if (grassy) {
                box(cx, cy - 0.5, cz, w * 0.82, 0.5, d * 0.82, dirt, dirt2.mul(0.95), bottom = true)
                box(cx + w * 0.05, cy - 1.0, cz, w * 0.56, 0.62, d * 0.56, rock.mul(1.04), rock, bottom = true)
            } else {
                box(cx, cy - 0.46, cz, w * 0.78, 0.46, d * 0.78, rock.mul(1.02), rockDark, bottom = true)
                box(cx + w * 0.05, cy - 0.92, cz, w * 0.5, 0.52, d * 0.5, rock.mul(1.04), rock, bottom = true)
            }
            box(cx - w * 0.06, cy - (if (grassy) 1.5 else 1.34), cz + d * 0.04, w * 0.3, 0.5, d * 0.34, rockDark, rockDark.mul(0.9), bottom = true)
            for ((i, t) in treeSpots.withIndex()) {
                pine(cx + t[0], cy + 0.14, cz + t[1], t[2], seed * 7 + i)
            }
        }

        private fun clouds() {
            val white = c(0xffffff); val shade = c(0xe3f0f9)
            val under = c(0xd7e7f2)
            fun cloud(cx: Double, cy: Double, cz: Double, w: Double, seed: Int) {
                box(cx, cy, cz, w, 0.55, 1.3, white, shade, em = true, two = true, bottom = true, bottomCol = under)
                box(cx - w * 0.28, cy + 0.3, cz, w * 0.42, 0.42, 1.0, white, shade, em = true, two = true, bottom = true, bottomCol = under)
                box(cx + w * 0.3, cy - 0.08, cz + 0.1, w * 0.44, 0.4, 1.0, white, shade.mul(0.99), em = true, two = true, bottom = true, bottomCol = under)
            }
            cloud(-8.6, 12.5, -13.0, 4.0, 1)
            cloud(-2.4, 13.3, -15.0, 2.9, 2)
            cloud(4.2, 12.8, -14.0, 3.4, 3)
            cloud(10.2, 12.2, -13.0, 2.6, 4)
        }

        private fun sky() {
            // big floating island top-right with pines
            floating(6.5, 10.5, -6.2, 3.5, 2.6, 5, true, listOf(doubleArrayOf(-0.95, 0.15, 1.0), doubleArrayOf(0.95, -0.1, 1.1), doubleArrayOf(0.05, 0.5, 0.86)))
            // floating island top-centre-left with one pine
            floating(-0.5, 10.0, -7.8, 2.35, 1.9, 3, true, listOf(doubleArrayOf(-0.35, -0.1, 0.92)))
            // small floating rocks
            floating(2.9, 8.8, -10.4, 1.15, 0.95, 9, false, emptyList())
            floating(8.8, 8.1, -9.6, 1.35, 1.1, 10, false, emptyList())
            floating(4.8, 7.8, -11.6, 0.95, 0.8, 11, false, emptyList())
            clouds()
        }

        // ------------------------------------------------------------ small details
        private fun details() {
            // shore rocks
            val rock = c(0x928d86)
            box(4.7, 0.22, 3.95, 0.8, 0.55, 0.8, rock.mul(1.08), rock)
            box(5.5, 0.16, 4.15, 0.6, 0.42, 0.6, rock.mul(1.05), rock.mul(0.94))
            box(6.4, 0.2, 4.05, 0.75, 0.5, 0.7, rock, rock.mul(0.92))
            box(-3.7, 0.14, -2.6, 0.55, 0.4, 0.55, rock.mul(1.05), rock.mul(0.95))
            // light shore foam along the cliffs and the bridge piers
            val shore = c(0xc4e9f6); val shore2 = c(0xdaf3fb)
            for (i in 0 until 8) {
                val x0 = 4.3 + i * 0.82
                quad(v(x0, 0.07, 4.02), v(x0 + 0.78, 0.07, 4.02), v(x0 + 0.66, 0.07, 4.34), v(x0 - 0.06, 0.07, 4.34), if (i % 2 == 0) shore else shore2, two = true)
            }
            for (i in 0 until 4) {
                val z0 = 3.15 + i * 0.8
                quad(v(0.02, 0.07, z0), v(0.34, 0.07, z0 + 0.06), v(0.34, 0.07, z0 + 0.72), v(0.02, 0.07, z0 + 0.78), if (i % 2 == 0) shore else shore2, two = true)
            }
            for (i in 0 until 3) {
                val z0 = 7.15 + i * 1.0
                quad(v(-1.02, 0.07, z0), v(-0.68, 0.07, z0 + 0.05), v(-0.68, 0.07, z0 + 0.85), v(-1.02, 0.07, z0 + 0.9), shore, two = true)
            }
            // grass tufts on the cliffs
            val tuft = c(0x5f9c46)
            for ((i, p) in listOf(Triple(-6.5, 3.4, -1.0), Triple(7.4, 4.6, 3.8), Triple(8.6, 4.7, 3.6), Triple(10.2, 4.9, 3.9), Triple(-3.2, 4.6, 4.1)).withIndex()) {
                val gy = CastleDiorama.groundTop(p.first, p.second)
                box(p.first, gy + 0.1, p.second, 0.36, 0.22, 0.14, tuft.mul(1.05), tuft.mul(0.95))
                box(p.first + 0.2, gy + 0.08, p.second, 0.14, 0.18, 0.14, tuft, tuft.mul(0.9))
            }
            // yellow flowers on the meadow
            val petal = c(0xffd94a)
            for (p in listOf(doubleArrayOf(-5.7, 6.2), doubleArrayOf(-3.4, 4.3), doubleArrayOf(-6.3, 8.2), doubleArrayOf(5.6, 2.4), doubleArrayOf(6.4, 3.1), doubleArrayOf(8.2, 2.8), doubleArrayOf(7.2, 3.6))) {
                val gy = CastleDiorama.groundTop(p[0], p[1])
                if (gy <= 0.0) continue
                box(p[0], gy + 0.1, p[1], 0.07, 0.2, 0.07, c(0x4c8a3c), c(0x4c8a3c))
                box(p[0], gy + 0.24, p[1], 0.26, 0.16, 0.22, petal, petal.mul(0.92))
                box(p[0], gy + 0.3, p[1], 0.12, 0.1, 0.12, c(0xf3a83a), c(0xf3a83a))
            }
        }
    }
}
