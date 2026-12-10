"""Prepare permanent painted parts and their silhouette measurements for the ridge puppets."""
import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter
from scipy import ndimage as nd
from scipy.interpolate import PchipInterpolator

from eclipse_ridge_art import ora


CELL = 256
PAD = 5
SIZE = CELL - 2 * PAD
ROWS = 25
# Keep the texel density close in both axes of narrow parts. Mapping a 246 px
# square across a five-pixel horn forces distant mip levels along its full length.
SLOTS = [(246,120),(186,115),(168,132),(46,172),(58,172),(32,204),
         (222,144),(172,148),(83,80),(134,96),(20,105),(120,84),(117,97),(93,126),(38,27)]
BOXES = [(0, 0, 601, 450), (601, 0, 985, 450), (985, 0, 1536, 450),
         (20, 448, 508, 1024), (510, 448, 970, 1024), (988, 448, 1536, 1024)]


def bleed(im):
    a = np.array(im.convert("RGBA"))
    solid = a[:, :, 3] > 44
    y, x = nd.distance_transform_edt(~solid, return_distances=False, return_indices=True)
    a[~solid, :3] = a[y[~solid], x[~solid], :3]
    return Image.fromarray(a)


def largest(im):
    a = np.asarray(im)[:, :, 3]
    labels, n = nd.label(a > 48)
    if not n:
        raise ValueError("Empty cutout")
    core = labels == (1 + np.argmax(np.bincount(labels.ravel())[1:]))
    mask = nd.binary_dilation(core, iterations=3)
    data = np.array(im)
    data[:, :, 3] = np.where(mask, a, 0)
    result = Image.fromarray(data)
    return bleed(result.crop(result.getbbox()))


def resample(image, x, y):
    a = np.asarray(image)
    coords = np.broadcast_arrays(y, x)
    return np.stack([nd.map_coordinates(a[:, :, ch], coords, order=1, mode="nearest")
                     for ch in range(4)], axis=-1)


def bounds(image, yy):
    a = np.asarray(image)[:, :, 3]
    widths = []
    for row in a:
        xs = np.flatnonzero(row > 100)
        widths.append((xs[0], xs[-1]) if len(xs) else (np.nan, np.nan))
    b = np.array(widths)
    ok = np.isfinite(b[:, 0])
    return tuple(np.interp(yy, np.flatnonzero(ok), b[ok, j]) for j in (0, 1))


def profile(image, wrap, front=None, back=None):
    h, w = image.height, image.width
    v, u = np.mgrid[0:1:complex(SIZE), 0:1:complex(SIZE)]
    y = (2 + v * (h - 5))
    left, right = bounds(image, y[:, 0])
    if wrap:
        angle = u * 2 * np.pi - np.pi
        x = left[:, None] + (.5 + .47 * np.cos(angle)) * (right - left)[:, None]
    else:
        x = left[:, None] - 2 + u * (right - left + 4)[:, None]
    out = resample(image, x, y)
    if wrap:
        out[:, :, 3] = 255
        for ink,yaw in ((front,0),(back,np.pi)):
            if ink is None: continue
            at=(angle-yaw+np.pi)%(2*np.pi)-np.pi
            front_x = (ink.width - 1) * (.5 + .62 * np.sin(at))
            face = resample(ink, front_x, v * (ink.height - 1))
            t = np.clip((1.12 - np.abs(at)) / .34, 0, 1)
            t = (t*t*(3-2*t) * face[:, :, 3]/255)[:, :, None]
            out[:, :, :3] = (1-t)*out[:, :, :3] + t*face[:, :, :3]
    rows = np.linspace(2, h-3, ROWS)
    lo, hi = bounds(image, rows)
    shape = np.stack((lo / w, hi / w), axis=1)
    return Image.fromarray(out), shape


