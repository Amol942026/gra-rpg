"""Blender MCP. Author the Bell Keeper's planar gait and export the cyclic track."""

from pathlib import Path

import bpy


# Shift along the shoulders, projected depth, heave, roll. Paint pixels and
# radians, at 4-frame intervals. The other foot mirrors the lateral channels.
HALF_STRIDE = (
    (0., 0., .63, 0.),
    (.16, .04, .46, .0008),
    (.30, .10, .02, .0016),
    (.39, .13, -.42, .0024),
    (.42, .15, -.60, .0027),
    (.38, .13, -.49, .0026),
    (.30, .09, -.06, .0021),
    (.17, .04, .40, .0012),
)


# Height in the painted cell, half span, forward offset of the centre.
# Only the edges of the cut-out follow these curves. They never scale
# the pigment, the arm drawings or the spacing of the two sockets.
CONTOUR = (
    (27, 12.5, 8.7), (32, 19.7, 6.3), (37, 25.7, 4.1),
    (42, 30.0, 2.6), (47, 32.7, 1.95), (51, 33.8, 1.75),
    (55, 34.2, 1.66), (59, 34.2, 1.55), (64, 33.95, 1.36),
    (69, 33.45, 1.05), (74, 32.4, .94),
    (80, 29.8, .75), (86, 28.3, .32), (94, 27.8, .05),
    (104, 27.4, -.18), (110, 28.2, -.32), (116, 30.7, -.45),
    (122, 32.6, -.55), (127, 31.0, -.62),
)


def contour(scene):
    """Two flat outlines, seen head-on and from the side in the same units."""
    from mathutils.geometry import interpolate_bezier
    outlines = []
    for side_view, name in enumerate(("Obrys z przodu", "Obrys z boku")):
        curve = bpy.data.curves.new(name, 'CURVE')
        curve.dimensions = '2D'
        obj = bpy.data.objects.new(name, curve)
        scene.collection.objects.link(obj)
        obj.location = (105 * (1+side_view), 80, 0)
        spline = curve.splines.new('BEZIER')
        pts = spline.bezier_points
        pts.add(len(CONTOUR)-1)
        for k, (height, radius, forward) in enumerate(CONTOUR):
            pts[k].co = (radius+side_view*forward, -height, 0)
        for k, p in enumerate(pts):
            lo = pts[max(0, k-1)].co
            hi = pts[min(len(pts)-1, k+1)].co
            tangent = (hi-lo)/(lo.y-hi.y)
            p.handle_left_type = p.handle_right_type = 'FREE'
            p.handle_left = p.co - tangent * ((lo.y-p.co.y)/3)
            p.handle_right = p.co + tangent * ((p.co.y-hi.y)/3)
        rows = []
        for a, b in zip(pts, list(pts)[1:]):
            n = round(a.co.y-b.co.y)
            rows.extend(p.x for p in interpolate_bezier(a.co, a.handle_right, b.handle_left, b.co, n+1)[:-1])
        rows.append(pts[-1].co.x)
        assert len(rows) == CONTOUR[-1][0]-CONTOUR[0][0]+1
        outlines.append(rows)
    return [(x, y-x) for x, y in zip(*outlines)]


def sleeve_opening(scene, seam, base):
    """Space for the wooden arm below the collar, independent of dangling moss."""
    from mathutils.geometry import interpolate_bezier

    # Distance below the shoulder seam, extra width, tangent. The upper arm
    # rolls out from under the cloth and is fully free before the elbow.
    knots = ((0, .38, .32), (3, 2.56, 1.16), (8, 10.1, 1.52),
             (14, 17.4, 1.10), (20, 25.2, 1.65), (32, 54., 3.))
    curve = bpy.data.curves.new("Ramię • obrys pod mchem", 'CURVE')
    curve.dimensions = '2D'
    guide = bpy.data.objects.new(curve.name, curve)
    scene.collection.objects.link(guide)
    guide.location = (105, 80-seam, 0)
    points = curve.splines.new('BEZIER').bezier_points
    points.add(len(knots)-1)
    rows = []
    for i, (y, width, slope) in enumerate(knots):
        p = points[i]
        p.co = (base+width, -y, 0)
        p.handle_left_type = p.handle_right_type = 'FREE'
        if i:
            a = points[i-1]
            step = y-knots[i-1][0]
            a.handle_right = (a.co.x+step*knots[i-1][2]/3, a.co.y-step/3, 0)
            p.handle_left = (p.co.x-step*slope/3, p.co.y+step/3, 0)
            rows.extend(v.x for v in interpolate_bezier(a.co, a.handle_right, p.handle_left, p.co, step+1)[:-1])
    rows.append(points[-1].co.x)
    assert len(rows) == 33 and all(a < b for a, b in zip(rows, rows[1:]))
    return rows


