"""Pack the painted tower sprites and exact masks for the original valley."""

import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

from scenery_four_regions import defringe


ATLAS_SIZE = (1024, 576)
NEAR_CLOUD = (8, 8, 655, 144)
FAR_CLOUD = (680, 16, 300, 53)
STREAM = (8, 164, 508, 400)
STREAM_ORIGIN = (350, 500)
FIRE_ATLAS_SIZE = (768, 288)
APERTURE = (584, 8)
FIREPLACE_OPENING = (154, 300, 314, 562)


def ease(low, high, value):
    t = np.clip((value-low)/(high-low), 0, 1)
    return t*t*(3-2*t)


def sky_model(source, x, y):
    masks = ((44, 5, 401, 85), (365, 4, 563, 72), (42, 121, 400, 139),
             (360, 137, 743, 158), (864, 136, 1047, 149), (908, 151, 953, 173))
    sample = np.zeros(x.shape, dtype=bool)
    for left, top, right, bottom in masks:
        sample[top:bottom,left:right] = True
    u, v = x/1050-.5, y/160-.5
    components = np.stack((np.ones_like(u),u,v,u*u,u*v,v*v,u*u*v),axis=-1)
    train, colors = components[sample], source[sample,:3]
    keep = np.ones(colors.shape[0], dtype=bool)
    for _ in range(3):
        coeffs = np.linalg.lstsq(train[keep],colors[keep],rcond=None)[0]
        error = np.max(abs(train@coeffs-colors),axis=1)
        keep = error <= np.quantile(error,.91)
    return np.clip(components@coeffs,0,1)


def channel():
    # Banks of the painted river, sampled by height from the original plate.
    # Everything outside this contour, including bridge and rocks, stays fixed.
    edges = np.array((
        (500,625,629),(511,585,612),(523,558,589),(538,536,576),(552,530,566),
        (565,537,571),(577,551,586),(589,564,596),(599,564,589),(612,548,581),
        (626,530,584),(641,504,564),(655,500,553),(669,509,555),(681,504,551),
        (698,499,545),(716,461,550),(734,451,576),(754,431,622),(774,407,693),
        (792,405,756),(812,411,771),(834,420,743),(851,422,713),
        (878,436,696),(899,440,669)))
    left, top = STREAM_ORIGIN
    height, width = STREAM[3], STREAM[2]
    row, col = np.mgrid[top:top+height,left:left+width]
    line = row[:,0]
    begin = np.interp(line,edges[:,0],edges[:,1])[:,None]
    end = np.interp(line,edges[:,0],edges[:,2])[:,None]
    cover = ease(1,7,np.minimum(col-begin,end-col))*ease(500,518,row)
    bridge = (abs(row-(663.+.23*(col-509)))<6.2) & (col>=497) & (col<564)
    stones = ((col-443)/19)**2+((row-787)/10)**2<1.
    cover[bridge|stones] = 0
    # Smooth the flow coordinates independently of the original bank mask.
    kernel = np.array([1, 2, 3, 4, 5, 6, 5, 4, 3, 2, 1])/36
    smooth_left = np.convolve(np.pad(begin[:,0],5,mode="edge"),kernel,mode="valid")[:,None]
    smooth_right = np.convolve(np.pad(end[:,0],5,mode="edge"),kernel,mode="valid")[:,None]
    cross = np.clip((col-smooth_left)/(smooth_right-smooth_left),0,1)
    left_slope = np.gradient(smooth_left,axis=0)
    right_slope = np.gradient(smooth_right,axis=0)
    tangent = (1-cross)*left_slope+cross*right_slope
    # Arc length in travel-time coordinates. The foreground covers more screen
    # distance during the same portion of the current's cycle.
    middle_slope = (left_slope[:,0]+right_slope[:,0])*.5
    speed = .68+1.26*ease(top,top+height-1,line)
    travel = np.r_[0,np.cumsum((np.hypot(1,middle_slope)/speed)[1:])]
    along = np.broadcast_to((travel/travel[-1])[:,None],cross.shape)
    flow_direction = np.clip(.5+.13*tangent,0,1)
    return Image.fromarray(np.uint8(np.rint(255*np.stack((cross,along,flow_direction,cover),axis=-1))))


