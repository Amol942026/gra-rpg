"""Author and sample the two alpine animals' planar gait and action controls in Blender."""
import json
import math
from pathlib import Path


STANCE = {'Lynx': 40/64, 'Hedge': 43/64}
HIND_PHASE = {'Lynx': .22, 'Hedge': .32}
# Rise of the planted shoulder through one support exchange. Forequarters and
# hindquarters sample the same rhythm at their own footfall.
LOOPS = {
    'LynxRide': [(0,-.17),(.16,-1),(.34,-.67),(.60,.54),(.78,.97),(.91,.55),(1,-.17)],
    'HedgeRide': [(0,-.12),(.18,-.93),(.34,-.73),(.60,.39),(.78,.89),(.92,.44),(1,-.12)],
}
# The bite or paw strike makes contact at .58 in the game. Volley release is
# at .78/1.96. A shorter landing after an interrupted pounce uses these same curves.
ACTIONS = {
    'LynxDrive': [(0,0),(.20,-.26),(.42,-.49),(.51,.12),(.58,1),(.66,.91),(.80,.31),(.91,-.045),(1,0)],
    'LynxLoad': [(0,0),(.21,.32),(.43,1),(.55,.35),(.63,.08),(.76,.38),(.91,.09),(1,0)],
    'HedgeDrive': [(0,0),(.24,-.24),(.42,-.46),(.52,.18),(.58,1),(.68,.75),(.82,-.075),(1,0)],
    'HedgeLoad': [(0,0),(.19,.28),(.44,.91),(.57,.25),(.67,.14),(.78,.46),(.94,.05),(1,0)],
    'LeapForeHeight': [(0,0),(.19,0),(.28,6),(.38,25),(.51,32),(.63,23),(.72,10),(.79,0),(1,0)],
    'LeapHindHeight': [(0,0),(.30,0),(.38,7),(.50,27),(.60,33),(.71,22),(.80,6),(.86,0),(1,0)],
    'LeapPitch': [(0,0),(.19,-.038),(.26,-.048),(.39,.115),(.54,.063),(.72,-.083),(.82,-.115),(.92,.032),(1,0)],
    'VolleyDrive': [(0,0),(.25,-.50),(.37,-.82),(.397,-.86),(.455,.80),(.53,.36),(.65,-.19),(.82,.045),(1,0)],
    'VolleyLoad': [(0,0),(.18,.52),(.36,.97),(.40,1),(.48,.25),(.61,.49),(.79,.12),(1,0)],
}


def step_travel(stance):
    # Forward displacement in strides, with -1 stride/phase in support.
    # Lift-off and touchdown have the same tangent as the planted foot.
    keys=[(0,stance*.5,-1.),(stance,-stance*.5,-1.)]
    for z in (.22,.50,.78,1.):
        t=stance+(1-stance)*z
        easing=z*z*z*(10-15*z+6*z*z)
        keys.append((t,stance*.5-t+easing,-1+30*z*z*(1-z)*(1-z)/(1-stance)))
    return keys


