"""Register the two alpine material paintings to the existing planar rigs.

Each source plate contains a flank, a frontal head, a profile and detail swatches.
Normalized landmarks are on the paintings, independent of atlas resolution.
"""
import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

from eclipse_ridge_art import ora
from ridge_highland_paint import CELL, PAD, SHAPES, SIDE, SLOTS, Y


def smooth(a, b, x):
    t = np.clip((x-a)/(b-a), 0, 1)
    return t*t*(3-2*t)


def mix(a, b, weight):
    if isinstance(weight, np.ndarray):
        weight = weight[..., None]
    return a + (b-a)*weight


def grey(rgb):
    return rgb[..., 0]*.299 + rgb[..., 1]*.587 + rgb[..., 2]*.114


def sample(img, u, v, box=(0, 0, 1, 1)):
    """Sample a registered rectangle without extending background over its silhouette."""
    x0, y0, x1, y1 = box
    height, width = img.shape[:2]
    x = np.clip((x0+(x1-x0)*u)*(width-1), 0, width-1)
    y = np.clip((y0+(y1-y0)*v)*(height-1), 0, height-1)
    ix, iy = x.astype(np.int32), y.astype(np.int32)
    nx, ny = np.minimum(ix+1, width-1), np.minimum(iy+1, height-1)
    upper = mix(img[iy,ix], img[iy,nx], x-ix)
    lower = mix(img[ny,ix], img[ny,nx], x-ix)
    return mix(upper, lower, y-iy)


def plate(folder, name):
    fine = Image.open(folder/(name+'-comfy.png')).convert('RGB')
    pigment = Image.open(folder/(name+'-sunburst.png')).convert('RGB')
    if fine.size != (pigment.width*2, pigment.height*2) or pigment.width != pigment.height:
        raise ValueError(f'Unexpected plate resolution: {name}')
    pigment = pigment.resize(fine.size, Image.Resampling.LANCZOS)
    return np.asarray(Image.blend(pigment, fine, .52), dtype=np.float32)


FLANK = (0, 0, .5, .5)
FRONT = (.5, 0, 1, .5)
PROFILE = (0, .5, .5, 1)
RUFF = (.5, .5, .75, .75)
LEG = (.75, .5, 1, .75)
EAR = (.5, .75, .75, 1)
TIP = (.75, .75, 1, 1)


def flank(img, previous, u, v, lynx):
    theta = (u*2-1)*np.pi
    name = 'LynxBody' if lynx else 'HedgeBody'
    rows, left, right = np.asarray(SHAPES[name]).T
    lo, hi = np.interp(v, rows, left), np.interp(v, rows, right)
    x = lo+(hi-lo)*(.5+.5*np.cos(theta))
    length = max(right)-min(left)
    forward = (x-min(left))/length
    flank_depth = np.sin(theta)*np.sqrt((hi-lo)/length*4*v*(1-v))
    # Sample shorter locks at anatomical coordinates. At the spine both sides meet
    # at the same pigment instead of bending a whole side painting around the crown.
    strand_x = forward*1.78 + .13*flank_depth + .12*v + .10
    strand_x = .06+.88*(1-np.abs(np.remainder(strand_x,2)-1))
    if lynx:
        y_top, y_bottom = Y[name]
        spots = sample(previous,x/(previous.shape[1]-1),
                       (y_top+(y_bottom-y_top)*v)/(previous.shape[0]-1))
        undercoat = sample(img,strand_x,.065+.86*v+.04*flank_depth,FLANK)
        # Broad dark islands come from the species painting. The shorter guard
        # hairs break up their edges without changing the size of the markings.
        field = mix(spots,undercoat,.37)
        value = grey(field)[...,None]
        silver = value*np.array([.97,1.017,1.046],np.float32)
        return mix(field,silver,.19+.34*smooth(.20,.92,v))
    # A rear view sees the width of the rump, while a profile sees its length.
    # Paint across each surface so the hair does not wind into rings at the rump.
    side = sample(img,strand_x,.74+.205*v+.035*flank_depth,FLANK)
    cap = sample(img,.48+.41*flank_depth+.08*(forward-.5),
                 .69+.26*v+.022*forward,FLANK)
    coat = mix(side,cap,smooth(.40,.87,np.abs(np.cos(theta))))
    # The short umber hair stays tonally quieter than the bright edges of the quills.
    patch = Image.fromarray(np.rint(coat).clip(0,255).astype(np.uint8))
    broad = np.asarray(patch.filter(ImageFilter.GaussianBlur(radius=12)),dtype=np.float32)
    umber = np.array([83,64,51],np.float32)
    return umber+.24*(broad-np.array([112,80,54],np.float32))+.82*(coat-broad)


