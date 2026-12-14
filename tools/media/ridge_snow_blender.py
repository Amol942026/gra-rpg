"""Bake four 2D wind and snow channels for the ridge weather pass."""
from pathlib import Path
from time import perf_counter

import bpy

from marsh_melee_blender import bake


# Displacement in screen pixels and relative exposure as a flake tumbles.
# The shared wind and each flake's own wobble are sampled at different rates.
CHANNELS = ("podmuch", "znoszenie", "unoszenie", "jasnosc")
KEYS = (
    (0., 0., 0., 0., .87),
    (.12, 4., 4.1, -1.6, .99),
    (.25, 16., 1.8, .9, .82),
    (.40, 19., -3.2, 1.7, .91),
    (.55, 8., -1.2, -.8, .78),
    (.68, -3., 2.1, -.4, .94),
    (.80, -9., -.7, 1.4, .99),
    (.91, -5., -2.6, .8, .80),
    (1., 0., 0., 0., .87),
)


def run(project, header):
    started = perf_counter()
    project, header = Path(project), Path(header)
    if project.exists() or header.exists():
        raise FileExistsError("Use new project and header paths")
    # Keys outside the exported loop keep its Bezier handles continuous.
    keys = [(t + offset, *channels) for offset in (-1, 0, 1) for t, *channels in KEYS[:-1]]
    scene, frames = bake("Grań Zaćmienia | lekki śnieg", (CHANNELS, keys), 201)
    scene.render.fps = 25
    scene.frame_set(1)
    period = (scene.frame_end - 1) / scene.render.fps
    data = frames[::4]
    assert data[0] == data[-1]
    lines = ["#pragma once", "", "// Sampled by tools/media/ridge_snow_blender.py.",
             "namespace ridge_snow_data {",
             f"inline constexpr float Period={period:.2f}f;",
             "inline constexpr float Motion[][4]={"]
    lines.extend(" {" + ",".join(f"{n:.5f}f" for n in values) + "}," for values in data)
    header.write_text("\n".join([*lines, "};", "}", ""]), encoding="utf-8")
    bpy.context.window.scene = scene
    bpy.data.libraries.write(str(project), {scene}, fake_user=True, compress=True)
    return dict(project=str(project), version=bpy.app.version_string, period=period,
                samples=len(data), export_seconds=round(perf_counter()-started, 4))