def horn(sheet):
    # Cross sections perpendicular to the painted horn keep each growth ring in place.
    points = np.array([(1449,315),(1432,265),(1403,211),(1355,161),(1298,132),
                       (1222,119),(1154,127),(1094,153),(1051,195),(1025,244)])
    knots = np.r_[0, np.cumsum(np.linalg.norm(np.diff(points,axis=0),axis=1))]
    curve = PchipInterpolator(knots/knots[-1], points, axis=0)
    v = np.linspace(0,1,SIZE)
    p = curve(v)
    d = curve.derivative()(v)
    normal = np.column_stack((-d[:,1],d[:,0])) / np.linalg.norm(d,axis=1)[:,None]
    ofs = np.linspace(-84,84,255)
    xy = p[:,None,:]+normal[:,None,:]*ofs[None,:,None]
    mask = resample(sheet,xy[:,:,0],xy[:,:,1])[:,:,3]>90
    span = []
    for row in mask:
        indices = np.flatnonzero(row)
        span.append((ofs[indices[0]]-1,ofs[indices[-1]]+1) if len(indices) else (-1,1))
    lo,hi=np.array(span).T
    offset=lo[:,None]+(hi-lo)[:,None]*np.linspace(0,1,SIZE)
    xy=p[:,None,:]+normal[:,None,:]*offset[:,:,None]
    widths=np.interp(np.linspace(0,1,ROWS),v,(hi-lo)/max(hi-lo))
    return Image.fromarray(resample(sheet,xy[:,:,0],xy[:,:,1])), widths


def wing_cut(source, polygon, rect):
    stencil = Image.new("L", source.size)
    ImageDraw.Draw(stencil).polygon(polygon,fill=255)
    part = source.copy()
    part.putalpha(Image.fromarray(np.minimum(np.asarray(stencil), np.asarray(source)[:,:,3])))
    part = bleed(part.crop(rect))
    return part.resize((SIZE,SIZE), Image.Resampling.LANCZOS)


def clean_fine_edges(image, model, proof):
    """Keep the original opaque illustration. Suppress isolated matte on fine cut edges."""
    import onnxruntime as rt
    gray=Image.new("RGBA",image.size,(110,110,110,255))
    gray.alpha_composite(image)
    sample=np.asarray(gray.convert("RGB").resize((1024,1024),Image.Resampling.LANCZOS),dtype=np.float32)/255
    sample=(sample-np.array([.485,.456,.406],dtype=np.float32))/np.array([.229,.224,.225],dtype=np.float32)
    options=rt.SessionOptions()
    options.intra_op_num_threads=3
    session=rt.InferenceSession(str(model),options,providers=["CPUExecutionProvider"])
    mask=session.run(None,{session.get_inputs()[0].name:sample.transpose(2,0,1)[None]})[0].squeeze()
    if mask.min()<0 or mask.max()>1: mask=1/(1+np.exp(-np.clip(mask,-50,50)))
    result=Image.fromarray((mask*255).astype("uint8")).resize(image.size,Image.Resampling.LANCZOS)
    result.save(proof)
    data=np.array(image)
    alpha=data[:,:,3]
    keep=np.minimum(1,np.asarray(result)/95+alpha/135)
    data[:,:,3]=(alpha*keep).astype(np.uint8)
    return Image.fromarray(data)