def shoulder_turn(scene):
    """Keep the collar registered and seat the loose fibres on either side."""
    from mathutils.geometry import interpolate_bezier
    tracks = []
    # As a shoulder turns away from profile, the contact edge advances
    # down the sleeve. The same projection holds across the chest and back.
    for name, lo, hi, height in (("Plecy • krycie karczku", 4, 55, 1.),
                                  ("Barki • ułożenie rękawa", 6, 42, .94),
                                  ("Rękawy • przyleganie do piersi i pleców", 32, 80, 1.)):
        curve = bpy.data.curves.new(name, 'CURVE')
        curve.dimensions = '2D'
        guide = bpy.data.objects.new(name, curve)
        scene.collection.objects.link(guide)
        guide.location = (-105, -55 - 26 * len(tracks), 0)
        guide.scale.y = 20
        pts = curve.splines.new('BEZIER').bezier_points
        pts.add(1)
        a, b = pts
        a.co, b.co = (lo, 0, 0), (hi, height, 0)
        for p in (a, b):
            p.handle_left_type = p.handle_right_type = 'FREE'
            p.handle_left = (p.co.x-(hi-lo)/3, p.co.y, 0)
            p.handle_right = (p.co.x+(hi-lo)/3, p.co.y, 0)
        arc = interpolate_bezier(a.co, a.handle_right, b.handle_left, b.co, hi-lo+1)
        samples = [0.] * lo + [p.y for p in arc] + [height] * (100-hi)
        assert len(samples) == 101 and all(x <= y+1e-6 for x, y in zip(samples, samples[1:]))
        tracks.append(samples)
    return list(zip(*tracks))


def walking_moss(scene, torso):
    """Two linked 2D tracks, sampled in paint pixels at the arm's stride phase."""
    # The upper arm reaches back at 4 and forward around 31. Loose ends
    # settle slightly later. The other shoulder runs half a cycle behind.
    tracks = []
    for label, x, keys in (
        ("Mech • podparcie rękawa", -21, (0., 0., .07, .28, .69, 1.26, 1.92, 2.44,
                                        2.66, 2.55, 2.24, 1.81, 1.30, .78, .35, .08, 0.)),
        ("Mech • końcówki pasm", -17, (.06, 0., .02, .16, .46, .97, 1.60, 2.19,
                                       2.55, 2.59, 2.35, 1.96, 1.48, .99, .55, .22, .06)),
    ):
        point = bpy.data.objects.new(label, None)
        scene.collection.objects.link(point)
        point.parent = torso
        point.empty_display_type = 'CIRCLE'
        point.empty_display_size = 1.5
        point.location.x = x
        for i, height in enumerate(keys):
            point.location.y = height
            point.keyframe_insert(data_path="location", index=1, frame=1+4*i)
        cyclic_curves(point)
        tracks.append(point)
    samples = []
    for frame in range(1, 66):
        scene.frame_set(frame)
        samples.append(tuple(point.location.y for point in tracks))
    scene.frame_set(1)
    for channel in zip(*samples):
        assert abs(channel[0]-channel[-1]) < 1e-6 and min(channel) >= -1e-6
        assert max(abs(a-b) for a,b in zip(channel,channel[1:])) < .20
    return samples


