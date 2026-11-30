"""Compose directional sprites from painted 2D body and limb pieces."""
import math

import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage as ndi

from marsh_layered_pose import keeper_sleeves, toad_feet
from marsh_rebuild_paint import cycle
from marsh_surface_paint import sample, stitch


def smooth(value):
    t = np.clip(value, 0., 1.)
    return t*t*(3 - 2*t)


def piece(image, corners, pivot):
    mask = Image.new("L", (image.shape[1]*3, image.shape[0]*3))
    ImageDraw.Draw(mask).polygon([(3*x, 3*y) for x, y in corners], fill=255)
    coverage = np.asarray(mask.resize((image.shape[1], image.shape[0]),
                                      Image.Resampling.LANCZOS), dtype="f4") / 255.
    coverage *= image[..., 3]/255.
    rgba = np.dstack((image[..., :3]*coverage[..., None], coverage))
    return rgba.transpose(2, 0, 1), pivot


def position(layer, grid, x, y, width=1., tilt=0.):
    image, pivot = layer
    dx, dy = grid[1] - x, grid[0] - y
    c, s = math.cos(tilt), math.sin(tilt)
    sx = (dx*c+dy*s)/width + pivot[0]
    sy = dy*c-dx*s + pivot[1]
    return sample(image, (sy, sx)).transpose(1, 2, 0)


def composite(alpha, paint, limbs):
    solid = np.dstack((paint*alpha[..., None], alpha))
    # Only the part behind the trunk is masked. A sole below the body stays
    # opaque as its joint crosses from the front to the back of the actor.
    for depth, layer in sorted(limbs, key=lambda entry: entry[0]):
        visible = 1 - alpha * (1 - smooth((depth + 5.) / 10.))
        limb = layer * visible[..., None]
        solid = solid * (1-limb[..., 3:4]) + limb
    color = np.divide(solid[..., :3], solid[..., 3:4], out=np.zeros_like(paint),
                      where=solid[..., 3:4] > .00001)
    return np.clip(np.rint(np.dstack((color, solid[..., 3]*255))), 0, 255).astype("u1")


def horizontal_profile(image, rows, bottom):
    opaque = image[..., 3] >= 128
    occupied = np.flatnonzero(opaque.any(axis=1))
    source_rows = np.linspace(occupied[0], min(bottom, occupied[-1]), len(rows))
    x = np.arange(image.shape[1])
    left = np.min(np.where(opaque, x, image.shape[1]), axis=1)[occupied]
    right = np.max(np.where(opaque, x, 0), axis=1)[occupied]
    center = np.interp(source_rows, occupied, (left+right)*.5)
    radius = np.interp(source_rows, occupied, (right-left+1)*.5)
    return ndi.gaussian_filter1d(center, 1.1), ndi.gaussian_filter1d(radius, 1.1)


def painted_body(surface, grid, yaw, center, radius, coverage):
    """Project pigment and silhouette from the same cross section."""
    lateral = grid[1] - center[:, None]
    radius = np.maximum(.65, radius[:, None])
    alpha = np.clip(.5 + radius - np.abs(lateral), 0., 1.) * coverage
    longitude = yaw / 360. + np.arcsin(.965*np.clip(lateral/radius, -1., 1.)) / math.tau
    strip = surface
    paint = sample(strip, (grid[0], (longitude % 1.)*(strip.shape[2]-1))).transpose(1, 2, 0)
    return alpha, paint


