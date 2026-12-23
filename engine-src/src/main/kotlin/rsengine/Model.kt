package rsengine

import java.awt.Color
import java.io.File
import java.util.Base64

data class Vec3(var x: Double = 0.0, var y: Double = 0.0, var z: Double = 0.0) {
    operator fun plus(o: Vec3) = Vec3(x + o.x, y + o.y, z + o.z)
    operator fun minus(o: Vec3) = Vec3(x - o.x, y - o.y, z - o.z)
    operator fun times(s: Double) = Vec3(x * s, y * s, z * s)
    fun length() = Math.sqrt(x * x + y * y + z * z)
    fun copy3() = Vec3(x, y, z)
}

/** One node in the scene hierarchy. Every node can have its own RealScript and components. */
class SceneObject(
    var name: String,
    var kind: String,
    var pos: Vec3 = Vec3(),
    var rot: Vec3 = Vec3(),
    var scale: Vec3 = Vec3(1.0, 1.0, 1.0),
    var isStatic: Boolean = false,
    var tag: String = "Untagged",
    var layer: String = "Default",
    var hasRigidbody: Boolean = false,
    var mass: Double = 1.0,
    var drag: Double = 0.0,
    var useGravity: Boolean = true,
    var hasCollider: Boolean = false,
    var colliderCenter: Vec3 = Vec3(),
    var colliderSize: Vec3 = Vec3(1.0, 1.0, 1.0),
    var script: String? = null,
    var scriptSpeed: Double = 0.0,
    var scriptJump: Double = 0.0,
    var scriptGrounded: Boolean = true,
    var color: Color = Color(0x8a8f98),
    var model: String = "",
    var expanded: Boolean = true,
    var active: Boolean = true,
    val children: MutableList<SceneObject> = mutableListOf()
) {
    fun all(): List<SceneObject> { val out = ArrayList<SceneObject>(); collect(out); return out }
    private fun collect(out: MutableList<SceneObject>) { out.add(this); for (c in children) c.collect(out) }
    fun copy(): SceneObject {
        val o = SceneObject(name, kind, pos.copy3(), rot.copy3(), scale.copy3(), isStatic, tag, layer, hasRigidbody, mass, drag, useGravity, hasCollider,
            colliderCenter.copy3(), colliderSize.copy3(), script, scriptSpeed, scriptJump, scriptGrounded, color, model, expanded, active)
        for (c in children) o.children.add(c.copy())
        return o
    }
}

class ModelDef(val name: String) {
    val verts = ArrayList<Vec3>()
    val faces = ArrayList<List<Int>>()
}

data class LogLine(val source: String, val message: String, val level: Int = 0)

class Project {
    var name = "IslandQuest3D"
    var sceneName = "MainScene.rss"
    val roots = ArrayList<SceneObject>()
    val scripts = LinkedHashMap<String, String>()
    val models = LinkedHashMap<String, ModelDef>()
    var scenePath: String? = null
    var dirty = false

    fun all() = roots.flatMap { it.all() }
    fun find(name: String) = all().firstOrNull { it.name == name }
    fun parentOf(target: SceneObject): SceneObject? {
        fun walk(list: List<SceneObject>, parent: SceneObject?): SceneObject? {
            for (o in list) { if (o === target) return parent; val r = walk(o.children, o); if (r != null) return r }
            return null
        }
        return walk(roots, null)
    }
    fun remove(target: SceneObject): Boolean {
        if (roots.remove(target)) return true
        for (o in all()) if (o.children.remove(target)) return true
        return false
    }
    fun add(parent: SceneObject?, obj: SceneObject) { if (parent != null) parent.children.add(obj) else roots.add(obj) }