def shoulder_tufts(scene, pivot, elbow):
    """Three hanging bunches over the upper arm, driven by its forward swing."""
    # Read the elbow in side view, before the game projects the whole rig.
    # A change in the facing alone must never pump the moss up and down.
    travel = []
    for frame in range(1, 65):
        scene.frame_set(frame)
        travel.append(elbow.location.x - pivot.location.x)
    low, high = min(travel), max(travel)
    reach = [(x-low)/(high-low) for x in travel]
    tracks = []
    for name, x, height, slack, delay in (
        ("wewnętrzna", -7, 4.7, .23, 3),
        ("środkowa",    0, 6.4, .05, 0),
        ("zewnętrzna",  7, 5.6, .13, 1),
    ):
        tip = bpy.data.objects.new("Kępa • " + name, None)
        scene.collection.objects.link(tip)
        tip.parent = pivot
        tip.empty_display_type = 'CIRCLE'
        tip.empty_display_size = 2.
        tip.location.x = x
        for i in range(0, 65, 2):
            # The centre bears the load first. Let lighter tips trail its
            # contact, then settle back against the bark without overshoot.
            k = i-delay
            load = .65*reach[k % 64] + .25*reach[(k-2) % 64] + .10*reach[(k-4) % 64]
            contact = max(0., (load-slack)/(1.-slack))
            tip.location.y = -24. + height*contact*contact*(2.-contact)
            tip.keyframe_insert(data_path="location", index=1, frame=1+i)
        cyclic_curves(tip)
        tracks.append(tip)
    samples = []
    for frame in range(1, 66):
        scene.frame_set(frame)
        samples.append(tuple(o.location.y+24. for o in tracks))
    scene.frame_set(1)
    for channel in zip(*samples):
        assert abs(channel[0]-channel[-1]) < 1e-6 and min(channel) >= -1e-6
        assert max(abs(a-b) for a,b in zip(channel,channel[1:])) < .55
    return samples


# The tips lag the supporting tufts. The total lift stays slightly below
# the displacement of the sleeve, including at the peak of the stride.
CONTACT = (.576, .324)


def sleeve_seat(scene, torso, elbow, moss):
    """Lower edge of the loose tufts, in the rotating upper arm's own frame."""
    from math import atan2, sqrt
    from mathutils.geometry import interpolate_bezier

    pivot = bpy.data.objects.new("Ramię • oś rękawa", None)
    scene.collection.objects.link(pivot)
    pivot.parent = torso
    pivot.location = (-4.5, 24., 0.)
    curve = bpy.data.curves.new("Mech • brzeg rękawa", 'CURVE')
    curve.dimensions = '2D'
    edge = bpy.data.objects.new(curve.name, curve)
    scene.collection.objects.link(edge)
    edge.parent = pivot
    # Individual tips. Outside the biceps, leave the longer original fronds free.
    knots = (34.5, 28.5, 25.4, 23.7, 24.9, 21.8, 23.6, 21.6, 23.3)
    pts = curve.splines.new('BEZIER').bezier_points
    pts.add(2*len(knots)-2)
    for i, p in enumerate(pts):
        x, y = 2*i-16, -knots[8-abs(i-8)]
        p.co = (x, y, 0)
        p.handle_left_type = p.handle_right_type = 'FREE'
        p.handle_left, p.handle_right = (x-2/3, y, 0), (x+2/3, y, 0)
    profile = []
    for a, b in zip(pts, list(pts)[1:]):
        profile.extend(-p.y for p in interpolate_bezier(a.co, a.handle_right, b.handle_left, b.co, 3)[:-1])
    profile.append(-pts[-1].co.y)
    for frame, (support, tip) in enumerate(moss, 1):
        scene.frame_set(frame)
        dx = elbow.location.x-pivot.location.x
        dy = sqrt(36**2-dx**2)
        assert abs(pivot.location.y-dy-elbow.location.y) < .04
        pivot.rotation_euler.z = atan2(dx, dy)
        pivot.keyframe_insert(data_path="rotation_euler", index=2, frame=frame)
        edge.location.y = CONTACT[0]*support + CONTACT[1]*tip
        edge.keyframe_insert(data_path="location", index=1, frame=frame)
    cyclic_curves(pivot)
    cyclic_curves(edge)
    scene.frame_set(1)
    return profile, shoulder_tufts(scene, pivot, elbow)


