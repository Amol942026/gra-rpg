"""Editable 2D rig controls. Run build() in Blender through the local MCP."""
from pathlib import Path
import bpy


TRACKS = {
    # One hoof stays on the soil for the first 60% of the stride.
    "HoofForward": [(0,1),(.60,-1),(1,1)],
    "HoofLift": [(0,0),(.60,0),(.72,.92),(.77,1),(.88,.52),(.97,.06),(1,0)],
    "Weight": [(0,0),(.13,1),(.25,0),(.39,-.45),(.50,0),(.63,1),(.75,0),(.89,-.45),(1,0)],
    "Wing": [(0,.18),(.10,.30),(.26,.86),(.36,1),(.48,.84),(.63,.31),(.78,-.18),(.87,-.22),(1,.18)],
    "WingTip": [(0,-.10),(.10,.09),(.26,.65),(.41,.98),(.52,.92),(.68,.35),(.82,-.12),(.91,-.22),(1,-.10)],
    "Strike": [(0,0),(.21,.30),(.48,.80),(.58,.93),(.68,1),(.83,.44),(1,0)],
    "Bank": [(0,0),(.12,.033),(.27,.18),(.48,.54),(.67,.89),(.77,1),(.86,.95),(1,1)],
    "Settle": [(0,0),(.11,.017),(.33,.17),(.51,.49),(.71,.95),(.77,1),(.86,.96),(1,1)],
    "Fold": [(0,0),(.15,.06),(.38,.34),(.65,.73),(.85,.96),(1,1)],
    "Carry": [(0,1),(.14,.91),(.36,.52),(.62,.10),(.76,0),(1,0)],
}


def painted_stage(scene,folder,curves):
    """Flat reference stage for editing the actual hoof and wing controls."""
    collection=bpy.data.collections.new("Płaskie części · podgląd chodu i lotu")
    scene.collection.children.link(collection)
    def layer(name,filename,w,h,pos,pivot=(.5,.5),mirror=False):
        image=bpy.data.images.load(str(Path(folder)/(filename+".png")),check_existing=True)
        image.pack()
        data=bpy.data.meshes.new(name)
        left=-pivot[0]*w;bottom=-pivot[1]*h
        data.from_pydata([(left,bottom,0),(left+w,bottom,0),(left+w,bottom+h,0),(left,bottom+h,0)],[],[(0,1,2,3)])
        uv=data.uv_layers.new(name="Malowanie")
        for loop,co in zip(uv.data,[(0,0),(1,0),(1,1),(0,1)]):loop.uv=co
        mat=bpy.data.materials.new(name);mat.use_nodes=True
        graph=mat.node_tree;graph.nodes.clear()
        texture=graph.nodes.new("ShaderNodeTexImage");texture.image=image;texture.extension="CLIP"
        emission=graph.nodes.new("ShaderNodeEmission");transparent=graph.nodes.new("ShaderNodeBsdfTransparent")
        mix=graph.nodes.new("ShaderNodeMixShader");output=graph.nodes.new("ShaderNodeOutputMaterial")
        graph.links.new(texture.outputs["Color"],emission.inputs["Color"])
        graph.links.new(texture.outputs["Alpha"],mix.inputs[0]);graph.links.new(transparent.outputs[0],mix.inputs[1])
        graph.links.new(emission.outputs[0],mix.inputs[2]);graph.links.new(mix.outputs[0],output.inputs["Surface"])
        data.materials.append(mat)
        obj=bpy.data.objects.new(name,data);collection.objects.link(obj)
        obj.location=pos
        if mirror:obj.scale.x=-1
        return obj
    for near in (False,True):
        for rear in (False,True):
            x=-127 if rear else -64
            leg=layer(("Bliska " if near else "Daleka ")+("tylna" if rear else "przednia"),
                      "hind" if rear else "fore",35 if rear else 27,75,(x+(0 if near else 6),73,.4 if near else -.4),(.45,.97))
            for frame in range(1,66):
                phase=((frame-1)/64+(0 if near else .5)+(.58 if rear else 0))%1
                leg.rotation_euler.z=.44*curves["HoofForward"].evaluate(phase*64+1)
                leg.location.y=73+12*curves["HoofLift"].evaluate(phase*64+1)
                leg.keyframe_insert(data_path="rotation_euler",index=2,frame=frame)
                leg.keyframe_insert(data_path="location",index=1,frame=frame)
    coat=layer("Okrywa łupkowa","body",111,64,(-103,72,.5))
    neck=layer("Kryza","ruff",46,61,(-71,85,.6))
    head=layer("Kozioróg · głowa","head",53,43,(-51,104,.8))
    horns=[layer("Róg "+str(i),"horn",57,34,(-56-i*4,120-i*2,.7+i*.22),(.88,.16)) for i in range(2)]
    for frame in range(1,66):
        dy=2*curves["Weight"].evaluate(frame)
        for obj,y in [(coat,72),(neck,85),(head,104),(horns[0],120),(horns[1],118)]:
            obj.location.y=y+dy;obj.keyframe_insert(data_path="location",index=1,frame=frame)
    for right in (False,True):
        sign=1 if right else -1
        for fore in (False,True):
            wing=layer(("Prawe " if right else "Lewe ")+("górne" if fore else "dolne"),
                        "forewing" if fore else "hindwing",77 if fore else 62,49 if fore else 50,
                        (97+sign*4,81,1 if fore else .9),(.98,.14 if fore else .95),right)
            for frame in range(1,66):
                beat=curves["Wing" if fore else "WingTip"].evaluate(frame)
                wing.rotation_euler.z=sign*(.04+.37*beat)
                wing.scale.x=(-1 if right else 1)*(1-.14*beat)
                wing.keyframe_insert(data_path="rotation_euler",index=2,frame=frame)
                wing.keyframe_insert(data_path="scale",index=0,frame=frame)
        layer("Czułek "+str(right),"antenna",28,30,(97+sign*2,93,1.3),(.97,.03),right)
    layer("Ćma · głowa i odwłok","central",27,49,(97,76,1.2))
    cam_data=bpy.data.cameras.new("Kamera ortograficzna");cam_data.type="ORTHO";cam_data.ortho_scale=416;cam_data.clip_end=800
    cam=bpy.data.objects.new("Podgląd 2D",cam_data);collection.objects.link(cam);cam.location=(0,74,400);scene.camera=cam
    scene.render.film_transparent=True
    scene.render.resolution_x=832;scene.render.resolution_y=368;scene.render.resolution_percentage=100


