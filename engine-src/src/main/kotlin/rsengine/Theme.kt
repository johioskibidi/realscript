package rsengine

import java.awt.*
import java.awt.geom.*

/** Colors and small drawing helpers that give RealScript Engine the dark editor look. */
object Theme {
    val window = Color(0x1e1f22)
    val panel = Color(0x26282c)
    val panelAlt = Color(0x2b2d31)
    val header = Color(0x2d3036)
    val toolbar = Color(0x232529)
    val editorBg = Color(0x1e1f22)
    val gutter = Color(0x26282c)
    val input = Color(0x1b1c1f)
    val border = Color(0x3a3d44)
    val borderSoft = Color(0x33363c)
    val text = Color(0xd7dae0)
    val textDim = Color(0x9aa0aa)
    val textFaint = Color(0x6f7681)
    val accent = Color(0x2f7fd8)
    val accentBright = Color(0x4c9df0)
    val accentDark = Color(0x1f4f86)
    val selection = Color(0x2f4f7a)
    val selectionRow = Color(0x234a7d)
    val green = Color(0x4ec97a)
    val yellow = Color(0xe5c07b)
    val orange = Color(0xe59a4c)
    val red = Color(0xe06c75)
    val purple = Color(0xc586c0)
    val blue = Color(0x569cd6)
    val cyan = Color(0x4ec9b0)
    val string = Color(0xce9178)
    val comment = Color(0x6a9955)
    val number = Color(0xb5cea8)

    val uiFont: Font = pickFont(listOf("Segoe UI", "Inter", "Arial"), Font.PLAIN, 12f)
    val uiBold: Font = uiFont.deriveFont(Font.BOLD)
    val smallFont: Font = uiFont.deriveFont(11f)
    val monoFont: Font = pickFont(listOf("Cascadia Code", "Consolas", "JetBrains Mono", "Courier New"), Font.PLAIN, 13f)

    private fun pickFont(names: List<String>, style: Int, size: Float): Font {
        val installed = GraphicsEnvironment.getLocalGraphicsEnvironment().availableFontFamilyNames.toSet()
        for (n in names) if (installed.contains(n)) return Font(n, style, size.toInt()).deriveFont(size)
        return Font(Font.MONOSPACED, style, size.toInt()).deriveFont(size)
    }

    fun rrect(g: Graphics2D, x: Double, y: Double, w: Double, h: Double, r: Double, fill: Color?, stroke: Color? = null, sw: Float = 1f) {
        val p = RoundRectangle2D.Double(x, y, w, h, r, r)
        if (fill != null) { g.color = fill; g.fill(p) }
        if (stroke != null) { g.color = stroke; g.stroke = BasicStroke(sw); g.draw(p) }
    }

    fun text(g: Graphics2D, s: String, x: Int, y: Int, color: Color = text, font: Font = uiFont) {
        g.font = font; g.color = color; g.drawString(s, x, y)
    }

    fun centered(g: Graphics2D, s: String, r: Rectangle, color: Color = text, font: Font = uiFont) {
        g.font = font
        val fm = g.fontMetrics
        val x = r.x + (r.width - fm.stringWidth(s)) / 2
        val y = r.y + (r.height - fm.height) / 2 + fm.ascent
        g.color = color
        g.drawString(s, x, y)
    }
}

