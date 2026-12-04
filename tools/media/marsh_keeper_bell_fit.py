"""Fit the bell hanger and the near mantle to the Keeper's 2D torso paintings."""
from pathlib import Path


BEARINGS = 128
COVER_ROWS = (42., 58., 77.)

# Cell coordinates of the notch beneath the brow, measured on the torso views.
# A negative angle turns to screen left. The hidden views carry the mount
# around the back of the atlas to the opposite visible side.
HANGER = (
    (-180, 102., 47.), (-153, 98., 48.), (-135, 91., 49.),
    (-117, 82.6, 49.2), (-108, 78.9, 49.), (-90, 74.8, 48.5),
    (-81, 74.5, 47.8), (-72, 75.2, 48.), (-63, 76.8, 48.4),
    (-54, 80., 48.8), (-45, 84., 49.), (-36, 87.6, 49.2),
    (-27, 91., 49.4), (-18, 94.7, 49.8), (-9, 98.4, 50.),
    (0, 102., 50.), (9, 106.2, 50.), (18, 110.1, 49.8),
    (27, 114., 49.5), (36, 117.9, 49.3), (45, 121.8, 49.2),
    (54, 125.3, 49.2), (63, 127.9, 48.8), (72, 129.4, 48.5),
    (81, 130.1, 48.6), (90, 130., 48.8), (108, 125.8, 49.1),
    (117, 121.5, 49.3), (135, 113., 49.1), (153, 105., 48.5),
    (180, 102., 47.),
)

# Distance from the cell centre toward the leading edge of the near mantle, in
# three rows. The far side of the chest is clear in the frontal paintings.
MANTLE_EDGE = (
    (0, -53., -53., -53.), (27, -43., -45., -44.),
    (45, -7., -18., -17.), (54, 14., 0., 4.),
    (63, 23., 11., 11.), (72, 29., 18., 17.),
    (81, 33., 26., 24.3), (90, 36., 29.4, 28.5),
    (99, 41., 32.5, 30.7), (108, 47., 37.8, 34.8),
    (126, 54., 54., 54.), (153, 62., 62., 62.), (180, 62., 62., 62.),
)


def keyed_curves(control, keys, names, group):
    """Write monotone Bézier tangents so neither side of the turn overshoots."""
    for angle, *values in keys:
        for name, value in zip(names, values):
            control[name] = value
            control.keyframe_insert(data_path=f'["{name}"]', frame=181+angle, group=group)
    action = control.animation_data.action
    slot = control.animation_data.action_slot
    bag = next(bag for layer in action.layers for strip in layer.strips
               for bag in strip.channelbags if bag.slot_handle == slot.handle)
    result = []
    for name in names:
        curve = bag.fcurves.find(f'["{name}"]')
        points = curve.keyframe_points
        slopes = [(b.co.y-a.co.y)/(b.co.x-a.co.x) for a,b in zip(points, points[1:])]
        tangents = [slopes[0], *(2*a*b/(a+b) if a*b>0. else 0.
                                 for a,b in zip(slopes, slopes[1:])), slopes[-1]]
        for i, (point, tangent) in enumerate(zip(points, tangents)):
            before = points[max(0,i-1)].co.x
            after = points[min(len(points)-1,i+1)].co.x
            frame, value = point.co
            width_left, width_right = (frame-before)/3., (after-frame)/3.
            point.interpolation = "BEZIER"
            point.handle_left_type = point.handle_right_type = "FREE"
            point.handle_left = (frame-width_left, value-tangent*width_left)
            point.handle_right = (frame+width_right, value+tangent*width_right)
        curve.update()
        result.append(curve)
    return result


def author(scene):
    import bpy

    control = bpy.data.objects.new("Dzwon | zaczep i przednia krawędź płaszcza", None)
    scene.collection.objects.link(control)
    hanger = keyed_curves(control, HANGER, ("Zaczep X", "Zaczep Y"), "Zaczep na płaszczu")
    cover = keyed_curves(control, MANTLE_EDGE, ("Bark 42", "Bark 58", "Bark 77"), "Przysłonięcie dzwonu")
    control.animation_data.action.name = "Dzwonnik | oznaczenia kierunkowe płaszcza"
    return hanger, cover


def measure(curves, bearing):
    hanger, cover = curves
    angle = (90.-bearing*360./BEARINGS+180.) % 360. - 180.
    return (tuple(curve.evaluate(181+angle) for curve in hanger),
            tuple(curve.evaluate(181+abs(angle)) for curve in cover))


def write_header(curves, path):
    numbers = lambda values: ", ".join(f"{value:.5f}f" for value in values)
    points = []
    for i in range(BEARINGS):
        joint, edge = measure(curves, i)
        points.append(f" {{{numbers(joint)}, {{{numbers(edge)}}}}},")
    Path(path).write_text(
        "#pragma once\n#include <array>\n\n"
        "// Sampled in Blender using tools/media/marsh_keeper_bell_fit.py.\n"
        "namespace marsh_keeper_bell_fit {\n"
        "struct Guide { float x,y; std::array<float,3> edge; };\n"
        f"inline constexpr std::array<float,3> Rows={{{numbers(COVER_ROWS)}}};\n"
        f"inline constexpr std::array<Guide,{BEARINGS}> Guides={{{{\n"
        + "\n".join(points) + "\n}};\n}\n", encoding="utf-8")
