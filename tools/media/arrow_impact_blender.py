"""Blender 5.3 VSE. Animate the three flat motifs, export the transforms for raylib."""
from pathlib import Path
import math
import time
import bpy

FPS = 60
END = 36
CELL = 176
ZOOM = 2
PIVOTS = ((.50, .94), (.55, .50), (.10, .925))
# Keys are frame, width, height, clockwise angle, x, y and opacity at the contact.
# The separate stems ease out at different times. The crescent sweeps past the
# contact and the two wings open, flex, then lift away from one shared pivot.
STEMS = [
    [(0, 3, 5, -36, 0, 3, .15), (3, 18, 30, -52, 0, 3, .96),
     (8, 29, 48, -68, -1, 3, 1), (14, 26, 43, -62, -1, 3, .96),
     (19, 26, 45, -69, -2, 4, .80), (26, 18, 44, -80, -6, 6, 0)],
    [(0, 0, 0, 44, 0, 3, 0), (2, 3, 5, 47, 0, 3, .36),
     (6, 24, 35, 75, 0, 3, 1), (10, 30, 50, 93, 1, 3, 1),
     (16, 28, 46, 85, 2, 3, .88), (22, 24, 47, 90, 4, 4, .58),
     (29, 19, 44, 105, 9, 7, 0)],
    [(0, 0, 0, -13, 0, 3, 0), (3, 4, 9, -8, 0, 3, .5),
     (8, 24, 41, 5, 0, 2, 1), (12, 27, 49, 16, 0, 1, 1),
     (17, 26, 44, 10, 1, 1, .95), (24, 22, 46, 17, 2, 1, .66),
     (31, 16, 44, 29, 6, 3, 0)]
]
MOON = [
    [(0, 16, 20, -118, 0, 0, .35), (4, 54, 60, -64, 0, 0, 1),
     (9, 73, 78, 20, 0, 0, 1), (15, 77, 80, 108, 0, 0, .93),
     (21, 70, 79, 159, 0, 0, .61), (29, 62, 77, 190, 0, 0, 0)],
    [(0, 0, 0, 38, 0, 0, 0), (5, 14, 22, 76, 0, 0, .2),
     (10, 35, 51, 160, 0, 0, .60), (17, 41, 58, 244, 0, 0, .56),
     (24, 43, 62, 314, 0, 0, .25), (31, 46, 60, 337, 0, 0, 0)]
]
WING = [
    (0, 3, 6, -30, 0, 5, .15), (3, 21, 28, -20, 0, 5, .9),
    (7, 43, 53, -3, 0, 5, 1), (11, 57, 55, 17, 0, 5, 1),
    (15, 59, 49, 23, 0, 4, .96), (20, 53, 52, 7, 0, 0, .84),
    (26, 44, 47, -9, 0, -7, .52), (33, 40, 35, -20, 0, -18, 0)
]


