"""Shared planar attachment points for paintings and Blender motion."""
import math


def toad_feet(yaw):
    forward, right = math.cos(yaw), math.sin(yaw)
    for along, spacing, phase in ((27., 13., .25), (-24., 19., 0.)):
        for side in (-1., 1.):
            depth = along*right-side*spacing*forward
            yield (70.+along*forward+side*spacing*right, 84.+.23*depth,
                   depth, side, (phase+(side+1.)*.25) % 1.)


def keeper_sleeves(yaw):
    forward, right = math.cos(yaw), math.sin(yaw)
    width = .77+.23*right*right
    for side in (-1., 1.):
        depth = -side*forward
        x, y = 102.+7.*forward+side*34.*right, 58.+8.*depth
        yield (x, y), (x+side*3.*width, y+24.), depth, side
