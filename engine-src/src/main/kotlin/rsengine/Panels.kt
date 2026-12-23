package rsengine

import java.awt.*
import java.awt.event.*
import java.awt.geom.*
import javax.swing.*
import javax.swing.border.CompoundBorder
import javax.swing.border.EmptyBorder
import javax.swing.border.LineBorder

fun darkMenu(items: List<Pair<String, () -> Unit>>): JPopupMenu {
    val m = JPopupMenu()
    m.background = Color(0x2b2d31); m.border = BorderFactory.createLineBorder(Theme.border)
    for ((label, action) in items) {
        val mi = JMenuItem(label)
        mi.background = Color(0x2b2d31); mi.foreground = Theme.text; mi.font = Theme.uiFont
        mi.border = EmptyBorder(5, 12, 5, 16)
        mi.addActionListener { action() }
        m.add(mi)
    }
    return m
}

private class HRow(val obj: SceneObject, val depth: Int, val parent: SceneObject?)

class HeaderBar(private val title: String, private val icon: String = "vp", private val accentBlue: Boolean = true) : JComponent() {
    init { preferredSize = Dimension(10, 28); isOpaque = true }
    override fun paintComponent(g0: Graphics) {
        val g = g0.create() as Graphics2D
        g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON)
        g.color = Color(0x2b2d31); g.fillRect(0, 0, width, height)
        g.color = Color(0x1b1c1f); g.fillRect(0, height - 1, width, 1)
        if (accentBlue) {
            Icons.draw(g, icon, 8, 7, 14)
            g.color = Theme.accentBright
            g.fillRect(26, height - 3, Math.min(width - 30, g.getFontMetrics(Theme.uiBold).stringWidth(title) + 22), 2)
        }
        g.font = Theme.uiBold.deriveFont(12.5f); g.color = Color(0xd7dae0)
        g.drawString(title, if (accentBlue) 30 else 10, 19)
        g.dispose()
    }
}

