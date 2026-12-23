package rsengine

import java.awt.*
import java.awt.event.*
import java.awt.geom.*
import javax.swing.*
import javax.swing.event.DocumentEvent
import javax.swing.event.DocumentListener
import javax.swing.text.*
import javax.swing.undo.UndoManager

private data class Snippet(val name: String, val insert: String, val preview: String, val kind: String = "snippet")

private val SNIPPETS = listOf(
    Snippet("say", "say \"Hello\"", "say \"Hello\""),
    Snippet("if", "if condition then\n  \nend", "if x > 0 then\n  |\nend"),
    Snippet("repeat", "repeat 10 times\n  \nend", "repeat 10 times\n  |\nend"),
    Snippet("for", "for i from 1 to 10\n  \nend", "for i from 1 to 10\n  |\nend"),
    Snippet("command", "command onUpdate(dt)\n  \nend", "command onUpdate(dt)\n  |\nend"),
    Snippet("when game starts", "when game starts\n  \nend", "when game starts\n  |\nend"),
    Snippet("every frame", "every frame\n  \nend", "every frame\n  |\nend"),
    Snippet("when", "when game starts\n  \nend", "when game starts\n  |\nend"),
    Snippet("every", "every frame\n  \nend", "every frame\n  |\nend"),
    Snippet("box", "box(0, 1, 0, 1, 1, 1, \"#e8edf4\")", "box(x, y, z, w, h, d, color)"),
    Snippet("sphere", "sphere(0, 1, 0, 0.5, \"#e8edf4\")", "sphere(x, y, z, r, color)"),
    Snippet("rbox", "rbox(0, 1, 0, 1, 1, 1, 0, \"#e8edf4\")", "rbox(x, y, z, w, h, d, turn, color)"),
    Snippet("ground", "ground(-10, -10, 10, 10, 0, \"#6fae4e\")", "ground(x1, z1, x2, z2, y, color)"),
    Snippet("block", "block(0, 1, 0, 1, 1, 1, \"#6fae4e\", \"#8a6a44\")", "block(x, y, z, w, h, d, top, side)"),
    Snippet("camera", "camera(0, 5, 10, 0, 1, 0)", "camera(x, y, z, lookX, lookY, lookZ)"),
    Snippet("model", "model(\"name.obj\", 0, 1, 0, 1, 0, \"white\")", "model(name, x, y, z, size, turn, color)"),
    Snippet("label", "label(20, 20, \"Score: 0\", 22, \"white\")", "label(x, y, \"text\", size, color)"),
    Snippet("rect", "rect(10, 10, 100, 40, \"#3b82f6\")", "rect(x, y, w, h, color)"),
    Snippet("circle", "circle(60, 60, 24, \"#e06c75\")", "circle(x, y, r, color)"),
    Snippet("line", "line(0, 0, 100, 100, \"white\")", "line(x1, y1, x2, y2, color)"),
    Snippet("text", "text(1) Hello", "text(order) Hello"),
    Snippet("game", "game = enabled", "game = enabled"),
    Snippet("gui", "gui = enabled", "gui = enabled"),
    Snippet("mode", "mode = \"3d\"", "mode = \"3d\""),
    Snippet("title", "title = \"My Game\"", "title = \"My Game\""),
    Snippet("width", "width = 800", "width = 800"),
    Snippet("height", "height = 600", "height = 600"),
    Snippet("background", "background = \"#101830\"", "background = \"#101830\""),
    Snippet("color", "color = \"#e8edf4\"", "color = \"#e8edf4\""),
    Snippet("fps", "fps = 60", "fps = 60"),
    Snippet("loop", "loop = enabled", "loop = enabled"),
    Snippet("fullapp", "fullapp = true", "fullapp = true"),
    Snippet("key", "key(\"left\")", "key(\"left\")"),
    Snippet("keypressed", "keypressed(\"space\")", "keypressed(\"space\")"),
    Snippet("clicked", "clicked()", "clicked()"),
    Snippet("mousedown", "mousedown()", "mousedown()"),
    Snippet("mousex", "mousex()", "mousex()"),
    Snippet("mousey", "mousey()", "mousey()"),
    Snippet("random", "random(1, 10)", "random(a, b)"),
    Snippet("number", "number(text)", "number(text)"),
    Snippet("str", "str(value)", "str(value)"),
    Snippet("length", "length(list)", "length(list)"),
    Snippet("contains", "contains(list, value)", "contains(list, value)"),
    Snippet("clamp", "clamp(value, 0, 1)", "clamp(v, lo, hi)"),
    Snippet("lerp", "lerp(a, b, 0.5)", "lerp(a, b, t)"),
    Snippet("dist", "dist(0, 0, 0, 1, 1, 1)", "dist(x1, y1, z1, x2, y2, z2)"),
    Snippet("playsound", "playsound(\"sound.wav\")", "playsound(file)"),
    Snippet("import", "import engine.core", "import engine.core"),
    Snippet("export", "export value = 1", "export value = 1"),
    Snippet("return", "return value", "return value"),
    Snippet("stop", "stop", "stop"),
    Snippet("finish", "finish", "finish")
)

