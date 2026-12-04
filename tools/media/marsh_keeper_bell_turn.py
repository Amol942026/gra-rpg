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


HEADINGS = 32
APERTURES = 16
COLUMNS = 24
ROWS = (HEADINGS * APERTURES + COLUMNS - 1) // COLUMNS
SIGHT_MIN, SIGHT_MAX = -.82, .70
FACE_RADIUS, PROFILE_RADIUS = 1., .67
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


def patina_map(path):
    with Image.open(path) as image:
        grain = np.asarray(image.convert("L"), dtype="f4")
    dark, light = np.percentile(grain, (8, 92))
    if light - dark < 2:
        raise ValueError("Expected visible tonal variation in the bell patina")
    grain = np.clip((grain - dark) * (2. / (light - dark)) - 1., -1., 1.)
    # Mirror the sampling domain so the patina joins cleanly around the bell.
    return np.concatenate((grain, grain[:, ::-1]), axis=1)


def paint(texture, yaw, aperture, patina=None):
    # Project the same succession of painted rings onto a 2D card. Negative
    # sight angles show the crown and outside of the lip. The hollow and its
    # far wall become visible only once the lip actually points at the viewer.
    sight = SIGHT_MIN + (SIGHT_MAX - SIGHT_MIN) * aperture
    axial = math.sqrt(1. - sight * sight)
    side, forward = math.cos(yaw), math.sin(yaw)
    lateral_axis = FACE_RADIUS * forward
    fore_axis = PROFILE_RADIUS * side
    breadth = math.hypot(lateral_axis, fore_axis)
    depth = FACE_RADIUS * PROFILE_RADIUS / breadth
    # The ellipse's near arc shears on the painted card at oblique headings.
    skew = -sight * side * forward * (PROFILE_RADIUS**2 - FACE_RADIUS**2) / breadth**2 * X
    brim_radius = 14.4 * breadth
    brim_depth = 14.4 * depth
    lip_center = 6. + 25. * axial
    bottom_edge = lip_center + 1.33 * axial
    heights = (2.3, 4.1, 6., 8.5, 11., 15.5, 19.5, 22.8, 25., 26.33)
    cross_sections = (2.1, 4.9, 7.7, 9.3, 9.6, 9.2, 10.5, 12.55, 14.4, 14.4)
    # Locate the projected front arc before drawing its paint and ribs.
    def section_depth(height):
        ring = np.interp(height, heights, cross_sections)
        across = X / (breadth * ring)
        return 6. + axial * height + skew - sight * depth * ring * np.sqrt(np.maximum(0., 1. - across * across))

    lo = np.full_like(X, heights[0])
    hi = np.full_like(X, heights[-1])
    for _ in range(9):
        mid = .5 * (lo + hi)
        before = section_depth(mid) <= Y
        lo = np.where(before, mid, lo)
        hi = np.where(before, hi, mid)
    height = .5 * (lo + hi)
    radius = breadth * np.interp(height, heights, cross_sections)
    u = np.clip(X / radius, -1., 1.)
    roundness = np.sqrt(1. - u * u)
    # The visible decoration follows the same point on the elliptical casting.
    section = np.arctan2(lateral_axis * u - fore_axis * roundness,
                         fore_axis * u + lateral_axis * roundness)
    weathering = np.zeros_like(height)
    if patina is not None:
        rows, columns = patina.shape
        weathering = ndi.map_coordinates(
            patina, (np.clip((height - 2.3) / 24., 0., 1.) * (rows-1), section * columns / math.tau),
            order=1, mode="grid-wrap",
        )
    close_to_rim = np.sqrt(np.maximum(0., 1. - (X / brim_radius)**2))
    crown_y = 7. + 3. * (1. - roundness) * axial + .6 * sight
    front_edge = bottom_edge + skew - sight * brim_depth * close_to_rim
    body_span = np.minimum(radius - abs(X), np.minimum(Y - crown_y, front_edge - Y))
    shell = soft_edge(body_span)
    eye_y = 5.65 + .43 * sight
    eye_w = 1.4 + 1.6 * abs(forward)
    eye = soft_edge(ellipse(X, Y - eye_y, eye_w, 3.06))
    eye *= 1. - soft_edge(ellipse(X, Y - eye_y + .15, .48 + 1.07 * abs(forward), 1.42))
    clasp = soft_edge(ellipse(X, Y - (6.4 + 2.47 * axial), 3.77 * breadth, 1.68))
    pin = soft_edge(ellipse(X, Y - 5.53, 1.48, .71))
    hook = np.maximum(np.maximum(eye, clasp), pin)
    hook_color = (np.array((75., 70., 45.)) +
                  gaussian(X + .7, 1.2)[..., None] * np.array((66., 57., 30.)))

    tex = ndi.map_coordinates(texture, ((height + 6.) * DENSITY, (X / breadth + 18.) * DENSITY),
                              order=1, mode="nearest")
    shoulder = gaussian(height - 6.1 + .48 * u, 2.65)
    reflected = gaussian(u - .75, .24) * roundness
    glaze = gaussian(u + .43, .59) * (.61 + .39 * roundness)
    band = 27. * gaussian(height - 7.9, .46) + 31. * gaussian(height - 20.5, .55)
    inset = 22. * gaussian(height - 8.72, .43) + 23. * gaussian(height - 21.42, .45)
    # A pointed casting seam, a small front cartouche and irregular patina
    # are tied to the painted surface rather than the screen or highlights.
    band_y = gaussian(height - 14.2, 3.1)
    seam = gaussian(np.sin((section + .22) * 2.), .15) * band_y
    crest_u = np.sin(section)
    crest_v = (height - 14.) / 3.2
    face = np.clip(np.cos(section), 0., 1.)
    diamond = abs(crest_u + .12 * crest_v) * 3.0 + abs(crest_v)
    crest = (54. * gaussian(diamond - .72, .19) -
             25. * gaussian(diamond - .45, .20)) * face
    rib_v = (height - 14.) / 4.2
    rib_u = np.sin(section + .77 + .16 * rib_v)
    rib = (28. * gaussian(rib_u + .095, .115) -
           20. * gaussian(rib_u - .05, .108)) * np.clip(np.cos(section + .77), 0., 1.)
    rib *= gaussian(rib_v, .79)
    casting = (4.8 * np.sin(7. * section + .48 * height)
               + 3.0 * np.sin(11. * section - .67 * height)) * roundness
    bronze = np.array((48., 51., 39.)) + glaze[..., None] * np.array((74., 70., 48.))
    bronze += (shoulder * (.43 + .57 * glaze))[..., None] * np.array((25., 24., 18.))
    bronze += reflected[..., None] * np.array((18., 23., 18.))
    bronze += (.63 * band * (.44 + .56 * glaze) - .76 * inset + .70 * tex)[..., None]
    bronze += (casting + 7. * seam + 19. * weathering)[..., None] * np.array((.85, 1.05, .87))
    bronze += (crest + rib)[..., None] * np.array((.72, .64, .48))
    body = layer(np.where(shell[..., None] >= .5, bronze, hook_color), np.maximum(hook, shell))

    xx = X
    yy = Y - lip_center - skew
    mouth = .78 + max(0., sight) * brim_depth
    outer = ellipse(xx, yy, brim_radius, mouth)
    inner = ellipse(xx, yy + .17 * axial, (14.4 - 2.41) * breadth, max(.65, mouth - 1.36))
    front_lip = np.clip(.49 + .54 * yy / mouth, 0., 1.)
    lateral_light = gaussian(xx + 4.3, 7.4)
    bevel = (.53 + .47 * front_lip) * gaussian(outer - .32, .54)
    ridge = gaussian(inner + .40, .43) * (.20 + .8 * front_lip)
    antique = np.array((69., 71., 53.)) + lateral_light[..., None] * np.array((32., 30., 19.))
    antique += (bevel + .78 * ridge)[..., None] * np.array((48., 43., 32.))
    antique -= gaussian(outer - .93, .47)[..., None] * np.array((25., 24., 17.))
    antique += (.46 * tex + 12. * weathering)[..., None]
    if sight <= 0.:
        # Only the thick outside bead is visible through the raised-crown
        # views. Its near arc is the lower edge, not a painted oval over it.
        lip_axis = lip_center + skew - sight * brim_depth * close_to_rim + .54 * axial
        bevel = gaussian(Y-lip_axis, .65)
        antique += bevel[..., None] * np.array((36., 34., 25.)) * lateral_light[...,None]
        lip = layer(antique, soft_edge(np.minimum(brim_radius-abs(xx), 1.11*axial-abs(Y-lip_axis))))
        empty = Image.new("RGBA", (WIDTH, HEIGHT))
        return body, lip, empty, empty
    lip = layer(antique, soft_edge(outer))

    deep = gaussian(yy + .38 * mouth, .74 * mouth) * gaussian(xx - 1.35 * side, .81 * brim_radius)
    wash = gaussian(yy - .58 * mouth, .41 * mouth) * gaussian(xx + 4.7, .72 * brim_radius)
    inside = np.array((41., 41., 27.)) - deep[..., None] * np.array((27., 28., 18.))
    inside += wash[..., None] * np.array((41., 33., 16.))
    inside += gaussian(inner - .32, .45)[..., None] * front_lip[..., None] * np.array((11., 8., 3.))
    inside_visible = np.clip(sight/.14, 0., 1.)
    cavity = layer(inside + (.19 * tex)[..., None], soft_edge(inner)*inside_visible)

    clapper_x = .93 * side
    clapper_y = -.36 + .23 * mouth
    stalk_x = clapper_x + .23 * side * (yy - clapper_y)
    stalk = soft_edge(ellipse(xx - stalk_x, yy - clapper_y + .28 * mouth, .56, .63 * mouth))
    ball = soft_edge(ellipse(xx - clapper_x, yy - clapper_y, 1.62, 1.08 + 1.02 * sight))
    clapper_color = (np.array((57., 55., 35.)) +
                     gaussian(xx - clapper_x + .45, .87)[..., None] * np.array((57., 45., 21.)))
    heart = layer(clapper_color, np.maximum(.68 * stalk, ball) * soft_edge(inner - .7)*inside_visible)
    return body, lip, cavity, heart


