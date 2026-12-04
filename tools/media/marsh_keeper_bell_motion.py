"""Author and sample the Keeper's attached planar bell through Blender MCP."""

import hashlib
import json
import math
from pathlib import Path
import struct
from time import perf_counter

import bpy

import marsh_motion_blender as body
import marsh_keeper_bell_fit as fit


KEY_COUNT = 64
TRACKS = ("Chód", "Atak", "Trafienie")
STARTS = (1, 73, 145)
SPAN = (64, 63, 63)
ATLAS_COLUMNS, ATLAS_ROWS = 24, 22
ATLAS_FACINGS, ATLAS_APERTURES = 32, 16
ATLAS_SIZE = (ATLAS_COLUMNS * 72, ATLAS_ROWS * 84)
SIGHT_MIN, SIGHT_MAX = -.82, .70
FLOOR_SQUASH = .52
REST_PITCH = .21


def swing(clip, phase):
    beat = math.tau * phase
    if clip == 0:
        return (.036 * math.sin(beat - .68) + .008 * math.sin(2 * beat - .35),
                .034 * math.cos(2 * beat - .70))
    envelope = math.sin(math.pi * phase) ** 2
    if clip == 1:
        return (.52 * envelope * math.cos(beat - math.tau * .54),
                envelope * (.41 * math.cos(beat - math.tau * .46) + .16))
    return (-.19 * envelope * math.sin(2 * beat),
            .10 * envelope * math.sin(beat + .3))


def author_control(scene):
    control = bpy.data.objects.new("Wychylenia lokalne dzwonu | Y w bok, X przód–tył", None)
    scene.collection.objects.link(control)
    for clip, (start, span) in enumerate(zip(STARTS, SPAN)):
        for key in range(9):
            phase = key / 8
            side, forward = swing(clip, phase)
            control.rotation_euler = (forward, side, 0)
            control.keyframe_insert(data_path="rotation_euler", frame=start + span * phase,
                                    group=TRACKS[clip])
    action = control.animation_data.action
    action.name = "Dzwon | wahadło zaczepione na płaszczu"
    for layer in action.layers:
        for strip in layer.strips:
            for bag in strip.channelbags:
                for curve in bag.fcurves:
                    axis = curve.array_index
                    if axis > 1:
                        continue
                    for index, point in enumerate(curve.keyframe_points):
                        clip, key = divmod(index, 9)
                        phase = key / 8
                        # Match the tangent at both ends of the walking loop.
                        h = .0001
                        slope = (swing(clip, phase + h)[1 - axis] -
                                 swing(clip, phase - h)[1 - axis]) / (2 * h * SPAN[clip])
                        width = SPAN[clip] / 24
                        at, value = point.co
                        point.handle_left_type = point.handle_right_type = "FREE"
                        point.handle_left = (at - width, value - slope * width)
                        point.handle_right = (at + width, value + slope * width)
                    curve.update()
    return control


def bake(control, path):
    action = control.animation_data.action
    curves = {curve.array_index: curve for layer in action.layers for strip in layer.strips
              for bag in strip.channelbags for curve in bag.fcurves}
    tracks = []
    for clip, start in enumerate(STARTS):
        keys = []
        for sample in range(KEY_COUNT):
            frame = start + sample
            value = (curves[1].evaluate(frame), curves[0].evaluate(frame))
            if clip > 0 and sample in (0, KEY_COUNT - 1):
                if any(abs(axis) > 1e-6 for axis in value):
                    raise ValueError("Atak i reakcja muszą wracać do neutralnej pozy dzwonu")
                value = (0., 0.)
            if not all(math.isfinite(axis) and abs(axis) < 1. for axis in value):
                raise ValueError(f"Nieprawidłowy przechył dzwonu {TRACKS[clip]} {sample}: {value}")
            keys.append(value)
        tracks.append(keys)
    if math.dist(tracks[0][0], tracks[0][-1]) >= .025:
        raise ValueError("Chód dzwonu nie zamyka się płynnie")
    attack_peak = max(key[0] for key in tracks[1])
    if not .43 < attack_peak < .58:
        raise ValueError(f"Zamach dzwonu wychodzi poza zakres gestu: {attack_peak}")
    result = b"KBL1" + b"".join(struct.pack("<2f", *angles) for keys in tracks for angles in keys)
    path.write_bytes(result)
    return tracks, hashlib.sha256(result).hexdigest()


def point_on_body(displacement, cell):
    width, height, anchor_x, anchor_y = body.CELLS[3]
    divisions = body.SIDE - 1
    x = cell[0] * divisions / width
    y = cell[1] * divisions / height
    row, col = int(y), int(x)
    u, v = x - col, y - row
    middle = displacement[row + 1, col] if v >= u else displacement[row, col + 1]
    delta = ((1 - max(u, v)) * displacement[row, col] +
             abs(u - v) * middle + min(u, v) * displacement[row + 1, col + 1])
    return (cell[0] + delta[0] - anchor_x, anchor_y - cell[1] - delta[1])


