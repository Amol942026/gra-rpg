"""Pack two painted plants and bake their rotating points of ground contact."""

import argparse
from pathlib import Path

import numpy as np
from PIL import Image


CELL = 192
DIAMETER = 144
ANGLES = 128


def plant(tile):
    alpha = tile.getchannel("A")
    bounds = alpha.point(lambda value: 255 if value > 32 else 0).getbbox()
    if not bounds:
        raise ValueError("Empty painted plant")
    x0, y0, x1, y1 = bounds
    bounds = (max(0, x0 - 8), max(0, y0 - 8), min(tile.width, x1 + 8), min(tile.height, y1 + 8))
    cropped = tile.crop(bounds)
    cropped.putalpha(cropped.getchannel("A").point(lambda value: value if value > 9 else 0))
    ratio = DIAMETER / max(x1 - x0, y1 - y0)
    size = tuple(round(dimension * ratio) for dimension in cropped.size)
    painted = cropped.convert("RGBa").resize(size, Image.Resampling.LANCZOS).convert("RGBA")
    image = Image.new("RGBA", (CELL, CELL))
    image.paste(painted, ((CELL - size[0]) // 2, (CELL - size[1]) // 2))
    return image


def ground_support(image):
    y, x = np.where(np.asarray(image.getchannel("A")) >= 64)
    x, y = x + .5 - CELL / 2, y + .5 - CELL / 2
    angles = np.arange(ANGLES) * (2 * np.pi / ANGLES)
    return np.max(np.sin(angles)[:, None] * x + np.cos(angles)[:, None] * y, axis=1)


def shadow():
    y, x = np.mgrid[:32, :64].astype(np.float32)
    radius = ((x - 31.5) / 30)**2 + ((y - 15.5) / 14)**2
    rgba = np.zeros((32, 64, 4), dtype=np.uint8)
    rgba[:, :, :3] = (48, 34, 24)
    rgba[:, :, 3] = np.rint(200 * np.maximum(0, 1 - radius)**1.85)
    return Image.fromarray(rgba)


def run(source, output, header, cards):
    image = Image.open(source).convert("RGBA")
    atlas = Image.new("RGBA", (2 * CELL + 64, CELL))
    supports = []
    for index in range(2):
        x0, x1 = image.width * index // 2, image.width * (index + 1) // 2
        edge = plant(image.crop((x0, 0, x1, image.height)))
        edge.save(cards / ("rdzawy.png" if index == 0 else "jasny.png"))
        atlas.paste(edge, (index * CELL, 0))
        supports.append(ground_support(edge))
    atlas.paste(shadow(), (2 * CELL, 0))
    # Save premultiplied RGBA to preserve thin branches through the mip chain.
    premultiplied = atlas.convert("RGBa")
    Image.frombytes("RGBA", premultiplied.size, premultiplied.tobytes()).save(output, optimize=True)
    lines = ["#pragma once", "", "// Baked by tools/media/desert_tumbleweed_atlas.py.",
             "namespace tumbleweed_contact {",
             f"inline constexpr int Cell={CELL}, Diameter={DIAMETER};",
             f"inline constexpr float Depth[2][{ANGLES}]={{"]
    for distances in supports:
        lines.append(" {")
        for at in range(0, ANGLES, 8):
            lines.append("  " + ",".join(f"{d:.4f}f" for d in distances[at:at + 8]) + ",")
        lines.append(" },")
    header.write_text("\n".join([*lines, "};", "}", ""]), encoding="utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("source", "output", "header", "cards"):
        parser.add_argument(name, type=Path)
    run(**vars(parser.parse_args()))