class ToadTurn:
    """A fixed-height painted body and four independently placed feet."""
    def __init__(self, paintings, grid):
        self.grid = grid
        self.surface = stitch(paintings, list(range(0, 360, 45)), paintings, grid)
        self.rows = np.arange(25, 83)
        self.side_centers, self.side_radius = horizontal_profile(paintings[0], self.rows, 76)
        _, self.front_radius = horizontal_profile(paintings[2], self.rows, 74)
        _, self.back_radius = horizontal_profile(paintings[6], self.rows, 74)
        self.feet = (
            piece(paintings[0], [(83,64),(95,63),(103,70),(102,80),(111,87),(109,91),
                                 (93,90),(88,85),(86,77)], (97,88)),
            piece(paintings[0], [(35,62),(50,61),(59,67),(62,78),(57,85),(63,90),
                                 (43,91),(31,86),(27,75)], (46,88)),
        )

    def frame(self, yaw, rear=True, front_legs=True):
        angle = math.radians(yaw)
        c, s = math.cos(angle), math.sin(angle)
        front = (1+s)*.5
        across = self.back_radius + (self.front_radius-self.back_radius)*front
        half = np.hypot(self.side_radius*c, across*s)
        center = 70 + (self.side_centers-70)*c
        # The cap and underside taper in the same rows in every view.
        taper = np.sqrt(smooth((self.rows-22.)/8.)*smooth((85.-self.rows)/15.))
        height = self.grid.shape[1]
        rows = np.arange(height)
        center = np.interp(rows, self.rows, center)
        radius = np.interp(rows, self.rows, half*taper)
        visible = (rows >= self.rows[0]) & (rows <= self.rows[-1])
        alpha, paint = painted_body(self.surface[0], self.grid, yaw, center, radius,
                                    visible[:, None])
        limbs = []
        for i, (x, y, depth, sign, _) in enumerate(toad_feet(angle)):
            if i>=2 and not rear:
                break
            if i<2 and not front_legs:
                continue
            width = (.78+.22*c*c)*sign
            limbs.append((depth, position(self.feet[i//2], self.grid, x, y, width, .34*sign*s)))
        return composite(alpha, paint, limbs)


def cloak_core(alpha, grid, yaw):
    row = grid[0]
    shoulders = smooth((row-48.)/15.)
    cuffs = 1-smooth((row-128.)/16.)
    c = math.cos(math.radians(yaw))
    half = 39. - 5.*c*c
    limit = 90. - (90.-half)*shoulders*cuffs
    return np.minimum(alpha, np.clip(.5 + limit - np.abs(grid[1]-(102.+3.*c)), 0., 1.))


class KeeperTurn:
    """Keep the sleeves on the shoulder sockets instead of the cloak UVs."""
    def __init__(self, paintings, grid):
        self.grid = grid
        angles = list(range(0, 360, 45))
        trunk = []
        for yaw, image in zip(angles, paintings):
            body = image.copy()
            core = cloak_core(body[..., 3]/255., grid, yaw)
            body[..., 3] = np.rint(255*core).astype("u1")
            trunk.append(body)
        self.surface = stitch(trunk, angles, trunk, grid, keeper=True)
        # Fit the cloak as a single closed outline. Remove the two sleeve
        # silhouettes before fitting, and keep the toes from the original art
        # as their own entries in the depth stack.
        rows = np.arange(grid.shape[1])
        cores = []
        for body in trunk:
            solid = body[..., 3] >= 128
            active = np.flatnonzero(solid.any(axis=1))
            x = np.arange(body.shape[1])
            left = np.where(solid, x, body.shape[1]).min(axis=1)[active]
            right = np.where(solid, x, 0).max(axis=1)[active]
            center = np.interp(rows, active, (left+right)*.5)
            radius = np.interp(rows, active, (right-left+1)*.5)
            cores.append(np.stack((ndi.gaussian_filter1d(center, 1.4),
                                   ndi.gaussian_filter1d(radius, 1.3))))
        self.outline = cycle(np.asarray(cores))
        self.hem = smooth((grid[0]-13.)/8.)*(1-smooth((grid[0]-124.)/15.))
        first = [(65,48),(78,52),(83,63),(82,78),(75,94),(76,112),(75,129),
                 (70,141),(60,139),(54,128),(50,109),(52,80),(56,60)]
        self.sleeves = [
            piece(paintings[2], first, (68,58)),
            piece(paintings[2], [(203-x,y) for x,y in first], (135,58)),
        ]
        root = [(73,118),(88,115),(94,124),(93,137),(96,150),
                (89,156),(71,153),(67,145),(71,135)]
        self.roots = [
            piece(paintings[2], root, (81,145)),
            piece(paintings[2], [(203-x,y) for x,y in root], (122,145)),
        ]

    def sleeve_atlas(self, front=None):
        atlas = Image.new("RGBA", (104, 208))
        for i, (paint, (x, y)) in enumerate(self.sleeves):
            rgba = paint.transpose(1, 2, 0)
            rgba = rgba[y-16:y+88, x-26:x+26].copy()
            coverage = rgba[..., 3:4]
            color = np.divide(rgba[..., :3], coverage, out=np.zeros_like(rgba[..., :3]),
                              where=coverage > 0)
            # Retain texture under the edge of the mantle when the sleeve
            # swings. The source cut alone leaves some of the pivot exposed.
            sy, sx = np.indices(coverage.shape[:2])
            root = 1-smooth((np.hypot((sx-26.)/10.,(sy-16.)/11.)-.78)/.22)
            _, nearest = ndi.distance_transform_edt(coverage[..., 0] < .85, return_indices=True)
            if front is not None:
                pigment = front[y-16:y+88, x-26:x+26, :3].astype("f4")
                color = np.where((coverage > .45), pigment, color)
            color = np.where((root > coverage[..., 0])[..., None], color[tuple(nearest)], color)
            coverage[..., 0] = np.maximum(coverage[..., 0], root)
            # Amber fibres catch the light. The thin shadow on the edge
            # separates the sleeves from the olive mantle at game scale.
            edge = ndi.distance_transform_edt(coverage[...,0] > .5)
            fold = smooth((sy-27.)/22.)
            rim = (1-smooth((edge-1.)/2.2))*fold
            warm = np.float32((1.17,1.05,.91))
            color *= (1-.33*rim[...,None]) * (1+(warm-1)*fold[...,None])
            # The cuffs overlap around the elbow. Each piece is then rotated
            # as a single plane, with full coverage at the shared hinge.
            rows = np.arange(104)[:, None]
            for part, mask in enumerate((1-smooth((rows-55)/4), smooth((rows-45)/4))):
                pixels = np.dstack((color, coverage[..., 0]*mask*255))
                atlas.paste(Image.fromarray(np.rint(pixels).clip(0,255).astype("u1")),
                            (i*52, part*104))
        return atlas

    def feet_atlas(self, front):
        """Paint two shin/foot pairs with an overlap around each ankle."""
        atlas = Image.new("RGBA", (80, 112))
        rows = np.arange(56)[:, None]
        for i, (part, (x,y)) in enumerate(self.roots):
            cover = part[3, y-40:y+16, x-20:x+20].copy()
            rgb = front[y-40:y+16, x-20:x+20, :3]
            for section, mask in enumerate((1-smooth((rows-42)/7), smooth((rows-34)/6))):
                rgba = np.dstack((rgb, cover*mask*255))
                atlas.paste(Image.fromarray(np.rint(rgba).astype("u1")),(i*40,section*56))
        return atlas

    def sockets(self, count):
        """Place each arm under the actual direction-specific painted mantle."""
        rows = np.arange(self.grid.shape[1])
        positions = []
        for index in range(count):
            yaw = index * 360/count
            angle = math.radians(yaw)
            c, s = math.cos(angle), math.sin(angle)
            center, radius = self.outline(yaw)
            arms = []
            for side in (-1,1):
                y = 56. + 5.*(-side*c)
                x = np.interp(y, rows, center) + .61*side*s*np.interp(y, rows, radius)
                arms.append((x, y))
            positions.append(arms)
        return np.asarray(positions, dtype="<f4")

    def body_profile(self, yaw):
        s = math.sin(math.radians(yaw))
        center, radius = self.outline(yaw)
        rows = self.grid[0, :, 0]
        waist = smooth((rows-66.)/22.) * (1-smooth((rows-106.)/27.))
        # Leave room for the sleeves on each side below the shoulder mantle.
        radius = radius*(1-(.09+.18*s*s)*waist)
        return center, radius

    def frame(self, yaw, feet=True):
        angle = math.radians(yaw)
        c, s = math.cos(angle), math.sin(angle)
        center, radius = self.body_profile(yaw)
        alpha, paint = painted_body(self.surface[0], self.grid, yaw, center, radius, self.hem)
        limbs = []
        if feet:
            for i, (_, _, depth, side) in enumerate(keeper_sleeves(angle)):
                limbs.append((9.*depth, position(self.roots[i], self.grid, 102.+12.*c+side*21.*s,
                                                 144.+4.8*depth, .79+.21*s*s)))
        return composite(alpha, paint, limbs)