private val keywords = setOf("if", "then", "else", "end", "repeat", "times", "while", "forever", "for", "from", "to", "step", "in", "command", "return", "stop", "skip", "finish", "when", "every", "start", "game", "starts", "frame", "and", "or", "not", "true", "false", "import", "export", "enabled", "as")
private val builtins = setOf("say", "ask", "text", "title", "width", "height", "theme", "background", "color", "game", "mode", "frames", "fps", "loop", "fullapp", "mobilecontrols", "gui", "random", "length", "upper", "lower", "join", "split", "put", "contains", "number", "str", "abs", "round", "floor", "ceil", "sqrt", "sin", "cos", "tan", "min", "max", "now", "clamp", "lerp", "dist", "hash", "noise2", "noise3", "rect", "circle", "line", "pic", "label", "clear", "camera", "box", "rbox", "ground", "sphere", "model", "block", "key", "keypressed", "mousex", "mousey", "mousedown", "clicked", "rightclicked", "rightdown", "wheel", "screenwidth", "screenheight", "playsound", "savefile", "readfile", "writefile")

/** The script editor: tabs, line numbers, syntax colors and the VS Code style Tab autocomplete popup. */
class EditorPanel(val state: AppState) : JPanel(null) {
    private val layered = JLayeredPane()
    private val scroll = JScrollPane()
    private val text = JTextPane()
    private val gutter = Gutter()
    private val popup = CompletionPopup()
    private var loading = false
    private var popupOpen = false
    private var popupStart = 0
    private var suggestions: List<Snippet> = emptyList()
    private var selIndex = 0

    private val tabStrip = TabStrip()
    private val status = StatusBar()
    private val undo = UndoManager()
    private val styleTimer = Timer(18) { applyPendingStyle() }
    private var styleFrom = 0
    private var styleTo = 0
    var onNewScript: () -> Unit = {}

    private val normal = SimpleAttributeSet()
    private val kw = SimpleAttributeSet()
    private val kw2 = SimpleAttributeSet()
    private val cmt = SimpleAttributeSet()
    private val strAttr = SimpleAttributeSet()
    private val numAttr = SimpleAttributeSet()
    private val callAttr = SimpleAttributeSet()
    private val varAttr = SimpleAttributeSet()