def build(blend, header, recipe, references):
    import bpy
    scene=bpy.data.scenes.new('Grań · miękki krok, skok i salwa')
    scene.use_fake_user=True
    scene.frame_start,scene.frame_end,scene.render.fps=1,65,60
    bpy.context.window.scene=scene
    controls=bpy.data.collections.new('Krzywe używane przez grę')
    scene.collection.children.link(controls)
    samples={}

    def channel(name,knots,loop=False,manual=False):
        obj=bpy.data.objects.new(name,None);controls.objects.link(obj)
        obj.empty_display_size=.07;obj.location.x=len(samples)*.32
        if loop and not manual:
            knots=[(t-1,y) for t,y in knots[:-1]]+knots+[(t+1,y) for t,y in knots[1:]]
        for key in knots:
            obj.location.y=key[1]
            obj.keyframe_insert('location',index=1,frame=1+64*key[0],group=name)
        anim=obj.animation_data
        fc=anim.action.layers[0].strips[0].channelbag(anim.action_slot).fcurves[0]
        for i,k in enumerate(fc.keyframe_points):
            if manual:
                t,y,slope=knots[i]
                left=(t-knots[i-1][0])/3 if i else .03
                right=(knots[i+1][0]-t)/3 if i+1<len(knots) else .03
                k.handle_left_type=k.handle_right_type='FREE'
                k.handle_left=(1+64*(t-left),y-slope*left)
                k.handle_right=(1+64*(t+right),y+slope*right)
            else:
                k.handle_left_type=k.handle_right_type='AUTO_CLAMPED'
        fc.update();samples[name]=[fc.evaluate(j+1) for j in range(65)]
        if loop:samples[name][-1]=samples[name][0]
        return fc

    tracks={}
    for species,stance in STANCE.items():
        tracks[species+'Travel']=channel(species+'Travel',step_travel(stance),True,True)
        # A cat clears the hock early. The hedgehog brushes lower across the snow.
        swing=[(0,0),(.19,.43),(.41,1),(.68,.64),(.87,.21),(1,0)] if species=='Lynx' else [
            (0,0),(.18,.28),(.43,.92),(.57,1),(.77,.51),(.90,.15),(1,0)]
        tracks[species+'Lift']=channel(species+'Lift',[(0,0)]+[(stance+(1-stance)*t,y) for t,y in swing],True)
        tracks[species+'Roll']=channel(species+'Roll',
            [(0,0),(.35,0),(stance-.115,.21),(stance,.78),
             (stance+.07,1),(stance+.17,-.16),(.92,-.42),(1,0)],True)
    for name,keys in LOOPS.items():tracks[name]=channel(name,keys,True)
    for name,keys in ACTIONS.items():tracks[name]=channel(name,keys)

    # Editable side references and four separately phased foot markers in the same scene.
    for n,(name,refname) in enumerate((('Lynx','rys'),('Hedge','jez'))):
        collection=bpy.data.collections.new('Ryś · wykrok' if n==0 else 'Jeż · krok')
        scene.collection.children.link(collection)
        ref=bpy.data.objects.new('Profil · '+refname,None);ref.empty_display_type='IMAGE'
        ref.data=bpy.data.images.load(str(Path(references)/(refname+'-profil.png')));ref.data.pack()
        ref.empty_display_size=4.8;ref.location=(-3+6*n,0,0);collection.objects.link(ref)
        for hind in (False,True):
            for side in (0,1):
                marker=bpy.data.objects.new(('Tylna' if hind else 'Przednia')+(' lewa' if side==0 else ' prawa')+' · '+refname,None)
                marker.empty_display_type='CIRCLE';marker.empty_display_size=.09;collection.objects.link(marker)
                for j in range(65):
                    phase=(j/64+.5*side+HIND_PHASE[name]*hind)%1
                    marker.location=(ref.location.x+(-.78 if hind else .75)
                                     +tracks[name+'Travel'].evaluate(1+64*phase)*(1.95 if n==0 else 1.08),
                                     -.83+tracks[name+'Lift'].evaluate(1+64*phase)*(.38 if n==0 else .19),.02)
                    marker.keyframe_insert('location',frame=1+j,group='Faza kroku')
    camera=bpy.data.cameras.new('Orto');camera.type='ORTHO';camera.ortho_scale=13
    view=bpy.data.objects.new('Kamera kart 2D',camera);scene.collection.objects.link(view)
    view.location=(0,0,12);scene.camera=view;scene.render.film_transparent=True
    for f,tag in [(1,'Podparcie'),(27,'Wyrzut kolców'),(38,'Kontakt w zwarciu'),(41,'Odbicie rysia'),(44,'Odbicie jeża')]:
        scene.timeline_markers.new(tag,frame=f)
    scene.frame_set(1)
    lines=['#pragma once','namespace highland_gait {']
    for name in STANCE:
        lines.append(f'inline constexpr float {name}Stance={STANCE[name]:.8f}f, {name}HindPhase={HIND_PHASE[name]:.6f}f;')
    for name,values in samples.items():
        lines.append('inline constexpr float '+name+'[65]={'+','.join(f'{v:.7f}f' for v in values)+'};')
    Path(header).write_text('\n'.join(lines+['}'])+'\n',encoding='utf-8')
    Path(recipe).write_text(json.dumps({'stance':STANCE,'hind_phase':HIND_PHASE,'samples':samples},indent=2),encoding='utf-8')
    bpy.ops.wm.save_as_mainfile(filepath=str(blend),copy=True,compress=True)
