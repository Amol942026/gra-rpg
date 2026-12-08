"""Author a gust passage in Blender and bake the runtime envelopes."""

import math
from pathlib import Path

import bpy

from marsh_melee_blender import bake


CHANNELS = ("distance", "hop", "visibility")
KEYS = (
    (0.00, 0.000, 0.00, 0.0),
    (0.07, 0.034, 0.00, 1.0),
    (0.18, 0.142, 0.00, 1.0),
    (0.23, 0.218, 1.00, 1.0),
    (0.29, 0.311, 0.00, 1.0),
    (0.40, 0.448, 0.00, 1.0),
    (0.48, 0.501, 0.00, 1.0),
    (0.57, 0.585, 0.46, 1.0),
    (0.62, 0.668, 0.00, 1.0),
    (0.70, 0.768, 0.00, 1.0),
    (0.74, 0.821, 0.67, 1.0),
    (0.79, 0.880, 0.00, 1.0),
    (0.90, 0.974, 0.00, 1.0),
    (0.99, 0.998, 0.00, 0.0),
    (1.00, 1.000, 0.00, 0.0),
)


def run(project, header, cards):
    project, header = Path(project), Path(header)
    if project.exists() or header.exists():
        raise FileExistsError("Use fresh paths for the Blender scene and its export")

    scene, frames = bake("Morze Piasków | podmuch i toczenie", (CHANNELS, KEYS), 121)
    scene.render.fps = 24
    for index, file in enumerate(cards):
        image = bpy.data.images.load(file, check_existing=False)
        image.pack()
        card = bpy.data.objects.new(("Luźne gałązki", "Zwarty kłąb")[index], None)
        scene.collection.objects.link(card)
        card.empty_display_type = "IMAGE"
        card.empty_display_size = 1.0
        card.data = image
        for frame, (progress, hop, opacity) in enumerate(frames, 1):
            card.location = (progress * 10 - 5, index * 1.3 + .19 * hop, 0)
            card.rotation_euler.z = -progress * 10 / .49 + index * .91
            card.color = (1, 1, 1, opacity)
            for property_name in ("location", "rotation_euler", "color"):
                card.keyframe_insert(data_path=property_name, frame=frame)
        action = card.animation_data.action
        for layer in action.layers:
            for strip in layer.strips:
                for bag in strip.channelbags:
                    for curve in bag.fcurves:
                        for point in curve.keyframe_points:
                            point.interpolation = "LINEAR"

    assert frames[0] == (0., 0., 0.) and frames[-1] == (1., 0., 0.)
    assert all(a[0] < b[0] for a, b in zip(frames, frames[1:]))
    assert all(0 <= value <= 1 for frame in frames for value in frame)
    assert math.isclose(max(frame[1] for frame in frames), 1, abs_tol=.01)

    scene.frame_set(39)
    lines = ["#pragma once", "", "// Baked by tools/media/desert_tumbleweed_blender.py.",
             "namespace tumbleweed_motion {", "inline constexpr float Gust[][3]={"]
    lines.extend(" {" + ",".join(f"{value:.6f}f" for value in frame) + "}," for frame in frames)
    header.write_text("\n".join([*lines, "};", "}", ""]), encoding="utf-8")
    bpy.data.libraries.write(str(project), {scene}, fake_user=True, compress=True)
    return {"samples": len(frames), "fps": scene.render.fps, "packed_cards": len(cards), "project": str(project)}