    init {
        background = Theme.editorBg
        text.background = Theme.editorBg
        text.foreground = Theme.text
        text.caretColor = Color(0xe8edf4)
        text.selectionColor = Theme.selection
        text.font = Theme.monoFont
        text.border = BorderFactory.createEmptyBorder(6, 8, 8, 8)
        text.isEditable = true
        text.putClientProperty("caretWidth", 2)
        (text.document as AbstractDocument).putProperty(PlainDocument.tabSizeAttribute, 2)
        styleSetup()
        styleTimer.isRepeats = false
        text.document.addUndoableEditListener { e -> if (!loading) undo.addEdit(e.edit) }

        scroll.setBorder(BorderFactory.createEmptyBorder())
        scroll.setViewportView(text)
        scroll.setRowHeaderView(gutter)
        scroll.horizontalScrollBarPolicy = ScrollPaneConstants.HORIZONTAL_SCROLLBAR_AS_NEEDED
        scroll.verticalScrollBarPolicy = ScrollPaneConstants.VERTICAL_SCROLLBAR_AS_NEEDED
        scroll.verticalScrollBar.unitIncrement = 16
        scroll.horizontalScrollBar.unitIncrement = 16
        scroll.background = Theme.editorBg

        layered.add(scroll); layered.setLayer(scroll, JLayeredPane.DEFAULT_LAYER)
        layered.add(tabStrip); layered.setLayer(tabStrip, JLayeredPane.PALETTE_LAYER)
        layered.add(popup); layered.setLayer(popup, JLayeredPane.POPUP_LAYER)
        layered.add(status); layered.setLayer(status, JLayeredPane.PALETTE_LAYER)
        popup.isVisible = false
        add(layered)

        text.document.addDocumentListener(object : DocumentListener {
            override fun insertUpdate(e: DocumentEvent) { onEdit(e.offset, e.length) }
            override fun removeUpdate(e: DocumentEvent) { onEdit(e.offset, 0) }
            override fun changedUpdate(e: DocumentEvent) { }
        })
        text.addCaretListener {
            status.line = text.caretPosition
            status.repaint()
            if (popupOpen) { val ctx = wordAtCaret(); if (ctx == null) hidePopup() else { popupStart = ctx.second; filterSuggestions(ctx.first) } }
        }
        text.addKeyListener(object : KeyAdapter() {
            override fun keyPressed(e: KeyEvent) {
                if (popupOpen) {
                    when (e.keyCode) {
                        KeyEvent.VK_DOWN -> { selIndex = (selIndex + 1) % suggestions.size; popup.repaint(); e.consume(); return }
                        KeyEvent.VK_UP -> { selIndex = (selIndex - 1 + suggestions.size) % suggestions.size; popup.repaint(); e.consume(); return }
                        KeyEvent.VK_ENTER, KeyEvent.VK_TAB -> { applySnippet(); e.consume(); return }
                        KeyEvent.VK_ESCAPE -> { hidePopup(); e.consume(); return }
                    }
                }
                if (e.isControlDown && e.keyCode == KeyEvent.VK_Z) {
                    if (e.isShiftDown) redo() else undo(); e.consume(); return
                }
                if (e.isControlDown && e.keyCode == KeyEvent.VK_Y) { redo(); e.consume(); return }
                if (e.keyCode == KeyEvent.VK_ENTER) { autoIndentEnter(); e.consume(); return }
                if (e.keyCode == KeyEvent.VK_TAB) {
                    if (e.isControlDown) { showPopupForWord(); e.consume() }
                    else if (e.isShiftDown) { unindentLine(); e.consume() }
                    else {
                        val ctx = wordAtCaret()
                        if (ctx != null && ctx.first.length >= 1) { popupStart = ctx.second; filterSuggestions(ctx.first); showPopup(); e.consume() }
                        else insertAtCaret("  ")
                        e.consume()
                    }
                } else if (e.keyCode == KeyEvent.VK_SPACE && e.isControlDown) {
                    showPopupForAll(); e.consume()
                } else if (e.keyCode == KeyEvent.VK_ESCAPE) {
                    hidePopup()
                }
            }
        })
        text.addMouseListener(object : MouseAdapter() {
            override fun mousePressed(e: MouseEvent) { if (popupOpen) hidePopup() }
        })
        text.addFocusListener(object : FocusAdapter() {
            override fun focusLost(e: FocusEvent) { /* keep popup for clicks on it (handled by popup) */ }
        })
        MouseAdapterForwarder(text)

        popup.onPick = { idx -> selIndex = idx; applySnippet() }
        popup.onClose = { hidePopup() }
        popup.onHover = { idx -> selIndex = idx; popup.repaint() }

        loadActiveTab()
    }

    private fun MouseAdapterForwarder(c: JComponent) { }
    private fun styleSetup() {
        StyleConstants.setForeground(normal, Theme.text)
        StyleConstants.setFontFamily(normal, Theme.monoFont.family); StyleConstants.setFontSize(normal, Theme.monoFont.size)
        StyleConstants.setForeground(kw, Color(0xc586c0)); StyleConstants.setForeground(kw2, Color(0x569cd6))
        StyleConstants.setForeground(cmt, Theme.comment); StyleConstants.setForeground(strAttr, Theme.string)
        StyleConstants.setForeground(numAttr, Theme.number); StyleConstants.setForeground(callAttr, Color(0x4ec9b0))
        StyleConstants.setForeground(varAttr, Color(0x9cdcfe))
    }


    fun restyle() {
        val doc = text.styledDocument
        styleRegion(doc, 0, doc.length)
    }

