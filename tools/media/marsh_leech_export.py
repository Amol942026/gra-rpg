"""Export the Blender-authored leech as rigid cutouts and cyclic pose keys."""
import json
import struct
from pathlib import Path
from time import perf_counter

import bpy
import numpy as np


BEARINGS = 128
PHASES = 24


def corners(piece):
    return piece.xy[[0,-1,-1,0],[0,0,-1,-1]]


def transform(quad):
    at = quad.mean(axis=0)
    edge = quad[3]-quad[0]
    axis = edge/np.linalg.norm(edge)
    return at, axis


def owner(piece):
    return 19 if piece.label.startswith("03 ") else int(piece.label.rsplit(" ",1)[-1])


def preview_poses(rig, path, frames):
    if not path.is_file():
        return [rig.frame(1, i*BEARINGS/frames, (i*7/frames)%1.) for i in range(frames)]
    rows=np.loadtxt(path,delimiter=",")
    poses=[]
    for row in rows:
        facing,phase=row[:2]
        joints=row[2:].reshape(19,3)
        pose=rig.frame(1,facing,phase)
        ring_poses=[rig.frame(1,heading,phase) for heading,_,_ in joints]
        for i,piece in enumerate(pose.parts):
            index=owner(piece)
            if index==19:
                continue
            _,x,y=joints[index]
            curved=ring_poses[index].parts[i]
            curved.xy=curved.xy+np.array((x,y))/rig.LEECH_ACTOR_SCALE
            pose.parts[i]=curved
        poses.append(pose)
    return poses


def run(repo, master, output):
    from marsh_compass_blender import load_script, paint_material, planar_master, layer_stack

    repo, master, output = Path(repo), Path(master), Path(output)
    rig = load_script(repo, "marsh_compass_rig")
    layout = json.loads((output/"paint-boxes.json").read_text())
    names = list(layout)
    origin = rig.frame(1, 0)
    count = len(origin.parts)
    slots = layer_stack(origin)
    header = bytearray(struct.pack("<4s4H", b"MLC2", count, BEARINGS, PHASES, len(names)))
    for box in layout.values():
        header.extend(struct.pack("<4H", *box))
    reference = []
    for index, piece in enumerate(origin.parts):
        quad = corners(piece)
        at, (c,s) = transform(quad)
        local = (quad-at) @ np.array(((c,-s),(s,c)))
        a,b,_ = slots[index]
        header.extend(struct.pack("<9f4H", *local.ravel(), piece.shade, names.index(piece.paint), a, b, owner(piece)))
        reference.append(local)
    start = perf_counter()
    keys = np.empty((BEARINGS,PHASES,count,7), dtype="<f4")
    for bearing in range(BEARINGS):
        for phase in range(PHASES):
            pose = rig.frame(1, bearing, phase/PHASES)
            for j,piece in enumerate(pose.parts):
                quad = corners(piece)
                at,(c,s) = transform(quad)
                local = (quad-at) @ np.array(((c,-s),(s,c)))
                if not np.allclose(local,reference[j],rtol=0,atol=.001):
                    raise ValueError(f"Distorted leech plate {bearing}/{phase}/{j}")
                keys[bearing,phase,j] = (*at,c,s,*piece.clip)
    (output/"leech-crawl.bin").write_bytes(header+keys.tobytes())
    export_seconds = perf_counter()-start

    brushes = {}
    for name in names:
        image = bpy.data.images.load(str(master/"parts"/f"{name}.png"), check_existing=False)
        image.pack()
        brushes[name] = (image,None,paint_material(image))
    poses = preview_poses(rig,output/"trail.csv",144)
    scene = planar_master(rig,poses,1,brushes,master,np.zeros(len(poses)),[layer_stack(pose) for pose in poses])
    scene.name = "Pijawka | pełzanie po łuku"
    scene.render.fps = len(poses)//4
    scene.render.engine = "BLENDER_EEVEE"
    scene.camera.location.x = 0.
    scene.camera.location.y = 0.
    scene.camera.data.ortho_scale = 240.
    scene.render.resolution_x = 720
    scene.render.resolution_y = 522
    scene.render.resolution_percentage = 65
    bpy.data.libraries.write(str(master/"Pijawka-chwyt.blend"),{scene},compress=True,fake_user=True)
    bpy.context.window.scene = scene
    start = perf_counter()
    for frame in (1,len(poses)//4+1,len(poses)//2+1,len(poses)*5//8+1,len(poses)*3//4+1):
        scene.frame_set(frame)
        scene.render.filepath = str(master/f"kontrola-{frame:03}.png")
        bpy.ops.render.render(write_still=True,scene=scene.name)
    return {"bearing_keys":BEARINGS,"phase_keys":PHASES,"parts":count,
            "export_seconds":round(export_seconds,3),"render_seconds":round(perf_counter()-start,3)}
