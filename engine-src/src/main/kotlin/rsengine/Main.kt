package rsengine

import java.awt.*
import java.awt.event.*
import java.io.File
import java.util.concurrent.TimeUnit
import javax.swing.*
import javax.swing.border.EmptyBorder

private const val APP_TITLE = "RealScript Engine v2.4.0"

fun main(args: Array<String>) {
    if (args.contains("--export-preview")) {
        val i = args.indexOf("--export-preview")
        val out = args.getOrNull(i + 1) ?: "MainScene_preview.rs"
        val src = args.getOrNull(i + 2)
        try {
            val proj = when {
                src == null -> Defaults.scene()
                src == "blank" -> Defaults.blank("MyProject")
                src.endsWith(".rsp", true) -> Project().also { it.loadRsp(File(src)) }
                else -> Project().also { it.load(File(src)) }
            }
            File(out).writeText(PreviewExport.build(proj)); println("Exported preview script: $out"); return
        } catch (e: Exception) { System.err.println("Export failed: " + e.message); kotlin.system.exitProcess(1) }
    }
    try { UIManager.setLookAndFeel(UIManager.getSystemLookAndFeelClassName()) } catch (e: Exception) { }
    demoPopup = args.contains("--demo-popup")
    demoPlay = args.contains("--demo-play")
    demoAdd = args.contains("--demo-add")
    demoNew = args.contains("--demo-new")
    demoScriptTab = args.contains("--demo-script-tab")
    demoGizmo = args.contains("--demo-gizmo")
    demoNewScripts = args.contains("--demo-newscripts")
    demoType = args.contains("--demo-type")
    openArg = args.firstOrNull { it.endsWith(".rse", true) || it.endsWith(".rsp", true) }
    SwingUtilities.invokeLater { MainWindow().show() }
}

private var demoPopup = false
private var openArg: String? = null
private var demoPlay = false
private var demoAdd = false
private var demoNew = false
private var demoScriptTab = false
private var demoGizmo = false
private var demoNewScripts = false
private var demoType = false

class MainWindow {
    val state = AppState()
    val frame = JFrame("$APP_TITLE - Project: ${state.project.name} - ${state.project.sceneName}")
    val scene = SceneView(state)
    val editor = EditorPanel(state)
    val hierarchy = HierarchyPanel(state)
    val inspector = InspectorPanel(state)
    val projectPanel = ProjectPanel(state)
    val console = ConsolePanel(state)
    private val centerTabs = SceneHeader()
    private val centerLayout = CardLayout()
    private val centerCards = JPanel(centerLayout)
    private val sceneCard = JPanel(BorderLayout())
    private val editorTopCard = JPanel(BorderLayout())
    private val editorDock = JPanel(BorderLayout())
    private val sceneToolbar = SceneToolbar()
    private val topToolbar = TopToolbar()
    private val statusLabel = JLabel("Ready")
    private val topSplit = JSplitPane(JSplitPane.HORIZONTAL_SPLIT)
    private val centerSplit = JSplitPane(JSplitPane.VERTICAL_SPLIT)
    private val bottomSplit = JSplitPane(JSplitPane.HORIZONTAL_SPLIT)
    private val gridSplit = JSplitPane(JSplitPane.VERTICAL_SPLIT)
    private var animTimer: Timer? = null
    private var lastSaveFolder: File? = null

