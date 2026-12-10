"""Editable cutout exposures and timing curves for the two alpine residents."""
from pathlib import Path
import bpy
from forest_squirrel_blender import camera_for


def build(sources, output):
    sources, output = Path(sources), Path(output)
    scene = bpy.data.scenes.new("Grań · obrót i kontakt z ziemią")
    camera_for(scene, 384, 192)
    scene.frame_start,scene.frame_end,scene.render.fps=1,161,48
    data=[]
    for k,stem in enumerate(("koziorog","cma")):
        image=bpy.data.images.load(str(sources/(stem+"-roboczy.png")),check_existing=False)
        image.pack()
        mesh=bpy.data.meshes.new(stem+" · płaska plansza")
        mesh.from_pydata([(0,0,0),(0,-192,0),(192,-192,0),(192,0,0)],[],[(0,1,2,3)])
        mesh.update();uv=mesh.uv_layers.new()
        for loop in mesh.loops:
            x,y,_=mesh.vertices[loop.vertex_index].co;uv.data[loop.index].uv=(x/192,1+y/192)
        obj=bpy.data.objects.new(stem,mesh);scene.collection.objects.link(obj);obj.location.x=k*192
        mat=bpy.data.materials.new(stem+" · odsłonięcia");mat.use_nodes=True;mesh.materials.append(mat)
        nodes=mat.node_tree.nodes;nodes.clear();links=mat.node_tree.links
        tex=nodes.new("ShaderNodeTexImage");tex.image=image
        uvnode=nodes.new("ShaderNodeTexCoord");mapping=nodes.new("ShaderNodeMapping")
        mapping.inputs["Scale"].default_value=(.1,1/9,1)
        links.new(uvnode.outputs["UV"],mapping.inputs[0]);links.new(mapping.outputs[0],tex.inputs[0])
        surface=nodes.new("ShaderNodeEmission");transparent=nodes.new("ShaderNodeBsdfTransparent")
        mix=nodes.new("ShaderNodeMixShader");end=nodes.new("ShaderNodeOutputMaterial")
        for a,b in [(tex.outputs["Color"],surface.inputs[0]),(tex.outputs["Alpha"],mix.inputs[0]),
                    (transparent.outputs[0],mix.inputs[1]),(surface.outputs[0],mix.inputs[2]),(mix.outputs[0],end.inputs[0])]:links.new(a,b)
        mat.surface_render_method="BLENDED"
        # Turn towards the landing side, arrest wingbeats/hoof motion, make
        # contact, then let fur and wings settle into the persistent body.
        tracks=[
          [(0,0,0,1),(8,.18,0,.79),(15,.58,0,.46),(22,1,0,0),(32,1,.26,0),(42,1,.57,0),(53,1,.85,0),(61,1,.98,0),(64,1,1,0)],
          [(0,0,0,1),(9,.21,0,.88),(17,.66,0,.51),(24,1,0,0),(33,1,.18,0),(43,1,.51,0),(51,1,.77,0),(61,1,.97,0),(64,1,1,0)]]
        channels=("obrot","upadek","ruch")
        for tick,*values in tracks[k]:
            for name,value in zip(channels,values):
                obj[name]=float(value);obj.keyframe_insert(data_path=f'["{name}"]',frame=97+tick)
        anim=obj.animation_data
        curves=anim.action.layers[0].strips[0].channelbag(anim.action_slot).fcurves
        curves=[curves.find(f'["{name}"]') for name in channels]
        for curve in curves:
            for key in curve.keyframe_points:
                key.handle_left_type=key.handle_right_type="AUTO_CLAMPED"
        vals=[[round(255*min(1,max(0,c.evaluate(97+t)))) for c in curves] for t in range(65)]
        data.extend(vals)
        shift=mapping.inputs["Location"]
        for frame in range(1,162):
            if frame<=97:
                n=min(frame-1,96);cell=n if n<=48 else 96-n
                reflect=n>48
            else:
                turn,fall,_=vals[frame-97];cell=round(24*turn/255) if turn<255 else 49+round(40*fall/255);reflect=False
            shift.default_value=(cell%10*.1+(.1 if reflect else 0),(8-cell//10)/9,0)
            mapping.inputs["Scale"].default_value=(-.1 if reflect else .1,1/9,1)
            for inp in (shift,mapping.inputs["Scale"]):inp.keyframe_insert(data_path="default_value",frame=frame)
    for frame,label in ((1,"Przód"),(25,"Profil"),(49,"Tył"),(97,"Utrata równowagi"),(139,"Składanie kończyn"),(161,"Spoczynek")):scene.timeline_markers.new(label,frame=frame)
    scene.frame_set(1)
    bpy.data.libraries.write(str(output/"Obrot-i-upadek-Grani.blend"),{scene},fake_user=True,compress=True)
    rows=[",".join("{"+",".join(map(str,row))+"}" for row in data[i:i+8]) for i in range(0,len(data),8)]
    (output/"ridge_fall_curves.hpp").write_text("#pragma once\nnamespace ridge_motion {\ninline constexpr unsigned char FallCurves[][3]={\n"+",\n".join(rows)+"\n};\n}\n",encoding="ascii")
    return len(data)
