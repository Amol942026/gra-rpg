"""Emberfall • painted 2D Varkhor. Execute in Blender with ROOT and DEST paths.
A loop of keyed guide objects controls the gait. A second action advances the
turntable. The six old hand-painted plates remain the anatomical reference.
The visor and heart move on separate arcs inside the outline of the armour.
Bake only this changing surface. Hands, feet and mantle stay separate in game.
"""
from pathlib import Path
import math
import bpy
import numpy as np
from math import sin, cos, pi
out=Path(DEST)
out.mkdir(parents=True,exist_ok=True)
root=Path(ROOT)
src=bpy.data.images.load(str(root/'assets/volcano/varkhor.png'),check_existing=True)
assert tuple(src.size)==(2048,1536)
raw=np.empty(2048*1536*4,dtype=np.float32)
src.pixels.foreach_get(raw)
raw=raw.reshape(1536,2048,4)[::-1]
def part(p,d=2):
    return raw[256*p:256*(p+1),256*d:256*(d+1)]
def png(name,pixels):
    h,w,_=pixels.shape
    image=bpy.data.images.new('Varkhor • '+name,width=w,height=h,alpha=True,float_buffer=False)
    image.pixels.foreach_set(np.ascontiguousarray(pixels[::-1],dtype=np.float32).reshape(-1))
    image.update()
    image.file_format=next(x.identifier for x in image.bl_rna.properties['file_format'].enum_items if x.identifier=='PNG')
    image.filepath_raw=str(out/(name+'.png'))
    image.save()
    return image

def guide(sc,name):
    obj=bpy.data.objects.new(name,None)
    sc.collection.objects.link(obj)
    obj.empty_display_size=.2
    return obj

def key(o,frame,at,roll=0):
    o.location=at
    o.rotation_euler.z=math.radians(roll)
    o.keyframe_insert(data_path='location',frame=frame)
    o.keyframe_insert(data_path='rotation_euler',index=2,frame=frame)

def plate(sc,name,part_index):
    obj=guide(sc,name)
    image=png(name,part(part_index))
    image.pack()
    obj.empty_display_type=next(x.identifier for x in obj.bl_rna.properties['empty_display_type'].enum_items if x.identifier=='IMAGE')
    obj.data=image
    obj.empty_display_size=128
    return obj