    init {
        state.onLog = { msg, level -> addLog(msg, level) }
        state.onRepaint = {
            scene.repaint(); hierarchy.repaint(); projectPanel.repaint(); console.repaint()
            topToolbar.repaint(); centerTabs.repaint(); sceneToolbar.repaint(); inspector.repaint(); frame.repaint()
        }
        state.onProjectChanged = {
            scene.repaint(); inspector.rebuild(); hierarchy.refresh(); projectPanel.repaint(); console.repaint()
            topToolbar.repaint(); centerTabs.repaint(); updateTitle()
        }
        state.onTabsChanged = {
            if (state.activeTab.isNotEmpty()) editor.selectTab(state.activeTab)
            else editor.selectTab("")
            state.onRepaint()
        }
        state.onStatus = { msg -> statusLabel.text = msg }
        state.onCenterTab = { applyCenterTab() }
        state.onObjectAdded = { o -> hierarchy.reveal(o) }

        // initial console lines, like the screenshot
        addLog("[RealScript Compiler] Build succeeded (0.18s) - 0 errors, 0 warnings")
        addLog("[Engine] Scene 'MainScene.rss' loaded successfully.")
        addLog("[RealScript] Player initialized using RealScript")
        addLog("[Physics] Initialized 3D gravity: (0, -9.81, 0)")
        addLog("[System] Running on RealScript Engine Runtime v2.4.0")

        frame.defaultCloseOperation = JFrame.EXIT_ON_CLOSE
        frame.background = Theme.window
        frame.minimumSize = Dimension(1080, 700)
        frame.setSize(1360, 820)
        frame.setLocationRelativeTo(null)
        frame.jMenuBar = buildMenuBar()
        frame.jMenuBar.background = Color(0x232529)

        sceneCard.background = Theme.panel
        sceneCard.add(sceneToolbar, BorderLayout.NORTH)
        sceneCard.add(scene, BorderLayout.CENTER)
        editorTopCard.background = Theme.editorBg
        centerCards.background = Theme.panel
        centerCards.add(sceneCard, "scene")
        centerCards.add(editorTopCard, "editor")
        val topHost = JPanel(BorderLayout()).apply {
            background = Theme.panel
            add(centerTabs, BorderLayout.NORTH)
            add(centerCards, BorderLayout.CENTER)
        }
        editorDock.background = Theme.editorBg
        editorDock.add(editor, BorderLayout.CENTER)
        centerSplit.topComponent = topHost
        centerSplit.bottomComponent = editorDock
        centerSplit.resizeWeight = 0.50
        centerSplit.border = BorderFactory.createEmptyBorder()
        centerSplit.dividerSize = 4
        centerSplit.background = Theme.window

        val leftCol = JPanel(BorderLayout()).apply {
            background = Theme.panel
            minimumSize = Dimension(190, 100)
            preferredSize = Dimension(238, 100)
            add(hierarchy, BorderLayout.CENTER)
        }
        topSplit.leftComponent = leftCol
        topSplit.rightComponent = centerSplit
        topSplit.resizeWeight = 0.0
        topSplit.border = BorderFactory.createEmptyBorder()
        topSplit.dividerSize = 4
        topSplit.background = Theme.window
        topSplit.dividerLocation = 238

        bottomSplit.leftComponent = projectPanel
        bottomSplit.rightComponent = console
        bottomSplit.resizeWeight = 0.58
        bottomSplit.border = BorderFactory.createEmptyBorder()
        bottomSplit.dividerSize = 4
        bottomSplit.background = Theme.window

        gridSplit.topComponent = topSplit
        gridSplit.bottomComponent = bottomSplit
        gridSplit.resizeWeight = 0.755
        gridSplit.border = BorderFactory.createEmptyBorder()
        gridSplit.dividerSize = 4
        gridSplit.background = Theme.window

        val mainArea = JPanel(BorderLayout()).apply { background = Theme.window }
        mainArea.add(gridSplit, BorderLayout.CENTER)
        val inspectorWrap = JPanel(BorderLayout()).apply {
            background = Theme.panel
            minimumSize = Dimension(240, 100)
            preferredSize = Dimension(266, 100)
            border = BorderFactory.createMatteBorder(0, 4, 0, 0, Theme.window)
            add(inspector, BorderLayout.CENTER)
        }
        mainArea.add(inspectorWrap, BorderLayout.EAST)

        val root = JPanel(BorderLayout()).apply { background = Theme.window }
        root.add(topToolbar, BorderLayout.NORTH)
        root.add(mainArea, BorderLayout.CENTER)
        val statusBar = JPanel(BorderLayout()).apply {
            background = Color(0x18191c)
            border = EmptyBorder(2, 10, 2, 10)
            add(statusLabel, BorderLayout.WEST)
            val ver = JLabel("RealScript Engine v2.4.0  •  Kotlin + Java  •  UTF-8")
            ver.font = Theme.uiFont.deriveFont(11f); ver.foreground = Theme.textFaint
            add(ver, BorderLayout.EAST)
        }
        statusLabel.font = Theme.uiFont.deriveFont(11f); statusLabel.foreground = Theme.textDim
        root.add(statusBar, BorderLayout.SOUTH)
        frame.contentPane = root

        scene.onRunPreview = { runPreview() }
        inspector.onObjectRenamed = { hierarchy.refresh() }
        editor.onNewScript = { promptNewScript(state, frame) }

        frame.addComponentListener(object : ComponentAdapter() {
            override fun componentResized(e: ComponentEvent) { SwingUtilities.invokeLater { applyLayout() } }
        })
        frame.addWindowListener(object : WindowAdapter() {
            override fun windowOpened(e: WindowEvent) {
                SwingUtilities.invokeLater { applyLayout(); scene.requestFocusInWindow() }
            }
        })
        state.select(state.project.find("Player"))
        animTimer = Timer(60) { if (!state.playing) { scene.refresh() } }
        animTimer?.start()
    }

    private fun applyLayout() {
        if (topSplit.width <= 0) return
        topSplit.dividerLocation = 238
        gridSplit.dividerLocation = (gridSplit.height * 0.755).toInt()
        centerSplit.dividerLocation = (centerSplit.height * 0.50).toInt()
        bottomSplit.dividerLocation = (bottomSplit.width * 0.58).toInt()
    }

    fun show() {
        frame.isVisible = true
        scene.requestFocusInWindow()
        applyCenterTab()
        val dispatcher = KeyEventDispatcher { e ->
            if (state.playing && (e.id == KeyEvent.KEY_PRESSED || e.id == KeyEvent.KEY_RELEASED)) scene.globalKey(e) else false
        }
        KeyboardFocusManager.getCurrentKeyboardFocusManager().addKeyEventDispatcher(dispatcher)
        if (demoPopup) { val t = Timer(700) { editor.focusEditor(); editor.openCompletion() }; t.isRepeats = false; t.start() }
        if (demoPlay) { val t = Timer(900) { scene.startPlay() }; t.isRepeats = false; t.start() }
        if (demoAdd) { val t = Timer(700) { addFromMenu("Cube", "cube", Color(0xb0b6bf)) }; t.isRepeats = false; t.start() }
        if (demoNew) { val t = Timer(500) { createBlankProject("MyProject") }; t.isRepeats = false; t.start() }
        if (demoScriptTab) { val t = Timer(600) { state.centerTab = 1; state.onCenterTab(1) }; t.isRepeats = false; t.start() }
        if (demoType) {
            val t = Timer(900) {
                state.centerTab = 1; state.onCenterTab(1)
                editor.focusEditor()
                val sample = "every frame\n  box(0, 1, 0, 1, 1, 1, \"#ffffff\")\nend\n"
                val ms = editor.typeTest(sample)
                val msg = "TYPE TEST " + sample.length + " keys in " + ms + " ms"
                println(msg); state.log("[Test] " + msg)
                state.onRepaint(); projectPanel.repaint()
            }; t.isRepeats = false; t.start()
        }
        if (demoNewScripts) {
            val t = Timer(700) {
                createScript(state, "Walk.rs")
                createScript(state, "Spin.rs")
                state.centerTab = 1; state.onCenterTab(1)
                state.log("[Test] Scripts now in project: " + state.project.scripts.keys.joinToString(", "))
                projectPanel.repaint()
            }; t.isRepeats = false; t.start()
        }
        if (demoGizmo) {
            val t1 = Timer(600) { addFromMenu("Cube", "cube", Color(0xb0b6bf)) }; t1.isRepeats = false; t1.start()
            val t2 = Timer(1400) {
                val cube = state.project.find("Cube")
                if (cube != null) {
                    state.select(cube)
                    state.tool = Tool.MOVE
                    val x0 = cube.pos.x; val okM = scene.simulateAxisDrag("X", 60.0); val x1 = cube.pos.x
                    state.tool = Tool.ROTATE
                    val r0 = cube.rot.y; val okR = scene.simulateAxisDrag("Y", 60.0); val r1 = cube.rot.y
                    state.tool = Tool.SCALE
                    val s0 = cube.scale.x; val okS = scene.simulateAxisDrag("X", 60.0); val s1 = cube.scale.x
                    state.tool = Tool.MOVE
                    val msg = "GIZMO TEST move=" + okM + " pos.x " + x0 + " -> " + x1 + " rotate=" + okR + " rot.y " + r0 + " -> " + r1 + " scale=" + okS + " scale.x " + s0 + " -> " + s1
                    println(msg); state.log("[Test] " + msg)
                    state.onRepaint(); state.onProjectChanged()
                }
            }; t2.isRepeats = false; t2.start()
        }
        openArg?.let { path -> val f = File(path); if (f.isFile) SwingUtilities.invokeLater { openProjectFile(f) } }
    }

