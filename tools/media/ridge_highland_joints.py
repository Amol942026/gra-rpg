"""Editable planar shoulder and hip seams for the two highland animals, run in Blender."""
import json
import math
from pathlib import Path


# Torso rows and meridians on the positive flank. The opposite flank is its reflection.
SITES = [('Ryś · łopatka',11,13),('Ryś · biodro',11,20),
         ('Jeż · łopatka',12,14),('Jeż · biodro',12,19)]
PROFILES = {
    'Follow': [(0,0),(.07,.025),(.17,.18),(.30,.63),(.43,.94),(.53,1),(1,1)],
    'FurMix': [(0,0),(.095,0),(.20,.13),(.33,.51),(.46,.86),(.57,1),(1,1)],
    'LynxShoulder': [(0,6.8),(.17,7.8),(.32,6.5),(.48,5.35),(.68,4.55),(.83,3.8),(1,3.1)],
    'LynxHaunch': [(0,8.1),(.17,9.7),(.29,8.4),(.45,6.6),(.64,4.8),(.82,3.95),(1,3.45)],
    'HedgeShoulder': [(0,3.7),(.15,4.2),(.33,3.7),(.49,3.15),(.72,2.4),(1,1.66)],
    'HedgeHaunch': [(0,4.4),(.17,4.9),(.33,4.3),(.50,3.55),(.73,2.6),(1,1.8)],
}


def perimeter():
    # Start on the forward edge and walk once around the actual hole in the coat.
    points = ([(row,0) for row in range(5,-1,-1)] + [(0,col) for col in range(1,4)]
              + [(row,3) for row in range(1,11)] + [(10,col) for col in range(2,-1,-1)]
              + [(row,0) for row in range(9,4,-1)])
    result = []
    for i,(row,col) in enumerate(points):
        fore, out = 1-2*col/3, 1-2*row/10
        length = math.hypot(fore,out)
        fore, out = fore/length, out/length
        along = (math.atan2(out,fore)/(2*math.pi)) % 1 if i<len(points)-1 else 1
        result.append((row,col,max(1,min(9,row)),max(1,min(2,col)),fore,out,along))
    return result


def build(blend, header, recipe, atlas):
    import bpy
    scene = bpy.data.scenes.new('Grań · połączenia łap z tułowiem')
    scene.use_fake_user = True
    scene.frame_start,scene.frame_end,scene.render.fps = 1,65,60
    bpy.context.window.scene = scene
    curves = {}
    for i,(name,knots) in enumerate(PROFILES.items()):
        pin = bpy.data.objects.new(name,None)
        scene.collection.objects.link(pin)
        pin.empty_display_size = .08
        pin.location.x = i*.38
        for t,val in knots:
            pin.location.y = val
            pin.keyframe_insert('location',index=1,frame=1+64*t,group='Profil od nasady łapy')
        anim = pin.animation_data
        fc = anim.action.layers[0].strips[0].channelbag(anim.action_slot).fcurves[0]
        for k in fc.keyframe_points:
            k.handle_left_type=k.handle_right_type='AUTO_CLAMPED'
        fc.update()
        curves[name]=[fc.evaluate(j+1) for j in range(65)]
    ref=bpy.data.objects.new('Malowane części z Krity',None)
    ref.empty_display_type='IMAGE'
    ref.data=bpy.data.images.load(str(atlas));ref.data.pack()
    ref.empty_display_size=8
    scene.collection.objects.link(ref)
    # These curves live on the flat torso paintings in the atlas. Their control
    # points are exactly the material coordinates subsequently sewn in the game.
    rim=perimeter()
    for n,(name,top,start) in enumerate(SITES):
        for side in (1,-1):
            curve=bpy.data.curves.new(name,'CURVE');curve.dimensions='2D'
            poly=curve.splines.new('POLY');poly.points.add(len(rim)-2)
            for pt,(row,col,*_) in zip(poly.points,rim):
                u=(start+col)/24 if side==1 else 1-(start+col)/24
                v=(top+row)/24
                pt.co=((5.5+245*u)/128-4,4-((512 if n>=2 else 0)+5.5+245*v)/128,0,1)
            poly.use_cyclic_u=True;curve.bevel_depth=.009
            obj=bpy.data.objects.new(name+(' · lewa' if side>0 else ' · prawa'),curve)
            obj.location.z=.01;scene.collection.objects.link(obj)
    camera=bpy.data.cameras.new('Orto');camera.type='ORTHO';camera.ortho_scale=9
    view=bpy.data.objects.new('Kamera kart',camera);view.location=(0,0,12)
    scene.collection.objects.link(view);scene.camera=view;scene.render.film_transparent=True
    scene.frame_set(1)
    regs=[(s[1],s[2]) for s in SITES]
    info={'sites':regs,'rim':rim,'profiles':curves,'leg_paint_row':1024}
    Path(recipe).write_text(json.dumps(info,indent=2),encoding='utf-8')
    def floats(vals): return ','.join(f'{v:.7f}f' for v in vals)
    lines=['#pragma once','namespace highland_joints {',
           'struct Site { int row,sector; };',
           'inline constexpr Site Sites[]={'+','.join('{%d,%d}'%r for r in regs)+'};',
           'struct RimPoint { int row,sector,innerRow,innerSector; float fore,out,u; };',
           'inline constexpr RimPoint Rim[]={']
    for row,col,ir,ic,f,o,u in rim:lines.append(' {%d,%d,%d,%d,'%(row,col,ir,ic)+floats((f,o,u))+'},')
    lines.append('};')
    for name,vals in curves.items():lines.append('inline constexpr float '+name+'[65]={'+floats(vals)+'};')
    lines.append('}')
    Path(header).write_text('\n'.join(lines)+'\n',encoding='utf-8')
    bpy.ops.wm.save_as_mainfile(filepath=str(blend),copy=True,compress=True)


