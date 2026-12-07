"""Pack five painted views per duck and register the in-between silhouettes."""
from pathlib import Path
import argparse

import numpy as np
from PIL import Image


WIDTH, HEIGHT = 112, 88
ANCHOR = (56, 65)
SPECIES = ("krzyzowka", "cyraneczka", "czernica")
# Bill tip, base of bill, near eye and folded wing in the five registered views.
# In the rear view the first two points meet the edge of the head where the bill disappears.
FEATURES = (
    (((56,58),(56,44),(49,40),(39,44)), ((89,49),(78,37),(72,34),(42,46)),
     ((105,38),(91,29),(86,26),(47,54)), ((88,31),(82,28),(79,25),(65,61)),
     ((64,31),(62,30),(62,26),(73,61))),
    (((56,65),(56,52),(49,44),(39,48)), ((89,53),(77,42),(71,38),(48,48)),
     ((105,41),(91,36),(87,32),(47,51)), ((89,35),(82,32),(80,29),(66,52)),
     ((64,35),(62,34),(62,30),(71,59))),
    (((55,55),(55,42),(49,36),(39,51)), ((90,50),(79,40),(71,35),(45,53)),
     ((105,40),(92,33),(86,29),(48,51)), ((88,33),(81,30),(79,27),(66,54)),
     ((64,33),(62,32),(62,28),(70,59))),
)


def painted_views(sheet, row):
    width, height = sheet.size
    top, bottom = row * height // 3, (row + 1) * height // 3
    occupied = np.asarray(sheet)[top:bottom, :, 3] > 28
    cuts = [0]
    for column in range(1, 5):
        middle, span = width * column // 5, width // 18
        projection = occupied[:, middle-span:middle+span].sum(axis=0)
        gap = np.flatnonzero(projection == 0)
        if not len(gap):
            raise ValueError(f"No transparent gutter in row {row}, column {column}")
        cuts.append(middle-span + int(np.median(gap)))
    cuts.append(width)
    crops = []
    for left, right in zip(cuts, cuts[1:]):
        tile = sheet.crop((left, top, right, bottom))
        bounds = tile.getchannel("A").point(lambda a: 255 if a > 20 else 0).getbbox()
        if bounds is None:
            raise ValueError("Empty duck view")
        crops.append(tile.crop(bounds))
    scale = 94 / crops[2].width
    centers = (.50, .46, .46, .48, .50)
    waterlines = (.79, .84, .89, .80, .74)
    views = []
    for crop, cx, cy in zip(crops, centers, waterlines):
        size = tuple(round(n*scale) for n in crop.size)
        bird = crop.convert("RGBa").resize(size, Image.Resampling.LANCZOS).convert("RGBA")
        plate = Image.new("RGBA", (WIDTH, HEIGHT))
        plate.paste(bird, (round(ANCHOR[0]-cx*size[0]), round(ANCHOR[1]-cy*size[1])))
        views.append(plate)
    return views


def scanlines(plate):
    pixels = np.asarray(plate, dtype=np.float32) / 255.
    pixels[:, :, :3] *= pixels[:, :, 3:4]
    solid = pixels[:, :, 3] > .055
    rows = np.flatnonzero(solid.any(axis=1))
    return pixels, rows, solid[rows].argmax(axis=1)-1, WIDTH-solid[rows, ::-1].argmax(axis=1)


def bilinear(pixels, x, y):
    x, y = np.clip(x, 0, WIDTH-1), np.clip(y, 0, HEIGHT-1)
    ix, iy = x.astype(int), y.astype(int)
    nx, ny = np.minimum(ix+1, WIDTH-1), np.minimum(iy+1, HEIGHT-1)
    fx, fy = (x-ix)[..., None], (y-iy)[..., None]
    a = pixels[iy, ix]*(1-fx) + pixels[iy, nx]*fx
    b = pixels[ny, ix]*(1-fx) + pixels[ny, nx]*fx
    return a*(1-fy) + b*fy


def relative_features(source, points):
    _, rows, left, right = source
    px, py = np.asarray(points, dtype=float).T
    lo, hi = np.interp(py, rows, left), np.interp(py, rows, right)
    return np.stack((np.clip((px-lo)/(hi-lo), .01, .99), (py-rows[0])/(rows[-1]-rows[0])), axis=-1)


