"""Register painted alpine residents into half-turn and fall strips. Work in straight sRGB, with separate silhouette and colour fields."""
import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageOps
from scipy import ndimage as nd
from scipy.spatial import Delaunay
from skimage.registration import optical_flow_ilk

from eclipse_ridge_art import ora

N = 192
Y, X = np.mgrid[:N, :N].astype(np.float32)
PIX = np.stack((X.ravel(), Y.ravel()), axis=1)
BORDER = [(0, 0), (96, 0), (191, 0), (191, 96), (191, 191), (96, 191), (0, 191), (0, 96)]
GOAT_BOX = [(54, 25, 134, 179), (49, 26, 143, 178), (10, 17, 182, 179),
            (46, 17, 149, 179), (63, 18, 129, 179), (6, 104, 183, 179)]
# Corresponding near horn tip, horn arch, brow, eye, nose, withers, rump,
# rear knee / hoof, far hind hoof, near wrist / hoof, far fore hoof, brisket, flank.
GOAT = [
 [(60,46),(71,26),(88,56),(87,75),(96,97),(80,65),(67,87),(73,136),(79,176),(62,155),(112,132),(113,176),(128,155),(100,122),(75,111)],
 [(67,50),(84,29),(119,54),(127,73),(136,91),(101,66),(64,78),(67,133),(78,176),(53,149),(112,133),(127,176),(106,149),(115,114),(78,112)],
 [(85,51),(119,22),(155,55),(168,70),(176,84),(117,62),(42,76),(22,127),(22,173),(61,164),(103,133),(103,176),(145,170),(128,119),(63,112)],
 [(82,39),(101,20),(128,44),(140,62),(145,76),(115,64),(70,75),(68,135),(74,175),(52,165),(122,116),(122,151),(101,150),(119,108),(80,116)],
 [(74,39),(82,22),(86,45),(83,56),(88,64),(92,61),(77,83),(78,138),(78,174),(112,174),(119,120),(118,149),(72,148),(106,104),(80,113)]]
# Thorax, eye, tail, leading wing tip and shoulder on either side, the two
# ocelli, corners of the hind wings, tips of both antennae.
MOTH = [
 [(96,85),(99,80),(96,146),(8,46),(46,63),(184,46),(145,65),(56,109),(137,110),(39,138),(154,138),(67,54),(128,54)],
 [(119,86),(129,80),(82,141),(10,28),(53,52),(181,41),(150,66),(60,110),(138,105),(40,138),(147,124),(97,53),(142,54)],
 [(139,94),(156,91),(80,135),(39,26),(78,47),(131,57),(132,77),(82,105),(107,101),(53,127),(115,117),(132,60),(151,64)],
 [(109,74),(122,66),(92,118),(26,26),(62,41),(168,61),(145,73),(59,93),(113,112),(40,123),(94,149),(104,31),(162,30)],
 [(96,88),(96,65),(96,136),(8,62),(47,70),(182,62),(145,69),(59,118),(133,118),(37,145),(155,145),(67,47),(126,47)]]


def resize(image, wh):
    return image.convert("RGBa").resize(wh, Image.Resampling.LANCZOS).convert("RGBA")


def clean_goat(raw, mask):
    rgb = np.asarray(raw.convert("RGB"), np.float32)
    a = np.asarray(mask.convert("L").resize(raw.size, Image.Resampling.LANCZOS), np.float32) / 255
    valid = nd.binary_erosion(a > .94, iterations=2) & (rgb.min(2) < 198)
    idx = nd.distance_transform_edt(~valid, return_distances=False, return_indices=True)
    inner = rgb[tuple(idx)]
    # Estimate coverage of hair against the original white studio backdrop.
    direction = 255 - inner
    coverage = np.clip(np.sum((255-rgb)*direction, 2) / np.maximum(1, np.sum(direction**2, 2)), 0, 1)
    fringe = np.clip((nd.distance_transform_edt(a>.4)-1)/5, 0, 1)
    opacity = a * (fringe + (1-fringe)*coverage)
    colour = inner + (rgb-inner)*fringe[..., None]
    return Image.fromarray(np.dstack((colour, opacity*255)).clip(0,255).astype("uint8"))


def place(part, box):
    bbox = part.getchannel("A").point(lambda a: 255 if a>35 else 0).getbbox()
    x,y,r,b = box
    tile = Image.new("RGBA",(N,N))
    tile.paste(resize(part.crop(bbox),(r-x,b-y)),(x,y))
    return tile