    // ---- project file: simple text format, scripts stored as base64 ----
    fun save(file: File) {
        val sb = StringBuilder()
        sb.append("RSENGINE 2.4.0\n").append("project=").append(name).append('\n').append("scene=").append(sceneName).append('\n')
        fun writeObj(o: SceneObject, parent: String) {
            val v = listOf(parent, o.name, o.kind, o.pos.x, o.pos.y, o.pos.z, o.rot.x, o.rot.y, o.rot.z, o.scale.x, o.scale.y, o.scale.z,
                if (o.isStatic) 1 else 0, o.tag, o.layer, if (o.hasRigidbody) 1 else 0, o.mass, o.drag, if (o.useGravity) 1 else 0,
                if (o.hasCollider) 1 else 0, o.colliderCenter.x, o.colliderCenter.y, o.colliderCenter.z, o.colliderSize.x, o.colliderSize.y, o.colliderSize.z,
                o.script ?: "", o.scriptSpeed, o.scriptJump, if (o.scriptGrounded) 1 else 0, Integer.toHexString(o.color.rgb), o.model,
                if (o.expanded) 1 else 0, if (o.active) 1 else 0)
            sb.append("OBJ|").append(v.joinToString("|") { it.toString().replace("|", " ") }).append('\n')
            for (c in o.children) writeObj(c, o.name)
        }
        for (r in roots) writeObj(r, "")
        for ((n, code) in scripts) sb.append("SCRIPT|").append(n).append('|').append(Base64.getEncoder().encodeToString(code.toByteArray(Charsets.UTF_8))).append('\n')
        file.writeText(sb.toString(), Charsets.UTF_8)
        scenePath = file.absolutePath; dirty = false
    }


    // ---- load a RealScript Studio project (.rsp): scene, models and game code ----
    fun loadRsp(file: File) {
        roots.clear(); scripts.clear(); models.clear()
        val lines = file.readLines(Charsets.UTF_8)
        var section = ""
        var curModel: ModelDef? = null
        val folder = SceneObject("Imported_Scene", "folder", expanded = true)
        val code = StringBuilder()
        var count = 0
        fun d(x: String) = x.toDoubleOrNull() ?: 0.0
        fun col(x: String): Color = try { Color(Integer.parseInt(x.removePrefix("#"), 16)) } catch (e: Exception) { Color(0x9aa0aa) }
        for (raw in lines) {
            val line = raw.trim()
            if (line.isEmpty()) continue
            when (section) {
                "code" -> { if (line == "endcode") section = "" else code.append(raw).append('\n') }
                "scene" -> {
                    val w = line.split(Regex("\\s+"))
                    when {
                        w[0] == "endscene" -> section = ""
                        w[0] == "cube" && w.size >= 9 -> { count++; folder.children.add(SceneObject("Cube_$count", "cube", Vec3(d(w[1]), d(w[2]), d(w[3])), rot = Vec3(0.0, d(w[7]), 0.0), scale = Vec3(d(w[4]), d(w[5]), d(w[6])), color = col(w[8]))) }
                        w[0] == "sphere" && w.size >= 6 -> { count++; val r = d(w[4]); folder.children.add(SceneObject("Sphere_$count", "sphere", Vec3(d(w[1]), d(w[2]), d(w[3])), scale = Vec3(r * 2, r * 2, r * 2), color = col(w[5]))) }
                        w[0] == "model" && w.size >= 8 -> { count++; val sz = d(w[5]); folder.children.add(SceneObject("Model_${w[1]}_$count", "model", Vec3(d(w[2]), d(w[3]), d(w[4])), rot = Vec3(0.0, d(w[6]), 0.0), scale = Vec3(sz, sz, sz), color = col(w[7]), model = w[1])) }
                    }
                }
                "models" -> {
                    val w = line.split(Regex("\\s+"))
                    if (w[0] == "endmodels") section = ""
                    else if (w[0] == "model" && w.size >= 2) { val m = ModelDef(w[1]); models[w[1]] = m; curModel = m; section = "model" }
                }
                "model" -> {
                    val w = line.split(Regex("\\s+"))
                    if (w[0] == "endmodel") { section = "models"; curModel = null }
                    else if (w[0] == "v" && w.size >= 4) curModel?.verts?.add(Vec3(d(w[1]), d(w[2]), d(w[3])))
                    else if (w[0] == "f" && w.size >= 4) { val ids = w.drop(1).mapNotNull { it.toIntOrNull()?.minus(1) }; if (ids.size >= 3) curModel?.faces?.add(ids) }
                }
                else -> {
                    val w = line.split(Regex("\\s+"))
                    when (w[0]) {
                        "name" -> name = line.removePrefix("name").trim()
                        "scene" -> section = "scene"
                        "models" -> section = "models"
                        "code" -> section = "code"
                    }
                }
            }
        }
        if (folder.children.isNotEmpty()) { folder.script = "MainScene.rs"; roots.add(folder) }
        val scriptName = "MainScene.rs"
        scripts[scriptName] = if (code.isNotEmpty()) code.toString() else "# $scriptName\n# Game code from ${file.name}\n"
        sceneName = file.name
        scenePath = null
        dirty = false
    }