    /** Color one line or a small changed range only. This keeps typing instant. */
    private fun styleRegion(doc: StyledDocument, fromOff: Int, toOff: Int) {
        val total = doc.length
        if (total <= 0) return
        val root = doc.defaultRootElement
        val a = fromOff.coerceIn(0, total)
        val b = toOff.coerceIn(a, total)
        val start = root.getElement(root.getElementIndex(a)).startOffset
        val endEl = root.getElement(root.getElementIndex(if (b >= total) (total - 1).coerceAtLeast(0) else b))
        val end = endEl.endOffset.coerceAtMost(total)
        if (end <= start) return
        val s = doc.getText(start, end - start)
        doc.setCharacterAttributes(start, s.length, normal, true)
        var i = 0
        while (i < s.length) {
            val c = s[i]
            if (c == '#') {
                var j = i; while (j < s.length && s[j] != '\n') j++
                doc.setCharacterAttributes(start + i, j - i, cmt, true); i = j; continue
            }
            if (c == '"') {
                var j = i + 1; while (j < s.length && s[j] != '"' && s[j] != '\n') { if (s[j] == '\\') j++; j++ }
                if (j < s.length && s[j] == '"') j++
                doc.setCharacterAttributes(start + i, j - i, strAttr, true); i = j; continue
            }
            if (c.isDigit()) {
                var j = i; while (j < s.length && (s[j].isDigit() || s[j] == '.')) j++
                doc.setCharacterAttributes(start + i, j - i, numAttr, true); i = j; continue
            }
            if (c.isLetter() || c == '_') {
                var j = i; while (j < s.length && (s[j].isLetterOrDigit() || s[j] == '_')) j++
                val w = s.substring(i, j)
                val attr = when {
                    keywords.contains(w) -> kw
                    builtins.contains(w) -> kw2
                    j < s.length && s[j] == '(' -> callAttr
                    else -> normal
                }
                if (attr !== normal) doc.setCharacterAttributes(start + i, j - i, attr, true)
                i = j; continue
            }
            i++
        }
    }

    private fun onEdit(off: Int, len: Int) {
        if (loading) return
        val tab = state.activeTab
        if (state.project.scripts.containsKey(tab)) {
            state.project.scripts[tab] = text.text
            state.project.dirty = true
        }
        val total = text.document.length
        val a = off.coerceIn(0, total)
        val b = (off + len).coerceIn(0, total)
        if (styleTimer.isRunning) {
            styleFrom = Math.min(styleFrom, a); styleTo = Math.max(styleTo, b)
        } else { styleFrom = a; styleTo = b }
        styleTimer.restart()
        gutter.repaint()
    }

    private fun applyPendingStyle() {
        val doc = text.styledDocument
        styleRegion(doc, styleFrom, styleTo)
        gutter.repaint()
    }

    private fun autoIndentEnter() {
        val doc = text.document
        val caret = text.caretPosition
        val root = doc.defaultRootElement
        val lineEl = root.getElement(root.getElementIndex(caret.coerceIn(0, doc.length)))
        val lineText = doc.getText(lineEl.startOffset, (caret - lineEl.startOffset).coerceAtLeast(0))
        var indent = StringBuilder()
        for (ch in lineText) { if (ch == ' ' || ch == '\t') indent.append(ch) else break }
        val trimmed = lineText.trim()
        val opensBlock = trimmed.endsWith(" then") || trimmed == "else" ||
            trimmed.startsWith("every frame") || trimmed.startsWith("when ") ||
            (trimmed.startsWith("command ") && (trimmed.endsWith(")") || trimmed.contains(")"))) ||
            trimmed.startsWith("repeat ") || trimmed.startsWith("for ") || trimmed.startsWith("while ") ||
            trimmed == "forever"
        val ins = "\n" + indent.toString() + if (opensBlock) "  " else ""
        try {
            doc.insertString(caret, ins, null)
            text.caretPosition = caret + ins.length
        } catch (e: Exception) { }
    }

    private fun unindentLine() {
        val doc = text.document
        val caret = text.caretPosition
        val root = doc.defaultRootElement
        val lineEl = root.getElement(root.getElementIndex(caret.coerceIn(0, doc.length)))
        val lineText = doc.getText(lineEl.startOffset, lineEl.endOffset - lineEl.startOffset)
        val remove = when {
            lineText.startsWith("  ") -> 2
            lineText.startsWith(" ") || lineText.startsWith("\t") -> 1
            else -> 0
        }
        if (remove > 0) {
            loading = true
            try { doc.remove(lineEl.startOffset, remove); text.caretPosition = (caret - remove).coerceAtLeast(lineEl.startOffset) }
            catch (e: Exception) { } finally { loading = false }
        }
    }