def bell_plane(scene, image, parent):
    paint, atlas = body.artwork(image, "Dzwon | brąz i wnętrze")
    if tuple(atlas.size) != ATLAS_SIZE:
        raise ValueError(f"Nieprawidłowy rozmiar atlasu dzwonu: {tuple(atlas.size)}")
    atlas.alpha_mode = "PREMUL"
    texture = next(node for node in paint.node_tree.nodes if node.type == "TEX_IMAGE")
    texture.extension = "CLIP"
    tiles = paint.node_tree.nodes.new("ShaderNodeMapping")
    coords = paint.node_tree.nodes.new("ShaderNodeTexCoord")
    tiles.inputs["Scale"].default_value = (1 / ATLAS_COLUMNS, 1 / ATLAS_ROWS, 1)
    paint.node_tree.links.new(coords.outputs["UV"], tiles.inputs["Vector"])
    paint.node_tree.links.new(tiles.outputs[0], texture.inputs["Vector"])
    mesh = bpy.data.meshes.new("Płaszczyzna dzwonu")
    mesh.from_pydata([(-18, -36, 0), (18, -36, 0), (18, 6, 0), (-18, 6, 0)], [], [(0, 1, 2, 3)])
    mesh.materials.append(paint)
    for loop, uv in zip(mesh.uv_layers.new(name="Komórka atlasu").data, ((0, 0), (1, 0), (1, 1), (0, 1))):
        loop.uv = uv
    bell = bpy.data.objects.new("Dzwon | sztywna warstwa 2D", mesh)
    scene.collection.objects.link(bell)
    bell.parent = parent
    return bell, tiles


def easing(value):
    t = max(0., min(1., value))
    return t*t*(3.-2.*t)


def projected_bell(across, forward, side, pitch):
    sin_side, cos_side = math.sin(side), math.cos(side)
    sin_pitch, cos_pitch = math.sin(pitch), math.cos(pitch)
    cos_elevation = math.sqrt(1.-FLOOR_SQUASH*FLOOR_SQUASH)
    lateral = sin_side*cos_pitch
    down = cos_side*cos_pitch
    right = across*sin_pitch+forward*lateral
    nearward = forward*sin_pitch-across*lateral
    span = cos_elevation*down+FLOOR_SQUASH*nearward
    sight = cos_elevation*nearward-FLOOR_SQUASH*down
    face = cos_elevation*(forward*cos_pitch+across*sin_side*sin_pitch)+FLOOR_SQUASH*cos_side*sin_pitch
    flank = cos_elevation*across*cos_side-FLOOR_SQUASH*sin_side
    return math.atan2(right, span), math.atan2(face, flank) % math.tau, sight