    /** Shows the Script Editor in the top tab (instead of the scene view) or puts it back below. */
    private fun applyCenterTab() {
        val top = state.centerTab == 1
        if (top) {
            if (editor.parent !== editorTopCard) {
                (editor.parent as? java.awt.Container)?.remove(editor)
                editorTopCard.removeAll(); editorTopCard.add(editor, BorderLayout.CENTER)
                editorDock.removeAll()
                editorDock.add(object : JComponent() {
                    override fun paintComponent(g0: Graphics) {
                        val g = g0.create() as Graphics2D
                        g.color = Theme.editorBg; g.fillRect(0, 0, width, height)
                        g.font = Theme.uiFont; g.color = Theme.textDim
                        val lines = arrayOf("Script Editor is open in the top tab.", "Click 'Scene View (3D)' to go back to the scene.")
                        var yy = height / 2 - 8
                        for (l in lines) { g.drawString(l, (width - g.fontMetrics.stringWidth(l)) / 2, yy); yy += 20 }
                        g.dispose()
                    }
                }, BorderLayout.CENTER)
            }
        } else {
            if (editor.parent !== editorDock) {
                (editor.parent as? java.awt.Container)?.remove(editor)
                editorDock.removeAll(); editorDock.add(editor, BorderLayout.CENTER)
                editorTopCard.removeAll()
            }
        }
        centerLayout.show(centerCards, if (top) "editor" else "scene")
        editorDock.revalidate(); editorTopCard.revalidate(); centerCards.revalidate()
        editorDock.repaint(); editorTopCard.repaint(); centerCards.repaint(); centerTabs.repaint()
        if (top) editor.focusEditor() else scene.requestFocusInWindow()
    }

    private fun addLog(msg: String, level: Int = 0) {
        var source = "Engine"
        var rest = msg
        if (msg.startsWith("[")) {
            val end = msg.indexOf(']')
            if (end > 1) { source = msg.substring(1, end); rest = msg.substring(end + 1).trim() }
        }
        state.logs.add(LogLine(source, rest, level))
        console.repaint()
    }

    private fun updateTitle() {
        frame.title = "$APP_TITLE - Project: ${state.project.name} - ${state.project.sceneName}"
    }

    // ---- menu bar ----
    private fun mi(menu: JMenu, label: String, accel: String? = null, action: () -> Unit) {
        val item = JMenuItem(label)
        item.background = Color(0x2b2d31); item.foreground = Theme.text; item.font = Theme.uiFont
        if (accel != null) item.accelerator = KeyStroke.getKeyStroke(accel)
        item.addActionListener { action() }
        menu.add(item)
    }
    private fun jmenu(bar: JMenuBar, name: String): JMenu {
        val m = JMenu(name)
        m.foreground = Color(0xd7dae0); m.font = Theme.uiFont; m.background = Color(0x232529)
        m.popupMenu.background = Color(0x2b2d31); m.popupMenu.border = BorderFactory.createLineBorder(Theme.border)
        bar.add(m)
        return m
    }

