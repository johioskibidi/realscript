package rsengine

enum class Tool(val label: String, val key: String) { MOVE("Move (W)", "M"), ROTATE("Rotate (E)", "E"), SCALE("Scale (R)", "R") }

/** Shared editor state. Panels read it and call the callbacks to refresh the window. */
class AppState {
    var project: Project = Defaults.scene()
    var selected: SceneObject? = null
    var tool: Tool = Tool.MOVE
    var localSpace = true
    var gridSnap = false
    var perspective = true
    var shaded = true
    var gizmos = true
    var mode2d = false
    var centerTab = 0
    var playing = false
    var paused = false
    var stepOnce = false
    var simTime = 0.0
    var score = 0
    var health = 100
    val openTabs = mutableListOf("PlayerController.rs")
    var activeTab = "PlayerController.rs"
    var activeAssetTab = "Scripts"
    var selectedAsset: String? = "PlayerController.rs"
    var consoleOpen = true
    val logs = ArrayList<LogLine>()
    var onLog: (String, Int) -> Unit = { _, _ -> }
    var onRepaint: () -> Unit = {}
    var onProjectChanged: () -> Unit = {}
    var onTabsChanged: () -> Unit = {}
    var onStatus: (String) -> Unit = {}
    var onObjectAdded: (SceneObject) -> Unit = {}
    var onCenterTab: (Int) -> Unit = {}

    fun log(msg: String, level: Int = 0) { onLog(msg, level) }

    fun openScript(name: String) {
        if (!project.scripts.containsKey(name)) return
        if (!openTabs.contains(name)) openTabs.add(name)
        activeTab = name
        onTabsChanged()
    }

    fun select(obj: SceneObject?) {
        selected = obj
        onRepaint()
        onProjectChanged()
    }
}
