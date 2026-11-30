"""Bake direction-dependent planar paintings of the Keeper's bronze bell."""
from argparse import ArgumentParser
import hashlib
import json
import math
from pathlib import Path
from time import perf_counter

import numpy as np
from PIL import Image
from scipy import ndimage as ndi

from marsh_keeper_bell import CELL, DENSITY, SAMPLES, flatten, save_master, soft_edge


HEADINGS = 24
APERTURES = 12
COLUMNS = 18
ROWS = HEADINGS * APERTURES // COLUMNS
WIDTH, HEIGHT = (edge * DENSITY for edge in CELL)
Y, X = (np.indices((CELL[1] * SAMPLES, CELL[0] * SAMPLES), dtype="f4") + .5) / SAMPLES
X -= 18


def gaussian(value, width):
    return np.exp(-(value / width) ** 2)


def ellipse(x, y, rx, ry):
    return (1. - np.hypot(x / rx, y / ry)) * min(rx, ry)


def layer(color, coverage):
    rgba = np.dstack((np.broadcast_to(color, (*X.shape, 3)), 255. * coverage))
    image = Image.fromarray(np.clip(np.rint(rgba), 0, 255).astype("u1"))
    return image.resize((WIDTH, HEIGHT), Image.Resampling.LANCZOS)


def relief(source):
    pixels = np.asarray(source.convert("RGBA"), dtype="f4")
    _, nearest = ndi.distance_transform_edt(pixels[..., 3] < 128, return_indices=True)
    luma = pixels[..., :3][tuple(nearest)] @ np.float32((.24, .67, .09))
    return np.clip(luma - ndi.gaussian_filter(luma, 2.), -19., 19.)


def paint(texture, yaw, aperture):
    # Each height is a curved, painted cross section of the same bell.
    # Its oblong casting and relief move with the character's heading.
    side, forward = math.cos(yaw), math.sin(yaw)
    breadth = math.hypot(1.055 * side, .91 * forward)
    neck = .58 * side
    lip_center = 32.45 - .35 * forward - .23 * aperture
    mouth = (3.18 + 4.88 * aperture) * (1.02 + .068 * forward)
    brim_radius = 14.8 * breadth
    body_y = np.clip(Y - .66 * side * X / 14., 0., None)
    radius = breadth * np.interp(body_y, (9, 10.5, 12, 13.8, 16, 21, 25.5, 28.4, 31.6),
                                (3.2, 6.2, 8.2, 9.35, 9.7, 9., 10.9, 12.6, 14.6))
    center = neck * np.clip((body_y - 6.) / 8., 0., 1.)
    u = np.clip((X - center) / radius, -1., 1.)
    roundness = np.sqrt(1. - u * u)
    section = np.arcsin(u) + yaw - math.pi / 2

    crown_y = 9.15 + 1.42 * (1. - roundness)
    body_span = np.minimum(radius - abs(X - center), np.minimum(body_y - crown_y, lip_center - body_y))
    shell = soft_edge(body_span)
    eye_y = 6.1 + .24 * forward
    eye_w = 1.95 + 1.75 * abs(forward)
    eye_x = X - .58 * side * (Y - 6.) / 3.
    eye = soft_edge(ellipse(eye_x, Y - eye_y, eye_w, 3.06))
    eye *= 1. - soft_edge(ellipse(eye_x + .16 * side, Y - eye_y + .15, .5 + 1.14 * abs(forward), 1.45))
    clasp = soft_edge(ellipse(X - neck, Y - 9.66, 3.62 * breadth, 1.87))
    hook = np.maximum(eye, clasp)
    hook_color = (np.array((75., 70., 45.)) +
                  gaussian(eye_x + .7, 1.2)[..., None] * np.array((66., 57., 30.)))

    tex = ndi.map_coordinates(texture, (Y * DENSITY, (X / breadth + 18.) * DENSITY), order=1, mode="nearest")
    shoulder = gaussian(body_y - 14.1 + .48 * u, 2.65)
    reflected = gaussian(u - .72, .22) * roundness
    glaze = gaussian(u + .42, .67) * (.68 + .32 * roundness)
    arc = body_y - 1.72 * roundness
    band = 31. * gaussian(arc - 12.1, .48) + 29. * gaussian(arc - 24.4, .55)
    inset = 21. * gaussian(arc - 14., .54) + 27. * gaussian(arc - 25.47, .60)
    # A pointed casting seam, a small front cartouche and irregular patina
    # are tied to the painted surface rather than the screen or highlights.
    band_y = gaussian(arc - 18.5, 3.1)
    seam = gaussian(np.sin((section + .22) * 2.), .15) * band_y
    crest_u = np.sin(section - .29)
    crest_v = (arc - 18.8) / 3.3
    face = np.clip(np.cos(section - .29), 0., 1.)
    diamond = abs(crest_u + .12 * crest_v) * 3.0 + abs(crest_v)
    crest = (43. * gaussian(diamond - .72, .21) -
             25. * gaussian(diamond - .38, .20)) * face
    rib_v = (arc - 19.) / 4.2
    rib_u = np.sin(section + .77 + .16 * rib_v)
    rib = (28. * gaussian(rib_u + .095, .115) -
           20. * gaussian(rib_u - .05, .108)) * np.clip(np.cos(section + .77), 0., 1.)
    rib *= gaussian(rib_v, .79)
    patina = (5.2 * np.sin(7. * section + .48 * body_y)
              + 3.2 * np.sin(11. * section - .67 * body_y)
              + 2.3 * np.sin(3. * section + .21 * body_y)) * roundness
    bronze = np.array((43., 53., 45.)) + glaze[..., None] * np.array((52., 49., 28.))
    bronze += (shoulder * (.33 + .67 * glaze))[..., None] * np.array((29., 24., 15.))
    bronze += reflected[..., None] * np.array((20., 24., 19.))
    bronze += (band * (.38 + .62 * glaze) - inset + .37 * tex)[..., None] * np.array((1.22, .99, .63))
    bronze += (patina + 9. * seam)[..., None] * np.array((.37, 1.05, .82))
    bronze += (crest + rib)[..., None] * np.array((1.20, .91, .50))
    body = layer(np.where(shell[..., None] >= .5, bronze, hook_color), np.maximum(hook, shell))

    # Concentric far and near edges make the lip thick enough to read in game.
    # The inset neck of the cavity grows darker towards its upper far wall.
    xx = X - .86 * center
    yy = Y - lip_center + .65 * side * xx / brim_radius
    outer = ellipse(xx, yy, brim_radius, mouth)
    inner = ellipse(xx, yy + .31, brim_radius - 2.52, max(1.26, mouth - 1.47))
    front_lip = np.clip(.49 + .54 * yy / mouth, 0., 1.)
    lateral_light = gaussian(xx + 4.3, 7.4)
    bevel = (.53 + .47 * front_lip) * gaussian(outer - .32, .54)
    ridge = gaussian(inner + .40, .43) * (.20 + .8 * front_lip)
    antique = np.array((65., 66., 47.)) + lateral_light[..., None] * np.array((36., 30., 16.))
    antique += (bevel + .78 * ridge)[..., None] * np.array((77., 60., 32.))
    antique -= gaussian(outer - .93, .47)[..., None] * np.array((25., 24., 17.))
    antique += (.29 * tex)[..., None]
    lip = layer(antique, soft_edge(outer))

    deep = gaussian(yy + .38 * mouth, .74 * mouth) * gaussian(xx - 1.35 * side, .81 * brim_radius)
    wash = gaussian(yy - .58 * mouth, .41 * mouth) * gaussian(xx + 4.7, .72 * brim_radius)
    inside = np.array((41., 41., 27.)) - deep[..., None] * np.array((27., 28., 18.))
    inside += wash[..., None] * np.array((41., 33., 16.))
    inside += gaussian(inner - .32, .45)[..., None] * front_lip[..., None] * np.array((11., 8., 3.))
    cavity = layer(inside + (.19 * tex)[..., None], soft_edge(inner))

    clapper_x = .93 * side
    clapper_y = -.36 + .23 * mouth
    stalk_x = clapper_x + .23 * side * (yy - clapper_y)
    stalk = soft_edge(ellipse(xx - stalk_x, yy - clapper_y + .28 * mouth, .56, .63 * mouth))
    ball = soft_edge(ellipse(xx - clapper_x, yy - clapper_y, 1.62, 1.08 + .87 * aperture))
    clapper_color = (np.array((57., 55., 35.)) +
                     gaussian(xx - clapper_x + .45, .87)[..., None] * np.array((57., 45., 21.)))
    heart = layer(clapper_color, np.maximum(.68 * stalk, ball) * soft_edge(inner - .7))
    return body, lip, cavity, heart