def valley(plate, output, pictures):
    image = Image.open(plate).convert("RGBA")
    if image.size != (1050,900):
        raise ValueError(f"Unexpected observatory artwork size: {image.size}")
    full = np.asarray(image,dtype=np.float32)/255
    src = full[:158,:,:3]
    y,x = np.mgrid[:158,:1050]
    sky = sky_model(src,x,y)
    big = ease(395,414,x)*(1-ease(133,144,y))
    small = ease(56,68,x)*(1-ease(339,357,x))*ease(85,94,y)*(1-ease(120,130,y))
    cloud_mask = np.maximum(big,small)
    sky_mask = (1-ease(132,148,y))*(1-(1-ease(17,45,x))*ease(114,129,y))
    # Extract the painted clouds into straight alpha against an estimated sky.
    diff = src-sky
    a = ease(.016,.145,np.max(abs(diff),axis=-1))
    raw_cloud = np.clip(sky+diff/np.maximum(a[...,None],.03),0,1)
    clean = full.copy()
    clean[:158,:,:3] = src*(1-sky_mask[...,None])+sky*sky_mask[...,None]
    Image.fromarray(np.uint8(np.rint(clean*255))).save(output/"dolina.png")
    clouds = Image.fromarray(np.uint8(np.rint(np.dstack((raw_cloud,a*cloud_mask))*255)))
    atlas = Image.new("RGBA",ATLAS_SIZE)
    for name, crop, area in (("Chmury",(395,0,1050,144),NEAR_CLOUD),
                             ("Dalekie-chmury",(56,82,356,135),FAR_CLOUD)):
        bank = clouds.crop(crop)
        # Feather both horizontal ends of a moving bank before it wraps.
        alpha = np.asarray(bank.getchannel("A"),dtype=np.float32)
        column = np.arange(bank.width)
        mask = ease(1,22,column)*(1-ease(bank.width-26,bank.width-1,column))
        bank.putalpha(Image.fromarray(np.uint8(np.rint(alpha*mask))))
        bank = defringe(bank)
        bank.save(pictures/(name+".png"))
        atlas.paste(bank,area[:2])
    atlas.paste(channel(),STREAM[:2])
    atlas.save(output/"dolina-efekty.png",optimize=True)


def resize(image, size):
    return image.convert("RGBa").resize(size,Image.Resampling.LANCZOS).convert("RGBA")


def mage(source, output):
    image = Image.open(source).convert("RGBA")
    bounds = image.getchannel("A").point(lambda v: 255 if v>22 else 0).getbbox()
    body = image.crop(bounds)
    scale = 386/body.height
    body = resize(body,(round(body.width*scale),386))
    a = np.asarray(body.getchannel("A"))
    x = np.where(a[-17:,:]>160)[1]
    feet = round(float(np.median(x[x>body.width*.23])))
    sprite = Image.new("RGBA",(256,416))
    sprite.paste(body,(154-feet,402-body.height))
    if sprite.getchannel("A").getbbox()[0]<4:
        raise ValueError("The mage exceeds the reserved staff margin")
    defringe(sprite).save(output/"eldrin.png",optimize=True)


def hearth(source, output, pictures, mask):
    painting = Image.open(source).convert("RGBA")
    cell_width = 192
    atlas = Image.new("RGBA",(3*cell_width,208))
    for i, name in enumerate(("Polano","Plomien","Jezyk")):
        image = painting.crop((painting.width*i//3,0,painting.width*(i+1)//3,painting.height))
        image.putalpha(image.getchannel("A").point(lambda a:a if a>=8 else 0))
        image = image.crop(image.getchannel("A").getbbox())
        ratio = min(170/image.width,184/image.height)
        image = resize(image,(round(image.width*ratio),round(image.height*ratio)))
        card = Image.new("RGBA",(cell_width,208))
        card.paste(image,((cell_width-image.width)//2,198-image.height))
        card = defringe(card)
        card.save(pictures/(name+".png"))
        atlas.paste(card,(i*cell_width,0))
    masked_hearth(atlas,mask).save(output/"kominek.png",optimize=True)


def masked_hearth(source, mask):
    if source.size not in ((576,208),FIRE_ATLAS_SIZE):
        raise ValueError(f"Unexpected hearth atlas size: {source.size}")
    cards = source.convert("RGBA").crop((0,0,576,208))
    with Image.open(mask) as image:
        if image.size != (512,640):
            raise ValueError(f"Unexpected fireplace painting size: {image.size}")
        aperture = image.convert("RGBA").crop(FIREPLACE_OPENING)
        if aperture.getchannel("A").getextrema() != (0,255):
            raise ValueError("The opening must be an alpha mask")
    atlas = Image.new("RGBA",FIRE_ATLAS_SIZE)
    atlas.paste(cards,(0,0))
    atlas.paste(aperture,APERTURE)
    return atlas


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("part",choices=("valley","mage","hearth"))
    parser.add_argument("source",type=Path)
    parser.add_argument("output",type=Path)
    parser.add_argument("pictures",type=Path)
    parser.add_argument("--aperture",type=Path,help="RGBA mask painted on the 512 x 640 fireplace")
    args = parser.parse_args()
    if args.part=="mage":
        mage(args.source,args.output)
    elif args.part=="valley":
        valley(args.source,args.output,args.pictures)
    else:
        if args.aperture is None:
            parser.error("hearth requires --aperture")
        hearth(args.source,args.output,args.pictures,args.aperture)