    fun undo() { if (undo.canUndo()) { try { undo.undo() } catch (e: Exception) { } } }
    fun redo() { if (undo.canRedo()) { try { undo.redo() } catch (e: Exception) { } } }
    fun doCut() { text.cut() }
    fun doCopy() { text.copy() }
    fun doPaste() { text.paste() }
    fun doSelectAll() { text.selectAll() }

    private fun wordAtCaret(): Pair<String, Int>? {
        val pos = text.caretPosition
        val s = text.text
        var st = pos
        while (st > 0 && (s[st - 1].isLetterOrDigit() || s[st - 1] == '_')) st--
        if (st == pos) return null
        return Pair(s.substring(st, pos), st)
    }

    private fun filterSuggestions(prefix: String, auto: Boolean = false) {
        val p = prefix.lowercase()
        suggestions = SNIPPETS.filter { it.name.lowercase().startsWith(p) && it.name.lowercase() != p }
        if (suggestions.isEmpty()) { if (!auto) hidePopup() }
        selIndex = selIndex.coerceIn(0, (suggestions.size - 1).coerceAtLeast(0))
        popup.setData(suggestions, selIndex)
        if (suggestions.isNotEmpty() && popupOpen) { positionPopup(); popup.repaint() }
    }

    private fun showPopupForWord() {
        val ctx = wordAtCaret()
        if (ctx != null) { popupStart = ctx.second; filterSuggestions(ctx.first) } else { popupStart = text.caretPosition; filterSuggestions("") }
        if (suggestions.isEmpty()) { suggestions = SNIPPETS; popup.setData(suggestions, 0) }
        showPopup()
    }
    private fun showPopupForAll() { popupStart = text.caretPosition; suggestions = SNIPPETS; selIndex = 0; popup.setData(suggestions, 0); showPopup() }

    private fun showPopup() {
        if (suggestions.isEmpty()) return
        popupOpen = true
        popup.isVisible = true
        layered.moveToFront(popup)
        popup.setData(suggestions, selIndex)
        positionPopup()
        layered.repaint()
    }
    private fun hidePopup() { popupOpen = false; popup.isVisible = false; layered.repaint() }

    private fun positionPopup() {
        val lw = layered.width; val lh = layered.height
        if (lw < 60 || lh < 60) return
        popup.maxRows = ((lh - 20) / 24).coerceIn(3, 11)
        popup.setData(suggestions, selIndex)
        val w = popup.prefWidth; val h = popup.prefHeight
        val pos = text.caretPosition
        val r = text.modelToView2D(pos)
        val p = if (r != null) SwingUtilities.convertPoint(text, r.x.toInt(), r.y.toInt(), layered) else Point(40, 40)
        val x = (p.x - 2).coerceIn(4, (lw - w - 4).coerceAtLeast(4))
        var y = p.y + (r?.height?.toInt() ?: 16) + 2
        if (y + h > lh - 6) {
            val above = p.y - h - 2
            y = if (above >= 4) above else ((lh - h - 4).coerceAtLeast(4))
        }
        popup.setBounds(x, y, w, h)
    }

    private fun applySnippet() {
        if (!popupOpen || suggestions.isEmpty()) return
        val sn = suggestions[selIndex.coerceIn(0, suggestions.size - 1)]
        val ins = sn.insert
        val caretMark = ins.indexOf('|')
        val clean = ins.replace("|", "")
        val doc = text.document
        val pos = text.caretPosition
        val start = popupStart.coerceIn(0, pos)
        loading = true
        try {
            doc.remove(start, pos - start)
            doc.insertString(start, clean, null)
            text.caretPosition = start + (if (caretMark >= 0) caretMark else clean.length)
        } catch (e: Exception) { }
        loading = false
        hidePopup()
        restyle()
        gutter.repaint()
        text.requestFocusInWindow()
    }

    private fun insertAtCaret(s: String) {
        try {
            val doc = text.document
            val pos = text.caretPosition
            doc.insertString(pos, s, null)
            text.caretPosition = pos + s.length
        } catch (e: Exception) { }
    }