def run(plates, output):
    plates, output = Path(plates), Path(output)
    started = time.perf_counter()
    if (output / "Trafienia.blend").exists():
        raise FileExistsError(output)
    output.mkdir(parents=True, exist_ok=True)
    scene = bpy.context.scene
    scene.name = "Trafienia"
    for obj in list(scene.objects):
        bpy.data.objects.remove(obj, do_unlink=True)
    camera = bpy.data.cameras.new("Kamera 2D")
    camera.type = 'ORTHO'
    camera.ortho_scale = CELL * 3
    scene.camera = bpy.data.objects.new("Kamera 2D", camera)
    scene.collection.objects.link(scene.camera)
    scene.camera.location.z = 10
    scene.render.fps = FPS
    scene.frame_start, scene.frame_end = 1, END + 1
    scene.render.resolution_x = ZOOM * CELL * 3
    scene.render.resolution_y = ZOOM * CELL
    scene.render.resolution_percentage = 100
    scene.render.film_transparent = True
    scene.view_settings.view_transform = "Standard"
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"
    scene.render.image_settings.color_depth = "8"
    scene.render.filepath = (output / "frames" / "fx-").as_posix()
    seq = scene.sequence_editor_create()
    pieces = []

    def layer(label, cell, keys, mirror=False):
        file = ("thorn", "moon", "flame")[cell] + "_00001_.png"
        strip = seq.strips.new_image(label, str(plates / file), channel=len(pieces)+1, frame_start=1)
        strip.frame_final_duration = END + 1
        strip.blend_type = 'ALPHA_OVER'
        strip.use_flip_x = mirror
        sign = -1 if mirror else 1
        ax, ay = PIVOTS[cell]
        for frame, width, height, angle, x, y, alpha in keys:
            # Keep each green stem several pixels wide at the smallest game scale.
            if cell == 0:
                width *= 1.32
                height *= 1.06
            radians = math.radians(angle)
            u, v = (.5 - ax)*width, (.5 - ay)*height
            cx = x + u*math.cos(radians) - v*math.sin(radians)
            cy = y + u*math.sin(radians) + v*math.cos(radians)
            tr = strip.transform
            tr.scale_x = max(.001, width*ZOOM/256)
            tr.scale_y = max(.001, height*ZOOM/256)
            # VSE flips the transformed strip around the entire output frame.
            tr.rotation = -radians
            tr.offset_x = (sign*(cell-1)*CELL + cx)*ZOOM
            tr.offset_y = -cy*ZOOM
            strip.blend_alpha = alpha
            for key in ["scale_x", "scale_y", "rotation", "offset_x", "offset_y"]:
                tr.keyframe_insert(data_path=key, frame=frame+1)
            strip.keyframe_insert(data_path="blend_alpha", frame=frame+1)
        pieces.append((cell, strip, mirror))

    for i, keys in enumerate(STEMS):
        layer("Ciern " + str(i+1), 0, keys)
    layer("Luna", 1, MOON[0])
    layer("Odbicie", 1, MOON[1])
    layer("Feniks L", 2, WING, True)
    layer("Feniks P", 2, WING)
    action = scene.animation_data.action
    for part in action.layers:
        for track in part.strips:
            for bag in track.channelbags:
                for curve in bag.fcurves:
                    for key in curve.keyframe_points:
                        key.handle_left_type = key.handle_right_type = "AUTO_CLAMPED"
                    curve.update()

    # Quantize once at export. In-game subframe interpolation uses the exact
    # same frame samples for any screen scale and both horizontal directions.
    rows = []
    for frame in range(1, END+2):
        scene.frame_set(frame)
        values = []
        for cell, strip, mirror in pieces:
            tr = strip.transform
            sign = -1 if mirror else 1
            sample = (sign*tr.offset_x/ZOOM - (cell-1)*CELL, -tr.offset_y/ZOOM,
                      tr.scale_x*256/ZOOM, tr.scale_y*256/ZOOM,
                      -sign*math.degrees(tr.rotation), strip.blend_alpha)
            assert all(math.isfinite(v) for v in sample)
            values.append("{" + ",".join(f"{n:.3f}f" for n in sample) + "}")
        rows.append(" {" + ",".join(values) + "}")
    header = ("#pragma once\n// Generated by tools/media/arrow_impact_blender.py at 60 Hz.\n"
              "namespace arrow_impact_motion {\n"
              "struct Pose {float x,y,w,h,angle,alpha;};\n"
              f"inline constexpr int Frames={END+1}, Rate={FPS};\n"
              "inline constexpr Pose Keys[Frames][7]={\n" + ",\n".join(rows) + "\n};\n}\n")
    (output / "arrow_impact_motion.hpp").write_text(header, encoding="utf-8")
    scene.frame_set(11)
    bpy.ops.wm.save_as_mainfile(filepath=str(output / "Trafienia.blend"), check_existing=False)
    t = time.perf_counter()
    bpy.ops.render.render(animation=True, scene=scene.name)
    files = list((output / "frames").glob("*.png"))
    assert len(files) == END + 1
    return {"seconds":time.perf_counter()-started, "render_seconds":time.perf_counter()-t,
            "frames":len(files), "layers":len(pieces), "version":bpy.app.version_string}
