"""Cut rigid hind-leg parts from the painted Ropucha and export its front half."""
from argparse import ArgumentParser
import hashlib
import json
from pathlib import Path

import numpy as np
from PIL import Image
from scipy import ndimage

from marsh_layered_turn import ToadTurn, piece
from marsh_rebuild_paint import complete_paint, keys
from marsh_surface_paint import sample
from marsh_view_pack import pack_species
from wanderer_paints import write_ora


# Each part uses the same local pivot. Only eight pixels overlap at either end.
CELL = (40, 48)
PIVOT = (20, 14)
DENSITY = 2
PARTS = (
    ("Udo", (43,61), (59,69), [(30,59),(35,55),(47,54),(56,57),(63,64),
                              (65,70),(61,75),(51,76),(38,72),(31,67)]),
    ("Podudzie", (57,69), (38,79), [(54,64),(61,65),(65,70),(60,76),
                                    (49,82),(41,86),(32,86),(29,81),(33,75),(42,69)]),
    ("Stopa", (42,82), (57,87), [(32,80),(37,75),(46,77),(51,80),(61,83),
                                 (66,86),(65,91),(57,91),(48,90),(36,90),(32,85)]),
)
FOREPARTS = (
    ("Ramię", (85,64), (83,75), [(78,63),(80,59),(87,59),(92,64),
                                (92,71),(89,78),(82,80),(77,74)]),
    ("Przedramię", (83,75), (94,85), [(79,69),(85,69),(90,74),(97,82),
                                     (99,86),(93,90),(87,86),(81,82),(78,76)]),
    ("Przednia łapa", (94,85), (107,89), [(88,81),(95,81),(102,82),(106,84),
                                          (111,87),(111,91),(98,92),(91,90),(87,87)]),
)


def limb_atlas(source, layer_dir, parts=PARTS, title="Ropucha-tylne-nogi"):
    width,height=(n*DENSITY for n in CELL)
    atlas=Image.new("RGBA",(width*len(parts),height))
    y,x=(np.indices((height,width),dtype="f4")+.5)/DENSITY-.5
    layers=[]
    for i,(name,start,end,polygon) in enumerate(parts):
        # The paint is sampled once in a local bone frame. Runtime quads use
        # these original coordinates directly, at unit scale.
        high=3
        points=[tuple(high*n for n in p) for p in polygon]
        image,_=piece(source,points,tuple(high*n for n in start))
        along=np.subtract(end,start).astype("f4")
        along/=np.linalg.norm(along)
        across=np.array((along[1],-along[0]))
        xx=start[0]+(x-PIVOT[0])*across[0]+(y-PIVOT[1])*along[0]
        yy=start[1]+(x-PIVOT[0])*across[1]+(y-PIVOT[1])*along[1]
        pixels=sample(image,(high*yy,high*xx)).transpose(1,2,0)
        a=pixels[...,3:4]
        color=np.divide(pixels[...,:3],a,out=np.zeros_like(pixels[...,:3]),where=a>.0001)
        rgba=np.clip(np.rint(np.dstack((color,a*255))),0,255).astype("u1")
        painted=Image.fromarray(rgba)
        atlas.paste(painted,(i*width,0))
        painted.save(layer_dir/f"{name}.png")
        layer=Image.new("RGBA",atlas.size)
        layer.paste(painted,(i*width,0))
        layers.append((name,layer))
    write_ora(layer_dir/f"{title}.ora",layers,title)
    return atlas


