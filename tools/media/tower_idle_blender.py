"""Eldrin's painted idle. Miron's jointed cutouts use atelier_blender.py."""

import math
from pathlib import Path

import bpy


def ease(a, b, x):
    t = min(1., max(0., (x-a)/(b-a)))
    return t*t*(3.-2.*t)


def eldrin_shapes(x, y):
    # Anchor the staff and the hand gripping it. The hood leads the beard on a turn.
    free = ease(68, 115, x)
    upper = free*(1.-ease(168, 295, y))
    head = free*(1.-ease(108, 167, y))
    face = 1.-ease(115, 177, x)
    toe = ease(68, 81, x)*(1.-ease(94, 125, x))*ease(304, 393, y)
    palm = free * (1.-ease(.52, 1., math.hypot((x-129)/51, (y-194)/31)))
    weight = free*ease(134, 211, y)*(1.-ease(237, 335, y))
    return ((upper*(1.9+(x-140)*.039), -8.8*upper),
            (head*(8.4+8.0*face), head*(face-.45)*3.9),
            (head*(137-y)*.102-4.1*palm, head*(4.4+(x-138)*.087)-9.8*palm),
            (2.1*toe+2.7*weight, -22.5*toe+1.6*weight))


# Times are seconds on the original 30 Hz gesture timeline. The pauses between
# glances and toe taps are independent of the breathing period.
ELDRIN = (
    [(0,0),(.38,0),(1.72,1),(3.50,-.18),(4.05,-.10),(5.60,.91),(7.52,-.22),(9.42,.97),(11.29,-.16),(12.9,.87),(14.6,0),(15,0)],
    [(0,0),(.9,0),(1.70,-.82),(2.65,-.88),(3.42,-.19),(4.34,0),(6.1,0),(6.85,.88),(7.9,.95),(8.87,.22),(9.48,0),(15,0)],
    [(0,0),(1.25,0),(2.04,-.35),(3.5,0),(6.46,0),(7.2,.46),(8.25,.39),(9.2,0),(12.1,0),(12.78,.74),(13.35,.72),(14.08,0),(15,0)],
    [(0,0),(3.55,0),(3.81,.94),(3.95,.99),(4.08,0),(4.25,0),(4.46,.60),(4.57,0),(10.45,0),(10.73,.85),(10.85,.88),(11.03,0),(15,0)])

AUTHOR_FPS = 30
PLAYBACK_FPS = 36