def rig():
    sc=bpy.data.scenes.new('Varkhor • Ruch płyt')
    if bpy.context.window:bpy.context.window.scene=sc
    cam=bpy.data.cameras.new('Ortho • 2D')
    cam.type=next(i.identifier for i in cam.bl_rna.properties['type'].enum_items if i.identifier=='ORTHO')
    cam.ortho_scale=164
    lens=bpy.data.objects.new('Podgląd 2D',cam)
    sc.collection.objects.link(lens)
    lens.location=(0,0,180)
    sc.camera=lens
    sc.render.fps=60
    sc.frame_start=1
    sc.frame_end=96
    sc.render.resolution_x=sc.render.resolution_y=480
    sc.render.resolution_percentage=100
    sc.render.film_transparent=True
    count=160
    ctrl=guide(sc,'Azymut • 160 kierunków')
    key(ctrl,1,(0,0,0),0)
    key(ctrl,count+1,(0,0,0),360)
    for layer in ctrl.animation_data.action.layers:
        for strip in layer.strips:
            for bag in strip.channelbags:
                for curve in bag.fcurves:
                    for k in curve.keyframe_points:
                        k.interpolation=next(i.identifier for i in k.bl_rna.properties['interpolation'].enum_items if i.identifier=='LINEAR')
    feet=guide(sc,'Stopa • podparcie i wybicie')
    body=guide(sc,'Napierśnik • przeniesienie ciężaru')
    arm=guide(sc,'Ramię • przeciwfaza')
    # Steps span 58 projected ground pixels at natural body scale 1.85.
    # Tangents repeat outside the visible range to close the loop.
    for cycle in [-1,0,1]:
        for fr,travel,lift,pitch in [(0,8.65,0,-2),(14,4.27,0,0),(28,-.12,0,0),(42,-4.5,0,1),(54,-8.25,.04,4),(60,-9.2,1.9,9),(68,-6.3,5.25,8),(76,.15,6.65,1),(85,6.22,4.82,-8),(91,8.62,1.52,-6)]:
            key(feet,1+fr+cycle*96,(travel,lift,0),pitch)
        for fr,x,drop,roll in [(0,-.55,0,-.8),(9,-1.62,1.52,-2.05),(21,-2.24,.05,-2.65),(33,-1.4,-1.37,-1.65),(42,-.34,-.88,-.43),(48,.55,0,.8),(57,1.62,1.52,2.05),(69,2.24,.05,2.65),(81,1.4,-1.37,1.65),(90,.34,-.88,.43)]:
            key(body,1+fr+cycle*96,(x,drop,0),roll)
        for fr,travel,lift,bend in [(0,-.93,1.7,-10),(10,-1,2,-12),(22,-.58,1,-7),(34,.23,.45,2),(48,.94,2.14,10),(56,1,2.5,11),(70,.50,.92,6),(83,-.35,.2,-4)]:
            key(arm,1+fr+cycle*96,(travel,lift,0),bend)
    def pose(o):
        return [float(o.location.x),float(o.location.y),float(math.degrees(o.rotation_euler.z))]
    walk=[]
    headings=[]
    for f in range(1,count+2):
        sc.frame_set(f)
        if f<=96:walk.append(pose(feet)+pose(body)+pose(arm))
        headings.append(ctrl.rotation_euler.z)
    assert max(abs(headings[i]-i*2*pi/count) for i in range(count+1))<.0001,headings[:5]
    cards=[plate(sc,name,i) for i,name in enumerate(('Płaszcz','Lewa stopa','Prawa stopa','Korpus','Lewe ramię','Prawe ramię'))]
    for i,k in enumerate(walk):
        for p,card in enumerate(cards):
            phase=walk[(i+(48 if p in (2,5) else 0))%96]
            x,y,a=k[3],-k[4],-k[5]
            if p==0:x*=.75;a*=.72
            elif p in (1,2):x=0;y=phase[1]-.52*phase[0];a=0
            elif p in (4,5):y+=phase[7]-.52*phase[6]*6;a+=phase[8]*.22
            key(card,i+1,(x,y,p*.05),a)
    sc.frame_set(1)
    return sc,walk,headings[:-1]
def smooth(a,b,z):
    t=np.clip((z-a)/(b-a),0,1)
    return t*t*(3-2*t)
