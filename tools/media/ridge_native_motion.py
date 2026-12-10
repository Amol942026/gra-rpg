"""Editable 2D Blender deformation cages and sampled animations of the two ridge residents."""
import math
from pathlib import Path

import bpy
from forest_squirrel_blender import camera_for

GRID=16
CHANNELS=5
HOOF_X=((65,82,111,130),(58,79,109,132),(23,60,102,146),(50,77,104,125),(51,67,82,100))
THORAX=(95,112,139,112,95)
IBEX_KEYS=((1,(0,0,.72,0,0)),(5,(.77,0,.31,0,0)),(9,(1,0,0,0,0)),
           (13,(.65,.58,0,0,0)),(17,(0,.92,0,0,0)),(21,(-.75,.39,0,0,0)),
           (25,(-1,0,0,0,0)),(29,(-.63,0,.47,0,0)),(33,(0,0,.72,0,0)))
MOTH_KEYS=((1,(-.43,.10,.55,0,0)),(5,(-1,.43,.06,0,0)),(9,(-.70,.57,-.46,0,0)),
           (14,(.18,.03,-.83,0,0)),(18,(.96,-.45,-.58,0,0)),(22,(.74,-.58,-.06,0,0)),
           (27,(.29,-.37,.54,0,0)),(33,(-.43,.10,.55,0,0)))


def ease(t):
    t=max(0,min(1,t))
    return t*t*(3-2*t)


def offsets(moth,view,x,y):
    side=math.sin(view*math.pi/4)
    if not moth:
        roots=HOOF_X[view]
        weights=[math.exp(-((x-r)/11.5)**2) for r in roots]
        w=sum(weights)+.0001
        leads=(weights[0]+weights[2])/w
        swing=(2*leads-1)*ease((y-102)/65)
        fore=ease((x-78)/57) if view not in (0,4) else 1
        head=ease((116-y)/56)*(.36+.64*fore)
        return ((swing*(7+11*side),swing*(4.7-3*side)),(0,-12*leads*ease((y-109)/58)),
                (0,-12*(1-leads)*ease((y-109)/58)),(head*(4+9*side),head*(15+6*fore)),
                ((96-x)*.12*ease((y-85)/88),-24*ease((y-85)/89)+8*head))
    root=THORAX[view]
    dist=min(1,abs(x-root)/84)
    membrane=ease((abs(x-root)-9)/71)*(1-.59*ease((y-117)/35))
    sign=-1 if x<root else 1
    wing=membrane*(.7+.3*dist)
    return ((-sign*12*wing,-33*wing),(-sign*4*wing,13*wing*ease((y-45)/65)),
            (2*math.sin(y*.023)*ease((y-57)/57),3*ease((y-69)/60)),
            (sign*8*wing,-13*wing+3*(1-wing)),(-sign*24*wing,22*wing))