def register_features(uv, target, original):
    # Pin the margin to the feather contour and register the interior pigment.
    # Two unregistered bills would otherwise appear at once during head turns.
    edge = np.linspace(0, 1, 7)
    pins = np.array([(u,v) for v in edge for u in (0,1)] +
                    [(u,v) for u in (.25,.5,.75) for v in (0,1)])
    centers = np.concatenate((target, pins))
    shifts = np.concatenate((original-target, np.zeros_like(pins)))
    def weights(p):
        diff = (p[..., None, :]-centers)/(.24,.15)
        return np.exp(-.5*np.sum(diff*diff, axis=-1))
    coefficients = np.linalg.solve(weights(centers)+.006*np.eye(len(centers)), shifts)
    return uv + weights(uv) @ coefficients


def between(first, second, controls, t):
    # Register both painted waterlines and feather contours before mixing pigment.
    sources = (scanlines(first), scanlines(second))
    start, end = [(1-t)*sources[0][1][i] + t*sources[1][1][i] for i in (0,-1)]
    y, x = np.mgrid[:HEIGHT, :WIDTH]
    v = (y[:, :1]-start)/(end-start)
    strips = []
    for pixels, rows, left, right in sources:
        sy = rows[0]+v*(rows[-1]-rows[0])
        strips.append((pixels, sy, np.interp(sy,rows,left), np.interp(sy,rows,right)))
    left = (1-t)*strips[0][2] + t*strips[1][2]
    right = (1-t)*strips[0][3] + t*strips[1][3]
    u = (x-left)/np.maximum(right-left,1)
    landmarks = [relative_features(src, points) for src, points in zip(sources, controls)]
    target = (1-t)*landmarks[0]+t*landmarks[1]
    uv = np.stack(np.broadcast_arrays(u,v),axis=-1)
    colors = []
    for (pix,rows,left_edge,right_edge), points in zip(sources,landmarks):
        mapped = register_features(uv,target,points)
        sy = rows[0]+mapped[:,:,1]*(rows[-1]-rows[0])
        lo,hi = np.interp(sy,rows,left_edge),np.interp(sy,rows,right_edge)
        colors.append(bilinear(pix,lo+mapped[:,:,0]*(hi-lo),sy))
    # A newly exposed eye or bill belongs to one side of the turn. Keep a single
    # painted accent there; adjacent feather colors can dissolve continuously.
    rgb = [color[:,:,:3]/np.maximum(color[:,:,3:4],1e-6) for color in colors]
    different = np.max(np.abs(rgb[0]-rgb[1]),axis=2,keepdims=True)
    accent = np.clip((different-.09)/.18,0,1)*np.minimum(colors[0][:,:,3:4],colors[1][:,:,3:4])
    pigment_mix = (1-accent)*(t*t*(3-2*t))+accent*float(t>.5)
    mixed = (1-pigment_mix)*colors[0]+pigment_mix*colors[1]
    outlines = [bilinear(pix,lo+u*(hi-lo),sy) for pix,sy,lo,hi in strips]
    contour = (1-t)*outlines[0]+t*outlines[1]
    mixed[:, :, :3] /= np.maximum(mixed[:, :, 3:4], 1e-6)
    edge_color = contour[:,:,:3]/np.maximum(contour[:,:,3:4],1e-6)
    valid = np.clip(mixed[:,:,3:4]/.18,0,1)
    mixed[:,:,:3] = valid*mixed[:,:,:3] + (1-valid)*edge_color
    mixed[:,:,3] = contour[:,:,3]
    return Image.fromarray(np.uint8(np.rint(255*np.clip(mixed,0,1))))


def pack(source, output, profiles):
    if output.exists():
        raise FileExistsError(output)
    profiles.mkdir(parents=True, exist_ok=True)
    atlas = Image.new("RGBA", (WIDTH*17, HEIGHT*3))
    with Image.open(source) as image:
        sheet = image.convert("RGBA")
        for row, name in enumerate(SPECIES):
            views = painted_views(sheet, row)
            views[2].save(profiles / (name+".png"))
            for frame in range(17):
                view, n = divmod(frame, 4)
                plate = views[view] if n == 0 else between(views[view], views[view+1], FEATURES[row][view:view+2], n/4.)
                box = plate.getchannel("A").point(lambda a: 255 if a > 12 else 0).getbbox()
                if not box or min(box[0], box[1], WIDTH-box[2], HEIGHT-box[3]) < 3:
                    raise ValueError(f"Clipped {name} view {frame}: {box}")
                atlas.paste(plate, (frame*WIDTH, row*HEIGHT))
    atlas.save(output, optimize=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("source", "output", "profiles"):
        parser.add_argument(arg, type=Path)
    args = parser.parse_args()
    pack(args.source, args.output, args.profiles)