def build(blend, header, stage_assets=None):
    scene = bpy.data.scenes.new("Grań · kostki chodu i skrzydeł")
    scene.frame_start,scene.frame_end=1,65
    scene.render.fps=60
    rows=[]; curves={}
    try:
        for index,(name,knots) in enumerate(TRACKS.items()):
            track=bpy.data.objects.new(name, None)
            scene.collection.objects.link(track)
            track.empty_display_type="CIRCLE"
            track.empty_display_size=.22
            track.location.x=index%5
            track.location.y=index//5 * 2
            for phase,value in knots:
                track.location.z=value
                track.keyframe_insert(data_path="location",index=2,frame=1+phase*64, group="Ruch 2D")
            anim=track.animation_data
            action=anim.action
            if hasattr(action,"fcurves"):
                fc=action.fcurves[0]
            else:
                fc=action.layers[0].strips[0].channelbag(anim.action_slot).fcurves[0]
            for point in fc.keyframe_points:
                point.handle_left_type=point.handle_right_type="AUTO_CLAMPED"
            if name=="HoofForward":
                # The root advances uniformly over a planted hoof. The swing
                # leaves the soil and returns with the same horizontal velocity.
                a,b,c=fc.keyframe_points
                a.interpolation="LINEAR"
                span=(c.co.x-b.co.x)/3
                slope=-2/(.60*64)
                b.handle_right_type=c.handle_left_type="FREE"
                b.handle_right=(b.co.x+span,b.co.y+slope*span)
                c.handle_left=(c.co.x-span,c.co.y-slope*span)
            if name in ("HoofForward","HoofLift","Weight","Wing","WingTip"):
                fc.modifiers.new("CYCLES")
            fc.update()
            curves[name]=fc
            rows.append("constexpr float "+name+"[65]={"+",".join("%.6ff"%fc.evaluate(i+1) for i in range(65))+"};")
        for key,frame in (("Kontakt",1),("Podparcie",20),("Wymach",48),("Domknięcie",65)):
            scene.timeline_markers.new(key,frame=frame)
        if stage_assets:painted_stage(scene,stage_assets,curves)
        scene.frame_set(1)
        bpy.data.libraries.write(str(blend),{scene},fake_user=True,compress=True)
        Path(header).write_text("#pragma once\nnamespace ridge_tracks {\nconstexpr float Stance=.60f;\n"+"\n".join(rows)+"\n}\n",encoding="utf-8")
    finally:
        bpy.data.scenes.remove(scene)