def attach_bell(scene, atlas, bearing, poses, tracks, guide):
    yaw = bearing * math.tau / 128
    across, forward = math.cos(yaw), math.sin(yaw)
    cell, _ = fit.measure(guide, bearing)
    from_front = abs(math.remainder(math.degrees(yaw)-90., 360.))
    behind = easing((from_front-73.)/75.)
    socket = bpy.data.objects.new("Zaczep na animowanym płaszczu", None)
    socket.empty_display_size = 2
    scene.collection.objects.link(socket)
    bell, tiles = bell_plane(scene, atlas, socket)
    for clip, start in enumerate(STARTS):
        for key in range(KEY_COUNT):
            phase = key / SPAN[clip]
            k = phase * (16 if clip == 0 else 15)
            first = int(k)
            following = (first + 1) % 16 if clip == 0 else min(first + 1, 15)
            weight = k - first
            delta = poses[clip * 16 + first] * (1 - weight) + poses[clip * 16 + following] * weight
            frame = start + key
            x, y = point_on_body(delta, cell)
            x1, y1 = point_on_body(delta, (cell[0], cell[1] + 14))
            parent_angle = math.atan2(x1 - x, y - y1)
            socket.location = (x, y, .02)
            socket.rotation_euler.z = parent_angle
            socket.keyframe_insert(data_path="location", frame=frame)
            socket.keyframe_insert(data_path="rotation_euler", frame=frame)
            side, pitch = tracks[clip][key]
            reach = 1.
            if clip == 1:
                reach -= behind*easing(min(phase,1.-phase)/.24)
            angle, heading, sight = projected_bell(across,forward,side*reach,REST_PITCH+pitch*reach)
            bell.rotation_euler.z = angle
            bell.keyframe_insert(data_path="rotation_euler", frame=frame)
            facing = int(heading * ATLAS_FACINGS / math.tau + .5) % ATLAS_FACINGS
            aperture = max(0., min(1., (sight-SIGHT_MIN)/(SIGHT_MAX-SIGHT_MIN)))
            index = facing * ATLAS_APERTURES + int(aperture * (ATLAS_APERTURES - 1) + .5)
            tile = tiles.inputs["Location"]
            tile.default_value = (index % ATLAS_COLUMNS / ATLAS_COLUMNS,
                                  1 - (index // ATLAS_COLUMNS + 1) / ATLAS_ROWS, 0)
            tile.keyframe_insert(data_path="default_value", frame=frame)
    animation = tiles.id_data.animation_data.action
    for layer in animation.layers:
        for strip in layer.strips:
            for bag in strip.channelbags:
                for curve in bag.fcurves:
                    for point in curve.keyframe_points:
                        point.interpolation = "CONSTANT"


def run(repo, project, export, bell_atlas=None, guide_header=None):
    assets = Path(repo) / "assets/media/mokradla-obrot"
    project, export = Path(project), Path(export)
    bell_atlas = Path(bell_atlas) if bell_atlas is not None else assets / "keeper-bell-turn.png"
    if project.exists():
        raise FileExistsError(project)
    project.parent.mkdir(parents=True, exist_ok=True)
    export.mkdir(parents=True, exist_ok=True)
    since = perf_counter()
    receipt = json.loads((assets / "motion-receipt.json").read_text(encoding="utf-8"))
    poses = body.motion_page(assets / "motion-3.png", receipt["species"][3]["decoded_geometry_sha256"])
    material, _ = body.artwork(assets / "neutral-3-0.png", "Kierunkowy płaszcz Dzwonnika")
    guides = bpy.data.scenes.new("Dzwonnik | Zaczep i krawędź płaszcza")
    guides.frame_start, guides.frame_end = 1, 361
    guide = fit.author(guides)
    guides.frame_set(181)
    if guide_header:
        fit.write_header(guide, guide_header)
    scenes = []
    bearings = (0, 12, 32, 52, 64)
    for bearing in bearings:
        # The body has sixteen keys spaced by four frames. For this attachment
        # review match the 63-frame non-looping bell previews, sample for sample.
        scene, torso = body.add_scene(3, bearing, material, poses[bearing])
        torso_action = torso.data.shape_keys.animation_data.action
        for layer in torso_action.layers:
            for strip in layer.strips:
                for bag in strip.channelbags:
                    for curve in bag.fcurves:
                        for point in curve.keyframe_points:
                            frame = point.co.x
                            for start in STARTS[1:]:
                                if start - 4 <= frame <= start + 64:
                                    point.co.x = start + (frame - start) * 63 / 60
                                    break
                        curve.update()
        # The original body scene ends its walk at key 15. Restore the cyclic
        # first key during the last four frames of the attached walk preview.
        first_key = torso.data.shape_keys.key_blocks[1]
        first_key.value = 0
        first_key.keyframe_insert(data_path="value", frame=61)
        first_key.value = 1
        first_key.keyframe_insert(data_path="value", frame=65)
        first_key.value = 0
        first_key.keyframe_insert(data_path="value", frame=68)
        if not scenes:
            control = author_control(scene)
            tracks, digest = bake(control, export / "keeper-bell-motion.bin")
        else:
            scene.collection.objects.link(control)
        attach_bell(scene, bell_atlas, bearing, poses[bearing], tracks, guide)
        scene.frame_end = 209
        scene.render.engine = "BLENDER_EEVEE"
        scene.render.threads_mode = "FIXED"
        scene.render.threads = 4
        scene.render.resolution_percentage = 66
        scene.render.image_settings.color_mode = "RGBA"
        scene.frame_set(17)
        scenes.append(scene)
    bpy.data.libraries.write(str(project), {*scenes, guides}, compress=True, fake_user=True)
    export_time = perf_counter() - since
    since = perf_counter()
    for i, (scene, frame) in enumerate(zip(scenes, (17, 17, 17, 108, 17))):
        scene.frame_set(frame)
        scene.render.filepath = str(project.parent / f"Dzwon-{i + 1}.png")
        with bpy.context.temp_override(scene=scene):
            bpy.ops.render.render(write_still=True, scene=scene.name)
    return {"export_seconds": round(export_time, 3), "render_seconds": round(perf_counter() - since, 3),
            "rendered_frames": len(scenes), "view_angles": [bearing * 360. / 128 for bearing in bearings],
            "tracks": list(TRACKS), "samples_per_track": KEY_COUNT,
            "atlas_sha256": hashlib.sha256(bell_atlas.read_bytes()).hexdigest(),
            "sha256": digest, "project": str(project), "asset": str(export / "keeper-bell-motion.bin")}
