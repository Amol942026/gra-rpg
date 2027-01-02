"""Krzywe 2D tarasu, powierzchni źródeł i nurkowania Sowy. Blender 5.3."""
from pathlib import Path
import bpy


def bake(directory, header):
    folder, dst = Path(directory), Path(header)
    blend = folder / 'Obserwatorium.blend'
    if blend.exists() or dst.exists():
        raise FileExistsError("Zachowaj wcześniejsze próbki i wybierz nową ścieżkę")
    scene = bpy.data.scenes.new("Dolina Świtu · ruch w płaszczyźnie obrazu")
    bpy.context.window.scene = scene
    cam = bpy.data.cameras.new("Widok z wieży")
    cam.type, cam.ortho_scale = 'ORTHO', 1050
    scene.camera = bpy.data.objects.new(cam.name, cam)
    scene.collection.objects.link(scene.camera)
    scene.camera.location.z = 100
    scene.render.fps = 60
    scene.render.resolution_x, scene.render.resolution_y = 1050, 900
    scene.render.film_transparent = True
    scene.frame_start, scene.frame_end = 1, 481

    # Zbiór znormalizowanych kanałów póz. Scena ma 8 s, pętle rozgrywki
    # i krótkie gesty są próbkowane niezależnie w ich własnym czasie.
    channels = {
        "fog":      [(0,0), (101,.51), (188,.15), (306,-.84), (393,-.40), (480,0)],
        "flame":    [(0,.75),(18,.96),(38,.66),(86,.82),(115,.53),(131,.84),
                     (180,.93),(205,.57),(258,.86),(293,.77),(338,.97),(365,.68),
                     (397,.91),(423,.52),(462,.73),(480,.75)],
        "tide":     [(0,.38),(56,.94),(111,.36),(154,.61),(243,.08),
                     (317,.85),(377,.53),(415,.67),(480,.38)],
        "plunge":   [(0,0),(192,0),(280,.075),(350,.30),(405,.60),(463,.97),(480,1)],
        "brace":    [(0,0),(218,0),(312,.46),(379,1),(441,.63),(480,0)],
        "rebound":  [(0,1),(25,1),(68,.87),(127,.46),(194,.10),(266,0),(480,0)],
        "thrust":   [(0,0),(31,-.36),(66,-.56),(141,.96),(195,.61),(304,0),(480,0)],
    }
    tracks = []
    for name, keys in channels.items():
        ctrl = bpy.data.objects.new(name, None)
        scene.collection.objects.link(ctrl)
        ctrl.empty_display_type = 'CIRCLE'
        for frame, value in keys:
            ctrl.location.y = value
            ctrl.keyframe_insert(data_path="location", index=1, frame=frame+1)
        for layer in ctrl.animation_data.action.layers:
            for strip in layer.strips:
                for bag in strip.channelbags:
                    for curve in bag.fcurves:
                        for point in curve.keyframe_points:
                            point.interpolation = 'BEZIER'
                            point.handle_left_type = point.handle_right_type = 'AUTO_CLAMPED'
                        curve.update()
        tracks.append(ctrl)
    rows = []
    for f in range(0,481,4):
        scene.frame_set(f+1)
        rows.append([round(obj.location.y * 10000) for obj in tracks])
    assert rows[0][:3] == rows[-1][:3]
    assert all(a[3] <= b[3] and a[5] >= b[5] for a,b in zip(rows,rows[1:]))
    scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(blend), copy=True)
    lines = ["#pragma once", "// tools/media/observatory_curves.py · Blender 5.3",
             "namespace observatory_motion {", "enum Track { "+", ".join(channels)+" };",
             "inline constexpr short keys[][7]={"]
    for i in range(0,len(rows),3):
        lines.append(' '+''.join('{'+','.join(map(str,row))+'},' for row in rows[i:i+3]))
    lines += ["};",
              "inline float at(Track channel,float t){",
              " const float frame=std::clamp(t,0.f,1.f)*120;",
              " const int i=std::min(119,int(frame));",
              " return (keys[i][channel]+(keys[i+1][channel]-keys[i][channel])*(frame-i))*.0001f;",
              "}", "}", ""]
    dst.write_text('\n'.join(lines),encoding='utf-8')
    print(len(rows),rows[0],rows[-1])
