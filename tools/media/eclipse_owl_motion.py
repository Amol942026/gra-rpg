"""Editable orthographic cutout for the copper owl. Bake its rigid joints for raylib."""
import json
import math
from pathlib import Path

import bpy

from forest_squirrel_tree_motion import plate
from forest_squirrel_blender import camera_for


def build(sprites, output):
    sprites, output = Path(sprites), Path(output)
    scene = bpy.data.scenes.new("Miedziana Sowa — lot i lądowanie")
    camera_for(scene,384,288)
    scene.render.fps = 30
    scene.frame_start, scene.frame_end = 1, 65
    scene.render.resolution_x, scene.render.resolution_y = 384, 288
    scene.camera.data.ortho_scale = 300
    scene.camera.location.x, scene.camera.location.y = 0, 60
    rig = bpy.data.objects.new("Bicie skrzydeł", None)
    scene.collection.objects.link(rig)
    # Rotation about each shoulder, apparent wing span, body lift and tuck.
    poses = ((1,-10,1,0,0),(5,-24,.96,2,0),(10,-31,.87,6,0),
             (14,-13,.98,9,0),(19,15,1.04,7,0),(24,28,.99,3,0),
             (29,11,1.02,-1,0),(33,-10,1,0,0),(39,10,.88,-2,.12),
             (46,34,.68,-3,.34),(55,68,.44,-5,.67),(65,86,.19,-6,1))
    for frame, angle, reach, lift, fold in poses:
        for key, value in zip(("angle","reach","lift","fold"), (angle,reach,lift,fold)):
            rig[key] = float(value)
            rig.keyframe_insert(data_path=f'["{key}"]', frame=frame)
    # All panels have flat UVs; the roots are held inside the same torso.
    images = [bpy.data.images.load(str(sprites/f"owl-{i}.png")) for i in range(4)]
    for image in images:
        image.pack()
    body = plate(scene,images[0],"Maska i tułów",(-58,113,116,116),(0,0,.03))
    wings = []
    for side in (-1,1):
        wing = plate(scene,images[1],"Lewe lotki" if side<0 else "Prawe lotki",
                     (-108,52,124,124),(side*13,74,.02))
        wing.scale.x=-side
        wings.append(wing)
    for frame, angle, reach, lift, fold in poses:
        body.location.y=lift
        body.keyframe_insert("location",frame=frame)
        for side,wing in zip((-1,1),wings):
            wing.rotation_euler.z=math.radians(side*angle)
            wing.scale.x=-side*reach
            wing.location.y=74+lift
            wing.keyframe_insert("location",frame=frame)
            wing.keyframe_insert("rotation_euler",frame=frame)
            wing.keyframe_insert("scale",frame=frame)
    scene.timeline_markers.new("Pętla lotu", frame=1)
    scene.timeline_markers.new("Składanie piór", frame=33)
    prev=bpy.context.window.scene
    try:
        bpy.context.window.scene=scene
        rows=[]
        for frame in range(1,66):
            scene.frame_set(frame)
            rows.append([float(rig[k]) for k in ("angle","reach","lift","fold")])
        scene.frame_set(9)
        bpy.data.libraries.write(str(output/"Miedziana-Sowa.blend"),{scene},fake_user=True,compress=True)
    finally:
        bpy.context.window.scene=prev
    (output/"poses.json").write_text(json.dumps(rows,indent=1),encoding="utf-8")
    fmt=lambda f:f"{f:.6f}f"
    header="#pragma once\n#include <array>\nnamespace ridge_owl_motion {\nstruct Pose{float angle,span,lift,fold;};\ninline constexpr std::array<Pose,65> Keys={{\n"
    header+="".join(" {"+",".join(map(fmt,row))+"},\n" for row in rows)+"}};\n}\n"
    (output/"ridge_owl_motion.hpp").write_text(header,encoding="utf-8")
