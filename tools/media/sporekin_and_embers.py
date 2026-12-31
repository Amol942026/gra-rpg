"""Rebuild the flat sporekin cutouts and the effect timing tracks in Blender 5.3."""
from math import cos, sin, tau, radians
from pathlib import Path

import bpy


def ease(t):
    a = min(1., max(0., t))
    return a*a*(3-2*a)


def effects(scene, destination):
    # Drawn in screen space. X, Y and Z are channels, not a 3D trajectory.
    tracks = {
        'Wyrwa': [(0, .23, .42, .62), (3, .73, 1.14, 1), (8, 1.02, .87, 1),
                  (14, .87, 1.06, .94), (22, .58, .86, .79),
                  (31, .31, .59, .32), (39, .09, .25, 0)],
        'Rozbicie': [(0, 0, 0, 0), (3, .17, 1, .34), (9, .51, .76, .86),
                    (16, .79, .29, 1), (27, .96, .05, .72), (39, 1, 0, 0)]
    }
    data = []
    for name, keys in tracks.items():
        control = bpy.data.objects.new(name, None)
        scene.collection.objects.link(control)
        for i, *values in keys:
            control.location = values
            control.keyframe_insert(data_path='location', frame=i+1)
        data.append(control)
    lines = ['#pragma once', '// Blender 5.3, tools/media/sporekin_and_embers.py, 60 Hz',
             'namespace ember_curves {', 'struct Sample {float height,width,heat,radius,burst,sparks;};',
             'inline constexpr Sample Keys[]={']
    for i in range(40):
        scene.frame_set(i+1)
        lines.append(' {'+','.join(f'{v:.5f}f' for obj in data for v in obj.location)+'},')
    lines += ['};', '}']
    (destination/'ember_curves.hpp').write_text('\n'.join(lines)+'\n', encoding='utf-8')


def build(sources, dest):
    sources, dest = Path(sources), Path(dest)
    dest.mkdir(exist_ok=False)
    scene = bpy.context.scene
    scene.name = 'Zarodnik kniei'
    scene.sequence_editor_clear()
    scene.animation_data_clear()
    for obj in list(scene.objects):
        bpy.data.objects.remove(obj, do_unlink=True)
    camera = bpy.data.cameras.new('Kamera 2D')
    camera.type = 'ORTHO'
    camera.ortho_scale = 144
    scene.camera = bpy.data.objects.new('Kamera 2D', camera)
    scene.collection.objects.link(scene.camera)
    scene.camera.location.z = 100
    scene.render.fps = 60
    scene.render.resolution_x = scene.render.resolution_y = 144
    scene.render.resolution_percentage = 100
    scene.render.film_transparent = True
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGBA'
    scene.render.use_sequencer = True
    scene.view_settings.view_transform = 'Standard'
    effects(scene, dest)
    seq = scene.sequence_editor_create()
    for view in range(3):
        back, profile = view == 1, view == 2
        start = 1+view*64
        layers = {}
        def part(name, idx, channel, width, flip=False):
            st = seq.strips.new_image(name, str(sources/f'part{idx}.png'), channel=channel, frame_start=start)
            st.frame_final_duration = 64
            st.blend_type = 'ALPHA_OVER'
            st.use_flip_x = flip
            st.transform.filter = 'CUBIC_MITCHELL'
            st.transform.scale_x = st.transform.scale_y = width/st.elements[0].orig_width
            layers[name] = st

        part('Korzeń dalszy', 4, 1, 22, back)
        part('Korzeń bliższy', 4, 2, 24, back)
        part('Szpony dalsze', 3, 3, 32, False)
        part('Kapelusz', view, 5, (65, 65, 61)[view])
        part('Szpony bliższe', 3, 4 if back else 6, 34, not profile)
        part('Zarodniki', 5, 7, 19)
        for i in range(64):
            frame = start+i
            # Eight idle, twelve steps, twelve cast, six hurt, one legacy
            # resting clip and two handed falls. No repeated stride endpoint.
            idle = sin(tau*i/8) if i<8 else 0
            phase = tau*(i-8)/12
            step = 8<=i<20
            gait = sin(phase) if step else 0
            cast = (i-20)/11 if 20<=i<32 else 0
            ready = ease(cast/.51)*(1-ease((cast-.51)/.20))
            swipe = ease((cast-.48)/.20)*(1-ease((cast-.75)/.25))
            wound = sin((i-32)/5*3.14159265) if 32<=i<38 else 0
            u = min(1,(i-38)/7) if i>=38 else 0
            if i>=48:
                u = (i%8)/7
            side = -1 if i>=56 else 1
            fall = ease(u)
            lean = side*fall
            tip = -1 if not back else 1
            angle = 3*gait+tip*(21*ready-24*swipe-11*wound)+lean*78
            x = 1.45*gait+tip*(7*swipe-4*ready-4*wound)+lean*12
            y = -55+idle*1.35+(2*cos(phase*2) if step else 0)+3*ready+2*swipe+2*wound+fall*19
            def rotated(dx, dy, deg):
                a = radians(deg)
                return (dx*cos(a)-dy*sin(a), dy*cos(a)+dx*sin(a))
            def setpart(name, cx, cy, rot):
                st = layers[name]
                tr = st.transform
                # The sequencer flips the entire output, including the pivot.
                mirror = -1 if st.use_flip_x else 1
                tr.offset_x = cx*mirror
                tr.offset_y = -49-cy
                tr.rotation = -radians(rot)*mirror
                for prop in ('offset_x','offset_y','rotation'):
                    tr.keyframe_insert(data_path=prop, frame=frame)
            setpart('Kapelusz', x, y, angle)
            for h in (-1,1):
                near = h==1
                rot = (9*h-10*gait*h if not profile else -17*gait*h)+h*4*ready+lean*58
                toe = max(0.,cos(phase)*h) if step else 0.
                lx = h*(6 if profile else 13)+h*gait*(9 if profile else 5)+tip*6*swipe
                ly = -15.8+(h-1)*1.25-6*toe+(max(0.,cos(phase))*2.8 if step else 0.)
                setpart('Korzeń bliższy' if near else 'Korzeń dalszy',
                        lx*(1-fall)-lean*19, ly*(1-fall)+(-17+4*h)*fall, rot)
                bx, by = rotated(h*(10 if profile else 22), 6+h*2, angle)
                armAngle = h*(4*idle-5-26*ready)+h*15*gait
                if profile and near:
                    armAngle -= 29
                armAngle -= tip*76*swipe
                # The root hands rotate at their painted shoulder knots.
                dx,dy = rotated(9 if near and not profile else -9, 15, armAngle)
                ax,ay = x+bx+dx,y+by+dy
                ax = ax*(1-fall)+(-9*side+25*h)*fall
                ay = ay*(1-fall)+(-22+3*h)*fall
                setpart('Szpony bliższe' if near else 'Szpony dalsze',ax,ay,
                        armAngle*(1-fall)+(55*h+lean*9)*fall)
            bx,by = rotated(14 if not back else -13,14,angle)
            setpart('Zarodniki',x+bx,y+by,angle+3*idle)
        for off, label in ((0,'Spoczynek'),(8,'Chód'),(20,'Atak'),(32,'Trafienie'),(48,'Upadek +'),(56,'Upadek -')):
            scene.timeline_markers.new(label,frame=start+off)
    scene.frame_start = 1
    scene.frame_end = 192
    scene.render.filepath = str(dest/'klatka-')
    scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(dest/'Zarodnik.blend'), relative_remap=False)
    bpy.ops.render.render(animation=True)
    print('GOTOWE', len(list(dest.glob('*.png'))))
