"""Prepare the permanent pigment strips and anatomical sections for two alpine residents."""
import argparse
from pathlib import Path
import numpy as np
from PIL import Image, ImageEnhance
from eclipse_ridge_art import ora

CELL, PAD, SIDE = 256, 5, 246
# Left and right outlines in the original lateral illustration, from crown to belly.
SHAPES = {
    'LynxBody': [(0,218,285),(.10,166,534),(.24,140,598),(.45,143,592),(.68,154,567),(.85,166,534),(1,288,407)],
    'LynxHead': [(0,682,720),(.13,665,748),(.29,646,768),(.48,637,786),(.65,634,802),(.75,640,803),(.9,653,753),(1,674,700)],
    'HedgeBody': [(0,311,363),(.14,215,470),(.33,152,544),(.58,88,594),(.78,82,587),(.91,104,550),(1,232,392)],
    'HedgeHead': [(0,652,675),(.18,620,698),(.38,609,735),(.59,604,789),(.71,616,813),(.81,627,792),(1,658,704)],
}
Y = {'LynxBody':(118,335),'LynxHead':(80,224),'HedgeBody':(657,941),'HedgeHead':(733,877)}
SLOTS=['LynxBody','LynxHead','CatLeg','Paw','Ear','EarTip','Tail','Cheek',
       'HedgeBody','HedgeHead','HedgeFoot','Quartz','EarLeather','DarkFur']
def prepare(source,detail,target,header):
    base=Image.open(source).convert('RGBA')
    if base.size!=(1536,1024):raise ValueError('The sheet does not match the anatomical pins')
    surface=Image.open(detail).convert('RGB').resize(base.size,Image.Resampling.LANCZOS)
    rgb=Image.blend(base.convert('RGB'),surface,.40)
    rgb=ImageEnhance.Color(rgb).enhance(.85)
    pixels=np.array(rgb)
    def sample(x,y):
        xs,ys=np.broadcast_arrays(x,y)
        xs=np.clip(xs,0,pixels.shape[1]-1);ys=np.clip(ys,0,pixels.shape[0]-1)
        ix,iy=xs.astype(int),ys.astype(int)
        jx,jy=np.minimum(ix+1,pixels.shape[1]-1),np.minimum(iy+1,pixels.shape[0]-1)
        fx,fy=(xs-ix)[...,None],(ys-iy)[...,None]
        return (pixels[iy,ix]*(1-fx)+pixels[iy,jx]*fx)*(1-fy)+(pixels[jy,ix]*(1-fx)+pixels[jy,jx]*fx)*fy
    v,u=np.mgrid[0:SIDE,0:SIDE]/(SIDE-1)
    angle=(u*2-1)*np.pi
    cv,sv=np.cos(angle),np.sin(angle)
    def region(rect):
        x1,y1,x2,y2=rect
        return sample(x1+(x2-x1)*u,y1+(y2-y1)*v)
    pieces={};profiles={}
    for name,pins in SHAPES.items():
        h,lft,rgt=np.asarray(pins).T
        left,right=np.interp(v,h,lft),np.interp(v,h,rgt)
        y1,y2=Y[name]
        pigment=sample(left+(right-left)*(.5+.5*cv),y1+(y2-y1)*v)
        if name.endswith('Head'):
            cat=name.startswith('Lynx')
            front=sample((1198 if cat else 1205)+(159 if cat else 122)*sv,
                         (162 if cat else 752)+(256 if cat else 226)*v)
            amt=np.clip((cv-.28)/.43,0,1);amt=(amt*amt*(3-2*amt))[:,:,None]
            pigment=pigment*(1-amt)+front*amt
        pieces[name]=pigment
        lo,hi=min(lft),max(rgt)
        profiles[name]=np.stack([(np.interp(np.linspace(0,1,25),h,edge)-lo)/(hi-lo) for edge in (lft,rgt)],axis=1)
    for name,box in {'CatLeg':(552,260,598,454),'Paw':(599,466,653,497),'Ear':(1051,73,1090,145),
        'EarTip':(696,42,704,69),'Tail':(172,174,102,222),'Cheek':(998,293,1091,367),
        'HedgeFoot':(513,951,535,990),'Quartz':(410,730,317,650),'EarLeather':(618,746,647,786),'DarkFur':(582,850,647,891)}.items():
        pieces[name]=region(box)
    # A quartz blade has its own longitudinal vein. Both facets use this same painting.
    pieces['Quartz']=sample(387-139*v+(u-.5)*25*np.sin(np.pi*v),721-56*v+(u-.5)*35*np.sin(np.pi*v))
    target.mkdir(parents=True,exist_ok=True)
    atlas=Image.new('RGBA',(1024,1024))
    layers=[]
    for i,name in enumerate(SLOTS):
        img=Image.fromarray(np.uint8(np.clip(pieces[name],0,255))).convert('RGBA')
        img.save(target/(name+'.png'))
        pos=(i%4*CELL+PAD,i//4*CELL+PAD)
        # Extrude into gutters before generating mip maps.
        buf=np.pad(np.array(img),((PAD,PAD),(PAD,PAD),(0,0)),mode='edge')
        cell=Image.fromarray(buf);atlas.paste(cell,(pos[0]-PAD,pos[1]-PAD))
        layers.append((name,cell,pos[0]-PAD,pos[1]-PAD))
    ora(target/'Rys-i-jez.ora',atlas.size,layers)
    atlas.save(target/'atlas-przed-krita.png')
    out=['#pragma once','namespace ridge_shapes {']
    for name,rows in profiles.items():
        out+=['inline constexpr float '+name+'[25][2]={',',\n'.join(' {'+f'{a:.6f}f,{b:.6f}f'+'}' for a,b in rows),'};']
    header.write_text('\n'.join(out+['}'])+'\n',encoding='utf-8')
if __name__=='__main__':
    p=argparse.ArgumentParser()
    for arg in ('source','detail','target','header'):p.add_argument(arg,type=Path)
    prepare(**vars(p.parse_args()))