// ============================== Scene Hierarchy ==============================
class HierarchyPanel(val state: AppState) : JPanel(BorderLayout()) {
    private val tree = TreeBody()
    private val addBtn = object : JComponent() {
        init {
            preferredSize = Dimension(120, 28)
            addMouseListener(object : MouseAdapter() {
                override fun mouseClicked(e: MouseEvent) { showAddMenu(e.component, 4, height) }
                override fun mouseEntered(e: MouseEvent) { repaint() }
                override fun mouseExited(e: MouseEvent) { repaint() }
            })
            cursor = java.awt.Cursor(java.awt.Cursor.HAND_CURSOR)
        }
        override fun paintComponent(g0: Graphics) {
            val g = g0.create() as Graphics2D
            g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON)
            Theme.rrect(g, 1.0, 2.0, width - 2.0, height - 4.0, 6.0, Color(0x33363c), Theme.border, 1f)
            Icons.draw(g, "plus", 10, 7, 13)
            g.font = Theme.uiFont; g.color = Theme.text
            g.drawString("Add Object", 27, 19)
            Icons.draw(g, "chevron", 100, 10, 9, Theme.textDim)
            g.dispose()
        }
    }
    private val top = JPanel(BorderLayout()).apply {
        background = Theme.panel
        border = EmptyBorder(4, 6, 4, 6)
        add(addBtn, BorderLayout.WEST)
    }
    private val scroll = JScrollPane(tree)
    init {
        background = Theme.panel
        add(HeaderBar("Scene Hierarchy", "vp"), BorderLayout.NORTH)
        add(top, BorderLayout.SOUTH)
        scroll.border = BorderFactory.createEmptyBorder(); scroll.background = Theme.panel
        scroll.horizontalScrollBarPolicy = ScrollPaneConstants.HORIZONTAL_SCROLLBAR_NEVER
        scroll.verticalScrollBar.unitIncrement = 16
        add(scroll, BorderLayout.CENTER)
    }
    fun refresh() { tree.flatten(); tree.revalidate(); tree.repaint() }
    fun reveal(o: SceneObject) {
        var p = state.project.parentOf(o)
        while (p != null) { p.expanded = true; p = state.project.parentOf(p) }
        refresh()
        val idx = tree.rowIndexOf(o)
        if (idx >= 0) scroll.viewport.setViewPosition(Point(0, Math.max(0, idx * 23 - 60)))
    }

    private fun showAddMenu(c: Component, x: Int, y: Int) {
        val items = listOf(
            "Cube" to { addObject("Cube", "cube", Color(0xb0b6bf)) },
            "Sphere" to { addObject("Sphere", "sphere", Color(0x4c9df0)) },
            "Coin" to { addObject("Coin", "coin", Color(0xf0b429), script = "CoinItem.rs") },
            "Player" to { addObject("Player", "player", Color(0x3f7fd0), script = "PlayerController.rs", rb = true, col = true) },
            "Enemy Orc" to { addObject("Enemy_Orc", "enemy", Color(0x5b9a47), script = "EnemyAI.rs", rb = true, col = true) },
            "Camera" to { addObject("Camera", "camera", Color(0x8a949f)) },
            "Directional Light" to { addObject("Directional Light", "light", Color(0xe5c07b)) },
            "Spawn Point" to { addObject("SpawnPoint", "spawn", Color(0xe06c75)) },
            "UI Text" to { addObject("Text", "ui", Color(0xe8edf4), script = "Score_Text.rs") },
            "Folder" to { addObject("Group", "folder", Color(0xd7b45a)) },
            "Empty Object" to { addObject("GameObject", "cube", Color(0x9aa0aa)) }
        )
        darkMenu(items).show(c, x, y)
    }

    private fun addObject(base: String, kind: String, color: Color, script: String? = null, rb: Boolean = false, col: Boolean = false) {
        val p = state.project
        var name = base; var n = 1
        while (p.find(name) != null) { n++; name = base + "_" + n.toString().padStart(2, '0') }
        val sel = state.selected
        val parent = if (sel != null && sel.kind == "folder") sel else (p.roots.firstOrNull { it.name == "Entities" } ?: p.roots.firstOrNull { it.kind == "folder" })
        if (parent != null) parent.expanded = true
        val posY = if (kind == "folder" || kind == "ui" || kind == "spawn") 1.2 else 1.7
        val o = SceneObject(name, kind, Vec3(0.6 + ((n - 1) % 4) * 1.1, posY, 1.4 + ((n - 1) / 4) * 1.1), color = color, script = script, hasRigidbody = rb, hasCollider = col,
            colliderSize = if (kind == "player" || kind == "enemy") Vec3(0.8, 1.8, 0.8) else Vec3(1.0, 1.0, 1.0), tag = if (kind == "player") "Player" else "Untagged")
        if (script != null && !p.scripts.containsKey(script)) p.scripts[script] = Defaults.PLAYER_SCRIPT
        p.add(parent, o)
        p.dirty = true
        state.select(o)
        state.onObjectAdded(o)
        state.log("[Editor] Created ${o.name} in the scene.")
        refresh()
    }

    private inner class TreeBody : JComponent() {
        private var rows: List<HRow> = emptyList()
        private var hover = -1
        private val rowH = 23
        init {
            isOpaque = true
            addMouseMotionListener(object : MouseAdapter() {
                override fun mouseMoved(e: MouseEvent) {
                    val idx = e.y / rowH
                    if (idx != hover) { hover = idx; repaint() }
                }
            })
            addMouseListener(object : MouseAdapter() {
                override fun mousePressed(e: MouseEvent) {
                    val idx = e.y / rowH
                    val r = rows.getOrNull(idx) ?: return
                    val chevX = 6 + r.depth * 14
                    if (e.x in chevX..(chevX + 14) && (r.obj.children.isNotEmpty() || r.obj.kind == "folder")) {
                        r.obj.expanded = !r.obj.expanded; refresh(); return
                    }
                    if (e.button == MouseEvent.BUTTON3) {
                        val menu = darkMenu(listOf(
                            "Add Child Folder" to { val c = SceneObject("Group", "folder"); r.obj.children.add(c); r.obj.expanded = true; state.onProjectChanged(); refresh() },
                            "Duplicate" to {
                                val copy = r.obj.copy(); copy.name = copy.name + "_Copy"
                                val par = state.project.parentOf(r.obj); state.project.add(par, copy); state.onProjectChanged(); refresh()
                            },
                            "Delete" to { deleteObject(r.obj) }
                        ))
                        menu.show(this@TreeBody, e.x, e.y); return
                    }
                    state.select(r.obj)
                }
            })
        }
        fun flatten() {
            val out = ArrayList<HRow>()
            fun walk(list: List<SceneObject>, depth: Int, parent: SceneObject?) {
                for (o in list) {
                    out.add(HRow(o, depth, parent))
                    if (o.expanded || o.kind == "folder") walk(o.children, depth + 1, o)
                }
            }
            walk(state.project.roots, 0, null)
            rows = out
            preferredSize = Dimension(180, out.size * rowH + 8)
        }
        fun rowIndexOf(o: SceneObject): Int = rows.indexOfFirst { it.obj === o }
        private fun deleteObject(o: SceneObject) {
            if (!state.project.remove(o)) return
            if (state.selected === o) state.select(null)
            state.project.dirty = true
            state.log("[Editor] Deleted ${o.name}.")
            state.onProjectChanged(); refresh()
        }
        override fun paintComponent(g0: Graphics) {
            val g = g0.create() as Graphics2D
            g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON)
            g.color = Theme.panel; g.fillRect(0, 0, width, height)
            g.font = Theme.uiFont
            for ((i, r) in rows.withIndex()) {
                val y = i * rowH
                val active = r.obj === state.selected
                if (active) {
                    g.color = Color(0x2b5a8f); g.fillRect(0, y, width, rowH)
                    g.color = Theme.accentBright; g.fillRect(0, y, 2, rowH)
                } else if (i == hover) {
                    g.color = Color(255, 255, 255, 12); g.fillRect(0, y, width, rowH)
                }
                val indent = 6 + r.depth * 14
                val hasKids = r.obj.children.isNotEmpty() || r.obj.kind == "folder"
                if (hasKids) {
                    val open = r.obj.expanded || r.obj.kind == "folder"
                    g.stroke = BasicStroke(1.4f, BasicStroke.CAP_ROUND, BasicStroke.JOIN_ROUND)
                    g.color = Color(0xaab2bd)
                    val cx = indent + 5; val cy = y + 11
                    if (open) { g.drawLine(cx - 3, cy - 1, cx, cy + 2); g.drawLine(cx, cy + 2, cx + 3, cy - 1) }
                    else { g.drawLine(cx - 1, cy - 3, cx + 2, cy); g.drawLine(cx + 2, cy, cx - 1, cy + 3) }
                }
                Icons.draw(g, r.obj.kind, indent + 14, y + 4, 15, if (active) Color(0xcfe2ff) else Color(0x9aa0aa))
                g.color = if (active) Color.WHITE else Color(0xd0d4da)
                g.font = if (active) Theme.uiBold else Theme.uiFont
                g.drawString(r.obj.name, indent + 35, y + 16)
            }
            g.dispose()
        }
    }
    override fun doLayout() {
        super.doLayout()
        tree.flatten()
    }
    fun expandTo(o: SceneObject) {
        var p = state.project.parentOf(o)
        while (p != null) { p.expanded = true; p = state.project.parentOf(p) }
        refresh()
    }
}

// ============================== Inspector ==============================
class InspectorPanel(val state: AppState) : JPanel(BorderLayout()) {
    private val content = JPanel(null)
    private val scroll = JScrollPane(content)
    var onObjectRenamed: () -> Unit = {}
    private var collapsed = HashSet<String>()

    init {
        background = Theme.panel
        add(HeaderBar("Inspector", "cube"), BorderLayout.NORTH)
        content.background = Theme.panel
        scroll.border = BorderFactory.createEmptyBorder(); scroll.background = Theme.panel
        scroll.horizontalScrollBarPolicy = ScrollPaneConstants.HORIZONTAL_SCROLLBAR_NEVER
        scroll.verticalScrollBar.unitIncrement = 16
        add(scroll, BorderLayout.CENTER)
        rebuild()
    }

    private fun tf(value: String, width: Int = 48): JTextField {
        val f = JTextField(value)
        f.background = Color(0x1b1c1f); f.foreground = Theme.text; f.font = Theme.uiFont.deriveFont(11.5f)
        f.caretColor = Color.WHITE; f.selectionColor = Theme.selection
        f.border = CompoundBorder(LineBorder(Theme.border, 1), EmptyBorder(2, 5, 2, 5))
        f.horizontalAlignment = JTextField.LEFT
        f.preferredSize = Dimension(width, 21)
        return f
    }

    private fun fmt(v: Double): String {
        if (Math.abs(v - Math.round(v)) < 0.0005) return Math.round(v).toString()
        return String.format("%.2f", v).trimEnd('0').trimEnd('.')
    }

