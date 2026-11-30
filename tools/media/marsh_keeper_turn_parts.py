"""Bake registered limb views and rotate the toes in the isometric ground plane."""
import math
from pathlib import Path

import numpy as np
from PIL import Image
from scipy import ndimage as ndi

from marsh_layered_turn import smooth
from marsh_surface_paint import sample


VIEWS = 64
COLS = 8
HAND_SOURCE = (Path(__file__).resolve().parents[2] /
               "art/creatures/marsh-turn/keeper-hand-outline.png")


def pixels(image, x, y, w, h):
    return np.asarray(image.crop((x,y,x+w,y+h)),dtype="f4")/255.


def warp(values, x, y):
    return np.stack([ndi.map_coordinates(channel,(y,x),order=1,mode="constant",
                    cval=0.,prefilter=False) for channel in values.transpose(2,0,1)],axis=-1)


def straighten(value):
    alpha = value[...,3:4]
    rgb = np.divide(value[...,:3], alpha, out=np.zeros_like(value[...,:3]), where=alpha>1.e-6)
    return np.rint(np.clip(np.dstack((rgb,alpha)),0.,1.)*255).astype("u1")


def over(bottom,top):
    return bottom*(1-top[...,3:4])+top


def rear_heel(tile, heel, x, y):
    """Paint the small rounded back of the same foot, registered to its ankle."""
    alpha = tile[...,3:4]
    rgb = np.divide(tile[...,:3], alpha, out=np.zeros_like(tile[...,:3]), where=alpha>1.e-6)
    # Sample bark from the ankle, away from the light grooves between the toes.
    bark = (alpha[...,0]>.55)&(y>=35)&(y<=39)
    _, nearest = ndi.distance_transform_edt(~bark, return_indices=True)
    rgb = ndi.gaussian_filter(rgb[tuple(nearest)], (.7,.7,0.))
    pigment = warp(rgb, 20.+.72*(x-20.), 37.+.55*(y-40.8))
    radius = np.hypot((x-20.)/6.15, (y-40.8)/4.2)
    coverage = smooth((1.15-radius)/.24)
    light = .81+.13*np.clip(1.-radius,0.,1.)+.09*smooth((42.-y)/6.)
    pad = np.dstack((pigment*(light*coverage)[...,None],coverage))
    collar = (1-smooth((y-39.)/3.5))*(1-smooth((abs(x-20.)-6.5)/2.5))
    collar = heel*collar[...,None]
    return over(collar,pad)


def sole_tile(tile, angle, section):
    y,x = np.indices(tile.shape[:2],dtype="f4")
    roll = smooth((y-39.)/5.)
    tile[..., :3] *= tile[...,3:4]
    if section==0:
        return straighten(tile*(1-roll[...,None]))
    heel = tile*(1-roll[...,None])
    toe = tile*roll[...,None]
    c,s = math.cos(angle),math.sin(angle)
    wide = x-20.
    along = (y-40.)/.70
    # Inverse horizontal rotation followed by the isometric squash.
    src_x = 20.+s*wide-c*along
    src_y = 40.+.70*(c*wide+s*along)
    rear_angle = math.asin(max(0.,-s))
    rear = smooth(rear_angle/(5.*math.pi/12.))
    if rear == 0.:
        return straighten(over(heel,warp(toe,src_x,src_y)))
    # Shorten the projection of the forward roots into the heel as the heel
    # turns towards the camera and covers them.
    src_x = 20.+(src_x-20.)*math.exp(.47*rear)
    src_y = 40.+(src_y-40.)*math.exp(1.90*rear)
    tips = warp(toe,src_x,src_y)*(1-smooth((rear-.82)/.18))
    heel += (rear_heel(tile,heel,x,y)-heel)*rear
    forward = over(heel,tips)
    return straighten(forward+(over(tips,heel)-forward)*rear)


def sleeve_mapping(coverage, angle, side, section):
    y,x = np.indices(coverage.shape,dtype="f4")
    c,s = math.cos(angle),math.sin(angle)
    cuff = smooth((y-56.)/31.)
    pivot = 26.+3.*side*section
    # Start with the yaw projection shared by the shoulder and elbow cuff.
    width = 1.-.17*abs(c)*cuff
    twist = (4.4*c - 1.25*side*(1.-s))*cuff
    roll = (4.*c+side*(1.-s))*smooth((y-36.)/38.)
    at = pivot+(x-pivot-twist)/width
    if section==1:
        forearm = smooth((y-52.)/13.)
        hand = smooth((y-74.)/14.)
        wrist = coverage[76:81].sum(axis=0)
        center = float((wrist*np.arange(coverage.shape[1],dtype="f4")).sum()/max(.0001,wrist.sum()))
        axis = pivot+(center-pivot)*hand
        neutral_width = (1.-.11*abs(c)*cuff)*(1.-.38*(1.-abs(c))*hand)
        neutral_shift = 4.4*c*cuff-.90*side*s*hand
        neutral = axis+(x-axis-neutral_shift)/neutral_width
        at += (neutral-at)*forearm
        # Register the pigment to the same cross section as the silhouette.
        # Yaw changes the screen projection without rolling the palm around
        # the forearm. The small blend at the elbow is hidden in the overlap.
        roll *= 1-forearm
    return at, at+roll, y, cuff


