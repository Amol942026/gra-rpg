"""Layered alpine tread surfaces and the receiving footprint of the painted solar plinth."""
from pathlib import Path
import argparse
import numpy as np
from PIL import Image,ImageDraw
from scipy import ndimage as nd
from eclipse_ridge_art import ora


def build(previous,objects,material,out,rock):
    base=Image.open(previous).convert("RGBA");width,height=base.size
    stone=Image.open(material).convert("RGB")
    tex=np.asarray(stone,np.float32); th,tw=tex.shape[:2]
    slate=np.asarray(Image.open(rock).convert("RGB"),np.float32)
    slate-=nd.gaussian_filter(slate,(17,17,0))
    yy,xx=np.mgrid[:height,:width];x=xx/width;y=yy/height
    rng=np.random.default_rng(74631)
    def smooth(a,b,v):
        t=np.clip((v-a)/(b-a),0,1);return t*t*(3-2*t)
    paint=np.zeros((height,width,4),np.uint8)
    seams=Image.new("RGBA",base.size);pen=ImageDraw.Draw(seams)
    for first,last,count in ((.092,.248,5),(.337,.517,6),(.615,.822,7)):
        step=(last-first)/count
        extend=.007
        edge=smooth(first-extend,first+.006,x)*(1-smooth(last-.006,last+extend,x))
        edge*=smooth(.151,.265,y)*(1-smooth(.757,.855,y))
        index=np.clip(np.floor((x-first)/step+.5).astype(int),0,count)
        row=(np.round(yy*.90+index*39+xx*.035).astype(int))%th
        col=(np.round(xx*1.17+yy*.31+index*67).astype(int))%tw
        grain=tex[row,col]
        fine=slate[(yy+index*47)%slate.shape[0],(xx+index*63)%slate.shape[1]]
        relief=(grain-grain.mean(axis=(0,1)))*.37+fine*.74
        within=(x-first)/step+.5
        frac=within-np.floor(within)
        # A soft light at the nose and compression against the next riser.
        wear=17*(1-smooth(0,.18,frac))-27*smooth(.67,.990,frac)
        shade=wear+4*np.sin(index*8.83)+rng.normal(0,1.9,(height,width))
        top=np.clip(np.array([127,126,126])+relief+shade[:,:,None],0,255)
        active=edge>0
        paint[active,:3]=np.uint8(top[active]);paint[active,3]=np.uint8(255*edge[active])
        for i in range(count):
            u=first+(i+.50)*step
            start,end=int(width*u),int(width*(u+step*.91))
            for joint in (rng.uniform(.26,.39),rng.uniform(.60,.74)):
                y0=int(joint*height)
                pts=[(start,y0),(start+6,y0+1),((start+end)//2,y0-1),(end,y0+rng.integers(-2,3))]
                pen.line([(a,b+2) for a,b in pts],fill=(159,164,170,76),width=2)
                pen.line(pts,fill=(59,63,69,106),width=2)
    ora(out/"schodnia.ora",base.size,[("Wyrzeźbione podesty i zaśnieżone brzegi",base,0,0),
        ("Płyty z łupku · powierzchnie poziome",Image.fromarray(paint),0,0),("Spoiny i krawędzie",seams,0,0)])
    # Project the *actual* rubble contour of the artwork onto its receiving
    # ground plane. The front rim needs contact as much as the shaft does.
    mirror=Image.open(objects).convert("RGBA").crop((0,460,360,920))
    ground=np.zeros((144,320),np.float32)
    a=np.asarray(mirror)[:,:,3].astype(np.float32)/255
    ground[36:131,:]=a[356:451,20:340]
    ground *= smooth(37,60,np.arange(144)[:,None])
    tight=nd.gaussian_filter(nd.maximum_filter(ground,size=(5,7)),2.5)
    diffuse=nd.gaussian_filter(ground,10)
    def tint(color,alpha):
        rgba=np.empty((*alpha.shape,4),np.uint8);rgba[:,:,:3]=color;rgba[:,:,3]=np.uint8(np.clip(alpha,0,1)*255)
        return Image.fromarray(rgba)
    ora(out/"posadowienie.ora",(320,144),[("Pył i wilgotny łupek",tint((39,43,48),diffuse*.69),0,0),
                            ("Cień styku pod kamieniami",tint((23,26,30),tight*.64),0,0)])
    ora(out/"lico.ora",stone.size,[("Laminacja ciętego łupku · Real-ESRGAN",stone.convert("RGBA"),0,0)])


if __name__=="__main__":
    p=argparse.ArgumentParser()
    for key in ("previous","objects","material","out"):p.add_argument(key,type=Path)
    p.add_argument("--rock",type=Path,default=Path("assets/media/gran-zacmienia/lupek.png"))
    a=p.parse_args();build(a.previous,a.objects,a.material,a.out,a.rock)