    private fun cb(selected: Boolean, label: String, onChange: (Boolean) -> Unit): JComponent {
        val c = object : JComponent() {
            var on = selected
            init {
                preferredSize = Dimension(110, 20)
                cursor = java.awt.Cursor(java.awt.Cursor.HAND_CURSOR)
                addMouseListener(object : MouseAdapter() {
                    override fun mousePressed(e: MouseEvent) { on = !on; onChange(on); repaint() }
                })
            }
            override fun paintComponent(g0: Graphics) {
                val g = g0.create() as Graphics2D
                g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON)
                Theme.rrect(g, 1.0, 3.0, 14.0, 14.0, 3.0, if (on) Color(0x2f7fd8) else Color(0x1b1c1f), if (on) Color(0x4c9df0) else Theme.border, 1f)
                if (on) {
                    g.color = Color.WHITE; g.stroke = BasicStroke(1.8f, BasicStroke.CAP_ROUND, BasicStroke.JOIN_ROUND)
                    g.drawLine(4, 10, 7, 13); g.drawLine(7, 13, 12, 7)
                }
                g.font = Theme.uiFont.deriveFont(11.5f); g.color = Theme.text
                g.drawString(label, 21, 14)
                g.dispose()
            }
        }
        return c
    }

    private fun addFields(p: JPanel, y0: Int, entries: List<Triple<String, JComponent, Int>>): Int {
        var y = y0
        // group by lines of up to 3
        var i = 0
        while (i < entries.size) {
            val row = entries.drop(i).take(3)
            var x = 8
            for ((label, comp, w) in row) {
                if (label.isNotEmpty()) {
                    val lw = if (label.length <= 1) 12 else 54
                    val lbl = JLabel(label).apply { font = Theme.uiFont.deriveFont(11.5f); foreground = if (label == "X") Color(0xe06c75) else if (label == "Y") Color(0x6fcf8a) else if (label == "Z") Color(0x5b9df0) else Theme.textDim; setBounds(x, y + 3, lw, 18) }
                    p.add(lbl); x += lw + 2
                }
                comp.setBounds(x, y, w, 21); p.add(comp); x += w + 8
            }
            y += 27; i += 3
        }
        return y
    }

    private fun section(p: JPanel, title: String, icon: String, y: Int, body: (Int) -> Int, key: String = title): Int {
        val open = !collapsed.contains(key)
        val h = object : JComponent() {
            init {
                setBounds(0, y, 252, 26); cursor = java.awt.Cursor(java.awt.Cursor.HAND_CURSOR)
                addMouseListener(object : MouseAdapter() {
                    override fun mousePressed(e: MouseEvent) { if (collapsed.contains(key)) collapsed.remove(key) else collapsed.add(key); rebuild() }
                })
            }
            override fun paintComponent(g0: Graphics) {
                val g = g0.create() as Graphics2D
                g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON)
                g.color = Color(0x2f3237); g.fillRect(0, 0, width, height)
                g.color = Color(0x202226); g.drawLine(0, height - 1, width, height - 1)
                Icons.draw(g, icon, 8, 6, 14)
                g.font = Theme.uiBold.deriveFont(12f); g.color = Color(0xd7dae0)
                g.drawString(title, 28, 17)
                g.stroke = BasicStroke(1.4f, BasicStroke.CAP_ROUND, BasicStroke.JOIN_ROUND); g.color = Color(0xaab2bd)
                val cx = width - 16; val cy = 13
                if (open) { g.drawLine(cx - 3, cy - 2, cx, cy + 1); g.drawLine(cx, cy + 1, cx + 3, cy - 2) } else { g.drawLine(cx - 2, cy - 3, cx + 1, cy); g.drawLine(cx + 1, cy, cx - 2, cy + 3) }
                g.dispose()
            }
        }
        p.add(h)
        var ny = y + 26
        if (open) ny = body(ny) + 4
        return ny
    }

    fun rebuild() {
        content.removeAll()
        val o = state.selected
        val W = 252
        var y = 0
        if (o == null) {
            val empty = JLabel("Select an object in the Hierarchy or Scene View.").apply {
                font = Theme.uiFont; foreground = Theme.textDim; setBounds(12, 24, 220, 40)
            }
            content.add(empty)
            content.preferredSize = Dimension(W, 120)
            content.revalidate(); content.repaint()
            return
        }
        // object header
        val head = object : JComponent() {
            init {
                setBounds(0, 0, W, 64)
                val nameField = tf(o.name, 128).apply { font = Theme.uiBold.deriveFont(12.5f); setBounds(38, 10, 128, 23) }
                nameField.addActionListener { rename(o, nameField.text) }
                nameField.addFocusListener(object : FocusAdapter() { override fun focusLost(e: FocusEvent) { rename(o, nameField.text) } })
                add(nameField)
                val stat = cb(o.isStatic, "Static", { o.isStatic = it; state.project.dirty = true; state.onProjectChanged() }).apply { setBounds(176, 11, 70, 20) }
                add(stat)
                val tagLbl = JLabel("Tag").apply { font = Theme.smallFont; foreground = Theme.textDim; setBounds(10, 41, 26, 18) }
                add(tagLbl)
                val tagBox = JComboBox(arrayOf("Untagged", "Player", "Enemy", "Coin", "Ground", "Spawn", "MainCamera", "Light")).apply {
                    selectedItem = o.tag; font = Theme.uiFont.deriveFont(11.5f); background = Color(0x1b1c1f); foreground = Theme.text
                    setBounds(38, 38, 96, 22)
                    addActionListener { o.tag = selectedItem.toString(); state.project.dirty = true }
                }
                add(tagBox)
                val layLbl = JLabel("Layer").apply { font = Theme.smallFont; foreground = Theme.textDim; setBounds(138, 41, 32, 18) }
                add(layLbl)
                val layBox = JComboBox(arrayOf("Default", "UI", "Water", "Terrain", "Entities")).apply {
                    selectedItem = o.layer; font = Theme.uiFont.deriveFont(11.5f); background = Color(0x1b1c1f); foreground = Theme.text
                    setBounds(172, 38, 74, 22)
                    addActionListener { o.layer = selectedItem.toString(); state.project.dirty = true }
                }
                add(layBox)
            }
            override fun paintComponent(g0: Graphics) {
                val g = g0.create() as Graphics2D
                g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON)
                g.color = Color(0x2b2d31); g.fillRect(0, 0, width, height)
                Icons.draw(g, o.kind, 12, 13, 18, Color(0xb8c2cc))
                g.dispose()
            }
            override fun doLayout() { super.doLayout() }
        }
        content.add(head)
        y = 68

        fun focusLost(block: () -> Unit) = object : FocusAdapter() { override fun focusLost(e: FocusEvent) { block() } }
        fun scalarField(label: String, value: Double, w: Int, onChange: (Double) -> Unit): JComponent {
            val f = tf(fmt(value), w)
            val apply = {
                val d = f.text.trim().toDoubleOrNull()
                if (d != null) { onChange(d); state.project.dirty = true; state.onRepaint() } else f.text = fmt(value)
            }
            f.addActionListener { apply() }
            f.addFocusListener(focusLost { apply() })
            return f
        }

        // Transform
        y = section(content, "Transform", "cube", y, { yy ->
            var cy = yy + 2
            fun line(label: String, get: () -> Vec3, set: (Vec3, Int, String) -> Unit) {
                val entries = listOf("X", "Y", "Z").mapIndexed { idx, ax ->
                    val f = tf(fmt(when (idx) { 0 -> get().x; 1 -> get().y; else -> get().z }), 44)
                    val ap = { val d = f.text.trim().toDoubleOrNull(); if (d != null) { set(get(), idx, d.toString()); state.project.dirty = true; state.onRepaint() } }
                    f.addActionListener { ap() }; f.addFocusListener(focusLost { ap() })
                    Triple(ax, f as JComponent, 44)
                }
                val lbl = JLabel(label).apply { font = Theme.uiFont.deriveFont(11.5f); foreground = Theme.textDim; setBounds(8, cy + 3, 52, 18) }
                content.add(lbl)
                var x = 62
                for ((ax, f, w) in entries) {
                    val al = JLabel(ax).apply { font = Theme.uiFont.deriveFont(Font.BOLD, 11f); foreground = if (ax == "X") Color(0xe06c75) else if (ax == "Y") Color(0x6fcf8a) else Color(0x5b9df0); setBounds(x, cy + 3, 12, 18) }
                    content.add(al); x += 13
                    f.setBounds(x, cy, w, 21); content.add(f); x += w + 6
                }
                cy += 27
            }
            line("Position", { o.pos }, { v3, i, s -> val d = s.toDouble(); if (i == 0) v3.x = d else if (i == 1) v3.y = d else v3.z = d })
            line("Rotation", { o.rot }, { v3, i, s -> val d = s.toDouble(); if (i == 0) v3.x = d else if (i == 1) v3.y = d else v3.z = d })
            line("Scale", { o.scale }, { v3, i, s -> val d = s.toDouble(); if (i == 0) v3.x = d else if (i == 1) v3.y = d else v3.z = d })
            cy
        }, "Transform")

        // Rigidbody
        if (o.hasRigidbody) {
            y = section(content, "Rigidbody", "cube", y, { yy ->
                var cy = yy + 4
                for ((label, value, setter) in listOf<Triple<String, Double, (Double) -> Unit>>(
                    Triple("Mass", o.mass, { o.mass = it }),
                    Triple("Drag", o.drag, { o.drag = it }))) {
                    val l = JLabel(label).apply { font = Theme.uiFont.deriveFont(11.5f); foreground = Theme.textDim; setBounds(12, cy + 2, 70, 18) }
                    val f = scalarField(label, value, 120, setter).apply { setBounds(104, cy, 120, 21) }
                    content.add(l); content.add(f); cy += 27
                }
                val gcb = cb(o.useGravity, "Use Gravity", { o.useGravity = it; state.project.dirty = true }).apply { setBounds(102, cy, 120, 20) }
                content.add(gcb); cy += 26
                cy
            }, "Rigidbody")
        }
        // Box Collider
        if (o.hasCollider) {
            y = section(content, "Box Collider", "cube", y, { yy ->
                var cy = yy + 2
                fun line(label: String, get: () -> Vec3, set: (Vec3, Int, String) -> Unit) {
                    val lbl = JLabel(label).apply { font = Theme.uiFont.deriveFont(11.5f); foreground = Theme.textDim; setBounds(8, cy + 3, 48, 18) }
                    content.add(lbl)
                    var x = 58
                    for ((idx, ax) in listOf("X", "Y", "Z").withIndex()) {
                        val cur = when (idx) { 0 -> get().x; 1 -> get().y; else -> get().z }
                        val f = tf(fmt(cur), 42)
                        val ap = { val d = f.text.trim().toDoubleOrNull(); if (d != null) { set(get(), idx, d.toString()); state.project.dirty = true; state.onRepaint() } }
                        f.addActionListener { ap() }; f.addFocusListener(focusLost { ap() })
                        val al = JLabel(ax).apply { font = Theme.uiFont.deriveFont(Font.BOLD, 11f); foreground = if (ax == "X") Color(0xe06c75) else if (ax == "Y") Color(0x6fcf8a) else Color(0x5b9df0); setBounds(x, cy + 3, 12, 18) }
                        content.add(al); x += 13
                        f.setBounds(x, cy, 42, 21); content.add(f); x += 48
                    }
                    cy += 27
                }
                line("Center", { o.colliderCenter }, { v3, i, s -> val d = s.toDouble(); if (i == 0) v3.x = d else if (i == 1) v3.y = d else v3.z = d })
                line("Size", { o.colliderSize }, { v3, i, s -> val d = s.toDouble(); if (i == 0) v3.x = d else if (i == 1) v3.y = d else v3.z = d })
                cy
            }, "Box Collider")
        }
        // RealScript Component
        if (o.script != null) {
            y = section(content, "RealScript Component (${o.script})", "script", y, { yy ->
                var cy = yy + 4
                val sl = JLabel("Script").apply { font = Theme.uiFont.deriveFont(11.5f); foreground = Theme.textDim; setBounds(12, cy + 2, 60, 18) }
                val names = (listOf("<none>") + state.project.scripts.keys).toTypedArray()
                val box = JComboBox(names).apply {
                    selectedItem = o.script ?: "<none>"; font = Theme.uiFont.deriveFont(11.5f); background = Color(0x1b1c1f); foreground = Theme.text
                    setBounds(78, cy, 160, 22)
                    addActionListener { val s = selectedItem.toString(); o.script = if (s == "<none>") null else s; state.project.dirty = true; state.onTabsChanged(); state.onProjectChanged(); SwingUtilities.invokeLater { rebuild() } }
                }
                content.add(sl); content.add(box); cy += 29
                if (o.script != null) {
                    for ((label, value, setter) in listOf<Triple<String, Double, (Double) -> Unit>>(
                        Triple("Speed", o.scriptSpeed, { o.scriptSpeed = it }),
                        Triple("Jump Force", o.scriptJump, { o.scriptJump = it }))) {
                        val l = JLabel(label).apply { font = Theme.uiFont.deriveFont(11.5f); foreground = Theme.textDim; setBounds(12, cy + 2, 70, 18) }
                        val f = scalarField(label, value, 100, setter).apply { setBounds(104, cy, 100, 21) }
                        content.add(l); content.add(f); cy += 27
                    }
                    val l = JLabel("Is Grounded").apply { font = Theme.uiFont.deriveFont(11.5f); foreground = Theme.textDim; setBounds(12, cy + 2, 80, 18) }
                    val gcb = cb(o.scriptGrounded, "", { o.scriptGrounded = it; state.project.dirty = true }).apply { setBounds(102, cy, 80, 20) }
                    content.add(l); content.add(gcb); cy += 28
                }
                cy
            }, "RealScript")
        }
        // Add Component button
        val addBtn = object : JComponent() {
            init {
                setBounds(28, y + 2, W - 56, 30); cursor = java.awt.Cursor(java.awt.Cursor.HAND_CURSOR)
                addMouseListener(object : MouseAdapter() {
                    override fun mousePressed(e: MouseEvent) {
                        val menu = darkMenu(listOf(
                            "Rigidbody" to { o.hasRigidbody = true; if (o.mass == 1.0) o.mass = 1.0; addComponent("Rigidbody") },
                            "Box Collider" to { o.hasCollider = true; addComponent("Box Collider") },
                            "RealScript Component" to {
                                if (o.script == null) { val name = o.name.replace(" ", "") + "Controller.rs"; if (!state.project.scripts.containsKey(name)) state.project.scripts[name] = "# $name\n# Write what this object does here.\nimport engine.core\n\ncommand onStart()\n  say \"${o.name} ready\"\nend\n\ncommand onUpdate(dt)\n  \nend\n"; o.script = name; state.openScript(name) }
                                addComponent("RealScript Component")
                            }
                        ))
                        menu.show(e.component, 0, e.component.height)
                    }
                })
            }
            fun addComponent(n: String) { state.project.dirty = true; state.log("[Editor] Added $n to ${o.name}."); state.onProjectChanged(); rebuild(); state.onRepaint() }
            override fun paintComponent(g0: Graphics) {
                val g = g0.create() as Graphics2D
                g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON)
                Theme.rrect(g, 1.0, 1.0, width - 2.0, height - 2.0, 6.0, Color(0x34373d), Theme.border, 1f)
                g.font = Theme.uiFont; g.color = Theme.text
                val s = "Add Component"
                g.drawString(s, (width - g.fontMetrics.stringWidth(s)) / 2, 19)
                g.dispose()
            }
        }
        content.add(addBtn)
        y += 42
        content.preferredSize = Dimension(W, y)
        content.revalidate(); content.repaint()
    }

    private fun rename(o: SceneObject, newName: String) {
        val n = newName.trim()
        if (n.isEmpty() || n == o.name) return
        if (state.project.find(n) != null) { rebuild(); return }
        o.name = n; state.project.dirty = true
        state.onProjectChanged(); onObjectRenamed()
    }
    private fun setVecComp(v3: Vec3, i: Int, s: String) {
        val d = s.trim().toDoubleOrNull() ?: return
        if (i == 0) v3.x = d else if (i == 1) v3.y = d else v3.z = d
        state.project.dirty = true
    }
}