def sleeve_tile(tile, angle, side, section, paint):
    at, pigment, y, cuff = sleeve_mapping(tile[...,3],angle,side,section)
    c,s = math.cos(angle),math.sin(angle)
    cover = warp(tile[...,3:4],at,y)[...,0]
    _, ext = ndi.distance_transform_edt(tile[...,3] < .25,return_indices=True)
    base = tile[tuple(ext)][...,:3]
    rolled = sample(base.transpose(2,0,1),(y,pigment)).transpose(1,2,0)
    # Tint the side that turns outwards with the pigment in the corresponding
    # painted profile or rear sleeve. The fibres keep one continuous UV track.
    front, profile, rear = paint
    neutral = front + abs(c)*(profile-front) + max(0.,-s)*(rear-front)
    color = rolled + (neutral-front)*(.34+.30*cuff[...,None])
    return np.clip(np.rint(np.dstack((color,cover))*255.),0,255).astype("u1")


def neutral_hand(tile, angle, contours):
    """Attach a relaxed dorsal hand to the existing painted wrist."""
    y, x = np.indices(tile.shape[:2], dtype="f4")
    alpha = tile[..., 3]
    wrist = alpha[73:77].mean(axis=0)
    across = np.arange(tile.shape[1], dtype="f4")
    center = (across*wrist).sum()/max(.01, wrist.sum())
    c = math.cos(angle)
    thickness = np.clip(wrist.sum()/35., .16, .21)
    width = thickness*(.76+.24*abs(c))
    along = (y-76.)*8.4+8.
    reach = smooth((y-77.)/9.)
    u = (x-center-.9*c*reach)/width
    facing = smooth((c+.36)/.72)
    main, thumb = contours
    # The back of the hand faces outward. Going through the edge view, the
    # folded thumb disappears behind the fingers before changing screen side.
    def shape(mask, across, length):
        rear = warp(mask, 64.-across, length)[..., 0]
        front = warp(mask, 64.+across, length)[..., 0]
        return rear+(front-rear)*facing

    fingers = shape(main, u, along)
    thumb_alpha = shape(thumb, u/.83, 55.+(along-55.)/.86)*smooth((abs(c)-.18)/.55)
    hand_alpha = fingers+thumb_alpha*(1-fingers)
    _, nearest = ndi.distance_transform_edt(alpha < .50, return_indices=True)
    bark = tile[tuple(nearest)][..., :3]
    pigment = warp(bark, center+.85*(x-center), 60.+.70*(y-76.))
    pigment += .58*(pigment-ndi.gaussian_filter(pigment, (.90,.90,0.)))
    dorsal = 64.+u*(2.*facing-1.)
    channels = sum(np.exp(-((dorsal-p)/3.1)**2) for p in (42.,55.,72.))
    grooves = .19*channels*smooth((along-85.)/21.)
    ridge = .12*np.exp(-((along-91.)/22.)**2) + .08*np.exp(-(u/19.)**2)
    hand_rgb = pigment*(.82+ridge-grooves)[..., None]
    folded = thumb_alpha*(1-fingers)
    painted = hand_rgb*(fingers+.76*folded)[..., None]

    join = smooth((y-76.)/4.5)[..., None]
    old = np.dstack((tile[..., :3]*alpha[..., None], alpha))
    hand = np.dstack((painted, hand_alpha))
    return straighten(old+(hand-old)*join)


def bake_neutral_hands(atlas, source=HAND_SOURCE):
    """Replace the paint beyond each wrist in the 64-direction sleeve atlas."""
    with Image.open(source) as image:
        if image.size != (256, 192):
            raise ValueError("Expected 128×192 masks for dorsal hand and thumb")
        solid = np.asarray(image.convert("RGBA"), dtype="f4")[..., 3:4]/255.
    contours = [ndi.gaussian_filter(part, (1.6, 1.6, 0.))
                for part in np.split(solid, 2, axis=1)]
    atlas = atlas.copy()
    for direction in range(VIEWS):
        angle = direction*math.tau/VIEWS
        col, row = direction%COLS, direction//COLS
        for side in range(2):
            x, y = (2*col+side)*52, (2*row+1)*104
            tile = pixels(atlas, x, y, 52, 104)
            painted = neutral_hand(tile, angle, contours)
            # Keep the forearm and elbow paint byte-for-byte.
            atlas.paste(Image.fromarray(painted[77:]), (x, y+77))
    return atlas


def directions(sleeves, feet, painted_views):
    result = []
    front = np.float32((.35,.30,.20))
    zones = []
    for view, boxes in ((0,((99,75,123,119),(98,72,123,119))),
                        (6,((119,78,143,120),(61,78,84,120)))):
        rgba = painted_views[view].astype("f4")/255
        pair = []
        for x,y,right,bottom in boxes:
            part = rgba[y:bottom,x:right]
            solid = part[...,3]>.72
            pair.append(np.median(part[...,:3][solid],axis=0) if solid.any() else front)
        zones.append(pair)
    for image,w,h,foot in ((sleeves,52,104,False),(feet,40,56,True)):
        atlas=Image.new("RGBA",(2*w*COLS,2*h*(VIEWS//COLS)))
        for direction in range(VIEWS):
            angle=direction*math.tau/VIEWS
            col,row=direction%COLS,direction//COLS
            for side in (-1,1):
                i=(side+1)//2
                for section in (0,1):
                    tile=pixels(image,i*w,section*h,w,h)
                    if foot:
                        color=sole_tile(tile,angle,section)
                    else:
                        color=sleeve_tile(tile,angle,side,section,(front,zones[0][i],zones[1][i]))
                    atlas.paste(Image.fromarray(color),((2*col+i)*w,(2*row+section)*h))
        result.append(atlas if foot else bake_neutral_hands(atlas))
    return result
