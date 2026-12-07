"""Bake the drifting water mist from a closed set of Blender curves."""
from pathlib import Path
from time import perf_counter

import bpy

from marsh_melee_blender import bake


CHANNELS = ("wind_cos", "wind_sin", "lift_pixels", "opacity")
# Traveling bends use this closed wind orbit at different phases across each bank.
KEYS = (
    (-.125, .7071, -.7071, 49., .95),
    (0.,    1.,     0.,    47., .96),
    (.125,  .7071,  .7071, 48., .965),
    (.25,   0.,     1.,    51., .96),
    (.375, -.7071,  .7071, 54., .95),
    (.5,   -1.,     0.,    53., .945),
    (.625, -.7071, -.7071, 50., .94),
    (.75,   0.,    -1.,    48., .945),
    (.875,  .7071, -.7071, 49., .95),
    (1.,    1.,     0.,    47., .96),
    (1.125, .7071,  .7071, 48., .965),
)


def run(project, header):
    project, header = Path(project), Path(header)
    if project.exists() or header.exists():
        raise FileExistsError("Use new Blender project and export paths")
    started = perf_counter()
    scene, frames = bake("Mokradła | snujące się opary nad taflą", (CHANNELS, KEYS), 241)
    scene.render.fps = 25
    # The keys on either side of the playback range give both ends matching tangents.
    # A cycle modifier would recalculate those tangents after the export was sampled.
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
    bpy.data.libraries.write(str(project), {scene}, fake_user=True, compress=True)
    return {"project": str(project), "cycle_seconds": period, "samples": len(data),
            "export_seconds": round(perf_counter() - started, 3)}