/** Creates a new script in the project and opens it in the Script Editor. */
fun createScript(state: AppState, rawName: String): String? {
    val p = state.project
    var name = rawName.trim().replace(" ", "_").replace(Regex("[^A-Za-z0-9_.-]"), "")
    if (name.isEmpty()) return null
    if (!name.endsWith(".rs") && !name.endsWith(".item")) name += ".rs"
    if (p.scripts.containsKey(name)) { state.openScript(name); state.log("[Editor] Script $name already exists. Opened it."); return name }
    p.scripts[name] = "# $name\n# Write what this object does here.\nimport engine.core\n\ncommand onStart()\n  say \"$name ready\"\nend\n\ncommand onUpdate(dt)\n  \nend\n"
    p.dirty = true
    state.openScript(name)
    state.log("[Editor] Created script $name.")
    state.onProjectChanged()
    return name
}

/** Asks for a name, then creates a new script and opens it in the editor. */
fun promptNewScript(state: AppState, parent: java.awt.Component): String? {
    val p = state.project
    var base = "NewScript"; var i = 1
    while (p.scripts.containsKey("$base.rs")) { i++; base = "NewScript$i" }
    val input = JOptionPane.showInputDialog(parent, "Name for the new script:", "$base.rs", JOptionPane.QUESTION_MESSAGE) ?: return null
    return createScript(state, input.toString())
}

