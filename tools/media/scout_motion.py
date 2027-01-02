"""Blender 5.3 MCP. Flat animation controls for the existing articulated hero."""
import bpy
import math
from pathlib import Path

def bake(atlas,output):
    output=Path(output)
    scene=bpy.context.scene
    scene.render.fps=60
    scene.frame_start,scene.frame_end=1,105
    scene.render.resolution_x,scene.render.resolution_y=384,256
    scene.render.resolution_percentage=100
    scene.render.film_transparent=True
    scene.render.image_settings.file_format='PNG'
    scene.render.image_settings.color_mode='RGBA'
    seq=scene.sequence_editor_create()
    header=['#pragma once','// Blender 5.3 / tools/media/scout_motion.py',
            'namespace ember::scout_keys {']
    def motion(name,label,start,fields,table):
        ctrl=bpy.data.objects.new(label,None)
        scene.collection.objects.link(ctrl)
        scene.timeline_markers.new(label,frame=start)
        names=fields.split()
        for t,*values in table:
            assert len(values)==len(names)
            for key,val in zip(names,values):
                ctrl[key]=float(val)
                ctrl.keyframe_insert(data_path='["'+key+'"]',frame=start+t,group=label)
        curves=ctrl.animation_data.action.layers[0].strips[0].channelbags[0].fcurves
        for c in curves:
            for k in c.keyframe_points:
                k.handle_left_type=k.handle_right_type='AUTO_CLAMPED'
                k.interpolation='BEZIER'
            c.update()
        data=[]
        for i in range(table[-1][0]+1):
            scene.frame_set(start+i)
            data.append([curves.find('["'+k+'"]').evaluate(start+i) for k in names])
        if name!='jab':
            header.append('struct '+name.title()+' {float '+','.join(names)+';};')
        header.append('inline constexpr '+('Cast' if name=='jab' else name.title())+' '+name+'[] = {')
        header.extend(' {'+','.join(f'{v:.4f}f' for v in group)+'},' for group in data)
        header.append('};')
        return data
    # Wrist goals in rest-spine space. Separate lead, gather, release and recovery.
    fields='weight yaw pitch rx ry rz lx ly lz tip'
    rest=(0,0,0,17,9,38,-17,9,38,0)
    cast=motion('cast','Zaklęcie',1,fields,[
        (0,*rest),(4,.50,-5,2,23,11,53,-22,13,51,-6),
        (9,1,-11,5,28,12,65,-21,18,62,-17),
        (13,1,-7,3,21,15,68,-15,21,57,-12),
        (17,1,7,-6,12,25,55,-21,20,50,12),
        (21,.975,10,-8,10,23,49,-29,13,46,16),
        (28,.54,4,-3,19,17,43,-23,14,42,6),(36,*rest)])
    # The left grip stays in its carry/locomotion pose. The last part of
    # the extension rolls the right clavicle forward, peaking at frame 9.
    motion('jab','Prawy prosty',41,fields,[
        (0,*rest),(3,.78,-7,2,19,8,44,-17,9,38,0),
        (5,1,-10,1,18,12,52,-17,9,38,0),
        (7,1,8,-6,16,20,55,-17,9,38,0),
        (9,1,21,-12,12,29.8,58,-17,9,38,0),
        (11,1,19,-11,13,27.7,57,-17,9,38,0),
        (15,.95,3,-2,17,14,48,-17,9,38,0),
        (20,.38,-2,1,18,8,36,-17,9,38,0),(24,*rest)])
    gait=motion('stride','Księga w biegu',69,'side reach lift roll pitch',[
        (0,-.8,0,-1.2,-2.5,-1),(4,-.54,-1,-.12,-1,1.3),
        (9,.2,-1.35,1.02,0,3.8),(14,.7,-.6,.02,1.9,1.1),(18,.85,.25,-1,2.7,-1.2),
        (22,.52,.9,.13,1.6,.4),(27,-.15,1.12,1.27,0,3.1),(32,-.6,.56,.14,-1.8,.4),
        (36,-.8,0,-1.2,-2.5,-1)])
    scene.timeline_markers.new('Uwolnienie',frame=18)
    scene.timeline_markers.new('Trafienie',frame=50)
    # Editable 2D study of the palm support. The game turns these controls
    # into hand / elbow poses and draws the book from its two separate leaves.
    for index,data in enumerate((cast,gait)):
        start=69 if index else 1
        strip=seq.strips.new_image('Księga',str(atlas),index+1,start)
        strip.frame_final_duration=len(data)
        strip.crop.max_x=strip.crop.min_y=256
        strip.blend_type='ALPHA_OVER'
        tr=strip.transform
        tr.scale_x=tr.scale_y=.46
        for i,row in enumerate(data):
            if index:
                x,y,z,roll,pitch=row
            else:
                weight,_,_,_,_,_,x,y,z,tip=row
                x,y,z,roll,pitch=(x+17)*weight,(y-17)*weight,(z-50)*weight*.7,0,tip
            tr.rotation=math.radians(roll-pitch*.5)
            tr.offset_x=59+5*x+3*(y+3)
            tr.offset_y=-59+5*z-1.6*y
            for prop in ['offset_x','offset_y','rotation']:
                tr.keyframe_insert(data_path=prop,frame=i+start)
    for i in (10,18,69,78,96):
        scene.frame_set(i)
        scene.render.filepath=str(output/f'ksiega-{i}.png')
        bpy.ops.render.render(write_still=True)
    scene.frame_set(10)
    bpy.ops.file.pack_all()
    bpy.ops.wm.save_as_mainfile(filepath=str(output/'ruch-zwiadowcy.blend'))
    (output/'scout_motion.hpp').write_text('\n'.join(header+['}','']),encoding='utf8')