    private fun loadActiveTab() {
        loading = true
        try {
            val name = state.activeTab
            val code = state.project.scripts[name] ?: ""
            text.text = code
            text.caretPosition = 0
            undo.discardAllEdits()
        } finally { loading = false }
        restyle()
        gutter.repaint()
        tabStrip.repaint()
        status.repaint()
    }

    fun selectTab(name: String) {
        state.activeTab = name
        loadActiveTab()
    }
    fun focusEditor() { text.requestFocusInWindow() }
    fun currentText(): String = text.text
    fun openCompletion() { showPopupForAll(); text.requestFocusInWindow() }
    /** Test helper: inserts text one key at a time and returns the time in milliseconds. */
    fun typeTest(sample: String): Long {
        val doc = text.document
        val t0 = System.nanoTime()
        for (ch in sample) {
            val pos = text.caretPosition.coerceAtMost(doc.length)
            doc.insertString(pos, ch.toString(), null)
            text.caretPosition = pos + 1
        }
        return (System.nanoTime() - t0) / 1_000_000L
    }

    override fun doLayout() {
        val w = width; val h = height
        layered.setBounds(0, 0, w, h)
        val tabH = 28
        tabStrip.setBounds(0, 0, w, tabH)
        status.setBounds(0, h - 24, w, 24)
        scroll.setBounds(0, tabH, w, h - tabH - 24)
        if (popupOpen) positionPopup()
    }

    private inner class Gutter : JComponent() {
        init { isOpaque = true }
        override fun getPreferredSize(): Dimension {
            val lines = (text.document.getDefaultRootElement().elementCount)
            val digits = Math.max(2, lines.toString().length)
            val fm = getFontMetrics(Theme.monoFont)
            return Dimension(fm.charWidth('0') * digits + 22, 10)
        }
        override fun paintComponent(g0: Graphics) {
            val g = g0.create() as Graphics2D
            g.color = Theme.gutter; g.fillRect(0, 0, width, height)
            g.color = Theme.borderSoft; g.drawLine(width - 1, 0, width - 1, height)
            g.font = Theme.monoFont.deriveFont(12f)
            val fm = g.fontMetrics
            val root = text.document.getDefaultRootElement()
            val ins = text.insets
            val curLine = root.getElementIndex(text.caretPosition)
            for (i in 0 until root.elementCount) {
                val el = root.getElement(i)
                val r = text.modelToView2D(el.startOffset) ?: continue
                val y = r.y + ins.top
                if (y + r.height < 0 || y > height) continue
                val label = (i + 1).toString()
                g.color = if (i == curLine) Color(0xc8ccd4) else Color(0x6f7681)
                g.drawString(label, width - 10 - fm.stringWidth(label), y.toInt() + fm.ascent)
            }
            g.dispose()
        }
    }

    private inner class StatusBar : JComponent() {
        var line = 0
        init { isOpaque = true }
        override fun paintComponent(g0: Graphics) {
            val g = g0.create() as Graphics2D
            g.color = Color(0x2a2c31); g.fillRect(0, 0, width, height)
            g.color = Theme.borderSoft; g.drawLine(0, 0, width, 0)
            val root = text.document.getDefaultRootElement()
            val li = root.getElementIndex(line) + 1
            val col = line - root.getElement(root.getElementIndex(line)).startOffset + 1
            g.font = Theme.smallFont; g.color = Theme.textDim
            val s = "RealScript  •  UTF-8  •  Line $li, Col $col"
            g.drawString(s, width - g.fontMetrics.stringWidth(s) - 12, 16)
            g.dispose()
        }
    }