// ============================== Project & Asset Manager ==============================
class ProjectPanel(val state: AppState) : JPanel(BorderLayout()) {
    private class Asset(val name: String, val tab: String, val icon: String, val color: Color, val script: String? = null, val addKind: String? = null)
    /** Script cards come from the project itself, so every new script appears here at once. */
    private fun assetList(): List<Asset> {
        val scriptAssets = state.project.scripts.keys.map { n ->
            val isItem = n.endsWith(".item")
            if (isItem) Asset(n, "Scripts", "potion", Color(0xd9534f), script = n)
            else Asset(n, "Scripts", "script", Color(0x5a94d6), script = n)
        }
        val items = state.project.scripts.keys.filter { it.endsWith(".item") }.map { n ->
            Asset(n, "Items", if (n.contains("Health", true)) "potion" else "sword", if (n.contains("Health", true)) Color(0xd9534f) else Color(0x9aa3ad), script = n)
        }
        return scriptAssets + items + listOf(
        Asset("Player", "Objects", "player", Color(0x3f7fd0), addKind = "player"),
        Asset("Coin", "Objects", "coin", Color(0xf0b429), addKind = "coin"),
        Asset("Enemy_Orc", "Objects", "enemy", Color(0x5b9a47), addKind = "enemy"),
        Asset("SpawnPoint", "Objects", "spawn", Color(0xe06c75), addKind = "spawn"),
        Asset("Main Camera", "Objects", "camera", Color(0x8a949f), addKind = "camera"),
        Asset("Directional Light", "Objects", "light", Color(0xe5c07b), addKind = "light"),
        Asset("Coin.prefab", "Prefabs", "coin", Color(0xf0b429), addKind = "coin"),
        Asset("Player.prefab", "Prefabs", "player", Color(0x3f7fd0), addKind = "player"),
        Asset("Chest.prefab", "Prefabs", "prefab", Color(0xc9a25a), addKind = "cube"),
        Asset("Tree.prefab", "Prefabs", "trees", Color(0x4f9a5c), addKind = "trees"),
        Asset("sand.png", "Textures", "terrain", Color(0xe3cf93), addKind = "terrain"),
        Asset("grass.png", "Textures", "terrain", Color(0x7dbd58), addKind = "terrain"),
        Asset("water.png", "Textures", "water", Color(0x3a95cf), addKind = "water"),
        Asset("bark.png", "Textures", "trees", Color(0x7c5a3a), addKind = "trees"),
        Asset("coin.wav", "Audio", "coin", Color(0xe8b33a)),
        Asset("jump.wav", "Audio", "player", Color(0x4c9df0)),
        Asset("music_loop.wav", "Audio", "script", Color(0x8a7ad6))
        )
    }
    private val tabs = listOf("Scripts", "Objects", "Items", "Prefabs", "Textures", "Audio")
    private var search = ""
    private var tabRects = HashMap<String, Rectangle>()
    private var catRects = HashMap<String, Rectangle>()
    private var cardRects = HashMap<Asset, Rectangle>()
    private var lastClickTime = 0L
    private var lastClickAsset: Asset? = null