    fun load(file: File) {
        roots.clear(); scripts.clear()
        val lines = file.readLines(Charsets.UTF_8)
        val flat = HashMap<String, SceneObject>()
        for (line in lines) {
            if (line.startsWith("project=")) name = line.removePrefix("project=")
            else if (line.startsWith("scene=")) sceneName = line.removePrefix("scene=")
            else if (line.startsWith("OBJ|")) {
                val p = line.split("|")
                if (p.size < 34) continue
                fun d(i: Int) = p[i].toDoubleOrNull() ?: 0.0
                fun i(i: Int) = p[i].toIntOrNull() ?: 0
                val o = SceneObject(p[2], p[3], Vec3(d(4), d(5), d(6)), Vec3(d(7), d(8), d(9)), Vec3(d(10), d(11), d(12)),
                    i(13) == 1, p[14], p[15], i(16) == 1, d(17), d(18), i(19) == 1, i(20) == 1, Vec3(d(21), d(22), d(23)), Vec3(d(24), d(25), d(26)),
                    p[27].ifEmpty { null }, d(28), d(29), i(30) == 1, try { Color(Integer.parseInt(p[31], 16)) } catch (e: Exception) { Color.gray }, p[32], i(33) == 1, (p.getOrNull(34)?.toIntOrNull() ?: 1) == 1)
                val parent = p[1]
                if (parent.isEmpty()) roots.add(o) else flat[parent]?.children?.add(o)
                flat[o.name] = o
            } else if (line.startsWith("SCRIPT|")) {
                val p = line.split("|", limit = 3)
                if (p.size == 3) try { scripts[p[1]] = String(Base64.getDecoder().decode(p[2]), Charsets.UTF_8) } catch (e: Exception) { }
            }
        }
        scenePath = file.absolutePath; dirty = false
    }
}

object Defaults {
    const val PLAYER_SCRIPT = """# PlayerController.rs
# Controls the player on the island: walk, jump and pick up coins.
# Attach this script to any object in the Inspector.
import engine.core
import engine.physics

export speed = 8.5
export jumpforce = 12.0
export grounded = true

command onStart()
  say "Player initialized using RealScript"
end

command onUpdate(deltaTime)
  movex = inputAxis("Horizontal")
  movez = inputAxis("Vertical")
  # Move the player in the camera direction.
  if abs(movex) > 0.01 or abs(movez) > 0.01 then
    turn player to atan2(movex, movez)
    walk movex * speed * deltaTime
  end
  if inputPressed("Space") and grounded then
    jump jumpforce
    grounded = false
  end
end

command onCollisionEnter(other)
  if contains(other.tag, "Ground") then
    grounded = true
  end
  if contains(other.tag, "Coin") then
    score = number(getValue("score")) + 1
    setValue("score", score)
    say "Coin collected! Score: " + str(score)
    remove other
  end
end
"""

    const val ENEMY_SCRIPT = """# EnemyAI.rs
# The orc walks a patrol path and chases the player when close.
import engine.core
import engine.physics

export speed = 2.5
export chaseRange = 6.0
export health = 100

command onStart()
  say "Enemy Orc ready on patrol"
end

command onUpdate(deltaTime)
  if distance(player) < chaseRange then
    face player
    walk speed * 1.6 * deltaTime
  else
    patrol around spawnPoint
  end
end
"""

