"""Baked 2D tracks for the Bell Keeper, authored in Blender through MCP."""

from math import asin, cos, sin, tau
from pathlib import Path

import bpy

# One orthographic turn. The two sleeves sit a little behind the hanger.
# The same arcs drive the inverse mapping of the painted coat in the game.
RADIUS, RISE, RIM = 27.5, 5.0, .90
SHOULDER = asin(4.5 / RADIUS) / tau


def controller(scene, name):
    obj = bpy.data.objects.new(name, None)
    scene.collection.objects.link(obj)
    obj.empty_display_type = 'CIRCLE'
    obj.empty_display_size = 1.8
    return obj


def author():
    scene = bpy.data.scenes.new("Dzwonnik • wspólny obrót")
    bpy.context.window.scene = scene
    scene.render.fps = 60
    scene.frame_start, scene.frame_end = 1, 257
    camera = bpy.data.cameras.new("Widok płaszczyzny")
    camera.type, camera.ortho_scale = "ORTHO", 88
    scene.camera = bpy.data.objects.new(camera.name, camera)
    scene.collection.objects.link(scene.camera)
    scene.camera.location.z = 10
    controls = []
    for name, u, y in (("Prawy bark", -SHOULDER, 0), ("Zaczep dzwonu", .25, 11),
                       ("Lewy bark", .5+SHOULDER, 0)):
        curve = controller(scene, name)
        for i in range(0, 257, 4):
            angle = tau*(u - i/256)
            curve.location = (RADIUS*sin(angle), y+RISE*(1-cos(angle)), 0)
            curve.keyframe_insert(data_path="location", frame=1+i)
        for layer in curve.animation_data.action.layers:
            for strip in layer.strips:
                for bag in strip.channelbags:
                    for fc in bag.fcurves:
                        for k in fc.keyframe_points:
                            # Tangents continue across the first/last key.
                            k.interpolation = 'BEZIER'
                            k.handle_left_type = k.handle_right_type = "FREE"
                            t, value = k.co
                            a = tau*(u - (t-1)/256)
                            rate = (-RADIUS*cos(a), -RISE*sin(a), 0)[fc.array_index]*tau/256
                            k.handle_left = (t-4/3, value-4*rate/3)
                            k.handle_right = (t+4/3, value+4*rate/3)
                        fc.update()
        controls.append(curve)
    return scene, controls


def export(directory):
    dest = Path(directory)
    dest.mkdir(parents=True, exist_ok=False)
    scene, controls = author()
    rows = []
    for frame in range(1, 258):
        scene.frame_set(frame)
        r, bell, left = [o.location.copy() for o in controls]
        rows.append((r.x, 61-r.y, bell.x, 61-bell.y, left.x, 61-left.y))
    for i, a in enumerate(rows):
        b = rows[(128-i) % 256]
        assert abs(a[0]+b[4]) < .0001 and abs(a[1]-b[5]) < .0001
    assert max(abs(a-b) for a,b in zip(rows[0], rows[-1])) < .0001
    scene.frame_set(65)
    lines = [
        '#pragma once', '#include <array>', '',
        '// Baked by tools/media/marsh_keeper_turn.py in Blender.',
        'namespace marsh_keeper_turn {',
        f'inline constexpr std::array<float,4> Projection{{{{{RADIUS}f,{RISE}f,{RIM}f,{1/tau:.10f}f}}}};',
        f'inline constexpr float Shoulder={SHOULDER}f;',
        'struct Key { float rightX,rightY,bellX,bellY,leftX,leftY; };',
        'inline constexpr std::array<Key,257> Mounts{{',
    ]
    for row in rows:
        lines.append('    {' + ', '.join(f'{v:.6f}f' for v in row) + '},')
    lines.extend(['}};', '}'])
    (dest / 'marsh_keeper_turn.hpp').write_text('\n'.join(lines)+'\n', encoding='utf-8', newline='\n')
    bpy.ops.wm.save_as_mainfile(filepath=str(dest / 'Obrot.blend'), copy=True)
