"""Blender 5.3, layered 2D rig. Open Varkhor.blend from the azimuth bake.
Set DEST to a new directory, then run through Blender MCP. The artist's
clockwise compass is measured from the front towards screen right. Export
both shoulder sockets in chest coordinates. Never animate an arm in world XY.
"""
import bpy
import math
from pathlib import Path
from math import sin,cos,pi,radians,degrees
out=Path(DEST)
out.mkdir(parents=True,exist_ok=True)
assert not (out/'Varkhor-ramiona.blend').exists()
s=bpy.context.scene
def get(prefix):
    return next(o for o in s.objects if o.name.startswith(prefix))
yaw=get('Azymut')
root=get('Korpus')
arms=[get('Lewe ramię'),get('Prawe ramię')]
s.frame_start,s.frame_end=1,160
s.render.fps=60
s.frame_set(1)
def guide(name,owner):
    obj=bpy.data.objects.new(name,None)
    s.collection.objects.link(obj)
    obj.empty_display_size=1
    obj.parent=owner
    return obj
def key(obj,frame,x,y,depth,angle,width,length):
    obj.location=(x,y,depth)
    obj.rotation_euler.z=radians(angle)
    obj.scale=(width,length,1.)
    for attr in ('location','scale','rotation_euler'):
        obj.keyframe_insert(data_path=attr,frame=frame)
def linear(obj):
    for layer in obj.animation_data.action.layers:
        for strip in layer.strips:
            for bag in strip.channelbags:
                for curve in bag.fcurves:
                    for k in curve.keyframe_points:
                        k.interpolation=next(i.identifier for i in k.bl_rna.properties['interpolation'].enum_items if i.identifier=='LINEAR')
# The spine pivot is (64,86) on the 128-unit sprite. Guides remain flat.
root.animation_data_clear()
root.empty_image_offset=(-.5,86/128-1)
sockets=[]
for i,art in enumerate(arms):
    socket=guide(('Bark L','Bark P')[i],root)
    sockets.append(socket)
    art.animation_data_clear()
    art.parent=socket
    art.empty_image_offset=(-(37,90)[i]/128,66.5/128-1)
    art.location=(0,0,0)
    art.rotation_euler.z=0
# Two periodic cycles in the editable preview. Runtime phase follows distance.
walk=get('Napierśnik')
swing=get('Ramię')
for fr in range(1,162):
    s.frame_set(fr)
    a=float(yaw.rotation_euler.z)
    fx,fy=sin(a),cos(a)
    k=(fr-1)*96/80
    f=1+k%96
    s.frame_set(int(f),subframe=f-int(f))
    x,y=walk.location[:2]
    roll=degrees(walk.rotation_euler.z)
    key(root,fr,x+4.6*fx,-y,.2,-roll-1.2*fx,1-.115*fx*fx,1)
    for i,flank in enumerate((-1,1)):
        f=1+(k+48*i)%96
        s.frame_set(int(f),subframe=f-int(f))
        # The shoulder caps track the outer rim of the cuirass. At the
        # silhouette exchange the arms pass outside the breastplate.
        depth=-flank*fx
        side=flank*fy
        spread=28.8+3.1*fy*fy
        offset=side*spread-1.6*fx
        up=19.5-9.2*depth-.95*fx*fx
        neutral=flank*(1-fy)*9.25-3.1*fx-2.8*side
        width=1+.058*depth-.05*fx*fx
        length=1+.062*depth
        key(sockets[i],fr,offset,up,depth*.13,-neutral,width,length)
        drive,raise_y=swing.location[:2]
        amplitude=degrees(swing.rotation_euler.z)
        key(arms[i],fr,0,0,0,fx*amplitude*.84,1,1+(fy*drive*2.35-raise_y*.72)/37)
for o in [root,*sockets,*arms]:linear(o)
rows=[]
for fr in range(1,162):
    s.frame_set(fr)
    row=[]
    for o in sockets:
        x,up,depth=o.location
        row.append((x,-up,depth/.13,-degrees(o.rotation_euler.z),o.scale.x,o.scale.y))
    rows.append(row)
assert max(abs(u-v) for a,b in zip(rows[0],rows[-1]) for u,v in zip(a,b))<.00005
assert max(abs(sum(x[0] for x in pair)) for pair in rows)<5
assert max(math.dist(a[i][:2],b[i][:2]) for a,b in zip(rows,rows[1:]) for i in range(2))<1.24
assert all(abs(a[2]+b[2])<1e-5 for a,b in rows)
lines=['#pragma once','// Blender 5.3: tools/media/varkhor_shoulders_blender.py. Local to the breastplate.',
       'namespace varkhor_shoulders {','struct Socket {float x,y,depth,angle,width,length;};',
       'inline constexpr Socket keys[][2]={']
for row in rows[:-1]:
    lines.append(' {'+','.join('{'+','.join(f'{v:.6f}f' for v in sample)+'}' for sample in row)+'},')
lines+=['};','}']
(out/'varkhor_shoulders.hpp').write_text('\n'.join(lines)+'\n',encoding='utf-8')
s.frame_set(1)
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Varkhor-ramiona.blend'),copy=True)
print('sockets',len(rows)-1,'frame 40',rows[40])
