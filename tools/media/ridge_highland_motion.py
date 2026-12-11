"""Blender MCP entry point for the ridge animals' planar animation channels."""
from pathlib import Path
import math
import bpy

# Separate channels let the knees yield ahead of the chest and the outer feathers.
CURVES={
 'ForeYield':[(0,0),(.09,.04),(.24,.56),(.43,.88),(.58,.68),(.84,.80),(1,.79)],
 'HindYield':[(0,0),(.19,.035),(.34,.28),(.51,.84),(.67,1),(.85,.89),(1,.88)],
 'TipOver':[(0,0),(.14,.02),(.31,.14),(.52,.61),(.72,.93),(.84,1),(1,1)],
 'ChestDrop':[(0,0),(.10,.018),(.25,.15),(.47,.41),(.68,.87),(.80,.97),(1,1)],
 'NeckLag':[(0,0),(.12,-.12),(.30,-.24),(.48,.23),(.72,.87),(.85,1),(1,.94)],
 'WingCatch':[(0,0),(.10,.40),(.22,.91),(.40,-.48),(.57,.32),(.75,-.10),(1,0)],
 'WingTrail':[(0,0),(.18,.14),(.31,.84),(.47,-.37),(.64,.26),(.86,-.05),(1,0)],
 'WingLand':[(0,0),(.23,.05),(.48,.29),(.68,.74),(.83,.94),(1,1)],
 'ReleaseLive':[(0,1),(.12,.95),(.33,.57),(.60,.17),(.84,0),(1,0)],
 'PounceLift':[(0,0),(.17,-.22),(.25,-.28),(.35,.68),(.48,1),(.63,.78),(.82,0),(.87,-.16),(1,0)],
 'PounceReach':[(0,0),(.25,-.37),(.38,.57),(.55,1),(.79,.63),(.89,-.09),(1,0)],
 'QuillLift':[(0,0),(.18,.42),(.38,.96),(.40,1),(.47,.44),(.57,.62),(.72,.28),(1,0)],
 'OwlCatch':[(0,0),(.11,.35),(.22,.95),(.38,-.50),(.56,.14),(.75,0),(1,0)],
}
def build(blend,header,sprites):
    scene=bpy.data.scenes.new('Grań · zwierzęta i ciężar upadku')
    scene.frame_start,scene.frame_end,scene.render.fps=1,65,60
    channels={};lines=['#pragma once','namespace highland_motion {']
    for i,(name,knots) in enumerate(CURVES.items()):
        pin=bpy.data.objects.new(name,None);scene.collection.objects.link(pin)
        pin.empty_display_size=.1;pin.location.x=i*2
        for t,val in knots:
            pin.location.y=val;pin.keyframe_insert('location',index=1,frame=1+t*64,group='Krzywe ruchu')
        anim=pin.animation_data;action=anim.action
        fc=action.layers[0].strips[0].channelbag(anim.action_slot).fcurves[0]
        for key in fc.keyframe_points:key.handle_left_type=key.handle_right_type='AUTO_CLAMPED'
        fc.update();channels[name]=fc
        lines.append('inline constexpr float '+name+'[65]={'+','.join(f'{fc.evaluate(j+1):.6f}f' for j in range(65))+'};')
    # Two registered orthographic side exposures, with editable anatomical guides.
    for index,name in enumerate(('rys','jez')):
        ref=bpy.data.objects.new('Malowany profil · '+name,None);ref.empty_display_type='IMAGE'
        ref.data=bpy.data.images.load(str(Path(sprites)/(name+'-profil.png')));ref.data.pack()
        ref.empty_display_size=5;ref.location=(-3+6*index,0,0);scene.collection.objects.link(ref)
        for label,x,y,channel,amp in [('Pierś',.5,-.05,'ChestDrop',-.55),('Przednie łapy',1,-.60,'ForeYield',.34),
             ('Tylne łapy',-1,-.60,'HindYield',.38),('Głowa',1.45,.32,'NeckLag',-.43)]:
            pin=bpy.data.objects.new(name+' · '+label,None);pin.empty_display_type='CIRCLE';pin.empty_display_size=.14
            pin.parent=ref;scene.collection.objects.link(pin);pin.location=(x,y,.04)
            for j in range(65):
                pin.location.y=y+amp*channels[channel].evaluate(j+1);pin.keyframe_insert('location',index=1,frame=j+1)
    camera=bpy.data.cameras.new('Orto');camera.type='ORTHO';camera.ortho_scale=13
    obj=bpy.data.objects.new('Kamera kart 2D',camera);obj.location=(0,0,10);scene.collection.objects.link(obj);scene.camera=obj
    scene.render.film_transparent=True
    for frame,label in [(1,'Trafienie'),(16,'Ugięcie'),(34,'Przechył'),(54,'Ciężar na boku'),(65,'Kontakt')]:
        scene.timeline_markers.new(label,frame=frame)
    scene.use_fake_user=True
    bpy.context.window.scene=scene
    scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(blend),copy=True,compress=True)
    Path(header).write_text('\n'.join(lines+['}'])+'\n',encoding='utf-8')
