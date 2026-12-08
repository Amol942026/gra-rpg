"""Bake the slow gusts and vertical lift of the marsh wind overlay."""
from pathlib import Path
from time import perf_counter

import bpy

from marsh_melee_blender import bake


CHANNELS = ("near_gust", "far_gust", "lift", "density")
# The outer keys preserve the tangents at the playback seam.
KEYS = (
    (-.16, .017, -.006, -.012, .83),
    (0., 0., 0., 0., .86),
    (.19, -.006, .013, .018, .92),
    (.40, -.019, .008, .003, .98),
    (.65, .006, -.021, -.018, .78),
    (.84, .017, -.006, -.012, .83),
    (1., 0., 0., 0., .86),
    (1.19, -.006, .013, .018, .92),
)


def run(project, header):
    project, header = Path(project), Path(header)
    if project.exists() or header.exists():
        raise FileExistsError("Use new Blender project and export paths")
    started = perf_counter()
    scene, frames = bake("Mokradła | podmuchy zielonej mgiełki", (CHANNELS, KEYS), 121)
    scene.render.fps = 20
    scene.frame_set(1)
    data = frames[::4]
    assert data[0] == data[-1], "The gust envelope must close in time"
    period = (scene.frame_end - 1) / scene.render.fps
    lines = ["#pragma once", "",
             "// Sampled from Blender by tools/media/marsh_wind_blender.py.",
             "namespace marsh_wind_data {",
             f"inline constexpr float Period={period:.6f}f;",
             "inline constexpr float Motion[][4]={"]
    lines.extend(" {" + ",".join(f"{value:.6f}f" for value in key) + "}," for key in data)
    header.write_text("\n".join([*lines, "};", "}", ""]), encoding="utf-8")
    bpy.context.window.scene = scene
    bpy.ops.wm.save_as_mainfile(filepath=str(project), compress=True)
    return {"project": str(project), "cycle_seconds": period, "samples": len(data),
            "export_seconds": round(perf_counter() - started, 3)}