def build(project, header, repo):
    project, header, repo = map(Path,(project, header, repo))
    if project.exists() or header.exists():
        raise FileExistsError("Use fresh master and export paths")
    configs = [
        ("Eldrin","Eldrin | oddech, spojrzenie i tupnięcie","assets/media/wieza-eldrina-ruch/eldrin.png",
         [0,42,68,79,91,105,121,139,157,179,204,233,256],
         [0,41,58,77,97,119,145,171,184,197,208,225,249,294,329,353,372,384,395,406,416],eldrin_shapes,ELDRIN)]
    units = 4
    lines = ["#pragma once","","// Baked by tools/media/tower_idle_blender.py. Offsets refer to source-paint pixels.",
             "namespace tower_idle_data {",f"inline constexpr float OffsetUnit=1.f/{units};","struct Shape { signed char xy[8]; };",
             "struct Frame { signed char channel[4]; };",
             "struct Rig { const short *x,*y; const Shape* shapes; const Frame* frames;",
             " int cols,rows,count; float period,reach; };"]
    scenes, info = set(), {}
    for symbol,title,path,xs,ys,shape,curves in configs:
        scene=bpy.data.scenes.new(title)
        scene.render.fps=PLAYBACK_FPS
        count=round(curves[0][-1][0]*AUTHOR_FPS)+1
        period=(count-1)/scene.render.fps
        scene.frame_end=count
        source=bpy.data.images.load(str(repo/path),check_existing=False)
        source.pack()
        width,height=source.size
        material=bpy.data.materials.new(title); material.use_nodes=True
        nodes=material.node_tree.nodes; links=material.node_tree.links
        output=next(n for n in nodes if n.type=="OUTPUT_MATERIAL")
        tex=nodes.new("ShaderNodeTexImage");tex.image=source
        emit=nodes.new("ShaderNodeEmission"); blend=nodes.new("ShaderNodeMixShader")
        transparent=nodes.new("ShaderNodeBsdfTransparent")
        for a,b in [(tex.outputs["Color"],emit.inputs["Color"]),(tex.outputs["Alpha"],blend.inputs[0]),
                    (transparent.outputs[0],blend.inputs[1]),(emit.outputs[0],blend.inputs[2]),
                    (blend.outputs[0],output.inputs["Surface"])]:
            links.new(a,b)
        coords=[(x,y) for y in ys for x in xs];cols=len(xs)
        mesh=bpy.data.meshes.new(title); verts=[(x/100,-y/100,0) for x,y in coords]
        faces=[]
        for r in range(len(ys)-1):
            for col in range(cols-1):
                i=r*cols+col
                faces.extend(((i,i+cols,i+cols+1),(i,i+cols+1,i+1)))
        mesh.from_pydata(verts,[],faces);mesh.update()
        uv=mesh.uv_layers.new(name="Malowana postać")
        for loop in mesh.loops:
            x,y=coords[loop.vertex_index]; uv.data[loop.index].uv=(x/width,1-y/height)
        actor=bpy.data.objects.new(symbol,mesh);scene.collection.objects.link(actor);mesh.materials.append(material)
        base=actor.shape_key_add(name="Spoczynek")
        keys=[]
        for ch,values in enumerate(curves):
            key=actor.shape_key_add(name=("Oddech","Skręt głowy","Pochylenie głowy","Tupnięcie" if symbol=="Eldrin" else "Moneta")[ch])
            key.slider_min=-1
            for i,(x,y) in enumerate(coords):
                dx,dy=shape(x,y)[ch]; key.data[i].co=((x+dx)/100,-(y+dy)/100,0)
            for sec,value in values:
                key.value=value;key.keyframe_insert(data_path="value",frame=1+sec*AUTHOR_FPS)
            keys.append(key)
        action=mesh.shape_keys.animation_data.action
        channels={curve.data_path:curve for lay in action.layers for strip in lay.strips for bag in strip.channelbags for curve in bag.fcurves}
        for curve in channels.values():
            for k in curve.keyframe_points:k.handle_left_type=k.handle_right_type="AUTO_CLAMPED"
        frames=[tuple(round(127*channels[key.path_from_id("value")].evaluate(f)) for key in keys) for f in range(1,count+1)]
        assert frames[0]==frames[-1]==(0,0,0,0)
        offsets=[]
        for i in range(len(coords)):
            row=[]
            for key in keys:
                d=key.data[i].co-base.data[i].co
                row.extend([round(100*units*d.x),round(-100*units*d.y)])
            offsets.append(row)
        assert max(abs(v) for row in offsets for v in row)<128
        reach=max(sum(abs(row[j+k]) for j in (0,2,4,6))/units for row in offsets for k in (0,1))+1
        # Preserve UV order for exact hit testing on the same triangles as the painting.
        import numpy as np
        w=np.asarray(frames)/127.; d=np.asarray(offsets).reshape(len(coords),4,2)/units
        p=np.array(coords)[None,:,:]+np.einsum("fc,vck->fvk",w,d)
        tri=np.asarray(faces);a=p[:,tri[:,1]]-p[:,tri[:,0]];b=p[:,tri[:,2]]-p[:,tri[:,0]]
        areas=a[:,:,0]*b[:,:,1]-a[:,:,1]*b[:,:,0]
        assert np.all(areas<0)
        cam_data=bpy.data.cameras.new(title);cam_data.type="ORTHO";cam_data.ortho_scale=height/100
        camera=bpy.data.objects.new("Kamera | "+symbol,cam_data);scene.collection.objects.link(camera)
        camera.location=(width/200,-height/200,5);scene.camera=camera
        scene.render.resolution_x=width;scene.render.resolution_y=height;scene.render.resolution_percentage=100
        scene.render.film_transparent=True;scene.view_settings.view_transform="Standard";scene.frame_set(1)
        lines += [f"inline constexpr short {symbol}X[]={{"+",".join(map(str,xs))+"};",
                  f"inline constexpr short {symbol}Y[]={{"+",".join(map(str,ys))+"};",
                  f"inline constexpr Shape {symbol}Shapes[]={{"]
        lines += [" {{"+",".join(map(str,row))+"}}," for row in offsets]
        lines += ["};",f"inline constexpr Frame {symbol}Frames[]={{"]
        lines += [" {{"+",".join(map(str,f))+"}}," for f in frames]
        lines += ["};",f"inline constexpr Rig {symbol}={{{symbol}X,{symbol}Y,{symbol}Shapes,{symbol}Frames,{cols},{len(ys)},{count},{period:.3f}f,{reach:.3f}f}};"]
        scenes.add(scene);info[symbol]={"frames":count,"vertices":len(coords),"period":period,"minimum_relative_triangle_area":float((areas/areas[0]).min())}
    lines += [f"inline constexpr int MaxVertices={max(v['vertices'] for v in info.values())};","}",""]
    header.write_text("\n".join(lines),encoding="utf-8")
    bpy.data.libraries.write(str(project),scenes,fake_user=True,compress=True)
    return info