def head(img, u, v, lynx):
    theta = (u*2-1)*np.pi
    facing, side = np.cos(theta), np.sin(theta)
    rows = (0,.18,.38,.55,.69,.78,.90,1)
    if lynx:
        x_near = (.68,.75,.80,.92,.951,.92,.75,.60)
        side_y = .285+.56*v
        front_x = .515
        widths = (.242,.300,.389,.405,.395,.35,.30,.245)
        heights = (.306,.354,.489,.59,.664,.741,.825,.883)
    else:
        x_near = (.63,.71,.805,.90,.967,.92,.76,.61)
        side_y = .27+.515*v
        front_x = .509
        widths = (.30,.36,.404,.411,.403,.38,.34,.30)
        heights = (.234,.321,.468,.572,.673,.742,.822,.875)
    near = np.interp(v, rows, x_near)
    far = .21+.052*v
    profile = sample(img, far+(near-far)*(.5+.5*facing), side_y, PROFILE)
    front = sample(img, front_x+np.interp(v,rows,widths)*side,
                   np.interp(v,rows,heights), FRONT)
    # Keep one pair of eyes as the muzzle passes the three-quarter angle.
    return mix(profile, front, smooth(-.12,.46,facing))


def crystal(img, number, u, v):
    # Sampling stays inside each painted facet as its silhouette narrows to the tip.
    left, right = ((.501,.668),(.671,.831),(.836,.998))[number]
    y = .042+.923*v
    center = (.575,.535,.615)[number]+(.49-(.575,.535,.615)[number])*smooth(.03,.61,y)
    span = .095+.77*smooth(.015,.40,y)
    field = sample(img, center+(u-.5)*span, y, (left,.5,right,1))
    field *= (.79+.21*(1-v))[...,None]
    return field


def prepare(folder, reference):
    ly, he = plate(folder, 'rys'), plate(folder, 'jez')
    previous = np.asarray(Image.open(reference).convert('RGB'), dtype=np.float32)
    # Supersample before the final reduction; dark thin hairs should not flicker at game size.
    g = np.linspace(0,1,SIDE*3,dtype=np.float32)
    u,v = np.meshgrid(g,g)
    layers = []
    def put(key, color, label):
        index = (SLOTS+['SmokyQuartz','CopperQuartz']).index(key)
        rgb = np.rint(np.clip(color,0,255)).astype(np.uint8)
        cell = Image.fromarray(rgb).resize((SIDE,SIDE),Image.Resampling.LANCZOS)
        cell = cell.filter(ImageFilter.UnsharpMask(radius=1.15, percent=38, threshold=4))
        padded = np.pad(np.asarray(cell), ((PAD,PAD),(PAD,PAD),(0,0)),mode='edge')
        layers.append((label,Image.fromarray(padded).convert('RGBA'),index%4*CELL,index//4*CELL))

    put('LynxBody',flank(ly,previous,u,v,True),'Ryś · zimowa okrywa i cętki')
    put('LynxHead',head(ly,u,v,True),'Ryś · głowa, policzki i oczy')
    leg = sample(ly,.13+.74*u,.05+.86*v,LEG)
    stocking = sample(previous,u,v,(552/1535,260/1023,598/1535,454/1023))
    put('CatLeg',mix(stocking,leg,.50),'Ryś · sierść nóg')
    toe = sample(previous,u,v,(.390,.448,.443,.490))
    paw = sample(ly,.23+.54*u,.46+.50*v,LEG)
    put('Paw',mix(paw,toe,.50*smooth(.23,.89,v)),'Ryś · łapy')
    ear_x = .75-.29*v + (u-.5)*(.055+.56*v)
    put('Ear',sample(ly,ear_x,.08+.87*v,EAR),'Ryś · wnętrze ucha')
    put('EarTip',sample(ly,.11+.75*u,.65+.32*v,TIP)*.74,'Ryś · pędzelki')
    put('Tail',sample(ly,.15+.68*u,.045+.91*v,TIP),'Ryś · ciemna końcówka ogona')
    ruff = sample(ly,.07+.86*u,.04+.91*v,RUFF)
    put('Cheek',ruff*(.72+.24*v)[...,None],'Ryś · płowy kołnierz')

    put('HedgeBody',flank(he,previous,u,v,False),'Jeż · grzbiet i kasztanowe podszycie')
    put('HedgeHead',head(he,u,v,False),'Jeż · pyszczek, nos i oczy')
    foot = sample(he,.23+.29*u,.73+.22*v,FLANK)*.77
    nails = sample(previous,u,v,(.296,.902,.359,.954))
    put('HedgeFoot',mix(foot,nails,.53*smooth(.55,1,v)),'Jeż · łapki i pazurki')
    put('EarLeather',sample(he,.255+.135*u,.272+.12*v,PROFILE),'Jeż · małżowina')
    put('DarkFur',sample(he,.08+.60*u,.69+.26*v,FLANK)*.67,'Jeż · ciemny podszerstek')
    for i,(name,label) in enumerate([('Quartz','łupek z miedzią'),('SmokyQuartz','kwarc dymny'),('CopperQuartz','kwarc rdzawy')]):
        put(name,crystal(he,i,u,v),'Jeż · '+label)
    master = Image.new('RGBA',(CELL*4,CELL*4))
    for _,tile,x,y in layers:
        master.paste(tile,(x,y))
    master.save(folder/'przed-retuszem.png')
    ora(folder/'Siersc-i-krysztal.ora',master.size,layers)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    parser.add_argument('reference',type=Path)
    opts = parser.parse_args()
    prepare(opts.folder,opts.reference)
