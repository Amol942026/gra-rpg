"""MCP Blendera. Jazda nad doliną i ruch medalionu końcowego, 7 fraz po 6 s."""
import math
from pathlib import Path

import bpy


def build(out):
    scene = bpy.context.scene
    dest = out / "Droga-do-domu.blend"
    if (bpy.data.filepath or bpy.data.is_dirty or set(scene.objects.keys()) != {"Camera", "Light", "Cube"}
            or dest.exists() or (out / "credits_motion.hpp").exists()):
        raise RuntimeError("Wymagana pusta sesja i nowy katalog docelowy")
    out.mkdir(parents=True, exist_ok=True)
    for obj in list(scene.objects):
        bpy.data.objects.remove(obj, do_unlink=True)
    scene.name = "Droga do domu"
    scene.render.engine = 'BLENDER_WORKBENCH'
    scene.display.shading.light = 'FLAT'
    scene.display.shading.color_type = 'OBJECT'
    scene.display.shading.show_specular_highlight = False
    scene.render.film_transparent = True
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGBA'
    scene.render.resolution_x, scene.render.resolution_y = 1440, 900
    scene.render.resolution_percentage = 100
    scene.render.fps = 30
    scene.frame_start, scene.frame_end = 0, 1260
    cam = bpy.data.cameras.new("Powrót do wsi")
    scene.camera = camera = bpy.data.objects.new(cam.name, cam)
    scene.collection.objects.link(camera)
    cam.type, cam.clip_end = 'ORTHO', 2400
    for second, left, top, height in [(0,113,4,854),(15,93,26,817),(31,72,86,749),(42,68,132,695)]:
        camera.location = (left+height*.8,-top-height*.5,1300)
        cam.ortho_scale = height*1.6
        camera.keyframe_insert("location",frame=second*30)
        cam.keyframe_insert("ortho_scale",frame=second*30)
    for i, label in enumerate(["Emberfall","Autor","Obraz","Muzyka","Silnik","Kroje pisma","Podziękowanie"]):
        scene.timeline_markers.new(label,frame=180*i)

    def layer(label,parent,points,color):
        c = bpy.data.curves.new(label,'CURVE')
        c.dimensions, c.fill_mode = '2D', 'BOTH'
        poly = c.splines.new('POLY')
        poly.points.add(len(points)-1)
        for p,(x,y) in zip(poly.points,points):
            p.co = (x,y,0,1)
        poly.use_cyclic_u = True
        obj = bpy.data.objects.new(label,c)
        scene.collection.objects.link(obj)
        obj.parent, obj.color = parent, color
        return obj

    rig = bpy.data.objects.new("Medalion",None)
    scene.collection.objects.link(rig)
    rig.parent = camera
    gem = layer("Serce",rig,[(0,51),(28,0),(0,-51),(-28,0)],(1,.34,.03,1))
    ring = bpy.data.objects.new("Pięć promieni",None)
    scene.collection.objects.link(ring)
    ring.parent = rig
    for i in range(5):
        spoke = layer("Promień",ring,[(0,88),(5,74),(0,64),(-5,74)],(1,.77,.24,1))
        spoke.rotation_euler.z = math.tau*i/5
    for i in range(7):
        for f,y,turn in [(0,0,0),(51,6,9),(103,1,25),(148,-3,44),(180,0,72)]:
            frame = i*180+f
            gem.location.y = y
            gem.keyframe_insert("location",frame=frame)
            ring.rotation_euler.z = math.radians(turn+i*72)
            ring.keyframe_insert("rotation_euler",frame=frame)

    data = ["#pragma once","// Blender 5.3 · tools/media/dawn_credits.py",
            "namespace credits_motion {","struct Pose {float x,y,height,lift,angle;};",
            "inline constexpr Pose Keys[]={"]
    for f in range(0,1261,15):
        scene.frame_set(f)
        h = cam.ortho_scale/1.6
        rig.scale = (h/900,)*3
        rig.location = (330*h/900,177*h/900,-10)
        rig.keyframe_insert("scale",frame=f)
        rig.keyframe_insert("location",frame=f)
        values = (camera.location.x,-camera.location.y,h,gem.location.y,ring.rotation_euler.z)
        data.append(" {"+",".join(f"{n:.5f}f" for n in values)+"},")
    (out/"credits_motion.hpp").write_text("\n".join(data+["};","}",""]),encoding="utf-8")
    for f in (0,60,705,1190):
        scene.frame_set(f)
        scene.render.filepath = str(out/f"proba-{f:04d}.png")
        bpy.ops.render.render(write_still=True)
    scene.frame_set(0)
    scene.render.filepath = "//klatki/napisy-"
    bpy.ops.wm.save_as_mainfile(filepath=str(dest))


if "OUT" in globals():
    build(Path(OUT))