def arm_swing(scene, torso, moss):
    """Two linked 2D guides for each projection. The other arm is half a cycle later."""
    # Elbow relative to shoulder, then cuff relative to elbow, in paint
    # pixels. The elbow reverses at 4/32, the heavy wrist link at 8/36.
    # Keep one smooth arc in each view and leave room for the swinging bell.
    profile = (
        (-7.26, -4.58), (-7.70, -5.93), (-7.10, -6.40), (-5.53, -5.90),
        (-3.22, -4.40), (-.48, -2.35), (2.31, .06), (4.51, 2.45),
        (5.45, 4.24), (4.96, 4.97), (3.53, 4.54), (1.55, 3.54),
        (-.65, 2.04), (-2.74, .44), (-4.65, -1.26), (-6.22, -2.98),
    )
    front = (
        (20.70, 14.50), (21.04, 15.10), (21.10, 15.35), (20.90, 15.21),
        (20.42, 14.75), (19.79, 13.87), (19.17, 12.74), (18.67, 11.65),
        (18.45, 10.94), (18.38, 10.87), (18.55, 11.05), (18.82, 11.28),
        (19.17, 11.64), (19.58, 12.15), (20.00, 12.86), (20.36, 13.68),
    )
    guides = []
    for label, x, keys in (("Profil", -4.5, profile), ("Przód", 27., front)):
        parent = torso
        for joint, link in enumerate(("łokieć", "nadgarstek")):
            point = bpy.data.objects.new(f"{label} • {link}", None)
            scene.collection.objects.link(point)
            point.parent = parent
            point.empty_display_type = 'CIRCLE'
            point.empty_display_size = 1.8
            for i, sample in enumerate((*keys, keys[0])):
                point.location.x = sample[joint] + (0. if joint else x)
                point.location.y = (0. if joint else 24.) - ((36.+joint)**2-sample[joint]**2)**.5
                point.keyframe_insert(data_path="location", index=0, frame=1+4*i)
                point.keyframe_insert(data_path="location", index=1, frame=1+4*i)
            cyclic_curves(point)
            guides.append((point, 0. if joint else x))
            parent = point
    samples = []
    for frame in range(1, 66):
        scene.frame_set(frame)
        samples.append(tuple(point.location.x-origin for point, origin in guides))
    scene.frame_set(1)
    for channel in zip(*samples):
        assert abs(channel[0]-channel[-1]) < 1e-6
        assert max(abs(a-b) for a,b in zip(channel,channel[1:])) < .8
    seat, tufts = sleeve_seat(scene, torso, guides[0][0], moss)
    return samples, seat, tufts


def cyclic_curves(obj):
    for layer in obj.animation_data.action.layers:
        for strip in layer.strips:
            for bag in strip.channelbags:
                for curve in bag.fcurves:
                    curve.modifiers.new('CYCLES')
                    for key in curve.keyframe_points:
                        key.interpolation = 'BEZIER'
                        key.handle_left_type = key.handle_right_type = "AUTO_CLAMPED"
                    curve.update()


