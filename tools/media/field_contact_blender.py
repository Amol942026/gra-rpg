"""Blender MCP, 2D motion controls for in-game rigs. Set DEST to a new folder."""
import bpy
from pathlib import Path

out = Path(DEST)
out.mkdir(parents=True, exist_ok=True)
project = out / 'Impulsy.blend'
assert not project.exists()
s = bpy.data.scenes.new("Emberfall • kontakt")
bpy.context.window.scene = s
s.render.fps = 60
s.frame_start, s.frame_end = 1, 41

def track(name, keys, y):
    control = bpy.data.objects.new(name, None)
    s.collection.objects.link(control)
    control.empty_display_size = 0.1
    for frame, x in keys:
        control.location = (x, y, 0)
        control.keyframe_insert(data_path="location", frame=frame+1)
    for layer in control.animation_data.action.layers:
        for strip in layer.strips:
            for bag in strip.channelbags:
                for curve in bag.fcurves:
                    for point in curve.keyframe_points:
                        choices = point.bl_rna.properties['handle_left_type'].enum_items
                        point.handle_left_type = point.handle_right_type = next(
                            item.identifier for item in choices if item.identifier == 'AUTO_CLAMPED')
    return control

# Local time at 60 Hz. The keeper track is a response to sleeve pressure,
# so reversing the step also reverses the lift without sliding the roots.
tracks = [
    ('Thrust', track('Włócznia • przesuw w dłoniach',
        [(0,0), (7,0), (9,.09), (10,.35), (11,.8), (12,1), (14,.94), (17,.54), (21,.09), (25,0), (30,0)], 3), 30),
    ('Hem', track('Dzwonnik • nacisk na końce mchu',
        [(0,0), (6,.06), (14,.33), (22,.76), (30,1)], 2), 30),
    ('Rake', track('Sowa • wbicie pazurów i odbicie',
        [(0,0), (2,.38), (4,.96), (5,1), (7,.97), (10,.70), (14,.19), (19,0), (28,0)], 1), 28),
    ('Debris', track('Sowa • lot odłamków pod wpływem grawitacji',
        [(f, 4*f*(40-f)/1600) for f in range(41)], 0), 40),
]
code = ['#pragma once', '// Blender 5.3, tools/media/field_contact_blender.py',
        'namespace ember::contact_motion {']
for name, control, frames in tracks:
    samples = []
    for i in range(frames+1):
        s.frame_set(i+1)
        samples.append(control.location.x)
    assert min(samples) >= -.00001 and abs(max(samples)-1) < .00001
    assert samples[0] == 0 and (name == 'Hem' or samples[-1] == 0)
    print(name, len(samples), 'peak', samples.index(max(samples)))
    code.append('inline constexpr float '+name+'[] = {')
    for i in range(0, len(samples), 8):
        code.append(' '+''.join(f'{sample:.7f}f,' for sample in samples[i:i+8]))
    code.append('};')
code.extend(['template<int N> inline float sample(const float (&keys)[N],float t){',
             ' if(t<=0)return keys[0];',
             ' if(t>=1)return keys[N-1];',
             ' const float x=t*(N-1);const int i=int(x);',
             ' return keys[i]+(keys[i+1]-keys[i])*(x-i);',
             '}', '}'])
(out/'field_contact_motion.hpp').write_text('\n'.join(code)+'\n',encoding='utf-8')
s.frame_set(1)
bpy.ops.wm.save_as_mainfile(filepath=str(project),copy=True)