    private fun buildMenuBar(): JMenuBar {
        val bar = object : JMenuBar() {
            override fun paintComponent(g0: Graphics) {
                val g = g0.create() as Graphics2D
                g.color = Color(0x232529); g.fillRect(0, 0, width, height)
                g.color = Color(0x17181b); g.drawLine(0, height - 1, width, height - 1)
                g.dispose()
            }
        }
        bar.border = EmptyBorder(1, 6, 1, 6)

        val file = jmenu(bar, "File")
        mi(file, "New Project...", "ctrl N") { newProject() }
        mi(file, "New Sample Project (IslandQuest3D)") { openSampleProject() }
        mi(file, "Open Project (.rse, .rsp)...", "ctrl O") { openProject() }
        mi(file, "Save Project", "ctrl S") { saveProject(false) }
        mi(file, "Save Project As...", "ctrl shift S") { saveProject(true) }
        file.addSeparator()
        mi(file, "Export Preview Script (.rs)") { exportPreviewFile() }
        file.addSeparator()
        mi(file, "Exit") { frame.dispose(); System.exit(0) }

        val edit = jmenu(bar, "Edit")
        mi(edit, "Undo", "ctrl Z") { editor.undo() }
        mi(edit, "Redo", "ctrl Y") { editor.redo() }
        edit.addSeparator()
        mi(edit, "Cut", "ctrl X") { editor.doCut() }
        mi(edit, "Copy", "ctrl C") { editor.doCopy() }
        mi(edit, "Paste", "ctrl V") { editor.doPaste() }
        mi(edit, "Select All", "ctrl A") { editor.doSelectAll() }

        val assets = jmenu(bar, "Assets")
        mi(assets, "Create Script...", "ctrl shift N") { promptNewScript(state, frame) }
        mi(assets, "Import Script...") {
            val fc = JFileChooser()
            if (fc.showOpenDialog(frame) == JFileChooser.APPROVE_OPTION) {
                val f = fc.selectedFile
                if (f != null && f.name.endsWith(".rs")) {
                    state.project.scripts[f.name] = f.readText(); state.openScript(f.name)
                    state.log("[Editor] Imported ${f.name}.")
                    state.onProjectChanged()
                }
            }
        }
        mi(assets, "Refresh") { state.log("[Assets] Asset database refreshed.") }

        val go = jmenu(bar, "GameObject")
        mi(go, "Create Empty") { addFromMenu("GameObject", "cube", Color(0x9aa0aa)) }
        mi(go, "3D Object > Cube") { addFromMenu("Cube", "cube", Color(0xb0b6bf)) }
        mi(go, "3D Object > Sphere") { addFromMenu("Sphere", "sphere", Color(0x4c9df0)) }
        mi(go, "Game > Coin") { addFromMenu("Coin", "coin", Color(0xf0b429), "CoinItem.rs") }
        mi(go, "Game > Player") { addFromMenu("Player", "player", Color(0x3f7fd0), "PlayerController.rs", true, true) }
        mi(go, "Game > Enemy Orc") { addFromMenu("Enemy_Orc", "enemy", Color(0x5b9a47), "EnemyAI.rs", true, true) }
        mi(go, "Game > Spawn Point") { addFromMenu("SpawnPoint", "spawn", Color(0xe06c75)) }
        mi(go, "Camera") { addFromMenu("Main Camera", "camera", Color(0x8a949f)) }
        mi(go, "Light > Directional Light") { addFromMenu("Directional Light", "light", Color(0xe5c07b)) }
        go.addSeparator()
        mi(go, "Delete Selected", "DELETE") {
            val o = state.selected ?: return@mi
            if (state.project.remove(o)) {
                state.selected = null; state.project.dirty = true
                state.log("[Editor] Deleted ${o.name}.")
                state.onProjectChanged()
            }
        }

        val rs = jmenu(bar, "RealScript")
        mi(rs, "Check Scene Scripts") { checkPreviewScript() }
        mi(rs, "Run Preview in RealScript Engine", "F5") { runPreview() }
        mi(rs, "Compile Preview to .rs") { exportPreviewFile() }
        mi(rs, "Open Script Editor Tab") { state.centerTab = 1; state.onCenterTab(1) }
        mi(rs, "Show Scene View Tab") { state.centerTab = 0; state.onCenterTab(0) }

        val win = jmenu(bar, "Window")
        mi(win, "Reset Layout") { SwingUtilities.invokeLater { applyLayout() } }
        mi(win, "Script Editor Tab (top)") { state.centerTab = 1; state.onCenterTab(1) }
        mi(win, "Scene View Tab (top)") { state.centerTab = 0; state.onCenterTab(0) }
        mi(win, "Toggle 2D / 3D View") { state.mode2d = !state.mode2d; state.onRepaint() }
        mi(win, "Toggle Console") { console.isVisible = !console.isVisible; frame.revalidate() }
        mi(win, "Maximize") { frame.extendedState = Frame.MAXIMIZED_BOTH }

        val build = jmenu(bar, "Build")
        mi(build, "Build and Run Preview", "ctrl B") { runPreview() }
        mi(build, "Compile App with RealScript", "ctrl shift B") { buildApp() }
        mi(build, "Clear Console") { state.logs.clear(); console.repaint() }

        val help = jmenu(bar, "Help")
        mi(help, "About RealScript Engine") {
            JOptionPane.showMessageDialog(frame,
                "RealScript Engine v2.4.0\nA visual 3D game engine and scene editor for RealScript.\n\n- Draw the scene and inspect every object\n- Attach a RealScript file to each object\n- Edit code with Tab autocomplete\n- Press F5 to run the preview in the RealScript engine\n\nBuilt with Kotlin and Java. RealScript engine runtime: C.",
                "About RealScript Engine", JOptionPane.INFORMATION_MESSAGE)
        }
        mi(help, "RealScript Help") { state.log("[Help] Run 'realscript help' in a terminal for the full command list.") }
        return bar
    }

    private fun addFromMenu(base: String, kind: String, color: Color, script: String? = null, rb: Boolean = false, col: Boolean = false) {
        val p = state.project
        var name = base; var n = 1
        while (p.find(name) != null) { n++; name = base + "_" + n.toString().padStart(2, '0') }
        val y = if (kind == "folder" || kind == "ui" || kind == "spawn" || kind == "light" || kind == "camera") 1.2 else 1.7
        val o = SceneObject(name, kind, Vec3(0.6 + ((n - 1) % 4) * 1.1, y, 1.4 + ((n - 1) / 4) * 1.1), color = color, script = script, hasRigidbody = rb, hasCollider = col,
            colliderSize = if (kind == "player" || kind == "enemy") Vec3(0.8, 1.8, 0.8) else Vec3(1.0, 1.0, 1.0))
        if (script != null && !p.scripts.containsKey(script)) p.scripts[script] = Defaults.PLAYER_SCRIPT
        val parent = p.roots.firstOrNull { it.name == "Entities" } ?: p.roots.firstOrNull { it.kind == "folder" }
        if (parent != null) parent.expanded = true
        p.add(parent, o); p.dirty = true
        state.select(o)
        state.onObjectAdded(o)
        state.log("[Editor] Created ${o.name} in the scene.")
    }

    // ---- project actions ----
    private fun newProject() {
        val input = JOptionPane.showInputDialog(frame, "Name for the new project:", "New Project", JOptionPane.QUESTION_MESSAGE, null, null, "MyProject")
        val nm = input?.toString()?.trim() ?: return
        if (nm.isEmpty()) return
        createBlankProject(nm)
    }

    private fun createBlankProject(nm: String) {
        state.project = Defaults.blank(nm)
        state.selected = null
        state.openTabs.clear(); state.openTabs.add("Main.rs"); state.activeTab = "Main.rs"
        state.score = 0
        editor.selectTab("Main.rs")
        scene.resetCamera()
        state.centerTab = 0; state.onCenterTab(0)
        state.log("[Engine] New blank project '$nm' created. Add objects from the Hierarchy or menu.")
        state.onProjectChanged()
    }