def premultiply(image):
    tile = np.asarray(image).copy()
    tile[..., 3][tile[..., 3] < 8] = 0
    tile[..., :3] = np.rint(tile[..., :3].astype("f4") * tile[..., 3:4] / 255.).astype("u1")
    return tile


def bake(source, output, master=None):
    start = perf_counter()
    with Image.open(source) as source_image:
        if source_image.size != (WIDTH, HEIGHT) or not source_image.convert("RGBA").getchannel("A").getbbox():
            raise ValueError("Expected a visible 72 × 84 painted bell reference")
        material = relief(source_image)
    atlas = Image.new("RGBA", (WIDTH * COLUMNS, HEIGHT * ROWS))
    boxes = set()
    for heading in range(HEADINGS):
        for aperture in range(APERTURES):
            layers = paint(material, math.tau * heading / HEADINGS, aperture / (APERTURES - 1))
            cell = flatten(layers)
            tile = premultiply(cell)
            if (np.any(tile[(0, -1), :, 3]) or np.any(tile[:, (0, -1), 3])
                or not np.all(tile[..., :3] <= tile[..., 3:4])):
                raise ValueError(f"Invalid atlas border or alpha at heading {heading}, aperture {aperture}")
            boxes.add(cell.getchannel("A").getbbox())
            index = heading * APERTURES + aperture
            atlas.paste(Image.fromarray(tile), (index % COLUMNS * WIDTH, index // COLUMNS * HEIGHT))
            if master and heading == HEADINGS // 4 and aperture == APERTURES // 2:
                save_master(layers, master)
    if len(boxes) < 10:
        raise RuntimeError("The selected headings and openings flatten to the same outline")
    atlas.save(output)
    return {
        "headings": HEADINGS, "apertures": APERTURES,
        "cell": [WIDTH, HEIGHT], "columns": COLUMNS, "rows": ROWS,
        "logical_pivot": [18, 6], "color": "RGBA8 premultiplied", "atlas": list(atlas.size),
        "source": str(source), "source_sha256": hashlib.sha256(source.read_bytes()).hexdigest(),
        "sha256": hashlib.sha256(output.read_bytes()).hexdigest(),
        "paint_seconds": round(perf_counter() - start, 3),
    }


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--master", type=Path)
    parser.add_argument("--receipt", type=Path)
    args = parser.parse_args()
    report = json.dumps(bake(args.source, args.output, args.master), indent=2)
    if args.receipt:
        args.receipt.write_text(report + "\n", encoding="utf8")
    print(report)