    const val COIN_SCRIPT = """# CoinItem.rs
# A spinning gold coin. It gives one point when the player touches it.
import engine.core

export value = 1
export spinSpeed = 90.0

command onStart()
  say "Coin ready"
end

command onUpdate(deltaTime)
  turn 0, spinSpeed * deltaTime, 0
  hover 0.25 using sin(time)
end

command onCollect(other)
  if other.tag == "Player" then
    other.score += value
    say "Coin collected!"
    destroy self
  end
end
"""

    const val HEALTH_SCRIPT = """# HealthPotion.item
# Restores health when the player picks it up.
import engine.core

export healAmount = 25

command onUse(target)
  target.health = min(target.health + healAmount, 100)
  say "Health restored by " + str(healAmount)
end
"""

    const val SWORD_SCRIPT = """# SwordWeapon.item
# A basic sword. It deals damage in front of the player.
import engine.core

export damage = 15
export range = 1.8

command onAttack(target)
  if distanceTo(target) <= range then
    target.health -= damage
    say "Hit " + target.name + " for " + str(damage)
  end
end
"""

    const val UI_SCRIPT = """# Score_Text.rs
# Shows the score and health on the UI canvas.
import engine.core.ui

command onStart()
  show "Score: 0"
end

command refresh()
  label(18, 18, "Score: " + str(score), 22, "white")
  label(18, 46, "Health: " + str(health), 18, "yellow")
end
"""


    fun blank(name: String): Project {
        val p = Project()
        p.name = name
        p.sceneName = "MainScene.rse"
        p.roots.add(SceneObject("Main Camera", "camera", Vec3(9.0, 7.5, 13.0), Vec3(-24.0, 28.0, 0.0), tag = "MainCamera", isStatic = true))
        p.roots.add(SceneObject("Directional Light", "light", Vec3(0.0, 10.0, 0.0), Vec3(50.0, -30.0, 0.0), tag = "Light", isStatic = true))
        val env = SceneObject("Environment", "folder", expanded = true)
        env.children.add(SceneObject("Ground", "cube", Vec3(0.0, 0.1, 0.0), scale = Vec3(14.0, 0.4, 14.0), isStatic = true, tag = "Ground", hasCollider = true, colliderSize = Vec3(14.0, 0.4, 14.0), color = Color(0x6fae4e)))
        p.roots.add(env)
        p.roots.add(SceneObject("Entities", "folder", expanded = true))
        val ui = SceneObject("UI_Canvas", "folder", expanded = true)
        ui.children.add(SceneObject("Score_Text", "ui", color = Color(0xe8edf4)))
        p.roots.add(ui)
        val starter = "# Main.rs - game code for " + name + "\n" +
            "title = \"" + name + "\"\n" +
            "game = enabled\nmode = \"3d\"\nfullapp = true\n" +
            "background = \"#6db7e8\"\n\n" +
            "when game starts\n  say \"" + name + " started!\"\nend\n\n" +
            "every frame\n  camera(8, 5, 10, 0, 1, 0)\n  ground(-12, -12, 12, 12, 0, \"#6fae4e\")\n  box(0, 1.2, 0, 1.2, 1.2, 1.2, \"#3b82f6\")\nend\n"
        p.scripts["Main.rs"] = starter
        return p
    }

