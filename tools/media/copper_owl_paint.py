"""Register the painted owl turntable and prepare its single-exposure directional cels."""
import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

from eclipse_ridge_art import cut, fit, ora


BODY = (144, 224)
FOOT = (40, 64)
VIEWS = ("Przód", "Trzy czwarte", "Profil", "Od pleców", "Tył")


def prepare(folder, refined):
    source = Image.open(folder / "kierunki-master.png").convert("RGBA")
    # Preserve the original paint and alpha. Only borrow fine metal relief from ESRGAN.
    rgb = np.asarray(source.convert("RGB"), dtype=np.float32)
    detail = Image.open(refined).convert("RGB").resize(source.size, Image.Resampling.LANCZOS)
    relief = np.asarray(detail, dtype=np.float32) - np.asarray(detail.filter(ImageFilter.GaussianBlur(1.7)))
    colour = Image.fromarray(np.uint8(np.clip(rgb + .34 * relief, 0, 255)))
    colour.putalpha(source.getchannel("A"))
    layers = []
    for i, name in enumerate(VIEWS):
        tile = cut(colour, (i*colour.width//5, 0, (i+1)*colour.width//5, colour.height))
        tile = fit(tile, 310, 505)
        layers.append((name, tile, i*320+(320-tile.width)//2, 8))
    parts = Image.open(folder / "stawy-master.png").convert("RGBA")
    for i, name in enumerate(("Pokrywy i lotki", "Spód skrzydła", "Szpony z przodu", "Szpony z boku")):
        col, row = i % 2, i // 2
        tile = cut(parts, (col*parts.width//2, row*parts.height//2,
                           (col+1)*parts.width//2, (row+1)*parts.height//2))
        tile = fit(tile, 385, 375)
        layers.append((name, tile, i*400+(400-tile.width)//2, 528+(380-tile.height)//2))
    ora(folder/"Sowa-obrot-i-stawy.ora", (1600, 920), layers)


def register(paint, size, height, pivot=.5, symmetric=False):
    tile = fit(paint, size[0]-6, height)
    canvas = Image.new("RGBA", size)
    left = round((size[0]-1)*.5-pivot*(tile.width-1))
    canvas.paste(tile, (left, (size[1]-tile.height)//2))
    if symmetric:
        # A mirror extension at the front and back must meet the exact same painted seam.
        half = canvas.crop((0,0,size[0]//2,size[1])).transpose(Image.Transpose.FLIP_LEFT_RIGHT)
        canvas.paste(half, (size[0]//2,0))
    return canvas


HEAD = ((.12,.33,.51,.69,.88),(.26,.60,.82,.91,.97),(.50,.80,.935,.966,.985),
        (.76,.91,.961,.978,.99),(.12,.33,.50,.67,.88))
BREAST = ((.10,.29,.50,.71,.90),(.12,.36,.68,.82,.94),(.13,.41,.78,.89,.96),
          (.08,.26,.53,.80,.92),(.10,.29,.50,.71,.90))
TAIL = ((.12,.31,.50,.69,.88),(.14,.32,.49,.70,.90),(.13,.31,.49,.68,.87),
        (.12,.30,.48,.67,.86),(.12,.31,.50,.69,.88))


def guides(image, index, foot=False):
    pixels = np.asarray(image)
    height, width = pixels.shape[:2]
    lines = []
    for y in range(height):
        occupied = np.flatnonzero(pixels[y,:,3] > 45)
        left, right = (float(occupied[0]), float(occupied[-1])) if len(occupied)>1 else (width*.5-1,width*.5+1)
        if foot:
            bands = (.12,.29,.5,.71,.88) if index==0 else (.11,.26,.44,.69,.89)
        else:
            # At the back quarter, the profile eye passes behind the nape.
            # The next interval follows back-plate rivets instead of the hidden facial disc.
            sections = (HEAD[index], BREAST[index], TAIL[index])
            bands = [np.interp(y/height,(.24,.42,.80),channel) for channel in zip(*sections)]
        lines.append([0,max(1,left-2),*[left+(right-left)*f for f in bands],
                      min(width-2,right+2),width-1])
    return np.array(lines)


def between(a, b, ga, gb, t):
    if t == 0: return a
    if t == 1: return b
    a, b = [np.asarray(im.convert("RGBa"),dtype=np.float32) for im in (a,b)]
    h,w=a.shape[:2]
    cols=np.arange(w); rows=np.arange(h)[:,None]
    common=ga+(gb-ga)*t
    def warp(colour,grid):
        coords=np.array([np.interp(cols,common[y],grid[y]) for y in range(h)])
        left=coords.astype(int)
        return colour[rows,left]+(colour[rows,np.minimum(left+1,w-1)]-colour[rows,left])*(coords-left)[:,:,None]
    start,end=warp(a,ga),warp(b,gb)
    # Paint and contours have already travelled to the same registered features.
    mix=t*t*(3-2*t)
    return Image.frombytes("RGBa",(w,h),np.uint8(np.clip(start+(end-start)*mix,0,255)).tobytes()).convert("RGBA")


def connected_edge(tile):
    # A rotating tine can end in an isolated antialiased pixel. Follow the actual
    # painted foot from the ankle, then keep the one-pixel soft rim of that outline.
    alpha=np.asarray(tile.getchannel("A"))
    solid=alpha>64; h,w=alpha.shape
    yy,xx=np.nonzero(solid)
    seed=np.argmin((xx-w*.50)**2+(yy-h*.46)**2)
    stack=[(int(yy[seed]),int(xx[seed]))];seen=np.zeros_like(solid)
    while stack:
        y,x=stack.pop()
        if seen[y,x]:continue
        seen[y,x]=True
        for ny in range(max(0,y-1),min(h,y+2)):
            for nx in range(max(0,x-1),min(w,x+2)):
                if solid[ny,nx] and not seen[ny,nx]:stack.append((ny,nx))
    if seen.sum()<.92*solid.sum():raise ValueError("The painted claw is disconnected from the ankle")
    rim=np.asarray(Image.fromarray(np.uint8(seen)*255).filter(ImageFilter.MaxFilter(3)))>0
    tile.putalpha(Image.fromarray(np.uint8(np.where(seen,alpha,np.where(rim,np.minimum(alpha,63),0)))))
    return tile


def bake(folder, output):
    master=Image.open(folder/"Sowa-obrot-i-stawy.png").convert("RGBA")
    core=[register(cut(master,(320*i,0,320*i+320,520)),BODY,202,
                   (.507,.505,.49,.495,.503)[i],i in (0,4)) for i in range(5)]
    for i, im in enumerate(core): im.save(folder/f"tulow-{i}.png")
    atlas=Image.new("RGBA",(7*BODY[0],7*BODY[1]))
    for i in range(49):
        j=min(i//12,3); t=(i-j*12)/12
        left,right=guides(core[j],j),guides(core[j+1],j+1)
        if j==3:
            # There are no eyes on the back of the helmet.
            left=guides(core[j],4)
        view=between(core[j],core[j+1],left,right,t)
        atlas.paste(view,(i%7*BODY[0],i//7*BODY[1]))
    atlas.save(output/"obrot.png")
    parts=Image.new("RGBA",(1152,704))
    wings=[]
    for i in range(2):
        im=cut(master,(400*i,523,400*(i+1),920))
        wing=Image.new("RGBA",(512,264))
        im=fit(im,500,254)
        wing.paste(im,((512-im.width)//2,(264-im.height)//2))
        wing.save(folder/f"skrzydlo-{i}.png");wings.append(wing)
    # Keep one registered silhouette and engraving. The underside painting supplies
    # broad warm reflections only, so selecting its exposure cannot double a feather.
    upper=np.asarray(wings[0].convert("RGB"),dtype=float)
    faces=[]
    for wing in wings:
        paper=Image.new("RGB",wing.size,(68,51,36));paper.paste(wing,mask=wing.getchannel("A"))
        faces.append(np.asarray(paper.filter(ImageFilter.GaussianBlur(6)),dtype=float))
    response=np.clip((faces[1]+18)/(faces[0]+18),.88,1.30)
    for i in range(9):
        tile=Image.fromarray(np.uint8(np.clip(upper*(1+(response-1)*i/8),0,255)))
        tile.putalpha(wings[0].getchannel("A"))
        tile=tile.convert("RGBa").resize((384,196),Image.Resampling.LANCZOS).convert("RGBA")
        parts.paste(tile,(i%3*384,i//3*196))
    feet=[register(cut(master,(i*400,523,(i+1)*400,920)),FOOT,54,.5,i==2) for i in (2,3)]
    for i in range(2): feet[i].save(folder/f"szpony-{i}.png")
    a,b=guides(feet[0],0,True),guides(feet[1],1,True)
    for i in range(25):
        parts.paste(connected_edge(between(*feet,a,b,i/24)), (i*40,600))
    shadow=Image.new("RGBA",(144,74))
    wing=wings[0].resize((65,30),Image.Resampling.LANCZOS)
    shadow.alpha_composite(wing,(7,21))
    shadow.alpha_composite(wing.transpose(Image.Transpose.FLIP_LEFT_RIGHT),(72,21))
    back=fit(core[-1],18,52)
    shadow.alpha_composite(back,((144-back.width)//2,10))
    silhouette=Image.new("RGBA",shadow.size,"white")
    silhouette.putalpha(shadow.getchannel("A").filter(ImageFilter.GaussianBlur(1.7)))
    parts.paste(silhouette,(1004,595))
    y,x=np.mgrid[-1:1:28j,-1:1:128j]
    contact=Image.new("RGBA",(128,28),"white")
    contact.putalpha(Image.fromarray(np.uint8(255*np.maximum(0,1-x*x-y*y)**2)))
    parts.paste(contact,(0,674))
    parts.save(output/"stawy.png")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action",choices=("prepare","bake"))
    parser.add_argument("folder",type=Path);parser.add_argument("path",type=Path)
    args=parser.parse_args()
    (prepare if args.action=="prepare" else bake)(args.folder,args.path)