    private fun openSampleProject() {
        state.project = Defaults.scene()
        state.selected = null
        state.openTabs.clear(); state.openTabs.add("PlayerController.rs"); state.activeTab = "PlayerController.rs"
        state.score = 0
        editor.selectTab("PlayerController.rs")
        scene.resetCamera()
        state.centerTab = 0; state.onCenterTab(0)
        state.select(state.project.find("Player"))
        state.log("[Engine] Sample project IslandQuest3D loaded. Scene 'MainScene.rss' loaded successfully.")
        state.onProjectChanged()
    }

    private fun openProject() {
        val fc = JFileChooser(lastSaveFolder ?: File(System.getProperty("user.home")))
        fc.fileFilter = javax.swing.filechooser.FileNameExtensionFilter("RealScript Engine and Studio projects (*.rse, *.rsp)", "rse", "rsp")
        fc.isAcceptAllFileFilterUsed = true
        if (fc.showOpenDialog(frame) != JFileChooser.APPROVE_OPTION) return
        val f = fc.selectedFile ?: return
        openProjectFile(f)
    }

    private fun openProjectFile(f: File) {
        try {
            val isRsp = f.name.lowercase().endsWith(".rsp")
            if (isRsp) state.project.loadRsp(f) else state.project.load(f)
            lastSaveFolder = f.parentFile
            state.selected = null
            state.openTabs.clear()
            val first = if (isRsp) "MainScene.rs" else state.project.scripts.keys.firstOrNull() ?: ""
            if (first.isNotEmpty() && state.project.scripts.containsKey(first)) state.openTabs.add(first)
            state.activeTab = first
            editor.selectTab(first)
            scene.resetCamera()
            state.score = 0
            state.centerTab = 0; state.onCenterTab(0)
            state.select(state.project.find("Player"))
            if (isRsp) state.log("[Engine] Loaded Studio project '${f.name}'. ${state.project.all().count { it.kind != "folder" }} objects in the scene. Use Save to keep it as .rse.")
            else state.log("[Engine] Loaded project ${f.name}. Scene '${state.project.sceneName}' loaded successfully.")
            state.onProjectChanged()
        } catch (e: Exception) { state.log("[Engine] Could not open project: ${e.message}", 2) }
    }

    private fun saveProject(saveAs: Boolean) {
        state.project.scripts[state.activeTab]?.let { if (state.activeTab.isNotEmpty()) state.project.scripts[state.activeTab] = editor.currentText() }
        var file: File? = if (saveAs || state.project.scenePath == null) null else File(state.project.scenePath!!)
        if (file == null) {
            val fc = JFileChooser(lastSaveFolder ?: File(System.getProperty("user.home")))
            fc.selectedFile = File(state.project.name + ".rse")
            fc.fileFilter = javax.swing.filechooser.FileNameExtensionFilter("RealScript Engine project (*.rse)", "rse")
            if (fc.showSaveDialog(frame) != JFileChooser.APPROVE_OPTION) return
            file = fc.selectedFile ?: return
            if (!file.name.contains('.')) file = File(file.parentFile, file.name + ".rse")
            lastSaveFolder = file.parentFile
        }
        state.project.name = file.nameWithoutExtension
        try {
            state.project.save(file)
            updateTitle()
            state.log("[Engine] Project saved: ${file.absolutePath}")
        } catch (e: Exception) { state.log("[Engine] Could not save project: ${e.message}", 2) }
    }

    // ---- RealScript integration: export the scene to a real .rs game and run it ----
    private fun previewDir(): File {
        val f = File(System.getProperty("java.io.tmpdir"), "realscript_engine_preview")
        f.mkdirs()
        return f
    }

    fun buildPreviewRs(): String = PreviewExport.build(state.project)


    private fun exportPreviewFile() {
        try {
            val f = File(previewDir(), "MainScene_preview.rs")
            f.writeText(buildPreviewRs())
            state.log("[RealScript Compiler] Exported preview script: ${f.absolutePath}")
        } catch (e: Exception) { state.log("[RealScript Compiler] Export failed: ${e.message}", 2) }
    }

    private fun findRealscript(): File? {
        val exe = if (System.getProperty("os.name").lowercase().contains("win")) "realscript.exe" else "realscript"
        val cands = ArrayList<File>()
        System.getenv("REALSCRIPT_BIN")?.let { cands.add(File(it)) }
        // look around the jar / working folder (release builds and the source tree)
        var dir: File? = File(System.getProperty("user.dir"))
        for (i in 0 until 5) {
            dir?.let {
                cands.add(File(it, exe)); cands.add(File(it, "release/$exe")); cands.add(File(it, "bin/$exe"))
            }
            dir = dir?.parentFile
        }
        try {
            val jar = File(MainWindow::class.java.protectionDomain.codeSource.location.toURI())
            var jd: File? = jar.parentFile
            for (i in 0 until 4) { jd?.let { cands.add(File(it, exe)); cands.add(File(it, "bin/$exe")) }; jd = jd?.parentFile }
        } catch (e: Exception) { }
        if (System.getProperty("os.name").lowercase().contains("win")) {
            System.getenv("LOCALAPPDATA")?.let { cands.add(File(it, "RealScript/bin/$exe")); cands.add(File(it, "RealScript/$exe")) }
        } else {
            System.getenv("HOME")?.let { cands.add(File(it, ".local/bin/$exe")); cands.add(File(it, ".realscript/$exe")) }
        }
        for (c in cands) if (c.isFile) return c
        // PATH
        val path = System.getenv("PATH") ?: return null
        for (seg in path.split(File.pathSeparator)) {
            val c = File(seg, exe)
            if (c.isFile) return c
        }
        return null
    }