def build(sources,out):
    sources,out=Path(sources),Path(out)
    out.mkdir(exist_ok=True,parents=True)
    scene=bpy.data.scenes.new("Grań Zaćmienia — studium ruchu 2D")
    camera_for(scene,960,384)
    scene.render.fps=30
    scene.frame_start,scene.frame_end=1,101
    all_deltas=[]
    all_weights=[]
    for kind,stem in enumerate(("koziorog","cma")):
        image=bpy.data.images.load(str(sources/(stem+".png")),check_existing=False)
        image.pack()
        material=bpy.data.materials.new(stem)
        material.use_nodes=True
        nodes=material.node_tree.nodes
        nodes.clear()
        tex=nodes.new("ShaderNodeTexImage");tex.image=image
        col=nodes.new("ShaderNodeEmission");trans=nodes.new("ShaderNodeBsdfTransparent")
        mix=nodes.new("ShaderNodeMixShader");end=nodes.new("ShaderNodeOutputMaterial")
        for src,dst in ((tex.outputs["Color"],col.inputs["Color"]),(tex.outputs["Alpha"],mix.inputs[0]),
                        (trans.outputs[0],mix.inputs[1]),(col.outputs[0],mix.inputs[2]),(mix.outputs[0],end.inputs[0])):
            material.node_tree.links.new(src,dst)
        material.surface_render_method="BLENDED"
        keys=MOTH_KEYS if kind else IBEX_KEYS
        action=((41,(0,0,0,0,0)),(49,(0,0,0,.64,0)),(55,(0,0,0,1,0)),
                (58,(0,0,0,-.35,0)),(65,(0,0,0,0,0)),(72,(0,0,0,0,0)),
                (77,(0,0,0,-.32,.08)),(88,(0,0,0,.30,.83)),(96,(0,0,0,.10,1)),(101,(0,0,0,.10,1)))
        for v in range(5):
            step=192/GRID
            coords=[(i*step,-j*step,0) for j in range(GRID+1) for i in range(GRID+1)]
            faces=[(q,q+GRID+1,q+GRID+2,q+1) for j in range(GRID) for i in range(GRID) for q in (j*(GRID+1)+i,)]
            mesh=bpy.data.meshes.new(stem+" kierunek "+str(v))
            mesh.from_pydata(coords,[],faces);mesh.update()
            obj=bpy.data.objects.new(mesh.name,mesh);scene.collection.objects.link(obj)
            obj.location=(v*192,-kind*192,0);mesh.materials.append(material)
            uv=mesh.uv_layers.new()
            for loop in mesh.loops:
                x,y,_=coords[loop.vertex_index]
                uv.data[loop.index].uv=((v%3+x/192)/3,1-(v//3-y/192)/2)
            obj.shape_key_add(name="Spoczynek")
            labels=("Rozpiętość","Lotki tylne","Odwłok","Uwolnienie pyłu","Opadanie") if kind else (
                    "Wykrok","Krok przekątny A","Krok przekątny B","Uderzenie rogami","Ugięcie nóg")
            shapes=[obj.shape_key_add(name=s) for s in labels]
            for shape in shapes:shape.slider_min=-1.0
            for index,(x,y,z) in enumerate(coords):
                vertex=[]
                for shape,(dx,dy) in zip(shapes,offsets(kind,v,x,-y)):
                    shape.data[index].co=(x+dx,y-dy,z)
                    baked=shape.data[index].co
                    vertex.extend((round((baked.x-x)*2),round((y-baked.y)*2)))
                assert max(abs(value) for value in vertex)<128
                all_deltas.append(vertex)
            for frame,values in keys+action:
                for i,shape in enumerate(shapes):
                    shape.value=values[i]
                    shape.keyframe_insert(data_path="value",frame=frame)
            if v==0:
                animator=obj.data.shape_keys.animation_data
                curves=animator.action.layers[0].strips[0].channelbag(animator.action_slot).fcurves
                channels=[curves.find(shape.path_from_id("value")) for shape in shapes]
                start=len(all_weights)
                for frame in list(range(1,34))+list(range(41,66))+list(range(72,102)):
                    all_weights.append([round(channel.evaluate(frame)*100) for channel in channels])
                assert len(set(tuple(row) for row in all_weights[start:start+33]))>=20
    for name,frame in (("Chód i lot",1),("Atak",41),("Śmierć",72),("Osiadanie",96)):
        scene.timeline_markers.new(name,frame=frame)
    scene.frame_set(9)
    bpy.data.libraries.write(str(out/"Bestie-Grani.blend"),{scene},fake_user=True,compress=True)
    def array(name,rows,n):
        body=["{"+",".join(str(v) for v in row)+"}" for row in rows]
        lines=[",".join(body[i:i+8]) for i in range(0,len(body),8)]
        return f"inline constexpr signed char {name}[][{n}]={{\n"+",\n".join(lines)+"\n};\n"
    (out/"ridge_native_motion.hpp").write_text("#pragma once\nnamespace ridge_motion {\ninline constexpr int Grid=16;\n"+
         array("Offsets",all_deltas,10)+array("Weights",all_weights,5)+"}\n",encoding="ascii")
    return len(all_deltas),len(all_weights)
