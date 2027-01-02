"""Cykliczny krok odnóża leśnego pająka. Płaska trajektoria w Blenderze 5.3."""
from pathlib import Path
import bpy


def bake(directory):
    folder = Path(directory)
    project, header = folder/'pajak.blend', folder/'spider_step.hpp'
    if project.exists() or header.exists():
        raise FileExistsError("Wybierz wolny katalog")
    scene = bpy.data.scenes.new("Pająk | podparcie i przeniesienie stopy")
    bpy.context.window.scene = scene
    cam = bpy.data.cameras.new("Widok z boku")
    cam.type, cam.ortho_scale = "ORTHO", 36
    scene.camera = bpy.data.objects.new(cam.name, cam)
    scene.collection.objects.link(scene.camera)
    scene.camera.location = (0, 3, 35)
    scene.render.fps = 60
    scene.frame_start, scene.frame_end = 1, 101
    ctrl = bpy.data.objects.new("Stopa", None)
    scene.collection.objects.link(ctrl)
    # Przez 60% cyklu podparta stopa dokładnie kompensuje ruch tułowia.
    # Po odepchnięciu stopa wędruje po łuku i hamuje przed kontaktem.
    for f, forward, z in [(0,10.2,0),(60,-10.2,0),(64,-10.93,.62),
                          (73,-6.4,4.35),(81,1.3,6.3),(90,8.7,3.8),
                          (96,10.93,.65),(100,10.2,0)]:
        ctrl.location = (forward,z,0)
        ctrl.keyframe_insert(data_path="location",frame=f+1)
    for layer in ctrl.animation_data.action.layers:
        for strip in layer.strips:
            for bag in strip.channelbags:
                for curve in bag.fcurves:
                    for key in curve.keyframe_points:
                        key.handle_left_type = key.handle_right_type = "AUTO_CLAMPED"
                    curve.keyframe_points[0].interpolation = "LINEAR"
                    if curve.array_index == 0:
                        for k in (1,-1):
                            v = curve.keyframe_points[k]
                            v.handle_left_type = v.handle_right_type = "FREE"
                            v.handle_left = (v.co.x-1,v.co.y+.34)
                            v.handle_right = (v.co.x+1,v.co.y-.34)
                    curve.update()
    poses = []
    for frame in range(1,102):
        scene.frame_set(frame)
        poses.append(tuple(round(x,4) for x in ctrl.location[:2]))
    assert poses[0] == poses[-1] and min(p[1] for p in poses) >= 0
    assert all(abs(poses[i][0]+i*.34-10.2)<.0002 and not poses[i][1] for i in range(61)), poses[::10]
    scene.frame_set(1)
    bpy.data.libraries.write(str(project),{scene},fake_user=True,compress=True)
    lines = ["#pragma once","// tools/media/spider_step.py · Blender 5.3",
             "namespace ember::spider_step {","constexpr float Cycle=34.f;",
             "struct Key {float travel,lift;};","inline constexpr Key keys[]={"]
    lines.extend(" "+''.join("{%.4ff,%.4ff},"%pair for pair in poses[i:i+5]) for i in range(0,len(poses),5))
    lines += ["};","inline Key sample(float phase){",
              " const float frame=(phase-std::floor(phase))*100.f;",
              " const int i=std::min(99,int(frame));",
              " auto a=keys[i],b=keys[i+1];",
              " return {a.travel+(b.travel-a.travel)*(frame-i),a.lift+(b.lift-a.lift)*(frame-i)};",
              "}","}",""]
    header.write_text(chr(10).join(lines),encoding="utf-8")
    print(len(poses), poses[0], poses[60], poses[81])