def axial(im):
    # One shared centreline where the half-turn meets its reflected half.
    t = np.clip((X-92)/7,0,1)
    return Image.composite(ImageOps.mirror(im), im, Image.fromarray((t*255).astype("uint8")))


def sample(a,y,x):
    return nd.map_coordinates(a,(y,x),order=1,mode="nearest",prefilter=False)


def fields(im):
    rgba = np.asarray(im, np.float32)
    a = rgba[:,:,3]/255
    solid = a >= .50
    idx = nd.distance_transform_edt(a < .6,return_distances=False,return_indices=True)
    col = rgba[:,:,:3][tuple(idx)]
    dist = nd.distance_transform_edt(solid)-nd.distance_transform_edt(~solid)
    dist = np.where(np.abs(dist)<=1, (a-.5)*2, dist)
    return np.dstack((col,dist)).astype(np.float32)


def warped(src, points, dst):
    mesh = Delaunay(dst)
    tri = mesh.find_simplex(PIX).clip(min=0)
    transform = mesh.transform[tri]
    uv = np.einsum("ijk,ik->ij",transform[:,:2],PIX-transform[:,2])
    weights = np.column_stack((uv,1-uv.sum(axis=1)))
    xy = np.einsum("ij,ijk->ik",weights,points[mesh.simplices[tri]]).reshape(N,N,2)
    return np.stack([sample(layer,xy[:,:,1],xy[:,:,0]) for layer in src.transpose(2,0,1)],axis=2)


def guide(im):
    colour=im[:,:,:3] @ np.array([.25,.55,.2],np.float32)
    coverage=np.clip(im[:,:,3]+.5,0,1)
    return ((colour/255*.63+.31)*coverage).astype(np.float32)


def inbetweens(left,right,left_marks,right_marks,count):
    """Bidirectional registration in the coordinates of the projected anatomy."""
    la=np.float32(BORDER+list(left_marks));ra=np.float32(BORDER+list(right_marks))
    a,b=fields(left),fields(right)
    mid=(la+ra)*.5
    ma,mb=guide(warped(a,la,mid)),guide(warped(b,ra,mid))
    fwd=optical_flow_ilk(ma,mb,radius=6,num_warp=9,gaussian=True,prefilter=True)
    rev=optical_flow_ilk(mb,ma,radius=6,num_warp=9,gaussian=True,prefilter=True)
    # Bidirectional residuals handle internal patterns after the body landmarks line up.
    delta=np.clip((fwd-rev)*.5,-11,11)
    yield left
    for i in range(1,count):
        t=i/count;dest=(1-t)*la+t*ra
        aa,bb=warped(a,la,dest),warped(b,ra,dest)
        ds=warped(np.moveaxis(delta,0,2),mid,dest)
        ay,ax=Y-t*ds[:,:,0],X-t*ds[:,:,1]
        by,bx=Y+(1-t)*ds[:,:,0],X+(1-t)*ds[:,:,1]
        aa=np.stack([sample(v,ay,ax) for v in aa.transpose(2,0,1)],2)
        bb=np.stack([sample(v,by,bx) for v in bb.transpose(2,0,1)],2)
        dist=(1-t)*aa[:,:,3]+t*bb[:,:,3]
        # Give surface detail to the painted side whose material is still visible.
        wa=(1-t)*np.clip(aa[:,:,3]+2,.06,3);wb=t*np.clip(bb[:,:,3]+2,.06,3)
        colour=(aa[:,:,:3]*wa[...,None]+bb[:,:,:3]*wb[...,None])/(wa+wb)[...,None]
        # Two fractional texture lookups soften fine fur. Restore the registered
        # detail at intermediate exposures only; both painted keys stay intact.
        colour+=.84*(4*t*(1-t))*(colour-nd.gaussian_filter(colour,(.9,.9,0)))
        yield Image.fromarray(np.uint8(np.dstack((colour,np.clip(.5+dist*.75,0,1)*255)).clip(0,255)))
    yield right