    private val body = object : JComponent() {
        init {
            isOpaque = true
            addMouseListener(object : MouseAdapter() {
                override fun mousePressed(e: MouseEvent) {
                    for ((name, r) in tabRects) if (!name.startsWith("__") && r.contains(e.point)) { state.activeAssetTab = name; repaint(); return }
                    for ((name, r) in catRects) if (r.contains(e.point)) { state.activeAssetTab = name; repaint(); return }
                    for ((a, r) in cardRects) if (r.contains(e.point)) {
                        state.selectedAsset = a.name
                        val now = System.currentTimeMillis()
                        if (lastClickAsset === a && now - lastClickTime < 400) openAsset(a)
                        lastClickAsset = a; lastClickTime = now
                        repaint(); return
                    }
                }
                override fun mouseMoved(e: MouseEvent) {
                    val overCard = cardRects.any { it.value.contains(e.point) }
                    cursor = java.awt.Cursor.getPredefinedCursor(if (overCard) java.awt.Cursor.HAND_CURSOR else java.awt.Cursor.DEFAULT_CURSOR)
                }
            })
        }
        override fun paintComponent(g0: Graphics) {
            val g = g0.create() as Graphics2D
            g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON)
            g.setRenderingHint(RenderingHints.KEY_TEXT_ANTIALIASING, RenderingHints.VALUE_TEXT_ANTIALIAS_ON)
            g.color = Theme.panel; g.fillRect(0, 0, width, height)
            tabRects.clear(); catRects.clear(); cardRects.clear()
            // toolbar row: Create +, Import, search
            val tbY = 2; val tbH = 26
            Theme.rrect(g, 6.0, tbY.toDouble(), 66.0, tbH.toDouble(), 5.0, Color(0x33363c), Theme.border, 1f)
            g.font = Theme.uiFont.deriveFont(11.5f); g.color = Theme.text
            g.drawString("Create +", 14, tbY + 17)
            tabRects["__create"] = Rectangle(6, tbY, 66, tbH)
            Theme.rrect(g, 78.0, tbY.toDouble(), 58.0, tbH.toDouble(), 5.0, Color(0x33363c), Theme.border, 1f)
            g.drawString("Import", 88, tbY + 17)
            tabRects["__import"] = Rectangle(78, tbY, 58, tbH)
            // search box
            val sx = 146; val sw = (width - sx - 8).coerceAtLeast(40)
            Theme.rrect(g, sx.toDouble(), tbY.toDouble(), sw.toDouble(), tbH.toDouble(), 5.0, Color(0x1b1c1f), Theme.border, 1f)
            Icons.draw(g, "search", sx + 6, tbY + 5, 14)
            g.font = Theme.uiFont.deriveFont(11.5f); g.color = if (search.isEmpty()) Theme.textFaint else Theme.text
            g.drawString(if (search.isEmpty()) "Search" else search, sx + 24, tbY + 17)
            // category list
            val listY = 32
            g.color = Color(0x222428); g.fillRect(0, listY, 76, height - listY)
            g.color = Theme.borderSoft; g.drawLine(76, listY, 76, height)
            var cy = listY + 4
            for (t in tabs) {
                val r = Rectangle(0, cy, 76, 21)
                catRects[t] = r
                val active = t == state.activeAssetTab
                if (active) { g.color = Color(0x2b5a8f); g.fillRect(1, cy, 74, 21); g.color = Theme.accentBright; g.fillRect(1, cy, 2, 21) }
                val icon = when (t) { "Scripts" -> "script"; "Objects" -> "cube"; "Items" -> "prefab"; "Prefabs" -> "prefab"; "Textures" -> "terrain"; else -> "water" }
                Icons.draw(g, icon, 8, cy + 5, 13, Color(0x9aa0aa))
                g.font = if (active) Theme.uiBold.deriveFont(11.5f) else Theme.uiFont.deriveFont(11.5f)
                g.color = if (active) Color.WHITE else Theme.textDim
                g.drawString(t, 26, cy + 15)
                cy += 22
            }
            // asset cards
            val areaX = 84; val areaW = width - areaX - 6
            val cw = 76; val ch = 82; val gap = 8
            val cols = ((areaW + gap) / (cw + gap)).coerceAtLeast(1)
            val list = assetList().filter { it.tab == state.activeAssetTab && (search.isEmpty() || it.name.contains(search, true)) }
            for ((i, a) in list.withIndex()) {
                val col = i % cols; val row = i / cols
                val x = areaX + col * (cw + gap); val y = 34 + row * (ch + gap)
                if (y + ch > height + 20) break
                val r = Rectangle(x, y, cw, ch)
                cardRects[a] = r
                val sel = state.selectedAsset == a.name
                Theme.rrect(g, x.toDouble(), y.toDouble(), cw.toDouble(), ch.toDouble(), 8.0, Color(0x2c2e33), if (sel) Theme.accent else Color(0x3a3d44), 1f)
                drawAssetIcon(g, a, x + cw / 2, y + 36)
                g.font = Theme.uiFont.deriveFont(10.5f)
                g.color = Color(0xd0d4da)
                val nm = a.name
                val fm = g.fontMetrics
                val fit = if (fm.stringWidth(nm) > cw - 6) { var s = nm; while (s.length > 4 && fm.stringWidth(s + "…") > cw - 6) s = s.dropLast(1); s + "…" } else nm
                g.drawString(fit, x + (cw - fm.stringWidth(fit)) / 2, y + ch - 10)
            }
            g.dispose()
        }
    }

    private fun drawAssetIcon(g: Graphics2D, a: Asset, cx: Int, cy: Int) {
        when (a.icon) {
            "script" -> {
                // file card with Rs / R8 look
                g.color = Color(0xe9edf2); Theme.rrect(g, cx - 17.0, cy - 21.0, 34.0, 42.0, 5.0, Color(0xe9edf2))
                g.color = Color(0xb9c0ca); g.fillRect(cx - 12, cy - 14, 24, 2); g.fillRect(cx - 12, cy - 9, 24, 2); g.fillRect(cx - 12, cy + 8, 24, 2); g.fillRect(cx - 12, cy + 13, 18, 2)
                g.font = Theme.uiBold.deriveFont(15f); g.color = a.color.darker()
                val s = if (a.name.contains("8")) "R8" else "Rs"
                g.drawString(s, cx - g.fontMetrics.stringWidth(s) / 2, cy + 3)
            }
            "potion" -> {
                g.color = Color(0xd9534f); g.fill(Ellipse2D.Double(cx - 18.0, cy - 6.0, 36.0, 32.0)); g.color = Color(0xf07c7c); g.fill(Ellipse2D.Double(cx - 12.0, cy - 2.0, 14.0, 12.0))
                g.color = Color(0xb8c2cc); g.fill(RoundRectangle2D.Double(cx - 6.0, cy - 22.0, 12.0, 18.0, 4.0, 4.0)); g.color = Color(0x8a6a44); g.fillRect(cx - 7, cy - 24, 14, 5)
            }
            "sword" -> {
                g.color = Color(0xb8c2cc); val p = Path2D.Double(); p.moveTo(cx + 16.0, cy - 20.0); p.lineTo(cx + 20.0, cy - 16.0); p.lineTo(cx - 6.0, cy + 10.0); p.lineTo(cx - 11.0, cy + 6.0); p.closePath(); g.fill(p)
                g.color = Color(0x8a6a44); g.fill(RoundRectangle2D.Double(cx - 22.0, cy + 8.0, 8.0, 22.0, 3.0, 3.0)); g.color = Color(0xe8b33a); g.fill(RoundRectangle2D.Double(cx - 26.0, cy + 6.0, 26.0, 5.0, 2.0, 2.0))
            }
            "coin" -> {
                g.color = Color(0xe8b33a); g.fill(Ellipse2D.Double(cx - 21.0, cy - 21.0, 42.0, 42.0)); g.color = Color(0xffd766); g.fill(Ellipse2D.Double(cx - 16.0, cy - 16.0, 32.0, 32.0))
                g.color = Color(0xc8902a); Theme.rrect(g, cx - 3.0, cy - 11.0, 6.0, 22.0, 2.0, Color(0xc8902a)); g.fill(Ellipse2D.Double(cx - 9.0, cy - 6.0, 18.0, 12.0))
            }
            "prefab" -> { g.color = Color(0xc9a25a); g.fill(Ellipse2D.Double(cx - 21.0, cy - 21.0, 42.0, 42.0)); Icons.draw(g, "prefab", cx - 14, cy - 14, 28, Color(0x6b4a1e)) }
            else -> { g.color = Color(0x393c42); g.fill(Ellipse2D.Double(cx - 21.0, cy - 21.0, 42.0, 42.0)); Icons.draw(g, a.icon, cx - 14, cy - 14, 28, a.color) }
        }
    }

    private fun openAsset(a: Asset) {
        val p = state.project
        if (a.script != null && p.scripts.containsKey(a.script)) {
            state.openScript(a.script)
            state.log("[Editor] Opened ${a.script} in the Script Editor.")
            return
        }
        if (a.addKind == null) { state.log("[Editor] ${a.name} is an asset. Drag-free preview is not ready yet."); return }
        val kind = a.addKind
        var name = a.name.substringBefore('.').replace(" ", "_"); var n = 1
        while (p.find(name) != null) { n++; name = a.name.substringBefore('.').replace(" ", "_") + "_" + n }
        val o = SceneObject(name, kind, Vec3(1.0, 1.2, 1.6), color = when (kind) { "player" -> Color(0x3f7fd0); "coin" -> Color(0xf0b429); "enemy" -> Color(0x5b9a47); "spawn" -> Color(0xe06c75); else -> Color(0xb0b6bf) },
            script = if (kind == "player") "PlayerController.rs" else if (kind == "coin") "CoinItem.rs" else if (kind == "enemy") "EnemyAI.rs" else null,
            hasCollider = true, hasRigidbody = kind == "player" || kind == "enemy", colliderSize = if (kind == "player" || kind == "enemy") Vec3(0.8, 1.8, 0.8) else Vec3(0.8, 0.8, 0.8),
            scale = if (kind == "coin") Vec3(0.45, 0.45, 0.45) else Vec3(1.0, 1.0, 1.0))
        val parent = p.roots.firstOrNull { it.name == "Entities" } ?: p.roots.firstOrNull { it.kind == "folder" }
        if (parent != null) parent.expanded = true
        if (o.kind == "cube") { o.scale = Vec3(1.0, 1.0, 1.0); o.color = Color(0xc9a25a); o.pos.y = 1.6 }
        p.add(parent, o); p.dirty = true
        state.select(o)
        state.onObjectAdded(o)
        state.log("[Editor] Added ${o.name} from ${a.name} to the scene.")
        repaint()
    }

    init {
        background = Theme.panel
        add(HeaderBar("Project & Asset Manager", "folder"), BorderLayout.NORTH)
        val sp = JScrollPane(body).apply { border = BorderFactory.createEmptyBorder(); background = Theme.panel; horizontalScrollBarPolicy = ScrollPaneConstants.HORIZONTAL_SCROLLBAR_NEVER; verticalScrollBar.unitIncrement = 16 }
        add(sp, BorderLayout.CENTER)
        body.preferredSize = Dimension(620, 220)
        // click handling for Create / Import is checked after paint fills tabRects; add separate mouse listener
        body.addMouseListener(object : MouseAdapter() {
            override fun mouseClicked(e: MouseEvent) {
                // handled in press for tabs/cards; special buttons:
            }
            override fun mousePressed(e: MouseEvent) {
                if (tabRects["__create"]?.contains(e.point) == true) {
                    val m = darkMenu(listOf(
                        "New Script" to { promptNewScript(state, this@ProjectPanel) },
                        "Import Script..." to {
                            val fc = JFileChooser()
                            fc.fileSelectionMode = JFileChooser.FILES_ONLY
                            if (fc.showOpenDialog(this@ProjectPanel) == JFileChooser.APPROVE_OPTION) {
                                val f = fc.selectedFile
                                if (f != null && f.name.endsWith(".rs")) {
                                    state.project.scripts[f.name] = f.readText()
                                    state.project.dirty = true; state.openScript(f.name)
                                    state.log("[Editor] Imported ${f.name}.")
                                    state.onProjectChanged()
                                } else if (f != null) state.log("[Editor] ${f.name} was not imported. Only .rs scripts can be imported.", 1)
                            }
                        }
                    ))
                    m.show(body, 6, 28)
                } else if (tabRects["__import"]?.contains(e.point) == true) {
                    val fc = JFileChooser()
                    fc.fileSelectionMode = JFileChooser.FILES_ONLY
                    if (fc.showOpenDialog(this@ProjectPanel) == JFileChooser.APPROVE_OPTION) {
                        val f = fc.selectedFile
                        if (f != null && f.name.endsWith(".rs")) {
                            state.project.scripts[f.name] = f.readText()
                            state.project.dirty = true; state.openScript(f.name)
                            state.log("[Editor] Imported ${f.name}.")
                            state.onProjectChanged()
                        } else if (f != null) state.log("[Editor] ${f.name} was not imported. Only .rs scripts can be imported.", 1)
                    }
                }
            }
        })
    }
}