def dorsal_layer_atlas(paint,original,layer_dir,outline,origin,tangent,across,names,filename):
    """Register a painted paw on a ground-oriented plane around its joint."""
    high=3
    image,_=piece(paint,[(high*x,high*y) for x,y in outline],tuple(high*v for v in origin))
    w,h=(value*DENSITY for value in CELL)
    y,x=(np.indices((h,w),dtype="f4")+.5)/DENSITY-.5
    dx,dy=x-PIVOT[0],y-PIVOT[1]
    xx=origin[0]+dx*across[0]+dy*tangent[0]
    yy=origin[1]+dx*across[1]+dy*tangent[1]
    pixels=sample(image,(high*yy,high*xx)).transpose(1,2,0)
    alpha=pixels[...,3:4]
    color=np.divide(pixels[...,:3],alpha,out=np.zeros_like(pixels[...,:3]),where=alpha>.0001)
    rgba=np.clip(np.rint(np.dstack((color,alpha*255))),0,255).astype("u1")
    rgba[...,3]=complete_paint(rgba)
    rgb=rgba[...,:3].astype("i2")
    fringe=(rgb[...,0]-rgb[...,1]>41)|(rgb[...,1]-rgb[...,2]>45)
    clean=(rgba[...,3]>220)&~fringe
    edge=(rgba[...,3]>0)&((rgba[...,3]<165)|fringe)
    indices=ndimage.distance_transform_edt(~clean,return_distances=False,return_indices=True)
    rgba[edge,:3]=rgba[indices[0,edge],indices[1,edge],:3]
    paw=Image.fromarray(rgba)
    atlas=original.copy()
    atlas.paste(paw,(2*w,0))
    layers=[]
    for i,name in enumerate(names):
        layer=Image.new("RGBA",atlas.size)
        layer.paste(atlas.crop((i*w,0,(i+1)*w,h)),(i*w,0))
        layers.append((name,layer))
    write_ora(layer_dir/filename,layers,"Ropucha — "+names[-1].lower())
    return atlas


def front_dorsal_atlas(source,original,layer_dir):
    front=keys(source,0,scale=3)[2]
    outline=((85,76),(98,76),(101,80),(104,85),(104,89),(96,92),
             (89,92),(86,90),(81,90),(80,87),(85,82),(83,82),(81,80))
    return dorsal_layer_atlas(front,original,layer_dir,outline,(92,78),(0,.76),(1/.77,0),
                              ("Ramię","Przedramię","Grzbiet przedniej łapy"),"Ropucha-lapy-kierunkowe.ora")


def hind_dorsal_atlas(source,original,layer_dir):
    rear=keys(source,0,scale=3)[7]
    outline=((69,85),(73,82.5),(79,80),(85,79.5),(88,81),(88.5,85),(89.5,87.5),
             (87,89.5),(84,89.5),(82,92),(78,92),(75,90),(71,89),(68.5,87))
    return dorsal_layer_atlas(rear,original,layer_dir,outline,(73.5,85.5),(1.,-.025),(-.02,-.79),
                              ("Udo","Podudzie","Grzbiet tylnej łapy"),"Ropucha-tylne-grzbiety.ora")


def bake(source, output, layers, forelegs=False):
    views=keys(source,0)
    grid=np.indices(views[0].shape[:2],dtype="f4")
    actor=ToadTurn(views,grid)
    name="toad-chest" if forelegs else "toad-body"
    work=output/name
    frames=work/"0"
    frames.mkdir(parents=True,exist_ok=True)
    for index in range(512):
        image=actor.frame(index*360/512,rear=False,front_legs=not forelegs)
        image[...,3]=complete_paint(image)
        Image.fromarray(image).save(frames/f"{index:03}.png",compress_level=2)
    profile=keys(source,0,scale=3)[0]
    if forelegs:
        front=limb_atlas(profile,layers,FOREPARTS,"Ropucha-przednie-nogi")
        front.save(output/"toad-front.png")
        front_dorsal_atlas(source,front,layers).save(output/"toad-front-dorsal.png")
    else:
        hind=limb_atlas(profile,layers)
        hind.save(output/"toad-hind.png")
        hind_dorsal_atlas(source,hind,layers).save(output/"toad-hind-dorsal.png")
    packed=output/"packed"
    packed.mkdir(exist_ok=True)
    receipt=pack_species(work,packed,0)
    for record in receipt["pages"]:
        name=record["file"]
        record["file"]=name.replace("views","toad-chest" if forelegs else "toad-body")
        (packed/name).replace(packed/record["file"])
    index="toad-chest-0.bin" if forelegs else "toad-body-0.bin"
    (packed/"views-0.bin").replace(packed/index)
    receipt["original_paint_sha256"]=hashlib.sha256(source.read_bytes()).hexdigest()
    (output/"toad-paint-receipt.json").write_text(json.dumps(receipt,indent=2))


if __name__=="__main__":
    parser=ArgumentParser(description=__doc__)
    parser.add_argument("source",type=Path)
    parser.add_argument("output",type=Path)
    parser.add_argument("layers",type=Path)
    parser.add_argument("--forelegs",action="store_true")
    args=parser.parse_args()
    bake(args.source,args.output,args.layers,args.forelegs)