def author():
    scene = bpy.data.scenes.new("Dzwonnik • krok i obrót")
    bpy.context.window.scene = scene
    scene.render.resolution_x = 216
    scene.render.resolution_y = 220
    scene.render.resolution_percentage = 100
    scene.render.fps = 60
    scene.frame_start, scene.frame_end = 1, 64
    camera = bpy.data.cameras.new("Płaska scena")
    camera.type = "ORTHO"
    camera.ortho_scale = 220
    scene.camera = bpy.data.objects.new(camera.name, camera)
    scene.collection.objects.link(scene.camera)
    scene.camera.location.z = 10

    torso = bpy.data.objects.new("Tułów | krok • projekcja na kierunek", None)
    scene.collection.objects.link(torso)
    torso.empty_display_type = "CIRCLE"
    torso.empty_display_size = 33
    torso.rotation_mode = 'XYZ'
    for f in range(0, 65, 4):
        shift, depth, bob, roll = HALF_STRIDE[f % 32 // 4]
        sign = 1 if f % 64 < 32 else -1
        torso.location = (shift * sign, -bob, 0)
        torso.rotation_euler.z = -roll * sign
        torso['Glebia'] = depth * sign
        for index in (0, 1):
            torso.keyframe_insert(data_path="location", index=index, frame=f + 1)
        torso.keyframe_insert(data_path="rotation_euler", index=2, frame=f + 1)
        torso.keyframe_insert(data_path='["Glebia"]', frame=f + 1)
    cyclic_curves(torso)
    for f, name in [(1, 'Lewa stopa'), (17, 'Uniesienie'), (33, 'Prawa stopa'), (49, 'Uniesienie')]:
        scene.timeline_markers.new(name, frame=f)
    return scene, torso


def bake(scene, torso, output):
    values = []
    for frame in range(1, 66):
        scene.frame_set(frame)
        values.append((torso.location.x, torso['Glebia'], -torso.location.y, -torso.rotation_euler.z))
    scene.frame_set(1)
    assert max(abs(a - b) for a, b in zip(values[0], values[-1])) < 1e-6
    lines = [
        '#pragma once', '#include <array>', '',
        '// Blender, one cyclic stride. Offsets in paint pixels, roll in radians.',
        'namespace marsh_keeper_stride {',
        'struct Key { float shift, depth, bob, roll; };',
        'inline constexpr std::array<Key,65> Stride{{',
    ]
    for sample in values:
        row = ', '.join('%.7ff' % (a if abs(a) > 1e-7 else 0) for a in sample)
        lines.append('    {' + row + '},')
    rim = contour(scene)
    lines.extend(['}};', 'struct Rim { float radius, forward; };',
                  f'inline constexpr int FirstRow={CONTOUR[0][0]};',
                  f'inline constexpr std::array<Rim,{len(rim)}> Profile{{{{'])
    for radius, forward in rim:
        lines.append('    {%.5ff, %.5ff},' % (radius, forward))
    seam = 55
    opening = sleeve_opening(scene, seam, rim[seam-CONTOUR[0][0]][0]-.8)
    lines.extend(['}};', '// Half-width available to the arms, measured down from the collar.',
                  f'inline constexpr int SeamRow={seam};',
                  f'inline constexpr std::array<float,{len(opening)}> SleeveOpening{{{{'])
    for i in range(0, len(opening), 8):
        lines.append('    ' + ', '.join('%.5ff' % width for width in opening[i:i+8]) + ',')
    turn = shoulder_turn(scene)
    lines.extend(['}};', '// Depth from profile (0) to straight on (1), front or rear.',
                  'struct TurnKey { float rear, fold, contact; };',
                  f'inline constexpr std::array<TurnKey,{len(turn)}> Turn{{{{'])
    for rear, fold, contact in turn:
        lines.append('    {%.7ff, %.7ff, %.7ff},' % (rear, fold, contact))
    moss = walking_moss(scene, torso)
    lines.extend(['}};', '// Walking sleeve contact and trailing tips, in paint pixels.',
                  'struct MossKey { float support, tip; };',
                  f'inline constexpr std::array<MossKey,{len(moss)}> Moss{{{{'])
    for support, tip in moss:
        lines.append('    {%.7ff, %.7ff},' % (support, tip))
    arms, seat, tufts = arm_swing(scene, torso, moss)
    lines.extend(['}};', '// Project each link at the continuous heading before solving its angle.',
                  'struct ArmKey { float upperForward, lowerForward, upperOut, lowerOut; };',
                  f'inline constexpr std::array<ArmKey,{len(arms)}> Swing{{{{'])
    for sample in arms:
        lines.append('    {%.6ff, %.6ff, %.6ff, %.6ff},' % sample)
    lines.extend(['}};', '// Loose fringe measured along the upper arm at x = -16 .. +16.',
                  'inline constexpr float SeatSupport=%.3ff, SeatTip=%.3ff;' % CONTACT,
                  f'inline constexpr std::array<float,{len(seat)}> SleeveSeat{{{{'])
    for i in range(0, len(seat), 8):
        lines.append('    ' + ', '.join('%.5ff' % s for s in seat[i:i+8]) + ',')
    lines.extend(['}};', '// Lift in upper-arm coordinates, from the chest outwards.',
                  'struct TuftKey { float inner, middle, outer; };',
                  f'inline constexpr std::array<TuftKey,{len(tufts)}> Tufts{{{{'])
    for sample in tufts:
        lines.append('    {%.5ff, %.5ff, %.5ff},' % sample)
    lines.extend(['}};', '}'])
    Path(output).write_text('\n'.join(lines) + '\n', encoding='utf-8', newline='\n')


def export(directory):
    dest = Path(directory)
    dest.mkdir(parents=True, exist_ok=False)
    scene, torso = author()
    bake(scene, torso, dest / 'marsh_keeper_stride.hpp')
    bpy.ops.wm.save_as_mainfile(filepath=str(dest / 'Dzwonnik.blend'), copy=True)