/** Small vector icons so the app does not depend on emoji fonts or image files. */
object Icons {
    fun draw(g0: Graphics2D, kind: String, x: Int, y: Int, s: Int, tint: Color = Theme.textDim) {
        val g = g0.create() as Graphics2D
        g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON)
        g.stroke = BasicStroke((s / 11f).coerceAtLeast(1.2f), BasicStroke.CAP_ROUND, BasicStroke.JOIN_ROUND)
        val cx = x + s / 2.0; val cy = y + s / 2.0; val r = s / 2.0
        when (kind) {
            "folder" -> {
                g.color = Color(0xd7b45a)
                val path = Path2D.Double()
                path.moveTo(cx - r * 0.85, cy - r * 0.55); path.lineTo(cx - r * 0.2, cy - r * 0.55)
                path.lineTo(cx, cy - r * 0.3); path.lineTo(cx + r * 0.85, cy - r * 0.3)
                path.lineTo(cx + r * 0.85, cy + r * 0.6); path.lineTo(cx - r * 0.85, cy + r * 0.6); path.closePath()
                g.fill(path)
            }
            "cube" -> {
                g.color = tint
                val top = Path2D.Double(); top.moveTo(cx, cy - r * 0.85); top.lineTo(cx + r * 0.78, cy - r * 0.4); top.lineTo(cx, cy + r * 0.02); top.lineTo(cx - r * 0.78, cy - r * 0.4); top.closePath()
                g.fill(top)
                g.color = tint.darker()
                val l = Path2D.Double(); l.moveTo(cx - r * 0.78, cy - r * 0.4); l.lineTo(cx, cy + r * 0.02); l.lineTo(cx, cy + r * 0.86); l.lineTo(cx - r * 0.78, cy + r * 0.42); l.closePath(); g.fill(l)
                g.color = tint.brighter()
                val rr = Path2D.Double(); rr.moveTo(cx + r * 0.78, cy - r * 0.4); rr.lineTo(cx, cy + r * 0.02); rr.lineTo(cx, cy + r * 0.86); rr.lineTo(cx + r * 0.78, cy + r * 0.42); rr.closePath(); g.fill(rr)
            }
            "camera" -> {
                g.color = tint
                val body = RoundRectangle2D.Double(cx - r * 0.85, cy - r * 0.45, r * 1.7, r * 1.15, r * 0.3, r * 0.3); g.fill(body)
                val len = Path2D.Double(); len.moveTo(cx + r * 0.78, cy - r * 0.1); len.lineTo(cx + r * 1.25, cy - r * 0.5); len.lineTo(cx + r * 1.25, cy + r * 0.5); len.lineTo(cx + r * 0.78, cy + r * 0.15); len.closePath(); g.fill(len)
                g.color = Color(0x1e1f22); val e = Ellipse2D.Double(cx - r * 0.5, cy - r * 0.3, r * 0.75, r * 0.75); g.fill(e)
            }
            "light" -> {
                g.color = Color(0xe5c07b)
                val e = Ellipse2D.Double(cx - r * 0.38, cy - r * 0.38, r * 0.76, r * 0.76); g.fill(e)
                g.stroke = BasicStroke(1.4f, BasicStroke.CAP_ROUND, BasicStroke.JOIN_ROUND)
                for (i in 0 until 8) {
                    val a = i * Math.PI / 4
                    g.drawLine((cx + Math.cos(a) * r * 0.6).toInt(), (cy + Math.sin(a) * r * 0.6).toInt(), (cx + Math.cos(a) * r * 0.95).toInt(), (cy + Math.sin(a) * r * 0.95).toInt())
                }
            }
            "terrain" -> {
                g.color = tint
                val p = Path2D.Double(); p.moveTo(cx - r * 0.95, cy + r * 0.5); p.lineTo(cx - r * 0.25, cy - r * 0.55); p.lineTo(cx + r * 0.1, cy - r * 0.05); p.lineTo(cx + r * 0.42, cy - r * 0.4); p.lineTo(cx + r * 0.95, cy + r * 0.5); p.closePath(); g.fill(p)
            }
            "water" -> {
                g.color = Color(0x4c9df0)
                for (k in 0 until 3) {
                    val yy = cy - r * 0.45 + k * r * 0.45
                    val p = Path2D.Double(); p.moveTo(cx - r * 0.9, yy)
                    p.quadTo(cx - r * 0.45, yy - r * 0.3, cx, yy); p.quadTo(cx + r * 0.45, yy + r * 0.3, cx + r * 0.9, yy)
                    g.draw(p)
                }
            }
            "rocks" -> {
                g.color = Color(0x9aa0aa)
                val p = Path2D.Double(); p.moveTo(cx - r * 0.8, cy + r * 0.6); p.lineTo(cx - r * 0.45, cy - r * 0.4); p.lineTo(cx + r * 0.05, cy - r * 0.65); p.lineTo(cx + r * 0.55, cy - r * 0.15); p.lineTo(cx + r * 0.8, cy + r * 0.6); p.closePath(); g.fill(p)
            }
            "trees" -> {
                g.color = Color(0x4f9a5c)
                val t = Path2D.Double(); t.moveTo(cx, cy - r * 0.9); t.lineTo(cx + r * 0.65, cy + r * 0.15); t.lineTo(cx - r * 0.65, cy + r * 0.15); t.closePath(); g.fill(t)
                g.color = Color(0x7a5a3a); g.fill(RoundRectangle2D.Double(cx - r * 0.14, cy + r * 0.1, r * 0.28, r * 0.75, 2.0, 2.0))
            }
            "player" -> {
                g.color = Color(0x4c9df0); g.fill(Ellipse2D.Double(cx - r * 0.28, cy - r * 0.85, r * 0.56, r * 0.56))
                g.color = tint; g.fill(RoundRectangle2D.Double(cx - r * 0.4, cy - r * 0.25, r * 0.8, r * 1.15, r * 0.25, r * 0.25))
            }
            "enemy" -> {
                g.color = Color(0x6aa84f); g.fill(Ellipse2D.Double(cx - r * 0.7, cy - r * 0.7, r * 1.4, r * 1.2))
                g.color = Color(0x222222); g.fill(Ellipse2D.Double(cx - r * 0.4, cy - r * 0.25, r * 0.2, r * 0.2)); g.fill(Ellipse2D.Double(cx + r * 0.2, cy - r * 0.25, r * 0.2, r * 0.2))
            }
            "spawn" -> {
                g.color = Color(0xe06c75); g.fill(Ellipse2D.Double(cx - r * 0.35, cy - r * 0.35, r * 0.7, r * 0.7))
                g.stroke = BasicStroke(1.6f); g.draw(Ellipse2D.Double(cx - r * 0.8, cy - r * 0.8, r * 1.6, r * 1.6))
            }
            "coin" -> {
                g.color = Color(0xe8b33a); g.fill(Ellipse2D.Double(cx - r * 0.85, cy - r * 0.85, r * 1.7, r * 1.7))
                g.color = Color(0xffd766); g.fill(Ellipse2D.Double(cx - r * 0.62, cy - r * 0.62, r * 1.24, r * 1.24))
                g.color = Color(0xc8902a); g.fill(RoundRectangle2D.Double(cx - r * 0.12, cy - r * 0.42, r * 0.24, r * 0.84, 2.0, 2.0))
            }
            "ui" -> {
                g.color = Color(0x8fb8e8); g.fill(RoundRectangle2D.Double(cx - r * 0.85, cy - r * 0.65, r * 1.7, r * 1.3, 3.0, 3.0)); g.color = Theme.panel; g.fill(RoundRectangle2D.Double(cx - r * 0.62, cy - r * 0.42, r * 1.24, r * 0.84, 2.0, 2.0))
            }
            "script" -> {
                g.color = Color(0x5a94d6)
                val p = Path2D.Double(); p.moveTo(cx - r * 0.6, cy - r * 0.9); p.lineTo(cx + r * 0.25, cy - r * 0.9); p.lineTo(cx + r * 0.7, cy - r * 0.45); p.lineTo(cx + r * 0.7, cy + r * 0.9); p.lineTo(cx - r * 0.6, cy + r * 0.9); p.closePath(); g.fill(p)
                g.color = Color(0xe8edf4); g.font = Font("Segoe UI", Font.BOLD, (s * 0.52).toInt()); val fm = g.fontMetrics
                g.drawString("R", (cx - fm.stringWidth("R") / 2).toInt(), (cy + fm.ascent / 2 - 1).toInt())
            }
            "prefab" -> {
                g.color = Color(0xc9a25a)
                val p = Path2D.Double(); p.moveTo(cx, cy - r * 0.85); p.lineTo(cx + r * 0.75, cy - r * 0.45); p.lineTo(cx + r * 0.75, cy + r * 0.45); p.lineTo(cx, cy + r * 0.85); p.lineTo(cx - r * 0.75, cy + r * 0.45); p.lineTo(cx - r * 0.75, cy - r * 0.45); p.closePath(); g.fill(p)
                g.color = Color(0x7a5a2a); g.fill(Ellipse2D.Double(cx - r * 0.3, cy - r * 0.3, r * 0.6, r * 0.6))
            }
            "play" -> {
                g.color = Color(0xd7dae0)
                val p = Path2D.Double(); p.moveTo(cx - r * 0.45, cy - r * 0.6); p.lineTo(cx + r * 0.65, cy); p.lineTo(cx - r * 0.45, cy + r * 0.6); p.closePath(); g.fill(p)
            }
            "pause" -> { g.color = Color(0xd7dae0); g.fill(RoundRectangle2D.Double(cx - r * 0.5, cy - r * 0.6, r * 0.34, r * 1.2, 1.0, 1.0)); g.fill(RoundRectangle2D.Double(cx + r * 0.16, cy - r * 0.6, r * 0.34, r * 1.2, 1.0, 1.0)) }
            "step" -> { g.color = Color(0xd7dae0); val p = Path2D.Double(); p.moveTo(cx - r * 0.65, cy - r * 0.55); p.lineTo(cx + r * 0.25, cy); p.lineTo(cx - r * 0.65, cy + r * 0.55); p.closePath(); g.fill(p); g.fill(RoundRectangle2D.Double(cx + r * 0.3, cy - r * 0.55, r * 0.3, r * 1.1, 1.0, 1.0)) }
            "wrench" -> {
                g.color = Color(0x9fc3ef)
                val p = Path2D.Double(); p.moveTo(cx - r * 0.75, cy + r * 0.75); p.lineTo(cx + r * 0.15, cy - r * 0.15); p.lineTo(cx + r * 0.02, cy - r * 0.3); p.lineTo(cx - r * 0.3, cy - r * 0.72); p.lineTo(cx - r * 0.55, cy - r * 0.55); p.lineTo(cx - r * 0.32, cy - r * 0.24); p.lineTo(cx - r * 0.24, cy - r * 0.32); p.lineTo(cx + r * 0.6, cy + r * 0.4); p.closePath(); g.fill(p)
                g.fill(Ellipse2D.Double(cx - r * 0.2, cy - r * 0.95, r * 0.55, r * 0.55))
            }
            "search" -> {
                g.color = Theme.textDim
                g.draw(Ellipse2D.Double(cx - r * 0.7, cy - r * 0.7, r * 1.05, r * 1.05))
                g.drawLine((cx + r * 0.15).toInt(), (cy + r * 0.15).toInt(), (cx + r * 0.75).toInt(), (cy + r * 0.75).toInt())
            }
            "plus" -> { g.color = Theme.text; g.drawLine((cx - r * 0.55).toInt(), cy.toInt(), (cx + r * 0.55).toInt(), cy.toInt()); g.drawLine(cx.toInt(), (cy - r * 0.55).toInt(), cx.toInt(), (cy + r * 0.55).toInt()) }
            "chevron" -> { g.color = Theme.textFaint; val p = Path2D.Double(); p.moveTo(cx - r * 0.35, cy - r * 0.5); p.lineTo(cx + r * 0.35, cy); p.lineTo(cx - r * 0.35, cy + r * 0.5); g.draw(p) }
            "vp" -> {
                g.color = tint
                val p = Path2D.Double(); p.moveTo(cx - r * 0.7, cy - r * 0.5); p.lineTo(cx, cy - r * 0.85); p.lineTo(cx + r * 0.7, cy - r * 0.5); p.lineTo(cx, cy - r * 0.12); p.closePath(); g.fill(p)
                g.color = tint.darker(); val q = Path2D.Double(); q.moveTo(cx - r * 0.7, cy - r * 0.5); q.lineTo(cx, cy - r * 0.12); q.lineTo(cx, cy + r * 0.85); q.lineTo(cx - r * 0.7, cy + r * 0.45); q.closePath(); g.fill(q)
            }
        }
        g.dispose()
    }
}
