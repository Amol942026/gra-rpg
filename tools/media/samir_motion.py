"""Run through the local Blender MCP in a fresh scene. No models or audio.
Bake the 2D transform keys for the four cutouts and the paired claw strike.
"""
import bpy
import math
from pathlib import Path

def bake(plates, output):
    scene = bpy.context.scene
    assert not len(scene.objects) and (not scene.sequence_editor or not len(scene.sequence_editor.strips))
    scene.name = "Samir i Zarodnik | ruch 2D"
    scene.frame_start,scene.frame_end=1,193
    scene.render.fps=40
    scene.render.resolution_x,scene.render.resolution_y=224,340
    scene.render.resolution_percentage=100
    scene.view_settings.view_transform='Standard'
    scene.render.film_transparent=True
    scene.render.image_settings.file_format='PNG'
    scene.render.image_settings.color_mode='RGBA'
    seq = scene.sequence_editor_create()
    ctrl=bpy.data.objects.new('Gesty',None)
    scene.collection.objects.link(ctrl)
    def keys(names,table):
        # Blender's automatic clamped Bezier handles give a flat apex and
        # follow-through while respecting the two fixed endpoints.
        for t,*values in table:
            for name,value in zip(names,values):
                ctrl[name]=float(value)
                ctrl.keyframe_insert(data_path='["'+name+'"]',frame=t+1,group="Ruch")
        curves=ctrl.animation_data.action.layers[0].strips[0].channelbags[0].fcurves
        data=[]
        for t in range(table[-1][0]+1):
            scene.frame_set(t+1)
            data.append([curves.find('["'+name+'"]').evaluate(t+1) for name in names])
        return data

    idle=keys(['Oddech','Kaftan','Flet','Skinienie'],[
        (0,0,0,0,0),(24,-2.5,.59,-2,2),(43,-3,.72,-3.3,1.3),(78,0,0,1.2,-1),
        (91,0,-.12,1.6,-.6),(130,-2.7,-.54,-2,-1.7),(147,-2.4,-.49,-1,2.4),
        (162,-1,-.28,1.3,.3),(183,0,0,0,0),(192,0,0,0,0)])
    strike=keys(['Przysiad','Uniesienie obu łap','Uderzenie','Ugięcie'],[
        (0,0,0,0,0),(6,.25,.07,0,.4),(15,.9,.57,0,.16),(23,1,1,0,0),
        (27,.82,.96,.04,.05),(32,.16,.29,.73,.6),(34,0,.02,1,.95),
        (36,0,0,.96,1),(40,0,0,.63,.74),(46,0,0,.11,.14),(52,0,0,0,0)])
    assert strike[34][2]==1 and strike[-1][2]==0 and idle[0]==idle[-1]
    for name,frame in [('Zamach',24),('Trafienie',35),('Powrót',53),('Skinienie',148)]:
        scene.timeline_markers.new(name,frame=frame)
    # Rotate in the image plane. A child pivot follows its parent.
    def rot(x,y,a):
        c,s=math.cos(math.radians(a)),math.sin(math.radians(a))
        return x*c-y*s,x*s+y*c
    parts=[]
    for i,name in enumerate(('podstawa','flet','kaftan','turban')):
        layer=seq.strips.new_image(name,str(plates/(name+'.png')),i+1,1)
        layer.frame_final_duration=193
        layer.blend_type='ALPHA_OVER'
        if i==0:continue
        parts.append(layer)
    transforms=[]
    for t,(breath,coat,arm,head) in enumerate(idle):
        row=[]
        for layer,(px,py,a) in zip(parts,[(73,72,arm),(99,266,0),(104,48,head)]):
            dx,dy=rot(px-99,py-266,coat)
            x,y=rot(112-px,170-py,coat+a)
            x+=99+dx-112
            y+=266+dy-170+breath
            tr=layer.transform
            tr.offset_x=x
            tr.offset_y=-y
            tr.rotation=-math.radians(coat+a)
            for name in ('offset_x','offset_y','rotation'):
                tr.keyframe_insert(data_path=name,frame=t+1)
            row.extend([x,y,coat+a])
        transforms.append(row)
    for i in [1,43,148]:
        scene.frame_set(i)
        scene.render.filepath=str(output/f'samir-{i}.png')
        bpy.ops.render.render(write_still=True)
    scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(output/'samir-i-zarodnik.blend'))
    def table(name,data):
        lines=['inline constexpr float '+name+'[]['+str(len(data[0]))+']={']
        for values in data:
            lines.append(' {'+','.join(f'{v:.4f}f' for v in values)+'},')
        return '\n'.join(lines+['};'])
    source='''#pragma once
// Blender 5.3, tools/media/samir_motion.py. XYZ = offset in plate pixels and angle in degrees.
namespace charmer_motion {
'''+table('Idle',transforms[::3])+'\n'+table('Strike',strike)+'\n}\n'
    (output/'charmer_motion.hpp').write_text(source,encoding='utf8')
    print(transforms[0],transforms[43],strike[34])