// ============================== Console ==============================
class ConsolePanel(val state: AppState) : JPanel(BorderLayout()) {
    private var collapsed = false
    private var paused = false
    private var frozen: List<LogLine> = emptyList()
    private val body = object : JComponent() {
        init { isOpaque = true; preferredSize = Dimension(400, 120) }
        override fun paintComponent(g0: Graphics) {
            val g = g0.create() as Graphics2D
            g.setRenderingHint(RenderingHints.KEY_TEXT_ANTIALIASING, RenderingHints.VALUE_TEXT_ANTIALIAS_ON)
            g.color = Theme.panel; g.fillRect(0, 0, width, height)
            val source = if (paused) frozen else state.logs
            val lines = if (collapsed) source.toMutableList().apply { reverse(); var i = 0; while (i < size - 1) { if (this[i].message == this[i + 1].message) removeAt(i).let { this[i] = this[i] } else i++ } } else source
            g.font = Theme.uiFont.deriveFont(12f)
            val fm = g.fontMetrics
            var y = 18
            val start = Math.max(0, lines.size - (height / 19 + 2))
            for (ln in lines.drop(start)) {
                val col = when (ln.level) { 2 -> Color(0xe06c75); 1 -> Color(0xe5c07b); else -> Color(0xd0d4da) }
                g.color = col
                val txt = "[${ln.source}] ${ln.message}"
                g.drawString(txt, 10, y)
                y += 19
            }
            if (lines.isEmpty()) { g.color = Theme.textFaint; g.drawString("[RealScript Compiler] Ready.", 10, 18) }
            g.dispose()
        }
    }
    private val clearBtn = toolBtn("Clear") { state.logs.clear(); state.onRepaint() }
    private val collapseBtn = toolBtn("Collapse") { collapsed = !collapsed; repaint() }
    private val staleBtn = toolBtn("Stale") { }
    private val pauseBtn = toolBtn("Pause") { paused = !paused; if (paused) frozen = state.logs.toList(); repaint() }

