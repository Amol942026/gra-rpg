"""Export the water's repeating 2D motion curves from Blender."""
from math import tau
from pathlib import Path
from time import perf_counter

import bpy

from marsh_melee_blender import bake


CHANNELS = ("swell", "ripples", "lap", "breeze")
KEYS = (
    (0., 0., 0., 0., 0.),
    (.25, .25*tau, .5*tau, .25*tau, .58),
    (.50, .50*tau, tau, .50*tau, .12),
    (.75, .75*tau, 1.5*tau, .75*tau, -.49),
    (1., tau, 2*tau, tau, 0.),
)
BREAKER_CHANNELS = ("crest_distance", "crest_light", "foam_distance", "foam_density")
BREAKER_KEYS = (
    (0., 2.58, 0., .56, 0.),
    (.10, 2.38, .26, .56, 0.),
    (.27, 1.77, .61, .56, 0.),
    (.43, 1.05, .82, .56, 0.),
    (.54, .65, .79, .53, .03),
    (.60, .44, .47, .42, .49),
    (.66, .32, .11, .39, .83),
    (.73, .27, 0., .44, .60),
    (.82, .26, 0., .64, .33),
    (.92, .26, 0., .91, .09),
    (1., .26, 0., 1.16, 0.),
)


def run(project, header):
    project, header = Path(project), Path(header)
    if project.exists() or header.exists():
        raise FileExistsError("Use new Blender project and export paths")
    started = perf_counter()
    scene, _ = bake("Mokradła | fala, zmarszczki i brzeg", (CHANNELS, KEYS), 121)
    scene.render.fps = 25
    curves = {}
    for layer in scene.objects[0].animation_data.action.layers:
        for strip in layer.strips:
            for bag in strip.channelbags:
                for curve in bag.fcurves:
                    curves[curve.data_path] = curve
    for channel in CHANNELS[:-1]:
        for point in curves[f'["{channel}"]'].keyframe_points:
            point.interpolation = "LINEAR"
    for frame, title in ((1, "Początek"), (31, "Narastanie podmuchu"), (91, "Uciszenie"),
                         (scene.frame_end, "Zamknięcie pętli")):
        scene.timeline_markers.new(title, frame=frame)
    frames = range(1, scene.frame_end + 1, 2)
    data = [tuple(curves[f'["{channel}"]'].evaluate(frame) for channel in CHANNELS)
            for frame in frames]
    seconds = (scene.frame_end-1)/scene.render.fps
    breaker, foam = bake("Brzeg | napływ, przełamanie i rozpad piany",
                         (BREAKER_CHANNELS, BREAKER_KEYS), 61)
    breaker.render.fps = scene.render.fps
    for frame, title in ((1, "Fala od strony jeziora"), (34, "Grzbiet dochodzi do płycizny"),
                         (41, "Rozlanie cienkiej piany"), (50, "Cofanie piany"), (61, "Rozproszenie")):
        breaker.timeline_markers.new(title, frame=frame)
    lines = ["#pragma once", "",
             "// Sampled from the Blender curves by tools/media/marsh_water_blender.py.",
             "namespace marsh_water_data {", f"inline constexpr float Period={seconds:.6f}f;"]
    for name, keys in (("Motion", data), ("Breaker", foam[::2])):
        lines.append(f"inline constexpr float {name}[][4]={{")
        lines.extend(" {"+",".join(f"{value:.6f}f" for value in key)+"}," for key in keys)
        lines.append("};")
    header.write_text("\n".join([*lines, "}", ""]), encoding="utf-8")
    scene.frame_set(1)
    breaker.frame_set(41)
    bpy.data.libraries.write(str(project), {scene, breaker}, compress=True, fake_user=True)
    return {"export_seconds": round(perf_counter()-started, 3), "project": str(project),
            "cycle_seconds": seconds, "samples": len(data), "shore_seconds": seconds*.5,
            "shore_samples": len(foam[::2])}
