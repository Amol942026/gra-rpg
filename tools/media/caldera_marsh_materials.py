"""Export molten droplets and pack marsh sedge relief with the original peat."""

import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

from scenery_four_regions import defringe, periodic


def magma_atlas(source, out, cards):
    painting = Image.open(source).convert("RGBA")
    atlas = Image.new("RGBA", (336, 112))
    for i, name in enumerate(("zuzel", "magma", "zar")):
        left, right = painting.width*i//3, painting.width*(i + 1)//3
        art = painting.crop((left, 0, right, painting.height))
        clean_alpha = art.getchannel("A").point(lambda value: value if value >= 10 else 0)
        art.putalpha(clean_alpha)
        box = clean_alpha.getbbox()
        if not box:
            raise ValueError(f"No painted magma for {name}")
        w, h = box[2]-box[0], box[3]-box[1]
        ratio = 92/max(w, h)
        art = art.crop(box).convert("RGBa").resize((round(w*ratio), round(h*ratio)),
                           Image.Resampling.LANCZOS).convert("RGBA")
        cell = Image.new("RGBA", (112, 112))
        cell.paste(art, ((112-art.width)//2, (112-art.height)//2))
        cell = defringe(cell)
        cell.save(cards/(name+".png"))
        atlas.paste(cell, (112*i, 0))
    atlas.save(out, optimize=True)


def marsh_material(painting, base, out):
    peat = Image.open(base).convert("RGBA")
    source = Image.open(painting).convert("L").resize(peat.size, Image.Resampling.LANCZOS)
    source = periodic(source.convert("RGB")).convert("L")
    near = np.asarray(source.filter(ImageFilter.GaussianBlur(.64)), dtype=np.float32)
    broad = np.asarray(source.filter(ImageFilter.GaussianBlur(6.5)), dtype=np.float32)
    luminance = np.clip(near+.42*(near-broad), 0, 255)
    low, high = np.percentile(luminance, (6, 95))
    height = np.clip((luminance-low)/(high-low), 0, 1)
    alpha = periodic(Image.fromarray(np.uint8(np.rint(height*255))).convert("RGB")).convert("L")
    peat.putalpha(alpha)
    peat.save(out, optimize=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("magma", "sedges", "peat", "out", "cards"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    magma_atlas(args.magma, args.out/"kule-magmy.png", args.cards)
    marsh_material(args.sedges, args.peat, args.out/"torf-runo.png")