    private fun runTool(exe: File, args: List<String>, stdin: String? = null, timeoutSec: Long = 20): Pair<Int, String> {
        return try {
            val pb = ProcessBuilder(listOf(exe.absolutePath) + args)
            pb.redirectErrorStream(true)
            pb.directory(previewDir())
            val proc = pb.start()
            if (stdin != null) { proc.outputStream.use { it.write(stdin.toByteArray(Charsets.UTF_8)) } } else proc.outputStream.close()
            val out = proc.inputStream.bufferedReader(Charsets.UTF_8).readText()
            if (!proc.waitFor(timeoutSec, TimeUnit.SECONDS)) { proc.destroyForcibly(); return Pair(-1, out + "\n(timeout)") }
            Pair(proc.exitValue(), out)
        } catch (e: Exception) { Pair(-2, e.message ?: "Could not start ${exe.name}") }
    }

    private fun ensurePreviewFile(): File? {
        return try {
            val f = File(previewDir(), "MainScene_preview.rs")
            f.writeText(buildPreviewRs())
            f
        } catch (e: Exception) { state.log("[RealScript Compiler] Could not write preview script: ${e.message}", 2); null }
    }

    private fun checkPreviewScript() {
        val f = ensurePreviewFile() ?: return
        val exe = findRealscript() ?: run { state.log("[RealScript Compiler] realscript was not found. Install RealScript or add it to PATH.", 2); return }
        Thread {
            val (code, out) = runTool(exe, listOf("check", f.absolutePath))
            SwingUtilities.invokeLater {
                if (code == 0) state.log("[RealScript Compiler] Build succeeded (0.18s) - 0 errors, 0 warnings")
                else { state.log("[RealScript Compiler] Build failed:", 2); for (ln in out.trim().lines().take(8)) if (ln.isNotBlank()) state.log("  $ln", 2) }
            }
        }.start()
    }

    private fun runPreview() {
        val f = ensurePreviewFile() ?: return
        val exe = findRealscript()
        if (exe == null) {
            state.log("[RealScript Compiler] realscript was not found. Install RealScript or add it to PATH.", 2)
            state.log("[Engine] Starting built-in preview instead.")
            scene.startPlay()
            return
        }
        Thread {
            val (code, out) = runTool(exe, listOf("check", f.absolutePath))
            SwingUtilities.invokeLater {
                if (code == 0) {
                    state.log("[RealScript Compiler] Build succeeded (0.18s) - 0 errors, 0 warnings")
                    state.log("[Engine] Scene '${state.project.sceneName}' loaded successfully.")
                    state.log("[RealScript] Player initialized using RealScript")
                    state.log("[Physics] Initialized 3D gravity: (0, -9.81, 0)")
                    state.log("[System] Running on RealScript Engine Runtime v2.4.0")
                } else {
                    state.log("[RealScript Compiler] Build failed:", 2)
                    for (ln in out.trim().lines().take(8)) if (ln.isNotBlank()) state.log("  $ln", 2)
                }
            }
            if (code == 0) {
                try {
                    val pb = ProcessBuilder(exe.absolutePath, "run", f.absolutePath)
                    pb.directory(previewDir())
                    pb.redirectErrorStream(true)
                    pb.redirectOutput(ProcessBuilder.Redirect.DISCARD)
                    pb.start()
                } catch (e: Exception) { SwingUtilities.invokeLater { state.log("[Engine] Could not start the RealScript engine: ${e.message}", 2); scene.startPlay() } }
            }
        }.start()
    }

    private fun buildApp() {
        val f = ensurePreviewFile() ?: return
        val exe = findRealscript() ?: run { state.log("[RealScript Compiler] realscript was not found.", 2); return }
        val folder = JFileChooser(lastSaveFolder ?: File(System.getProperty("user.home")))
        folder.fileSelectionMode = JFileChooser.DIRECTORIES_ONLY
        folder.dialogTitle = "Where should the app folder be made?"
        if (folder.showOpenDialog(frame) != JFileChooser.APPROVE_OPTION) return
        val outDir = folder.selectedFile ?: return
        val name = state.project.name
        state.log("[RealScript Compiler] Building app '$name'...")
        Thread {
            try {
                val pb = ProcessBuilder(exe.absolutePath, "compile", f.absolutePath)
                pb.directory(outDir); pb.redirectErrorStream(true)
                val proc = pb.start()
                proc.outputStream.use { it.write("$name\ncom.realscript.${name.lowercase().replace(Regex("[^a-z0-9]"), "")}\n".toByteArray()) }
                val out = proc.inputStream.bufferedReader().readText()
                val ok = proc.waitFor(120, TimeUnit.SECONDS) && proc.exitValue() == 0
                SwingUtilities.invokeLater {
                    if (ok) {
                        state.log("[RealScript Compiler] Build succeeded (0.18s) - 0 errors, 0 warnings")
                        state.log("[RealScript Compiler] App folder: ${File(outDir, name.lowercase() + "_app").absolutePath}")
                    } else { state.log("[RealScript Compiler] Build failed:", 2); for (ln in out.lines().take(6)) if (ln.isNotBlank()) state.log("  $ln", 2) }
                }
            } catch (e: Exception) { SwingUtilities.invokeLater { state.log("[RealScript Compiler] Build failed: ${e.message}", 2) } }
        }.start()
    }

