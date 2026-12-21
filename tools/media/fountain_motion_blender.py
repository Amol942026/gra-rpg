"""Author the two liquid rigs as 2D layers in a clean Blender MCP session.
Set DEST to an empty animation folder and MATERIAL to Krita's tafle.png.
The game draws the specular response at display resolution using the exported
channels. The clocks share a real impact at phase zero, not a held end frame.
"""
import bpy
import math
from math import sin, cos, tau, sqrt
from pathlib import Path

dest = Path(DEST)
dest.mkdir(exist_ok=True, parents=True)
project = dest / 'Zrodla.blend'
assert not project.exists() and not bpy.data.filepath and not bpy.data.is_dirty
scene = bpy.data.scenes.new("Emberfall • Dwie misy")
bpy.context.window.scene = scene
scene.frame_start, scene.frame_end = 1, 180
scene.render.fps = 60
scene.render.resolution_x, scene.render.resolution_y = 768, 384
scene.render.film_transparent = True
camera = bpy.data.cameras.new("Widok płaski")
camera.type = next(e.identifier for e in camera.bl_rna.properties['type'].enum_items if e.identifier == 'ORTHO')
camera.ortho_scale = 220
obj = bpy.data.objects.new("Kamera", camera)
scene.collection.objects.link(obj)
obj.location = (0, 0, 100)
scene.camera = obj

def control(name, parent=None, style='CIRCLE'):
    o = bpy.data.objects.new(name, None)
    scene.collection.objects.link(o)
    o.parent = parent
    o.empty_display_type = next(e.identifier for e in o.bl_rna.properties['empty_display_type'].enum_items if e.identifier == style)
    o.empty_display_size = 1.
    return o

art = control("Krita • farba tafli", style='IMAGE')
art.data = bpy.data.images.load(str(MATERIAL))
art.data.pack()
art.empty_display_size = 202
art.color[3] = .42
art.scale.y = .445
art.location.y = 0

def pose(o, f, x, y, angle, rx, ry):
    o.location = (x, y, 0)
    o.rotation_euler.z = angle
    o.scale = (rx, ry, 1)
    for attr in ('location','scale','rotation_euler'):
        o.keyframe_insert(data_path=attr, frame=f)

groups = []
for blood, name in enumerate(('Źródło many', 'Źródło życia')):
    parent = control(name, style='PLAIN_AXES')
    parent.location.x = (-50.5,50.5)[blood]
    dish = control(name+' • obieg', parent)
    mouth = control(name+' • wylot', parent)
    drop = control(name+' • struga' if not blood else name+' • kropla', parent)
    splash = control(name+' • rozbryzg', parent)
    groups.append((dish, mouth, drop, splash))
    # Gravity speeds the falling head up. Blood pools at the lip first.
    for n in range(181):
        a = tau*n/180
        u = n % (60 if blood else 30) / (60 if blood else 30)
        t = min(1., max(0., (u-(.66 if blood else .52))/(.34 if blood else .48)))
        q = min(1.,u/.64) if blood else min(1., u/.18)
        reach = (3.3 if blood else 1.6)*q + (18.2 if blood else 19.9)*t*t
        drip = q*(1-.18*t)
        dx = (1.45 if blood else 2.45)*sin(a*2+.4) + .64*cos(3*a)
        dy = (1.05 if blood else 1.5)*cos(3*a-.7)
        roll = (.115 if blood else .20)*sin(a) + .037*sin(4*a)
        width = (1.63+.64*sin(tau*u-.7)-.9*t if blood else 2.05+.31*cos(tau*u-.6)+.19*sin(4*a))
        pose(dish,n+1,dx,dy,roll,42,18)
        pose(mouth,n+1,0,25.5,0,width,1)
        pose(drop,n+1,(.47 if blood else 1.24)*sin(3*a)*(1-t),
             25.5-reach,0,(2.3 if blood else 1.9)*drip,(2.7+1.24*t)*drip)
        life=min(1.,u*(2.5 if blood else 1.24))
        pose(splash,n+1,0,4,0,(20 if blood else 31)*sqrt(life),1-life)
drain=control('Odpływ • poziom i skręt',style='PLAIN_AXES')
for n in range(61):
    t=n/60
    def ramp(a,b):
        x=max(0.,min(1.,(t-a)/(b-a)))
        return x*x*(3-2*x)
    pose(drain,n+1,0,-6.8*ramp(0,.76),1.78*ramp(.02,.99),1-ramp(.34,1),1-ramp(.78,1))
for group in [*groups,[drain]]:
    for control_obj in group:
        for layer in control_obj.animation_data.action.layers:
            for strip in layer.strips:
                for bag in strip.channelbags:
                    for curve in bag.fcurves:
                        for k in curve.keyframe_points:
                            k.interpolation=next(i.identifier for i in k.bl_rna.properties['interpolation'].enum_items if i.identifier=='LINEAR')
for f,name in [(1,'Uderzenie obu cieczy'),(31,'Fala many'),(61,'Koniec odpływu'),(121,'Trzecia kropla krwi')]:
    scene.timeline_markers.new(name,frame=f)
rows=[[],[]]
dr=[]
for f in range(1,182):
    scene.frame_set(f)
    for i,(dish,mouth,drop,splash) in enumerate(groups):
        rows[i].append([dish.location.x,-dish.location.y,dish.rotation_euler.z,mouth.scale.x,
                        drop.location.x,25.5-drop.location.y,drop.scale.x,drop.scale.y,
                        splash.scale.x,splash.scale.y])
    if f<=61: dr.append([-drain.location.y,drain.rotation_euler.z,drain.scale.x,drain.scale.y])
def record(vals):
    return ' {'+','.join(f'{v:.5f}f' for v in vals)+'},'
s=['#pragma once','// Blender 5.3 • tools/media/fountain_motion_blender.py','namespace spring_motion {',
   'struct Flow { float x,y,turn,mouth,dropX,dropY,rx,ry,wave,impact; };',
   'struct Drain { float fall,turn,radius,coverage; };',
   'inline constexpr Flow flow[2][180]={']
for values in rows:
    assert max(abs(x-y) for x,y in zip(values[0],values[-1]))<.0001
    s+=['{']+[record(key) for key in values[:-1]]+['},']
s+=['};','inline constexpr Drain drain[61]={']+[record(key) for key in dr]+['};','}']
assert dr[-1][-1]==0 and dr[0][-1]==1
(dest/'spring_motion.hpp').write_text('\n'.join(s)+'\n',encoding='utf-8')
scene.frame_set(1)
bpy.ops.wm.save_as_mainfile(filepath=str(project))
print('Motion exported', [len(v)-1 for v in rows], len(dr), project)
