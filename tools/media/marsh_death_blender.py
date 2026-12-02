"""Author and export the four marsh creatures' 2D fall curves."""
from pathlib import Path
from time import perf_counter

import bpy

from marsh_melee_blender import bake


FALL_TICKS_PER_SECOND = 52
TRACKS = (
    ("Toad", "Ropucha torfowa | upadek i oparcie brzucha", 20,
     ("drop", "roll", "paws", "belly_contact"),
     ((0., 0., 0., 0., 0.), (.12, 1.5, .012, .06, 0.), (.28, 4.5, .08, .35, 0.),
      (.49, 7.8, .25, .78, .08), (.67, 10.1, .32, .98, .73), (.77, 9.3, .30, 1., 1.),
      (.91, 9.7, .31, 1., 1.), (1., 9.7, .31, 1., 1.))),
    ("Leech", "Pijawka denna | opadanie przyssawki i zwijanie ogona", 19,
     ("mouth", "belly", "curl"),
     ((0., 0., 0., 0.), (.13, 1., .30, .3), (.31, 3.9, 1.35, 2.1),
      (.53, 5.3, 2.8, 6.7), (.75, 5.8, 3.3, 11.8),
      (.92, 5.8, 3.3, 13.2), (1., 5.8, 3.3, 13.2))),
    ("Wisp", "Błędnik trzcinowy | osiadanie i rozłożenie wici", 23,
     ("sink", "splay", "drift"),
     ((0., 0., 0., 0.), (.11, .04, .025, 1.4), (.29, .26, .30, 2.),
      (.52, .68, 1.0, .8), (.73, .94, 1.43, -.4),
      (.87, 1., 1.53, 0.), (1., 1., 1.53, 0.))),
    ("Keeper", "Dzwonnik Topieli | ugięcie kolan i upadek z dzwonem", 32,
     ("roll", "knee_drop", "brace", "sleeve_lag", "elbow", "bell"),
     ((0., 0., 0., 1., 0., 0., 0.), (.11, .07, 6., 1., .08, .10, .035),
      (.25, .16, 13., .92, .18, .24, -.09), (.40, .32, 12., .55, .15, .31, -.18),
      (.57, .60, 7., .20, -.10, .23, .13), (.72, .86, 2., 0., -.17, .11, .16),
      (.83, .98, 0., 0., .045, .18, -.07), (.94, 1., 0., 0., 0., .14, 0.),
      (1., 1., 0., 0., 0., .14, 0.))),
)


def retime(scene, contact):
    ratio = contact / (scene.frame_end - 1)
    action = scene.objects[0].animation_data.action
    for layer in action.layers:
        for strip in layer.strips:
            for bag in strip.channelbags:
                for curve in bag.fcurves:
                    for point in curve.keyframe_points:
                        x, left, right = point.co.x, point.handle_left.x, point.handle_right.x
                        point.co.x = 1. + (x - 1.) * ratio
                        point.handle_left.x = 1. + (left - 1.) * ratio
                        point.handle_right.x = 1. + (right - 1.) * ratio
                    curve.update()
    scene.render.fps = FALL_TICKS_PER_SECOND
    scene.frame_end = contact + 1
    scene.timeline_markers.new("Kontakt z podłożem", frame=scene.frame_end)
    scene.frame_set(1 + round(.62 * contact))


def run(project, header):
    project, header = Path(project), Path(header)
    if project.exists() or header.exists():
        raise FileExistsError("Use fresh Blender project and export paths")
    start = perf_counter()
    lines = ["#pragma once", "",
             "// Sampled from the Blender clips by tools/media/marsh_death_blender.py.",
             "namespace marsh_art::fall {",
             f"inline constexpr int FallTicksPerSecond={FALL_TICKS_PER_SECOND};"]
    scenes = []
    for symbol, title, contact, channels, keys in TRACKS:
        scene, frames = bake(title, (channels, keys), 61)
        retime(scene, contact)
        scenes.append(scene)
        lines.append(f"inline constexpr int {symbol}Contact={contact};")
        lines.append(f"inline constexpr float {symbol}[][{len(channels)}]={{")
        lines.extend(" {" + ",".join(f"{value:.5f}f" for value in frame) + "}," for frame in frames)
        lines.append("};")
    lines.append("}")
    header.write_text("\n".join(lines)+"\n", encoding="utf-8")
    bpy.context.window.scene = scenes[-1]
    default_scene = bpy.data.scenes.get("Scene")
    if default_scene:
        bpy.data.scenes.remove(default_scene)
    bpy.ops.wm.save_as_mainfile(filepath=str(project), compress=True)
    return {"export_seconds": round(perf_counter()-start, 3),
            "project": str(project), "scenes": [scene.name for scene in scenes],
            "contact_seconds": {symbol: contact/FALL_TICKS_PER_SECOND
                                for symbol, _, contact, _, _ in TRACKS}}
