"""Clean the graded squirrel atlas without changing its animation cells."""
from pathlib import Path
from time import perf_counter

import bpy
import numpy as np

from forest_squirrel_turn import CELL, COLUMNS, FRAMES, HEADINGS, ROWS


LUMA = np.array((.2126,.7152,.0722),dtype=np.float32)


def ease(low, high, values):
    t = np.clip((values-low)/(high-low),0.,1.)
    return t*t*(3.-2.*t)


def read_atlas(path):
    image = bpy.data.images.load(str(path),check_existing=False)
    if tuple(image.size) != (CELL*COLUMNS,CELL*ROWS):
        raise ValueError(f"Incorrect squirrel atlas size at {path}")
    sample = np.empty(CELL*COLUMNS*CELL*ROWS*4,dtype=np.float32)
    image.pixels.foreach_get(sample)
    return sample.reshape(CELL*ROWS,CELL*COLUMNS,4)[::-1]


def extend_fur(rgb, alpha):
    """Carry colors from the opaque fur into the cell's filtering gutter."""
    present = alpha>=.93
    paint = np.where(present[...,None],rgb,0.)
    for _ in range(7):
        colors = np.pad(paint,((1,1),(1,1),(0,0)))
        mask = np.pad(present,1)
        total = np.zeros_like(paint)
        count = np.zeros_like(alpha)
        for y,x in ((0,0),(0,1),(0,2),(1,0),(1,2),(2,0),(2,1),(2,2)):
            total += colors[y:y+CELL,x:x+CELL]
            count += mask[y:y+CELL,x:x+CELL]
        add = (count>0)&~present
        paint[add] = total[add]/count[add,None]
        present |= add
    return paint,present


def inner_coverage(alpha):
    p = np.pad(alpha,1)
    return np.minimum.reduce((alpha,p[:-2,1:-1],p[2:,1:-1],p[1:-1,:-2],p[1:-1,2:]))


def clean_cell(grade, source_alpha):
    rgb = grade[...,:3]
    coverage = source_alpha*ease(.055,.60,source_alpha)
    inside = inner_coverage(coverage)
    carried,valid = extend_fur(rgb,inside)
    # Include the opaque fringe when it borders transparency. Basing this
    # weight on the sample's alpha alone leaves that bright row intact.
    weight = (1.-ease(.34,.95,inside))*valid
    fur_luma = carried@LUMA
    graded_luma = rgb@LUMA
    taper = np.minimum(.92,graded_luma/np.maximum(fur_luma,1e-5))
    target = np.where((source_alpha>.16)[...,None],carried*taper[...,None],carried)
    output = np.empty_like(grade)
    output[...,:3] = rgb+(target-rgb)*weight[...,None]
    recessed = .62*coverage+.38*inside
    # Keep thin connected paws and fur at antialiasing coverage while
    # softening the adjoining opaque row.
    thin_fur = np.minimum(coverage,.324*ease(.09,.315,coverage))
    output[...,3] = np.maximum(recessed,thin_fur)
    return output


def run(original, graded, output):
    output = Path(output)
    start = perf_counter()
    before,grade = read_atlas(original),read_atlas(graded)
    pixels = np.zeros_like(before)
    for frame in range(FRAMES*HEADINGS):
        column,row = frame%COLUMNS,frame//COLUMNS
        y,x = row*CELL,column*CELL
        cell = (slice(y,y+CELL),slice(x,x+CELL))
        pixels[cell] = clean_cell(grade[cell],before[cell][...,3])
    image = bpy.data.images.new("Wiewiórka · półcień i czysta alfa",width=CELL*COLUMNS,height=CELL*ROWS,alpha=True)
    image.alpha_mode = "STRAIGHT"
    image.colorspace_settings.name = "sRGB"
    image.pixels.foreach_set(np.ascontiguousarray(pixels[::-1]).ravel())
    image.file_format = "PNG"
    image.filepath_raw = str(output/"wiewiorki.png")
    image.save()
    print({"render_seconds":perf_counter()-start,"cells":FRAMES*HEADINGS,
           "rgba_atlas":str(output/"wiewiorki.png")})