    private fun toolBtn(label: String, action: () -> Unit): JComponent = object : JComponent() {
        init {
            preferredSize = Dimension(if (label.length > 6) 74 else 52, 24)
            cursor = java.awt.Cursor(java.awt.Cursor.HAND_CURSOR)
            addMouseListener(object : MouseAdapter() { override fun mousePressed(e: MouseEvent) { action() } })
        }
        override fun paintComponent(g0: Graphics) {
            val g = g0.create() as Graphics2D
            g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON)
            g.color = Theme.toolbar; g.fillRect(0, 0, width, height)
            g.font = Theme.uiFont.deriveFont(11.5f); g.color = Theme.textDim
            g.drawString(label, 6, 16)
            g.dispose()
        }
    }

    init {
        background = Theme.panel
        add(HeaderBar("Console", "script"), BorderLayout.NORTH)
        val tools = JPanel(BorderLayout()).apply {
            background = Theme.toolbar
            border = EmptyBorder(0, 0, 0, 0)
            val left = JPanel(FlowLayout(FlowLayout.LEFT, 0, 2)).apply { background = Theme.toolbar; add(clearBtn); add(collapseBtn); add(staleBtn); add(pauseBtn) }
            add(left, BorderLayout.WEST)
        }
        // counts at right of console header row (drawn inside tools)
        val counts = object : JComponent() {
            override fun paintComponent(g0: Graphics) {
                val g = g0.create() as Graphics2D
                g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON)
                g.color = Theme.toolbar; g.fillRect(0, 0, width, height)
                g.font = Theme.uiFont.deriveFont(11.5f)
                var x = width - 126
                Icons.draw(g, "spawn", x, 6, 12, Color(0xd0d4da)); g.color = Color(0xd0d4da); g.drawString("0", x + 15, 16); x += 38
                g.color = Color(0xe5c07b); val tri = Path2D.Double(); tri.moveTo(x + 6.0, 6.0); tri.lineTo(x + 12.0, 16.0); tri.lineTo(x.toDouble(), 16.0); tri.closePath(); g.fill(tri); g.drawString("0", x + 16, 16); x += 40
                g.color = Color(0xe06c75); g.fillOval(x, 7, 9, 9); g.drawString("0", x + 15, 16)
                g.dispose()
            }
        }.apply { preferredSize = Dimension(140, 26) }
        tools.add(counts, BorderLayout.EAST)
        val top = JPanel(BorderLayout()).apply { background = Theme.toolbar; add(tools, BorderLayout.CENTER) }
        add(top, BorderLayout.NORTH)
        val sp = JScrollPane(body).apply { border = BorderFactory.createEmptyBorder(); background = Theme.panel; horizontalScrollBarPolicy = ScrollPaneConstants.HORIZONTAL_SCROLLBAR_NEVER; verticalScrollBar.unitIncrement = 16 }
        add(sp, BorderLayout.CENTER)
    }
    override fun doLayout() { super.doLayout() }
}