def bake(recipe, atlas, layers, folder):
    """Continue the existing fur across the rig's eight UV seams in a layered ORA."""
    from io import BytesIO
    from xml.etree import ElementTree as ET
    from zipfile import ZipFile, ZIP_DEFLATED
    import numpy as np
    from PIL import Image
    from ridge_highland_materials import sample

    def png(im):
        buf=BytesIO();im.save(buf,format='PNG');return buf.getvalue()
    job=json.loads(Path(recipe).read_text(encoding='utf-8'))
    source=Image.open(atlas).convert('RGBA')
    if source.size!=(1024,1024):raise ValueError('Expected the original sixteen material cells')
    rgb=np.asarray(source.convert('RGB'),dtype=np.float32)
    master=Image.new('RGBA',(1024,1280));master.paste(source,(0,0))
    strip_layers=[]
    ring=np.asarray(job['rim'])
    v,u=np.meshgrid(np.linspace(0,1,246),np.linspace(0,1,122),indexing='ij')
    def interpolate(column):return np.interp(u,ring[:,6],ring[:,column])
    perimeter_row,perimeter_col,fore=interpolate(0),interpolate(1),interpolate(4)
    transfer=np.interp(v,np.linspace(0,1,65),job['profiles']['FurMix'])[...,None]
    into=np.clip(v/.42,0,1)
    into=into*into*(3-2*into)*.71
    for spec,(row,col) in enumerate(job['sites']):
        cat=spec<2
        torso,leg=(0,2) if cat else (8,10)
        name=SITES[spec][0]
        for side in (1,-1):
            su=(col+perimeter_col+(1.5-perimeter_col)*into)/24
            sv=(row+perimeter_row+(5-perimeter_row)*into)/24
            def painted(slot,x,y):
                return sample(rgb,(256*(slot%4)+5+245*x)/1023,(256*(slot//4)+5+245*y)/1023)
            body=painted(torso,su if side>0 else 1-su,sv)
            distal=painted(leg,.5+.48*fore,v)
            ink=np.rint(body+(distal-body)*transfer).clip(0,255).astype(np.uint8)
            cell=Image.fromarray(np.pad(ink,((5,5),(3,3),(0,0)),mode='edge')).convert('RGBA')
            slot=spec*2+int(side<0)
            strip_layers.append((name+(' · lewa' if side>0 else ' · prawa'),slot,cell))
            master.paste(cell,(slot*128,1024))
    folder=Path(folder);folder.mkdir(parents=True,exist_ok=True)
    master.save(folder/'atlas-kontrolny.png')
    with ZipFile(layers) as old,ZipFile(folder/'Nasady-lap.ora','w',ZIP_DEFLATED) as out:
        xml=ET.fromstring(old.read('stack.xml'));xml.set('h','1280');xml.set('name','Nasady łap')
        stack=xml.find('stack')
        for entry in old.infolist():
            if entry.filename not in ('stack.xml','mergedimage.png','Thumbnails/thumbnail.png'):
                out.writestr(entry,old.read(entry))
        for name,slot,im in strip_layers:
            src=f'data/joint-{slot}.png'
            out.writestr(src,png(im))
            stack.insert(0,ET.Element('layer',{'name':name,'src':src,'composite-op':'svg:src-over',
                        'x':str(slot*128),'y':'1024','visibility':'visible','opacity':'1'}))
        out.writestr('stack.xml',ET.tostring(xml,encoding='utf-8'))
        out.writestr('mergedimage.png',png(master))
        small=master.copy();small.thumbnail((256,256),Image.Resampling.LANCZOS)
        out.writestr('Thumbnails/thumbnail.png',png(small))


if __name__=='__main__':
    import argparse
    parser=argparse.ArgumentParser(description='Assemble the painted Blender joint profiles in a Krita document')
    for arg in ('recipe','atlas','layers','folder'):parser.add_argument(arg,type=Path)
    bake(**vars(parser.parse_args()))