def death_marks(kind,stage):
    # Anatomical landmarks in the silhouette space of the three folded drawings.
    if kind=="koziorog":
        rows=[
         [(104,44),(133,25),(153,56),(163,75),(169,90),(113,58),(51,56),(27,123),(26,174),(56,172),(105,149),(112,172),(130,166),(141,119),(68,110)],
         [(97,89),(133,69),(158,100),(169,123),(177,141),(114,98),(48,99),(30,148),(62,173),(83,173),(116,151),(126,172),(143,165),(141,137),(75,134)],
         [(104,115),(137,106),(160,130),(162,145),(172,155),(119,118),(50,116),(24,146),(14,165),(34,175),(88,157),(80,170),(112,164),(137,150),(66,139)]]
    else:
        rows=[
         [(132,119),(153,115),(75,145),(61,28),(83,49),(67,75),(99,91),(81,121),(96,114),(47,148),(99,140),(133,77),(153,91)],
         [(132,147),(148,145),(73,159),(100,71),(113,91),(66,128),(97,126),(69,155),(105,134),(31,163),(96,151),(148,127),(166,136)],
         [(138,146),(159,145),(73,161),(61,49),(76,78),(52,107),(81,119),(63,156),(94,124),(19,167),(96,150),(173,136),(183,150)]]
    return rows[stage]


def build(previous,out):
    sheet=Image.open(out/"fazy-upadku.png").convert("RGBA")
    raw=Image.open(previous/"koziorog-master.png").convert("RGBA")
    for kind,marks in (("koziorog",GOAT),("cma",MOTH)):
        atlas=Image.open(previous/(kind+".png")).convert("RGBA");cells=[]
        for i in range(6):
            if kind=="koziorog":
                cuts=(0,505,989,1536);top=i//3*512
                part=raw.crop((cuts[i%3],top,cuts[i%3+1],top+512))
                part=clean_goat(part,Image.open(out/f"maska-{i}.png"))
                im=place(part,GOAT_BOX[i])
            else:
                x=i%3*N;y=i//3*N;im=atlas.crop((x,y,x+N,y+N))
                if i==5:im=ImageOps.mirror(im)
            cells.append(axial(im) if i in (0,4) else im)
        poses=[]
        turn_marks=marks
        if kind=="koziorog":
            # At a three-quarter view the foreground hind leg crosses the other
            # hind leg. Register the visible contours in screen order at that
            # instant; reversing their order folds a triangle through the hoof.
            legs=[
             [(66,118,63,140,62,151),(82,126,80,152,80,175),(108,126,110,152,112,175),(124,118,126,140,129,152)],
             [(58,113,55,135,55,151),(79,124,78,149,78,175),(96,117,95,137,94,152),(117,119,119,147,126,175)],
             [(38,117,22,146,23,173),(61,119,52,143,62,164),(108,119,100,148,104,176),(131,117,132,147,145,168)],
             [(59,116,54,143,54,164),(85,117,80,149,79,175),(105,111,103,135,102,149),(127,105,126,127,124,146)],
             [(76,117,75,140,74,164),(84,123,83,147,81,170),(108,123,109,147,111,170),(116,117,117,141,118,164)]]
            turn_marks=[row[:7]+row[13:]+[(leg[j],leg[j+1]) for leg in ls for j in (0,2,4)]
                        for row,ls in zip(marks,legs)]
        for i in range(4):
            frames=list(inbetweens(cells[i],cells[i+1],turn_marks[i],turn_marks[i+1],12))
            poses.extend(frames if not poses else frames[1:])
        w,h=sheet.size; y=0 if kind=="koziorog" else h//2
        boxes=([(12,51,180,179),(10,81,181,179)] if kind=="koziorog" else [(29,27,166,172),(22,67,179,179)])
        falling=[cells[2]]+[place(sheet.crop((j*w//2,y,(j+1)*w//2,y+h//2)),boxes[j]) for j in range(2)]+[cells[5]]
        anchors=[marks[2]]+[death_marks(kind,j) for j in range(3)]
        for i,n in enumerate((14,15,11)):
            frames=list(inbetweens(falling[i],falling[i+1],anchors[i],anchors[i+1],n))
            poses.extend(frames if not i else frames[1:])
        assert len(poses)==90
        layers=[];full=Image.new("RGBA",(10*N,9*N))
        for i in range(9):
            strip=Image.new("RGBA",(10*N,N))
            for j in range(10):strip.paste(poses[10*i+j],(j*N,0))
            label="Obrót" if i<5 else "Upadek"
            layers.append((f"{label} · pozy {i*10:02d}–{i*10+9:02d}",strip,0,i*N))
            full.paste(strip,(0,i*N))
        ora(out/(kind+".ora"),full.size,layers)
        full.save(out/(kind+"-roboczy.png"))
        print(kind,len(poses),flush=True)


if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("previous",type=Path);p.add_argument("output",type=Path)
    args=p.parse_args();build(args.previous,args.output)