def bake(headings):
    # The outer shoulder spikes, rim of the crown and lower skirt never
    # exchange silhouettes. Only the inset bands pass under these edges.
    src_face,src_back=part(3),part(3,6)
    cloth=part(0)
    yy,xx=np.mgrid[32:208,64:192].astype(np.float32)
    y=yy.astype(np.int32)
    card=src_face[32:208,64:192].copy()
    anchor=card[:,:,:3].copy()
    output=np.zeros((1760,2048,4),dtype=np.float32)
    center=127.4
    # Four short, overlapping arcs of the authored shell. Each panel is
    # sampled on its own tangent. Using one front and one back over 180°
    # stretched a single column of stone across the whole side view.
    visor=np.clip((yy-105)/9,0,1)
    def row_sample(img,u,v):
        ix=np.clip(np.floor(u).astype(np.int32),0,254)
        iy=np.clip(np.floor(v).astype(np.int32),0,254)
        fx=(u-ix)[...,None].astype('f')
        fy=(v-iy)[...,None].astype('f')
        return (img[iy,ix]*(1-fx)+img[iy,ix+1]*fx)*(1-fy)+(img[iy+1,ix]*(1-fx)+img[iy+1,ix+1]*fx)*fy
    def facet(local,i):
        c=np.sin(np.clip(local,-1.06,1.06))
        if i==0:
            return row_sample(src_face,center+radius*c,yy)
        stone=row_sample(part(3,(5,6,7)[i-1]),center+radius*c,yy)
        # Match the grain of all four plates at the same density. The
        # overlapping saddle of the cape covers the join at the back.
        back=row_sample(cloth,128+radius*c,128+(yy-111)*.96)
        if i==2:
            back[:,:,:3]*=.87
        else:
            side=1 if i==1 else -1
            granite=row_sample(cloth,128-side*radius*c,123+(yy-111)*.82)
            # Narrow embossed strip following the line of the side ribs.
            u=np.clip(radius*c,-15,15)
            arm=part(4 if i==1 else 5)
            v=yy-111
            u0=np.interp(v,[0,14,32,55,76,90],
                [79,76,72,69,69,73] if i==1 else [176,179,183,187,185,182])
            strip=row_sample(arm,u0+u,123+.94*v)
            cover=(smooth(16,10,np.abs(radius*c))*strip[:,:,3]*smooth(104,120,yy))[...,None]
            back=granite*(1-cover)+strip*cover
            back[:,:,:3]*=.94
        return stone*(1-visor[...,None])+back*visor[...,None]
    radius=np.interp(yy,[32,46,68,84,93,106,108,112,118,136,157,179,187,198],
        [15,19,21,24,24,17,14,30,42,49,46,41,33,26]).astype(np.float32)
    dx=(xx-center)/radius
    phi=np.arcsin(np.clip(dx,-.995,.995))
    band=smooth(1.025,.89,np.abs(dx))*smooth(38,51,yy)*smooth(194,178,yy)
    # The cast crease and the neck remain fixed. Neither sampling nor the
    # transition between adjacent panels changes the hit or hover alpha.
    band*=1-.76*smooth(102,110,yy)*smooth(116,110,yy)
    gain=(.95+.05*np.cos(phi)-.08*np.sin(phi))[...,None]
    for frame,angle in enumerate(headings):
        adv=phi-angle
        total=np.zeros_like(yy)
        light=np.zeros_like(anchor)
        for i in range(4):
            local=(adv-i*np.pi/2+np.pi)%(2*np.pi)-np.pi
            tex=facet(local,i)
            coverage=smooth(.04,.79,tex[:,:,3])
            w=smooth(.97,.64,np.abs(local))*coverage
            total+=w
            light+=w[...,None]*tex[:,:,:3]
        skin=light/np.maximum(.0001,total[...,None])
        factor=band[...,None]*smooth(.02,.85,total[...,None])
        # On axis the original plate includes cast light over both shoulders.
        # Keep that baked illumination around the shoulders as the gem turns.
        factor*=1-smooth(.64,.98,np.abs(dx))[...,None]*smooth(.73,1.,np.cos(angle))*.65
        tile=card.copy()
        tile[:,:,:3]=anchor*(1-factor)+skin*gain*factor
        col=frame%16;row=frame//16
        output[row*176:(row+1)*176,col*128:(col+1)*128]=tile
    image=png('varkhor-azymut',output)
    image.use_fake_user=True
    image.pack()
    return image

def header(walk):
    lines=['#pragma once','// Blender 5.3 • tools/media/varkhor_turn_blender.py • loop without a duplicate endpoint.',
        'namespace varkhor_step {','struct Pose { float travel,lift,pitch,shift,drop,roll,drive,raise,swing; };',
        'inline constexpr Pose keys[]={']
    for frame in walk:
        lines.append(' {'+','.join('{:.5f}f'.format(a) for a in frame)+'},')
    lines+=['};','}']
    (out/'varkhor_step.hpp').write_text('\n'.join(lines)+'\n',encoding='utf-8')
scene,walk,headings=rig()
header(walk)
bake(headings)
if bpy.context.window:bpy.context.window.scene=scene
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Varkhor.blend'),copy=True)
print('Turn',len(headings),'Gait',len(walk),'Destination',out)