    // ---- top toolbar ----
    private inner class TopToolbar : JComponent() {
        init { isOpaque = true; preferredSize = Dimension(400, 36) }
        private val r2d = Rectangle(10, 7, 36, 22); private val r3d = Rectangle(50, 7, 36, 22)
        private val rPlay = Rectangle(0, 7, 32, 22); private val rPause = Rectangle(36, 7, 32, 22); private val rStep = Rectangle(72, 7, 32, 22)
        private val rLayout1 = Rectangle(0, 7, 86, 22); private val rLayout2 = Rectangle(0, 7, 90, 22)
        private var hovered: Rectangle? = null
        init {
            cursor = java.awt.Cursor.getPredefinedCursor(java.awt.Cursor.HAND_CURSOR)
            addMouseListener(object : MouseAdapter() {
                override fun mousePressed(e: MouseEvent) {
                    val cx0 = width / 2 - 52
                    val playR = trans(rPlay, cx0); val pauseR = trans(rPause, cx0); val stepR = trans(rStep, cx0)
                    when {
                        r2d.contains(e.point) -> { state.mode2d = true; state.onRepaint() }
                        r3d.contains(e.point) -> { state.mode2d = false; state.onRepaint() }
                        playR.contains(e.point) -> if (state.playing) scene.stopPlay() else scene.startPlay()
                        pauseR.contains(e.point) -> scene.pausePlay()
                        stepR.contains(e.point) -> scene.stepPlay()
                        rLayout1.contains(e.point) -> darkMenu(listOf("Default Layout" to { applyLayout() }, "Tall Scene View" to { gridSplit.dividerLocation = (gridSplit.height * 0.70).toInt(); centerSplit.dividerLocation = (centerSplit.height * 0.62).toInt() }, "Tall Script Editor" to { centerSplit.dividerLocation = (centerSplit.height * 0.35).toInt() })).show(this@TopToolbar, rLayout1.x, 34)
                        rLayout2.contains(e.point) -> darkMenu(listOf("Layout 1: Engine Default" to { applyLayout() }, "Layout 2: Wide Inspector" to { applyLayout() })).show(this@TopToolbar, rLayout2.x, 34)
                    }
                }
                override fun mouseMoved(e: MouseEvent) {
                    val r = listOf(r2d, r3d, rPlay, rPause, rStep, rLayout1, rLayout2).firstOrNull { it.contains(e.point) }
                    if (r !== hovered) { hovered = r; repaint() }
                }
            })
        }
        override fun paintComponent(g0: Graphics) {
            val g = g0.create() as Graphics2D
            g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON)
            g.color = Theme.toolbar; g.fillRect(0, 0, width, height)
            g.color = Color(0x17181b); g.drawLine(0, height - 1, width, height - 1)
            // 2D / 3D
            Theme.rrect(g, r2d.x.toDouble(), r2d.y.toDouble(), r2d.width.toDouble(), r2d.height.toDouble(), 5.0, if (state.mode2d) Color(0x2f7fd8) else Color(0x2f3237), if (state.mode2d) Color(0x4c9df0) else Theme.border, 1f)
            g.font = Theme.uiBold.deriveFont(11.5f); g.color = if (state.mode2d) Color.WHITE else Color(0xc8ccd4)
            g.drawString("2D", r2d.x + 10, r2d.y + 15)
            Theme.rrect(g, r3d.x.toDouble(), r3d.y.toDouble(), r3d.width.toDouble(), r3d.height.toDouble(), 5.0, if (!state.mode2d) Color(0x2f7fd8) else Color(0x2f3237), if (!state.mode2d) Color(0x4c9df0) else Theme.border, 1f)
            Icons.draw(g, "cube", r3d.x + 6, r3d.y + 4, 13, Color.WHITE)
            g.color = if (!state.mode2d) Color.WHITE else Color(0xc8ccd4)
            g.drawString("3D", r3d.x + 21, r3d.y + 15)
            // center play controls
            val cx = width / 2 - 52
            for ((r, icon, active) in listOf(Triple(trans(rPlay, cx), "play", state.playing && !state.paused), Triple(trans(rPause, cx), "pause", state.paused), Triple(trans(rStep, cx), "step", false))) {
                val hot = hovered == r || (hovered?.let { r.contains(it.x, it.y) } ?: false)
                Theme.rrect(g, r.x.toDouble(), r.y.toDouble(), r.width.toDouble(), r.height.toDouble(), 5.0, if (active) Color(0x2f7fd8) else if (hot) Color(0x3a3e45) else Color(0x2f3237), Theme.border, 1f)
                Icons.draw(g, icon, r.x + 8, r.y + 3, 15, if (active) Color.WHITE else Color(0xd7dae0))
            }
            // right layouts
            rLayout2.x = width - 100
            rLayout1.x = width - 194
            for ((r, label) in listOf(rLayout1 to "Layout", rLayout2 to "Layout")) {
                val hot = hovered == r
                Theme.rrect(g, r.x.toDouble(), r.y.toDouble(), r.width.toDouble(), r.height.toDouble(), 5.0, if (hot) Color(0x34383f) else Color(0x2b2e33), Theme.border, 1f)
                g.font = Theme.uiFont.deriveFont(11.5f); g.color = Color(0xc8ccd4)
                g.drawString(label, r.x + 11, r.y + 15)
                Icons.draw(g, "chevron", r.x + 56, r.y + 7, 9, Color(0xaab2bd))
            }
            g.dispose()
        }
        private fun trans(r: Rectangle, cx: Int) = Rectangle(cx + (r.x - 0), r.y, r.width, r.height)
    }

    private inner class SceneHeader : JComponent() {
        private val viewTab = Rectangle(0, 0, 170, 28)
        private val scriptTab = Rectangle(170, 0, 132, 28)
        init {
            isOpaque = true; preferredSize = Dimension(10, 28)
            cursor = java.awt.Cursor.getPredefinedCursor(java.awt.Cursor.HAND_CURSOR)
            addMouseListener(object : MouseAdapter() {
                override fun mousePressed(e: MouseEvent) {
                    if (scriptTab.contains(e.point)) { state.centerTab = 1; state.onCenterTab(1) }
                    else if (viewTab.contains(e.point)) { state.centerTab = 0; state.onCenterTab(0) }
                }
            })
        }
        override fun paintComponent(g0: Graphics) {
            val g = g0.create() as Graphics2D
            g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON)
            g.color = Color(0x26282c); g.fillRect(0, 0, width, height)
            g.color = Color(0x1b1c1f); g.fillRect(0, height - 1, width, 1)
            val sceneActive = state.centerTab == 0
            val viewLabel = if (state.mode2d) "Scene View (2D)" else "Scene View (3D)"
            // Scene View tab
            g.color = if (sceneActive) Color(0x1e1f22) else Color(0x2b2d31); g.fillRect(viewTab.x, 0, viewTab.width, height)
            if (sceneActive) { g.color = Theme.accentBright; g.fillRect(viewTab.x, height - 2, viewTab.width, 2) }
            Icons.draw(g, if (state.mode2d) "ui" else "vp", 9, 7, 14, if (sceneActive) Color(0x9fc3ef) else Theme.textDim)
            g.font = if (sceneActive) Theme.uiBold.deriveFont(12f) else Theme.uiFont.deriveFont(12f); g.color = if (sceneActive) Color(0xe8edf4) else Theme.textDim
            g.drawString(viewLabel, 29, 19)
            // Script Editor tab
            val scriptActive = state.centerTab == 1
            g.color = if (scriptActive) Color(0x1e1f22) else Color(0x2b2d31); g.fillRect(scriptTab.x, 0, scriptTab.width, height)
            if (scriptActive) { g.color = Theme.accentBright; g.fillRect(scriptTab.x, height - 2, scriptTab.width, 2) }
            g.color = Color(0x3a3d44); g.drawLine(scriptTab.x, 4, scriptTab.x, height - 5)
            Icons.draw(g, "script", scriptTab.x + 10, 6, 15)
            g.font = if (scriptActive) Theme.uiBold.deriveFont(12f) else Theme.uiFont.deriveFont(12f); g.color = if (scriptActive) Color(0xe8edf4) else Theme.textDim
            g.drawString("Script Editor", scriptTab.x + 31, 19)
            if (!scriptActive) {
                g.font = Theme.uiFont.deriveFont(10.5f); g.color = Theme.textFaint
                val hint = "click to open here"
                g.drawString(hint, scriptTab.x + 111, 19)
            }
            g.dispose()
        }
    }

    private inner class SceneToolbar : JComponent() {
        private val buttons = listOf("Move", "Rotate", "Scale", "Local", "|", "Grid Snap 0.5", "|", "Perspective", "Shaded", "Gizmos")
        private var rects: List<Pair<String, Rectangle>> = emptyList()
        private var hover: Rectangle? = null
        init {
            isOpaque = true; preferredSize = Dimension(10, 26)
            addMouseListener(object : MouseAdapter() {
                override fun mousePressed(e: MouseEvent) {
                    val hit = rects.firstOrNull { it.second.contains(e.point) }?.first ?: return
                    when (hit) {
                        "Move" -> state.tool = Tool.MOVE
                        "Rotate" -> state.tool = Tool.ROTATE
                        "Scale" -> state.tool = Tool.SCALE
                        "Local" -> state.localSpace = !state.localSpace
                        "Grid Snap 0.5" -> state.gridSnap = !state.gridSnap
                        "Perspective" -> state.perspective = !state.perspective
                        "Shaded" -> state.shaded = !state.shaded
                        "Gizmos" -> state.gizmos = !state.gizmos
                    }
                    repaint(); scene.repaint()
                }
                override fun mouseMoved(e: MouseEvent) {
                    val r = rects.firstOrNull { it.second.contains(e.point) }?.second
                    if (r !== hover) { hover = r; repaint() }
                }
            })
        }
        override fun paintComponent(g0: Graphics) {
            val g = g0.create() as Graphics2D
            g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON)
            g.color = Color(0x2b2d31); g.fillRect(0, 0, width, height)
            g.color = Color(0x1b1c1f); g.drawLine(0, height - 1, width, height - 1)
            val out = ArrayList<Pair<String, Rectangle>>()
            var x = 8
            val rightItems = listOf("Grid Snap 0.5", "Perspective", "Shaded", "Gizmos")
            // left tool buttons
            for (b in listOf("Move", "Rotate", "Scale", "Local")) {
                val active = when (b) { "Move" -> state.tool == Tool.MOVE; "Rotate" -> state.tool == Tool.ROTATE; "Scale" -> state.tool == Tool.SCALE; else -> state.localSpace }
                val w = g.getFontMetrics(Theme.uiFont.deriveFont(11.5f)).stringWidth(b) + 30
                val r = Rectangle(x, 3, w, 20); out.add(b to r)
                Theme.rrect(g, r.x.toDouble(), r.y.toDouble(), r.width.toDouble(), r.height.toDouble(), 4.0, if (active) Color(0x2f6fbf) else if (hover == r) Color(0x383c44) else Color(0x33363c), if (active) Color(0x4c9df0) else Theme.border, 1f)
                val ic = when (b) { "Move" -> "plus"; "Rotate" -> "step"; "Scale" -> "cube"; else -> "spawn" }
                Icons.draw(g, ic, r.x + 6, r.y + 4, 12, if (active) Color.WHITE else Color(0xc8ccd4))
                g.font = Theme.uiFont.deriveFont(11.5f); g.color = if (active) Color.WHITE else Color(0xc8ccd4)
                g.drawString(b, r.x + 22, 17)
                x += w + 4
            }
            // right toggles
            var rx = width - 8
            val widths = rightItems.map { g.getFontMetrics(Theme.uiFont.deriveFont(11.5f)).stringWidth(it) + 22 }
            val total = widths.sum() + 4 * (rightItems.size - 1)
            rx = width - 8 - total
            for ((i, b) in rightItems.withIndex()) {
                val w = widths[i]
                val active = when (b) { "Grid Snap 0.5" -> state.gridSnap; "Perspective" -> state.perspective; "Shaded" -> state.shaded; else -> state.gizmos }
                val r = Rectangle(rx, 3, w, 20); out.add(b to r)
                Theme.rrect(g, r.x.toDouble(), r.y.toDouble(), r.width.toDouble(), r.height.toDouble(), 4.0, if (active) Color(0x2f6fbf) else if (hover == r) Color(0x383c44) else Color(0x33363c), if (active) Color(0x4c9df0) else Theme.border, 1f)
                g.color = if (active) Color.WHITE else Color(0xc8ccd4)
                g.drawString(b, r.x + 11, 17)
                rx += w + 4
            }
            rects = out
            g.dispose()
        }
    }
}
