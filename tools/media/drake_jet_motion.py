"""Blender 5.3 VSE, flat flame study. Export pressure, lift and reach
for three damaging breaths, at 60 samples per second."""
import bpy
import math
from pathlib import Path

def bake(atlas, output):
    scene = bpy.context.scene
    assert not len(scene.objects) and (not scene.sequence_editor or not len(scene.sequence_editor.strips))
    scene.name = "Żarowy drak | trzy wydechy"
    scene.frame_start,scene.frame_end=1,64
    scene.render.fps=60
    scene.render.resolution_x,scene.render.resolution_y=512,512
    scene.render.resolution_percentage=100
    scene.view_settings.view_transform='Standard'
    scene.render.film_transparent=True
    scene.render.image_settings.file_format='PNG'
    scene.render.image_settings.color_mode='RGBA'
    seq = scene.sequence_editor_create()
    ctrl=bpy.data.objects.new('Oddech',None)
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

    jets=keys(['Zasięg','Ciśnienie','Podmuch','Blask'],[
        (0,.34,.36,0,.68),(3,.89,.86,-.16,1),(6,1,1,-.38,1),
        (11,.988,.94,.18,.94),(18,.944,.76,.58,.82),(21,.99,1,.25,1),
        (27,1,.97,-.46,.98),(33,.95,.81,-.14,.90),(39,.94,.76,.35,.82),
        (42,1,1,.52,1),(49,.994,.97,-.35,.96),(54,1,.92,-.42,.84),
        (58,.962,.79,.07,.63),(62,.88,.53,.59,.12),(63,.84,.42,.71,0)])
    for i in [1,22,43]:
        scene.timeline_markers.new('Uderzenie '+str(1+i//21),frame=i)
    # Isolate the fire from the shared four-cell FX sheet.
    for i,(depth,angle) in enumerate([(1,0),(.86,-12),(.75,13)]):
        strip=seq.strips.new_image('Płomień '+str(i+1),str(atlas),i+1,1)
        strip.frame_final_duration=64
        strip.crop.min_x=512
        strip.crop.max_x=1024
        strip.blend_type='ALPHA_OVER'
        tr=strip.transform
        for t,(reach,pressure,lift,light) in enumerate(jets):
            a=math.radians(angle+lift*5)
            tr.rotation=a
            tr.scale_x=.86*reach*depth
            tr.scale_y=.65*pressure*(.48 if i else 1)
            tr.offset_x=-206+math.cos(a)*tr.scale_x*512-math.sin(a)*tr.scale_y*70
            tr.offset_y=math.sin(a)*tr.scale_x*512+math.cos(a)*tr.scale_y*70
            strip.blend_alpha=light*(.60 if i else 1.)
            for prop in ['scale_x','scale_y','offset_x','offset_y','rotation']:
                tr.keyframe_insert(data_path=prop,frame=t+1)
            strip.keyframe_insert(data_path='blend_alpha',frame=t+1)
    for i in [3,20,43]:
        scene.frame_set(i)
        scene.render.filepath=str(output/f'wydech-{i}.png')
        bpy.ops.render.render(write_still=True)
    scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(output/'zarowy-wydech-osiowanie.blend'))
    rows=['#pragma once','// Blender VSE, tools/media/drake_jet_motion.py',
          'namespace drake_jet {','struct Key {float reach,pressure,lift,light;};','inline constexpr Key curve[]={']
    rows+=[' {'+', '.join(f'{v:.4f}f' for v in group)+'},' for group in jets]
    (output/'drake_jet.hpp').write_text('\n'.join(rows+['};','}','']),encoding='utf8')