def premultiply(image):
    tile = np.asarray(image).copy()
    tile[..., 3][tile[..., 3] < 8] = 0
    tile[..., :3] = np.rint(tile[..., :3].astype("f4") * tile[..., 3:4] / 255.).astype("u1")
    return tile


def bake(source, output, master=None, patina=None):
    start = perf_counter()
    with Image.open(source) as source_image:
        if source_image.size == (8*WIDTH, 4*HEIGHT):
            # Sample the original flat-shaded bronze from its mid-angle tile.
            tile = source_image.convert("RGBA").crop((0, 2*HEIGHT, WIDTH, 3*HEIGHT))
            rgba = np.array(tile)
            rgba[..., :3] = np.rint(rgba[..., :3]*255. / np.maximum(1, rgba[..., 3:4])).clip(0,255)
            source_image = Image.fromarray(rgba)
        if source_image.size != (WIDTH, HEIGHT) or not source_image.convert("RGBA").getchannel("A").getbbox():
            raise ValueError("Expected a visible 72 × 84 painted bell reference")
        material = relief(source_image)
    weathering = patina_map(patina) if patina else None
    atlas = Image.new("RGBA", (WIDTH * COLUMNS, HEIGHT * ROWS))
    boxes = set()
    for heading in range(HEADINGS):
        for aperture in range(APERTURES):
            layers = paint(material, math.tau * heading / HEADINGS, aperture / (APERTURES - 1), weathering)
            cell = flatten(layers)
            tile = premultiply(cell)
            if (np.any(tile[(0, -1), :, 3]) or np.any(tile[:, (0, -1), 3])
                or not np.all(tile[..., :3] <= tile[..., 3:4])):
                raise ValueError(f"Invalid atlas border or alpha at heading {heading}, aperture {aperture}")
            boxes.add(cell.getchannel("A").getbbox())
            index = heading * APERTURES + aperture
            atlas.paste(Image.fromarray(tile), (index % COLUMNS * WIDTH, index // COLUMNS * HEIGHT))
            if master and heading == HEADINGS // 4 and aperture == 11:
                save_master(layers, master)
    if len(boxes) < 10:
        raise RuntimeError("The selected headings and openings flatten to the same outline")
    atlas.save(output)
    return {
        "headings": HEADINGS, "apertures": APERTURES,
        "sight_interval": [SIGHT_MIN, SIGHT_MAX],
        "cell": [WIDTH, HEIGHT], "columns": COLUMNS, "rows": ROWS,
        "logical_pivot": [18, 6], "color": "RGBA8 premultiplied", "atlas": list(atlas.size),
        "face_and_profile_radius": [FACE_RADIUS, PROFILE_RADIUS],
        "source": str(source), "source_sha256": hashlib.sha256(source.read_bytes()).hexdigest(),
        "patina": str(patina) if patina else None,
        "sha256": hashlib.sha256(output.read_bytes()).hexdigest(),
        "paint_seconds": round(perf_counter() - start, 3),
    }


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--master", type=Path)
    parser.add_argument("--receipt", type=Path)
    parser.add_argument("--patina", type=Path)
    args = parser.parse_args()
    report = json.dumps(bake(args.source, args.output, args.master, args.patina), indent=2)
    if args.receipt:
        args.receipt.write_text(report + "\n", encoding="utf8")
    print(report)
