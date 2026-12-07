"""Author and bake a swimming stroke and pack its three orthographic sprite references."""
from pathlib import Path
import math
import bpy

from marsh_melee_blender import bake


CHANNELS = ("heave_px", "pitch_degrees", "advance_tiles", "wake")
KEYS = (
    (-.18, -.12, -.46, -.017, .68),
    (0.,    .08,  .28,  .000, .78),
    (.14,  -.34,-1.15,  .021, .98),
    (.29,  -.43,-1.48,  .033, 1.0),
    (.48,   .20,  .80,  .012, .83),
    (.67,   .48, 1.42, -.009, .62),
    (.82,  -.12, -.46, -.017, .68),
    (1.,    .08,  .28,  .000, .78),
    (1.14, -.34,-1.15,  .021, .98),
)


def run(project, header, profiles):
    project, header, profiles = map(Path, (project, header, profiles))
    if project.exists() or header.exists():
        raise FileExistsError("Use new output paths for the editable project and its export")
    scene, frames = bake("Mokradła | cykl wiosłowania", (CHANNELS, KEYS), 41)
    scene.render.fps = 25
    for i, name in enumerate(("krzyzowka", "cyraneczka", "czernica")):
        image = bpy.data.images.load(str(profiles/(name+".png")), check_existing=False)
        image.pack()
        card = bpy.data.objects.new(name, None)
        scene.collection.objects.link(card)
        card.empty_display_type = "IMAGE"
        card.data = image
        card.empty_display_size = 2.
        for frame in range(0, 41, 2):
            heave, pitch, advance, _ = frames[(frame + i*11) % 40]
            card.location = ((i-1)*2.1 + advance*.22, heave*.05, 0)
            card.rotation_euler.z = math.radians(-pitch)
            card.keyframe_insert(data_path="location", frame=1+frame)
            card.keyframe_insert(data_path="rotation_euler", frame=1+frame)
    scene.frame_set(1)
    assert frames[0] == frames[-1]
    lines = ["#pragma once", "", "// Baked by tools/media/marsh_ducks_blender.py.",
             "namespace marsh_duck_motion {", "inline constexpr float Period=1.6f;",
             "inline constexpr float Stroke[][4]={"]
    lines.extend(" {" + ",".join(f"{x:.6f}f" for x in values) + "}," for values in frames)
    header.write_text("\n".join([*lines, "};", "}", ""]), encoding="utf-8")
    bpy.data.libraries.write(str(project), {scene}, fake_user=True, compress=True)
    return {"frames": len(frames), "period": 1.6, "project": str(project)}