    private inner class TabStrip : JComponent() {
        private val closeRects = HashMap<String, Rectangle>()
        private val tabRects = HashMap<String, Rectangle>()
        private val plusRect = Rectangle(0, 0, 24, 28)
        init {
            isOpaque = true
            addMouseListener(object : MouseAdapter() {
                override fun mousePressed(e: MouseEvent) {
                    if (plusRect.contains(e.point)) { hidePopup(); onNewScript(); return }
                    for ((name, r) in closeRects) if (r.contains(e.point)) {
                        state.openTabs.remove(name)
                        if (state.activeTab == name) {
                            state.activeTab = state.openTabs.lastOrNull() ?: ""
                            if (state.activeTab.isNotEmpty()) loadActiveTab() else { loading = true; text.text = ""; loading = false }
                        }
                        state.onTabsChanged(); repaint(); return
                    }
                    for ((name, r) in tabRects) if (r.contains(e.point)) { selectTab(name); return }
                }
            })
        }
        override fun paintComponent(g0: Graphics) {
            val g = g0.create() as Graphics2D
            g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON)
            g.color = Color(0x26282c); g.fillRect(0, 0, width, height)
            g.color = Color(0x1c1d20); g.fillRect(0, height - 1, width, 1)
            closeRects.clear(); tabRects.clear()
            // title "Script Editor"
            Icons.draw(g, "script", 8, 5, 16)
            g.font = Theme.uiFont.deriveFont(Font.BOLD, 12f); g.color = Color(0xc8ccd4)
            g.drawString("Script Editor", 30, 19)
            var x = 132
            g.font = Theme.uiFont.deriveFont(12f)
            for (name in state.openTabs) {
                val fm = g.fontMetrics
                val tw = fm.stringWidth(name) + 58
                val active = name == state.activeTab
                val r = Rectangle(x, 0, tw, height)
                tabRects[name] = r
                if (active) {
                    g.color = Theme.editorBg; g.fillRect(x, 0, tw, height)
                    g.color = Theme.accentBright; g.fillRect(x, 0, tw, 2)
                } else {
                    g.color = Color(0x2d2f34); g.fillRect(x, 0, tw, height)
                    g.color = Theme.borderSoft; g.drawLine(x + tw - 1, 5, x + tw - 1, height - 5)
                }
                val isItem = name.endsWith(".item")
                Icons.draw(g, if (isItem) "prefab" else "script", x + 8, 6, 15)
                g.font = if (active) Theme.uiFont.deriveFont(Font.BOLD, 12f) else Theme.uiFont.deriveFont(12f)
                g.color = if (active) Color(0xf0f2f5) else Theme.textDim
                g.drawString(name, x + 28, 19)
                val cr = Rectangle(x + tw - 22, 7, 15, 15)
                closeRects[name] = cr
                g.color = if (active) Color(0xc8ccd4) else Theme.textFaint
                g.stroke = BasicStroke(1.4f, BasicStroke.CAP_ROUND, BasicStroke.JOIN_ROUND)
                g.drawLine(cr.x + 4, cr.y + 4, cr.x + 11, cr.y + 11); g.drawLine(cr.x + 11, cr.y + 4, cr.x + 4, cr.y + 11)
                g.font = Theme.uiFont.deriveFont(12f)
                x += tw + 2
            }
            // "+" button to make a new script
            plusRect.setBounds(x + 2, 3, 24, height - 6)
            g.color = Color(0x2d2f34); g.fillRoundRect(plusRect.x, plusRect.y, plusRect.width, plusRect.height, 5, 5)
            g.color = Color(0x6f7681)
            g.stroke = BasicStroke(1.6f, BasicStroke.CAP_ROUND, BasicStroke.JOIN_ROUND)
            val px = plusRect.x + 12; val py = plusRect.y + plusRect.height / 2
            g.drawLine(px - 5, py, px + 5, py); g.drawLine(px, py - 5, px, py + 5)
            g.stroke = BasicStroke(1f)
            g.dispose()
        }
    }

    /** The popup from the second screenshot: suggestion list with wrench icons, blue row and a detail box. */
    private inner class CompletionPopup : JComponent() {
        var items: List<Snippet> = emptyList()
        private var sel = 0
        var onPick: (Int) -> Unit = {}
        var onClose: () -> Unit = {}
        var onHover: (Int) -> Unit = {}
        private val rowH = 24
        private val listW = 292
        private val detailW = 220
        var maxRows = 11
        val prefWidth get() = listW + detailW
        val prefHeight get() = rowH * items.size.coerceIn(1, maxRows.coerceIn(1, 11)) + 8
        private val closeRect = Rectangle(listW + detailW - 24, 8, 16, 16)

        init {
            addMouseListener(object : MouseAdapter() {
                override fun mousePressed(e: MouseEvent) {
                    if (closeRect.contains(e.point)) { onClose(); return }
                    val idx = (e.y - 4) / rowH
                    if (e.x < listW && idx in items.indices) onPick(idx)
                }
            })
            addMouseMotionListener(object : MouseAdapter() {
                override fun mouseMoved(e: MouseEvent) {
                    val idx = (e.y - 4) / rowH
                    if (e.x < listW && idx in items.indices && idx != sel) { sel = idx; onHover(idx); repaint() }
                }
            })
        }
        fun setData(list: List<Snippet>, selected: Int) { items = list; sel = selected }

        override fun paintComponent(g0: Graphics) {
            val g = g0.create() as Graphics2D
            g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON)
            g.setRenderingHint(RenderingHints.KEY_TEXT_ANTIALIASING, RenderingHints.VALUE_TEXT_ANTIALIAS_ON)
            val cap = maxRows.coerceIn(1, 11)
            val rows = items.size.coerceIn(1, cap)
            val listH = rowH * rows + 8
            val fullH = height
            // shadow / border
            g.color = Color(0, 0, 0, 110); g.fillRoundRect(3, 3, listW + detailW - 2, fullH - 2, 6, 6)
            g.color = Color(0x252526); g.fillRect(0, 0, listW, fullH)
            g.color = Color(0x454545); g.stroke = BasicStroke(1f); g.drawRect(0, 0, listW - 1, fullH - 1)
            g.font = Theme.monoFont.deriveFont(14f)
            val vis = items.take(cap)
            for ((i, sn) in vis.withIndex()) {
                val y = 4 + i * rowH
                if (i == sel) {
                    g.color = Color(0x0a4b7c); g.fillRect(1, y, listW - 2, rowH)
                    g.color = Color(0x2f7fd8); g.fillRect(1, y, 2, rowH)
                }
                Icons.draw(g, "wrench", 14, y + 4, 16, if (i == sel) Color(0x9fd0ff) else Color(0x9fc3ef))
                g.color = if (i == sel) Color(0xffffff) else Color(0xd4d4d4)
                g.font = Theme.monoFont.deriveFont(14f)
                val nm = sn.name
                g.drawString(nm, 38, y + 17)
                if (i == sel) {
                    // small return hint
                    g.font = Theme.smallFont; g.color = Color(0xb8d4f0)
                    val hint = "Tab"
                    g.drawString(hint, listW - g.fontMetrics.stringWidth(hint) - 12, y + 16)
                    g.font = Theme.monoFont.deriveFont(14f)
                }
            }
            if (items.size > cap) {
                g.color = Color(0x3a3d42)
                g.fillRect(listW - 7, 6, 4, listH - 12)
                val frac = (sel.toDouble() / (items.size - 1).coerceAtLeast(1))
                g.color = Color(0x6a6f78)
                g.fillRect(listW - 7, 6 + (frac * (listH - 28)).toInt(), 4, 22)
            }
            // detail box (like "Emmet Abbreviation" in the screenshot)
            val dx = listW
            val cur = items.getOrNull(sel.coerceIn(0, (items.size - 1).coerceAtLeast(0)))
            if (cur != null) {
                g.color = Color(0x252526); g.fillRect(dx, 0, detailW, fullH)
                g.color = Color(0x454545); g.stroke = BasicStroke(1f); g.drawRect(dx, 0, detailW - 1, fullH - 1)
                g.font = Theme.uiBold.deriveFont(12.5f); g.color = Color(0xc8c8c8)
                g.drawString("RealScript Abbreviation", dx + 12, 21)
                // close X
                g.color = Color(0xb8b8b8); g.stroke = BasicStroke(1.4f, BasicStroke.CAP_ROUND, BasicStroke.JOIN_ROUND)
                val cx = closeRect.x + 4; val cy = closeRect.y + 4
                g.drawLine(cx, cy, cx + 8, cy + 8); g.drawLine(cx + 8, cy, cx, cy + 8)
                g.color = Color(0x33363c); g.drawLine(dx + 1, 32, dx + detailW - 1, 32)
                g.font = Theme.monoFont.deriveFont(14f); g.color = Color(0xd4d4d4)
                val lines = cur.preview.split("\n")
                var py = 54
                for (ln in lines.take(6)) {
                    var draw = ln
                    var caretAt = -1
                    if (draw.contains('|')) { caretAt = draw.indexOf('|'); draw = draw.replace("|", "") }
                    g.drawString(draw, dx + 14, py)
                    if (caretAt >= 0) {
                        val fm = g.fontMetrics
                        val cx2 = dx + 14 + fm.stringWidth(draw.substring(0, caretAt.coerceAtMost(draw.length)))
                        g.color = Color(0xe8e8e8); g.fillRect(cx2, py - 13, 2, 17); g.color = Color(0xd4d4d4)
                    }
                    py += 20
                }
            }
            g.dispose()
        }
    }
}
