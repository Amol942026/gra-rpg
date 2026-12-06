"""Bake the drifting water mist from a closed set of Blender curves."""
from pathlib import Path
from time import perf_counter

import bpy

from marsh_melee_blender import bake


CHANNELS = ("drift_x", "drift_y", "lift", "opacity")
# The extra keys keep the drift and rise continuous across the loop boundary.
KEYS = (
    (-.25, 16., 7., 43., .81),
    (0., -26., 0., 40., .84),
    (.25, -3., -7., 48., .90),
    (.50, 27., -2., 57., .88),
    (.75, 16., 7., 43., .81),
    (1., -26., 0., 40., .84),
    (1.25, -3., -7., 48., .90),
)


def run(project, header):
    project, header = Path(project), Path(header)
    if project.exists() or header.exists():
        raise FileExistsError("Use new Blender project and export paths")
    started = perf_counter()
    scene, frames = bake("Mokradła | gęsta mgła nad wodą", (CHANNELS, KEYS), 121)
    scene.render.fps = 25
    control = scene.objects[0]
    for layer in control.animation_data.action.layers:
        for strip in layer.strips:
            for bag in strip.channelbags:
                for curve in bag.fcurves:
                    curve.modifiers.new("CYCLES")
    scene.frame_set(1)
    data = frames[::4]
    assert data[0] == data[-1], "Fog must close its loop"
    period = (scene.frame_end - 1) / scene.render.fps
    lines = ["#pragma once", "",
             "// Sampled from Blender by tools/media/marsh_mist_blender.py.",
             "namespace marsh_mist_data {",
             f"inline constexpr float Period={period:.6f}f;",
             "inline constexpr float Motion[][4]={"]
    lines.extend(" {" + ",".join(f"{value:.6f}f" for value in key) + "}," for key in data)
    header.write_text("\n".join([*lines, "};", "}", ""]), encoding="utf-8")
    bpy.context.window.scene = scene
    bpy.ops.wm.save_as_mainfile(filepath=str(project), compress=True)
    return {"project": str(project), "cycle_seconds": period, "samples": len(data),
            "export_seconds": round(perf_counter() - started, 3)}
