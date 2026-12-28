"""Blender 5.3, lokalny MCP. OUT to nowy katalog ujęcia. Tylko puste studio."""
import math
from pathlib import Path

import bpy


def build(out):
    out.mkdir(parents=True, exist_ok=True)
    master = out / "Serce-Switu.blend"
    if (bpy.data.filepath or master.exists() or bpy.context.scene.name != "Scene"
            or bpy.data.is_dirty or set(bpy.context.scene.objects.keys()) != {"Camera", "Light", "Cube"}):
        raise RuntimeError("Uruchom w oddzielnej, pustej sesji Blendera")
    scene = bpy.context.scene
    scene.name = "Serce Świtu"
    for obj in list(scene.objects):
        bpy.data.objects.remove(obj, do_unlink=True)

    scene.render.engine = 'BLENDER_WORKBENCH'
    scene.display.shading.light = 'FLAT'
    scene.display.shading.color_type = 'OBJECT'
    scene.display.shading.show_specular_highlight = False
    scene.render.film_transparent = True
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGBA'
    scene.render.resolution_x = scene.render.resolution_y = 512
    scene.render.resolution_percentage = 100
    scene.render.fps = 60
    scene.frame_start, scene.frame_end = 0, 144
    cam = bpy.data.cameras.new("Widok z przodu")
    cam.type, cam.ortho_scale = 'ORTHO', 340
    scene.camera = bpy.data.objects.new(cam.name, cam)
    scene.collection.objects.link(scene.camera)
    scene.camera.location.z = 400

    # Cztery płytki wokół rdzenia. Wspólne wierzchołki zamykają się bez luk.
    top, right, bottom, left = (0, -64), (38, -5), (0, 64), (-38, -5)
    n, e, s, w = (0, -28), (15, 0), (0, 28), (-15, 0)
    panes = [(n, e, s, w), (top, right, e, n), (right, bottom, s, e),
             (bottom, left, w, s), (left, top, n, w)]
    labels = ["Knieja", "Morze Piasków", "Kaldera", "Mokradła", "Grań"]
    landings = [138, 82, 103, 92, 113]
    glass = [(1., .68, .18, 1.), (1., .4, .04, 1.),
             (.6, .18, .012, 1.), (1., .87, .43, 1.)]
    rig, vertices = [], []
    for i, points in enumerate(panes):
        x, y = (sum(axis) / 4 for axis in zip(*points))
        local = [(a - x, b - y) for a, b in points]
        vertices.append(local)
        pivot = bpy.data.objects.new(labels[i], None)
        scene.collection.objects.link(pivot)
        rig.append(pivot)
        for j, (a, b) in enumerate(zip(local, local[1:] + local[:1])):
            ink = bpy.data.curves.new(labels[i] + " · szlif", "CURVE")
            ink.dimensions = '2D'
            ink.fill_mode = 'BOTH'
            poly = ink.splines.new('POLY')
            poly.points.add(2)
            for p, (u, v) in zip(poly.points, [(0, 0), a, b]):
                p.co = (u, -v, 0, 1)
            poly.use_cyclic_u = True
            obj = bpy.data.objects.new(ink.name, ink)
            scene.collection.objects.link(obj)
            obj.parent, obj.color = pivot, glass[(j + i) % 4]
        theta = math.tau * i / 5 - math.pi / 2
        turn = (.05, -.74, .91, -.52, .66)[i]
        end = landings[i]
        scene.timeline_markers.new(labels[i], frame=end)
        for f, u, v, angle in [
                (0, 103*math.cos(theta), 83*math.sin(theta), turn),
                (22, 118*math.cos(theta+.22), 97*math.sin(theta+.22), turn+.46),
                (end-29, 68*math.cos(theta-.19), 71*math.sin(theta-.19), turn*.57),
                (end, x, y, 0)]:
            pivot.location = (u, -v, 0)
            pivot.rotation_euler.z = -angle
            for channel in ('location', 'rotation_euler'):
                pivot.keyframe_insert(channel, frame=f)

    # Próbki co cztery klatki i dokładne momenty zetknięcia odłamków.
    def row(values):
        return "{" + ",".join(f"{n:.4f}f" for n in values) + "}"

    lines = ["#pragma once", "// Blender 5.3 · tools/media/dawn_finale.py",
             "namespace dawn_motion {", "struct Corner {float x,y;};",
             "inline constexpr Corner Glass[5][4]={"]
    for piece in vertices:
        lines.append(" {" + ",".join(map(row, piece)) + "},")
    lines += ["};", "struct Pose {float x,y,angle;};",
              "struct Key {float time;Pose piece[5];};", "inline constexpr Key Keys[]={"]
    for f in sorted(set(range(0, 145, 4)) | set(landings)):
        scene.frame_set(f)
        values = [row((p.location.x, -p.location.y, -p.rotation_euler.z)) for p in rig]
        lines.append(" {" + f"{f/60:.6f}f," + "{" + ",".join(values) + "}},")
    lines += ["};", "}"]
    (out / "dawn_finale_motion.hpp").write_text("\n".join(lines)+"\n", encoding="utf-8")
    for f in (0, 22, 72, 96, 116, 138, 144):
        scene.frame_set(f)
        scene.render.filepath = str(out / f"szlif-{f:03d}.png")
        bpy.ops.render.render(write_still=True)
    scene.frame_set(0)
    scene.render.filepath = "//klatki/serce-"
    bpy.ops.wm.save_as_mainfile(filepath=str(master))


if "OUT" in globals():
    build(Path(OUT))
