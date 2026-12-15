"""Bake normalized 2D VFX tracks from an isolated Blender MCP scene for Emberfall."""
from pathlib import Path
import bpy


def build(folder, atlas, field_atlas):
    target = Path(folder)
    target.mkdir(parents=True, exist_ok=True)
    master = target / "eldrin.blend"
    if master.exists():
        raise FileExistsError(master)
    scene = bpy.context.scene
    if bpy.data.filepath or not bpy.app.background:
        raise RuntimeError("Run in a dedicated background Blender with factory startup")
    for obj in list(scene.objects):
        bpy.data.objects.remove(obj, do_unlink=True)
    scene.name = "Eldrin - zaklęcia"
    scene.render.fps = 60
    scene.frame_start, scene.frame_end = 1, 33
    camera = bpy.data.cameras.new("Ortho")
    camera.type, camera.ortho_scale = "ORTHO", 9
    scene.camera = bpy.data.objects.new("Camera", camera)
    scene.collection.objects.link(scene.camera)
    scene.camera.location.z = 8
    # Screen-facing sprite reference; final scale and isometric projection in game.
    for index, src in enumerate((atlas, field_atlas)):
        sheet = bpy.data.images.load(str(src))
        sheet.pack()
        ref = bpy.data.objects.new(("Czary RGBA", "Efekty mapy RGBA")[index], None)
        scene.collection.objects.link(ref)
        ref.empty_display_type = "IMAGE"
        ref.data = sheet
        ref.empty_display_size = 4
        ref.location.x = -2.1 + 4.2 * index
        ref.location.y = 1.6
    tracks = {
        "Descent": [(1, 0), (9, .084), (17, .277), (25, .597), (33, 1)],
        "Ripple": [(1, 0), (5, .286), (12, .615), (22, .879), (33, 1)],
        "Ward": [(1, 0), (6, .108), (16, .789), (25, .976), (33, 1)],
        "Surge": [(1, 0), (7, .088), (14, .531), (21, .849), (33, 1)],
        "Plume": [(1, .08), (4, .73), (8, 1), (12, .93), (21, .64), (33, 0)],
        "Claw": [(1, 0), (5, .47), (12, .86), (18, .95), (33, 1)],
    }
    source = ["// Blender 2D tracks. Bake with tools/media/eldrin_spell_motion.py.",
              "#pragma once", "#include <algorithm>", "namespace eldrin_motion {"]
    for i, (name, keys) in enumerate(tracks.items()):
        node = bpy.data.objects.new(name, None)
        scene.collection.objects.link(node)
        node.empty_display_type = "CIRCLE"
        node.empty_display_size = .25
        node.location.x = i * 1.2 - 3.0
        node.delta_location.y = -1.7
        for frame, value in keys:
            node.location.y = value
            node.keyframe_insert("location", index=1, frame=frame)
        anim = node.animation_data
        curve = anim.action.layers[0].strips[0].channelbag(anim.action_slot).fcurves[0]
        for k in curve.keyframe_points:
            k.interpolation = "BEZIER"
            k.handle_left_type = k.handle_right_type = "AUTO_CLAMPED"
        if name in ("Descent", "Ripple"):
            k = curve.keyframe_points[-1 if name == "Descent" else 0]
            k.handle_left_type = k.handle_right_type = "VECTOR"
        curve.update()
        samples = [curve.evaluate(j+1) for j in range(33)]
        assert min(samples) >= 0 and max(samples) <= 1
        if name != "Plume":
            assert all(a <= b for a, b in zip(samples, samples[1:]))
        values = ",".join(f"{v:.6f}f" for v in samples)
        source.append("inline constexpr float " + name + "[33]={" + values + "};")
    source.extend(["inline float sample(const float (&track)[33],float t){",
                   " const float x=std::clamp(t,0.f,1.f)*32;",
                   " const int i=std::min(31,int(x));",
                   " return track[i]+(track[i+1]-track[i])*(x-i);", "}", "}"])
    scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(master), compress=True, copy=True)
    (target / "eldrin_spell_motion.hpp").write_text("\n".join(source)+"\n", encoding="utf-8")