    fun scene(): Project {
        val p = Project()
        p.scripts["PlayerController.rs"] = PLAYER_SCRIPT
        p.scripts["EnemyAI.rs"] = ENEMY_SCRIPT
        p.scripts["CoinItem.rs"] = COIN_SCRIPT
        p.scripts["HealthPotion.item"] = HEALTH_SCRIPT
        p.scripts["SwordWeapon.item"] = SWORD_SCRIPT
        p.scripts["Score_Text.rs"] = UI_SCRIPT

        p.roots.add(SceneObject("Main Camera", "camera", Vec3(9.0, 7.5, 13.0), Vec3(-24.0, 28.0, 0.0), tag = "MainCamera", isStatic = true))
        p.roots.add(SceneObject("Directional Light", "light", Vec3(0.0, 10.0, 0.0), Vec3(50.0, -30.0, 0.0), tag = "Light", isStatic = true))

        val env = SceneObject("Environment", "folder", expanded = true)
        env.children.add(SceneObject("Terrain_Island", "terrain", Vec3(0.0, 0.0, 0.0), scale = Vec3(11.0, 1.9, 9.0), isStatic = true, tag = "Ground", hasCollider = true, colliderSize = Vec3(11.0, 1.6, 9.0), color = Color(0x6fae4e)))
        env.children.add(SceneObject("Water_Plane", "water", Vec3(0.0, -0.4, 0.0), scale = Vec3(40.0, 0.2, 40.0), isStatic = true, tag = "Water", color = Color(0x2b7fbf)))
        env.children.add(SceneObject("Rock_Formations", "rocks", Vec3(-5.0, 0.95, -2.4), scale = Vec3(1.4, 1.2, 1.4), isStatic = true, tag = "Ground", hasCollider = true, colliderSize = Vec3(1.6, 1.2, 1.6), color = Color(0x8a8f96)))
        env.children.add(SceneObject("Foliage_Trees", "trees", Vec3(0.0, 1.02, -1.6), scale = Vec3(2.5, 1.15, 2.0), isStatic = true, color = Color(0x3f8a48)))
        p.roots.add(env)

        val ent = SceneObject("Entities", "folder", expanded = true)
        val player = SceneObject("Player", "player", Vec3(0.0, 1.2, 0.6), scale = Vec3(1.0, 1.0, 1.0), isStatic = false, tag = "Player", layer = "Default",
            hasRigidbody = true, mass = 1.0, drag = 0.0, useGravity = true, hasCollider = true, colliderCenter = Vec3(0.0, 0.9, 0.0), colliderSize = Vec3(0.8, 1.8, 0.8),
            script = "PlayerController.rs", scriptSpeed = 8.5, scriptJump = 12.0, scriptGrounded = true, color = Color(0x3f7fd0))
        ent.children.add(player)
        val orc = SceneObject("Enemy_Orc_01", "enemy", Vec3(4.6, 1.1, 2.2), rot = Vec3(0.0, -35.0, 0.0), scale = Vec3(1.0, 1.05, 1.0), isStatic = false, tag = "Enemy",
            hasRigidbody = true, mass = 2.0, hasCollider = true, colliderSize = Vec3(0.8, 1.7, 0.8), script = "EnemyAI.rs", scriptSpeed = 2.5, color = Color(0x5b9a47))
        ent.children.add(orc)
        ent.children.add(SceneObject("SpawnPoint", "spawn", Vec3(-1.8, 1.0, 1.8), tag = "Spawn", color = Color(0xe06c75)))
        val coins = SceneObject("FloatingCoins_Group", "folder", Vec3(0.0, 1.0, 0.0), expanded = true)
        coins.children.add(SceneObject("Coin_01", "coin", Vec3(-2.2, 1.6, 1.2), scale = Vec3(0.45, 0.45, 0.45), hasCollider = true, colliderSize = Vec3(0.6, 0.6, 0.6), script = "CoinItem.rs", color = Color(0xf0b429)))
        coins.children.add(SceneObject("Coin_02", "coin", Vec3(2.0, 1.6, 1.6), scale = Vec3(0.45, 0.45, 0.45), hasCollider = true, colliderSize = Vec3(0.6, 0.6, 0.6), script = "CoinItem.rs", color = Color(0xf0b429)))
        ent.children.add(coins)
        p.roots.add(ent)

        val ui = SceneObject("UI_Canvas", "folder", expanded = true)
        ui.children.add(SceneObject("Score_Text", "ui", Vec3(0.0, 0.0, 0.0), script = "Score_Text.rs", color = Color(0xe8edf4)))
        ui.children.add(SceneObject("HealthBar", "ui", Vec3(0.0, 0.0, 0.0), color = Color(0xe06c75)))
        p.roots.add(ui)
        return p
    }
}
