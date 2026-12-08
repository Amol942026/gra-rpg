"""Export the forest relief material and the six cells of marsh pond life."""

import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter


CELL_W, CELL_H = 160, 128
FROG_PIVOT = (83, 92)


def periodic(image):
    """Make opposite edges equal without mirroring the interior blade pattern."""
    data = np.asarray(image, dtype=np.float32).copy()
    feather = np.linspace(1., 0., 34, dtype=np.float32)
    feather = (feather**2*(3 - 2*feather))[:, None, None]
    for axis in (0, 1):
        sides = np.swapaxes(data, 0, axis)
        first, last = sides[:len(feather)], sides[-1:-len(feather)-1:-1]
        center = (first + last)*.5
        first += (center - first)*feather
        last += (center - last)*feather
    return Image.fromarray(np.uint8(np.rint(data)))


def grass_material(source, output):
    ground = periodic(Image.open(source).convert("RGB").resize((640, 640), Image.Resampling.LANCZOS))
    luma = ground.convert("L")
    short = np.asarray(luma.filter(ImageFilter.GaussianBlur(1.0)), dtype=np.float32)
    long = np.asarray(luma.filter(ImageFilter.GaussianBlur(6.7)), dtype=np.float32)
    relief = np.clip((.65*short + .35*long - 25.)/68., 0., 1.)
    material = ground.convert("RGBA")
    material.putalpha(Image.fromarray(np.uint8(np.rint(relief*255))))
    # The green artwork and the height channel share a repeat seam.
    periodic(material).save(output, optimize=True)


def defringe(image):
    pixels = np.array(image)
    rgb, alpha = pixels[..., :3], pixels[..., 3]
    known = alpha > 6
    for _ in range(5):
        old = known.copy()
        for dy, dx in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            near = np.roll(old, (dy, dx), (0, 1))
            found = ~known & near
            rgb[found] = np.roll(rgb, (dy, dx), (0, 1))[found]
            known |= found
    return Image.fromarray(pixels)


def pond_atlas(source, output, cards):
    orig = Image.open(source).convert("RGBA")
    if orig.size != (1536, 1024):
        raise ValueError(f"Unexpected Sunburst sheet layout: {orig.size}")
    sheet = Image.new("RGBA", (3*CELL_W, 2*CELL_H))
    # Register the three frog paintings to their belly and feet. Keep one
    # common scale so the body stays the same size as its legs unfold.
    per_pose_pivots = ((254, 870), (775, 814), (1325, 800))
    names = ("liscie", "lilia-biala", "lilia-rozowa", "zaba-spoczynek", "zaba-wybicie", "zaba-lot")
    for i, name in enumerate(names):
        col, row = i % 3, i // 3
        cell = Image.new("RGBA", (CELL_W, CELL_H))
        tile = orig.crop((512*col, 512*row, 512*(col+1), 512*(row+1)))
        alpha = tile.getchannel("A")
        contour = alpha.point(lambda value: value if value >= 10 else 0)
        tile.putalpha(contour)
        bounds = contour.getbbox()
        if not bounds:
            raise ValueError(f"No opaque art for {name}")
        chunk = tile.crop(bounds)
        scale = .26 if row else 126/max(chunk.size)
        w, h = (round(side*scale) for side in chunk.size)
        resized = chunk.convert("RGBa").resize((w, h), Image.Resampling.LANCZOS).convert("RGBA")
        if row:
            ax, ay = per_pose_pivots[col]
            left = round(FROG_PIVOT[0] - (ax - 512*col - bounds[0])*scale)
            top = round(FROG_PIVOT[1] - (ay - 512*row - bounds[1])*scale)
        else:
            left, top = (CELL_W - w)//2, (CELL_H - h)//2
        if min(left, top, CELL_W-left-w, CELL_H-top-h)<2:
            raise ValueError(f"Clipped margins for {name}: {(left, top, w, h)}")
        cell.paste(resized, (left, top))
        cell = defringe(cell)
        cell.save(cards/(name+".png"))
        sheet.paste(cell, (col*CELL_W, row*CELL_H))
    sheet.save(output, optimize=True)


def clump_atlas(source, output):
    painting = Image.open(source).convert("RGBA")
    bounds = (0, 598, 1550, painting.width)
    if painting.size != (2172, 724):
        raise ValueError(f"Unexpected grass clump sheet layout: {painting.size}")
    atlas = Image.new("RGBA", (384, 96))
    for i, size in enumerate(((91, 73), (114, 68), (92, 48))):
        clump = painting.crop((bounds[i], 0, bounds[i + 1], painting.height))
        alpha = clump.getchannel("A").point(lambda value: value if value > 10 else 0)
        clump.putalpha(alpha)
        box = alpha.getbbox()
        if not box:
            raise ValueError(f"Grass clump {i} is empty")
        resized = clump.crop(box).convert("RGBa")
        resized.thumbnail(size, Image.Resampling.LANCZOS)
        cell = Image.new("RGBA", (128, 96))
        cell.paste(resized.convert("RGBA"), ((128-resized.width)//2,79-resized.height))
        atlas.paste(defringe(cell), (128*i, 0))
    atlas.save(output, optimize=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for field in ("grass", "marsh", "output", "cards"):
        parser.add_argument(field, type=Path)
    args = parser.parse_args()
    grass_material(args.grass, args.output/"trawa.png")
    pond_atlas(args.marsh, args.output/"lilie-i-zaba.png", args.cards)