def main(args):
    art = args.art
    plate = Image.open(art/"czesci-kozioroga.png").convert("RGBA")
    ibex=Image.open(args.moth.with_name("koziorog-master.png")).convert("RGBA")
    front=ibex.crop((197,126,322,251))
    chest=ibex.crop((179,239,343,328))
    # Both patches are safely inside the painted animal (outside was a light matte).
    back=ibex.crop((723,697,811,795))
    wool, head, _, fore, hind, nape = [largest(plate.crop(b)) for b in BOXES]
    # The eyes will each have a single physical attachment on the skull.
    # Heal only the pupil and eyelids in the underlying cheek material.
    def cover_eye(im,cx,cy,rx,ry):
        x,y=np.meshgrid(np.arange(im.width),np.arange(im.height))
        weight=np.clip(1.7-(np.square((x-cx)/rx)+np.square((y-cy)/ry)),0,1)[:,:,None]
        data=np.asarray(im)
        patch=data[np.clip(y+round(ry*2.7),0,im.height-1),np.clip(x-round(rx*.55),0,im.width-1)]
        return Image.fromarray((data*(1-weight)+patch*weight).astype("uint8"))
    head=cover_eye(head,head.width*.642,head.height*.31,head.width*.055,head.height*.045)
    front=cover_eye(cover_eye(front,36,43,9,7),91,43,9,7)
    parts=[]; measurements={}
    def part(name, im):
        i=len(parts);im=im.convert("RGBa").resize(SLOTS[i],Image.Resampling.LANCZOS).convert("RGBA")
        # Restore fine pigment contrast after projection. Preserve the antialiased matte.
        alpha=im.getchannel("A")
        im=im.convert("RGB").filter(ImageFilter.UnsharpMask(radius=1.25,percent=104,threshold=2)).convert("RGBA")
        im.putalpha(alpha)
        parts.append((name,im,PAD+(i%4)*CELL,PAD+(i//4)*CELL))
    for name, im, wrap, face, backpatch in (("Barrel",wool,True,chest,back),("Skull",head,True,front,None),
                                  ("Neck",nape,True,chest,None),("Foreleg",fore,False,None,None),("Hindleg",hind,False,None,None)):
        skin, shape = profile(im,wrap,face,backpatch)
        part(name,skin);measurements[name]=shape
    curved,width=horn(plate);part("Horn",curved)
    moth=Image.open(args.moth).crop((0,0,510,512)).convert("RGBa").resize((448,450),Image.Resampling.LANCZOS).convert("RGBA")
    if args.birefnet_model:
        moth=clean_fine_edges(moth,args.birefnet_model,art/"matte-cma-birefnet.png")
    part("Forewing",wing_cut(moth,[(0,86),(46,81),(79,87),(111,101),(140,118),(169,140),(192,161),(207,170),(208,183),(200,194),(184,201),(129,209),(83,214),(41,203),(0,164)],(7,84,212,214)))
    part("Hindwing",wing_cut(moth,[(46,245),(75,222),(130,212),(181,205),(201,194),(207,199),(196,240),(177,287),(151,318),(121,333),(75,324),(45,280)],(44,194,205,329)))
    part("Antenna",wing_cut(moth,[(149,111),(175,111),(206,132),(219,155),(225,184),(220,191),(212,172),(201,157),(178,139),(151,125)],(149,112,226,191)))
    body = wing_cut(moth,[(233,158),(248,159),(259,169),(268,192),(261,212),(251,232),(246,264),(234,295),(221,275),(214,239),(205,216),(202,194),(210,170),(220,163)],(201,157,269,296))
    # Use moth facial details on the front and the original dorsal fuzz behind the head.
    fur = bleed(moth.crop((214,164,255,194))).resize((105,200), Image.Resampling.LANCZOS)
    skin, _ = profile(fur,True,body)
    part("MothBody",skin)
    part("MothLeg",wing_cut(moth,[(208,238),(215,238),(215,252),(208,282),(208,294),(220,350),(218,358),(211,341),(201,299),(198,285),(203,257)],(197,235,222,359)))
    mask=bleed(moth.crop((211,182,258,229)))
    head_skin,_=profile(fur,True,mask);part("MothHead",head_skin)
    abdomen=bleed(moth.crop((221,222,247,275)))
    abdomen_skin,_=profile(abdomen,True,abdomen);part("MothAbdomen",abdomen_skin)
    part("ThroatTuft",nape)
    eye=plate.crop((807,177,842,202))
    yy,xx=np.mgrid[-1:1:complex(eye.height),-1:1:complex(eye.width)]
    eye.putalpha(Image.fromarray((255*np.clip((1-xx*xx-yy*yy)*3.2,0,1)).astype("uint8")))
    part("AmberEye",eye)
    ora(art/(args.master_name+".ora"),(1024,1024),parts)
    header=["#pragma once","namespace ridge_shapes {",f"constexpr int Rows={ROWS};"]
    header.append("constexpr int Slots[][2]={"+",".join("{%d,%d}"%s for s in SLOTS)+"};")
    for name,shape in measurements.items():
        rows=",".join("{%.5ff,%.5ff}"%tuple(row) for row in shape)
        header.append(f"constexpr float {name}[Rows][2]={{"+rows+"};")
    header.append("constexpr float Horn[Rows]={"+",".join("%.5ff"%w for w in width)+"};\n}")
    args.header.write_text("\n".join(header)+"\n", encoding="utf-8")


if __name__=="__main__":
    parser=argparse.ArgumentParser()
    for key in ("art","moth","header"): parser.add_argument(key,type=Path)
    parser.add_argument("--birefnet-model",type=Path)
    parser.add_argument("--master-name",default="Czesci-stale")
    main(parser.parse_args())
