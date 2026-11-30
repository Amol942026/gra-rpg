"""Recover visible material detail from the full-size Bell Keeper paintings."""
import math

import numpy as np
from PIL import Image
from scipy import ndimage as ndi

from marsh_layered_turn import cloak_core, smooth
from marsh_rebuild_paint import keys
from marsh_surface_paint import painted_bell, sample, stitch


DENSITY = 2


def luma(rgb):
    return rgb @ np.float32((.2126, .7152, .0722))


def refine(rgba, pigment=None, blend=0., gain=.45):
    """Recover fine contrast in opaque paint while leaving the cutout intact."""
    base = rgba[..., :3].astype("f4")
    coverage = rgba[..., 3]/255.
    weight = smooth((coverage-.65)/.31)
    color = base if pigment is None else base + ((pigment-base)*blend*weight[..., None])
    value = luma(color)
    local = ndi.gaussian_filter(value*coverage, 1.06) / np.maximum(
        ndi.gaussian_filter(coverage, 1.06), .04)
    # Keep small tonal cues in bark and moss without outlining the alpha edge
    # or turning bright fibres into flattened white streaks.
    accent = np.clip((value-local)*gain, -11., 12.)
    color = color + (accent*weight)[..., None]
    result = rgba.copy()
    result[..., :3] = np.clip(np.rint(color), 0, 255).astype("u1")
    return result


class KeeperFinish:
    def __init__(self, master, grid):
        self.grid = grid
        views = keys(master, 3, scale=DENSITY)
        detail_grid = np.indices(views[0].shape[:2], dtype="f4")
        self.source_grid = detail_grid
        self.scene_grid = (detail_grid+.5)/DENSITY-.5
        headings = list(range(0, 360, 45))
        cloak = []
        for yaw, view in zip(headings, views):
            core = view.copy()
            alpha = cloak_core(view[..., 3]/255., self.scene_grid, yaw)
            core[..., 3] = np.rint(alpha*255).astype("u1")
            cloak.append(core)
        self.strip = stitch(cloak, headings, cloak, detail_grid, keeper=True, density=DENSITY)[0]
        size = grid.shape[2], grid.shape[1]
        self.front = np.asarray(Image.fromarray(views[2]).resize(size, Image.Resampling.LANCZOS))

    def dress(self, rig, yaw, frame):
        center, radius = rig.body_profile(yaw)
        y, x = self.scene_grid
        rows = self.grid[0,:,0]
        mid = np.interp(y[:,0], rows, center)[:,None]
        span = np.maximum(.65, np.interp(y[:,0], rows, radius))[:,None]
        across = np.arcsin(.965*np.clip((x-mid)/span, -1., 1.))/math.tau
        longitude = ((yaw/360.+across) % 1.)*(self.strip.shape[2]-1)
        paint = sample(self.strip, (self.source_grid[0], longitude)).transpose(1,2,0)
        h,w = frame.shape[:2]
        pigment = paint.reshape(h,DENSITY,w,DENSITY,3).mean(axis=(1,3))
        # Below the hem the root-foot planes supply the paint.
        blend = (.76*(1-smooth((self.grid[0]-111.)/13.)))[...,None]
        return refine(frame, pigment, blend, gain=.54)

    def sleeves(self, rig):
        return Image.fromarray(refine(np.asarray(rig.sleeve_atlas(self.front)), gain=.52))

    def bell(self):
        bell = painted_bell(self.front)[:,38:80,84:120].transpose(1,2,0)
        rgb = np.divide(bell[..., :3], bell[..., 3:4], out=np.zeros_like(bell[..., :3]),
                        where=bell[..., 3:4] > 0.)
        y,x = np.indices(bell.shape[:2])
        lit = np.exp(-((y-(27.8+.016*(x-18)**2))/1.15)**2 - ((x-11.)/11.)**2)
        patina = np.exp(-((y-16.)/14.)**2 - ((x-20.)/9.)**2)
        rgb += lit[...,None]*np.float32((26.,21.,11.))
        rgb += patina[...,None]*np.float32((-.8,5.,3.))
        rgba = np.clip(np.rint(np.dstack((rgb, bell[...,3]*255))),0,255).astype("u1")
        # The compositor adds the bell as premultiplied color.
        finished = refine(rgba, gain=.32)
        finished[..., :3] = np.rint(finished[..., :3]*bell[...,3:4]).astype("u1")
        return finished
