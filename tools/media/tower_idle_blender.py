"""Eldrin's painted idle. Miron's jointed cutouts use atelier_blender.py."""

import math
from pathlib import Path

import bpy


def ease(a, b, x):
    t = min(1., max(0., (x-a)/(b-a)))
    return t*t*(3.-2.*t)


def eldrin_shapes(x, y):
    # One pivot for hood, face and beard. Let the collar and sleeve take up
    # the small motion, keeping the crystal, hand on staff and both feet fixed.
    free = ease(68+11*(1-ease(58,119,y)), 113, x)
    breath = free*(1-ease(155,306,y))
    neck = free*(1-ease(130,206,y))
    sleeve = free*(1-ease(.25,1,math.hypot((x-119)/99,(y-198)/87)))
    def pivot(angle):
        cx, cy = x-142, max(41,y)-139
        c, s = math.cos(angle)-1, math.sin(angle)
        return (neck*(cx*c-cy*s), neck*(cx*s+cy*c))
    return ((-.42*breath, -2.35*breath), pivot(.033),
            (-.85*neck, 1.65*neck), (-1.35*sleeve, -2.85*sleeve))


# Independent breath, glance, nod and open-hand accents.
ELDRIN = (
    [(0,0),(.38,0),(1.72,1),(3.50,-.18),(4.05,-.10),(5.60,.91),(7.52,-.22),(9.42,.97),(11.29,-.16),(12.9,.87),(14.6,0),(15,0)],
    [(0,0),(.9,0),(1.70,-.82),(2.65,-.88),(3.42,-.19),(4.34,0),(6.1,0),(6.85,.88),(7.9,.95),(8.87,.22),(9.48,0),(15,0)],
    [(0,0),(1.25,0),(2.04,-.35),(3.5,0),(6.46,0),(7.2,.46),(8.25,.39),(9.2,0),(12.1,0),(12.78,.74),(13.35,.72),(14.08,0),(15,0)],
    [(0,0),(2.87,0),(3.85,.97),(4.3,.91),(5.37,0),(9.63,0),(10.5,.84),(10.98,.8),(12.05,0),(15,0)])

# W sali głowa zajmuje zaledwie kilkanaście pikseli. Własny rytm gestów
# pozwala zachować delikatniejszą animację w zbliżeniach fabularnych.
def hall_shapes(x, y):
    free = ease(68, 146, x)
    chest = free * (1-ease(138, 343, y))
    head = (1-ease(127, 219, y))*ease(69, 150, x)
    arm = ease(68, 145, x)*(1-ease(146, 232, x))
    arm *= ease(62, 194, y)*(1-ease(203, 308, y))
    dx, dy = x-143, max(y,41)-134
    # Obrót kaptura razem z twarzą. Dłoń wspartej ręki nie zsuwa się z laski.
    return ((-1.6*chest, -5.9*chest),
            (head*(1.75-dy*.058),head*dx*.058),
            (-.9*head, 2.3*head),
            (-.45*arm,-6.7*arm))


HALL = (
    [(0,0),(.96,.95),(2.28,-.18),(3.48,1),(4.83,-.20),(6.13,.91),(7.54,-.22),(8.64,.83),(10,0)],
    [(0,0),(1.2,-.77),(1.88,-.81),(3.38,.26),(4.80,.93),(5.5,.9),(7.1,-.28),(7.85,-.37),(9,.19),(10,0)],
    [(0,0),(1.10,0),(1.73,.79),(2.3,.44),(3.5,0),(4.83,-.21),(6.35,.8),(6.83,.72),(8.35,0),(10,0)],
    [(0,0),(.95,.83),(1.44,.92),(2.56,-.19),(3.8,.26),(4.6,-.21),(5.82,.92),(6.33,.98),(7.48,-.17),(8.8,.26),(10,0)])


AUTHOR_FPS = 30
PLAYBACK_FPS = 36


def build(project, header, repo):
    project, header, repo = map(Path,(project, header, repo))
    if project.exists() or header.exists():
        raise FileExistsError("Use fresh master and export paths")
    configs = [
        ("Eldrin","Eldrin | oddech, spojrzenie i gest dłoni","assets/media/wieza-eldrina-ruch/eldrin.png",
         [0,42,68,79,91,105,121,139,157,179,204,233,256],
         [0,41,58,77,97,119,145,171,184,197,208,225,249,294,329,353,372,384,395,406,416],eldrin_shapes,ELDRIN)]
    configs.append(("HallEldrin","Eldrin | Sala Przybycia",*configs[0][2:5],hall_shapes,HALL))
    units = 12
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
            key=actor.shape_key_add(name=("Oddech","Skręt głowy","Skinienie","Gest dłoni")[ch])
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
        # Bound local stretching in every baked pose, including shear that
        # would be invisible in an area-only check.
        edges=np.stack((a,b),axis=-1)
        stretch=np.linalg.svd(edges@np.linalg.inv(edges[0]),compute_uv=False)
        assert stretch.min()>.84 and stretch.max()<1.16, (stretch.min(),stretch.max())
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
        scenes.add(scene);info[symbol]={"frames":count,"vertices":len(coords),"period":period,"minimum_relative_triangle_area":float((areas/areas[0]).min()),
                                       "local_scale":[float(stretch.min()),float(stretch.max())]}
    lines += [f"inline constexpr int MaxVertices={max(v['vertices'] for v in info.values())};","}",""]
    header.write_text("\n".join(lines),encoding="utf-8")
    bpy.data.libraries.write(str(project),scenes,fake_user=True,compress=True)
    return info
