"""Author and bake the squirrel's flat tree motions in Blender."""
import json
from pathlib import Path
from time import perf_counter

import bpy

from forest_squirrel_blender import camera_for


PARAMETERS = ("attach", "height", "pitch", "stride", "cover", "opacity", "shadow")
# Poses define attachment to the trunk, elevation, pitch, and paw phase.
# The remaining channels govern leaf coverage, opacity, and ground contact.
CLIMB = (
    (1,  (0., 0., 0., 0., 0., 1., 1.)),
    (5,  (.03, .012, 8., .11, 0., 1., .89)),
    (13, (.83, .31, 47., .37, 0., 1., .10)),
    (18, (1., .38, 55., .58, 0., 1., 0.)),
    (26, (1., .62, 51., 1.01, .04, 1., 0.)),
    (33, (1., .78, 42., 1.40, .25, .98, 0.)),
    (39, (1., .94, 34., 1.78, .82, .60, 0.)),
    (44, (1., 1., 31., 2., 1., 0., 0.)),
)
LEAP = (
    (1,  (1., 1., -12., 0., 1., 0., 0.)),
    (5,  (.96, .965, -13., .17, .67, .73, 0.)),
    (11, (.73, .85, -23., .38, .12, 1., .05)),
    (19, (.33, .54, -34., .60, 0., 1., .27)),
    (26, (.08, .19, -24., .79, 0., 1., .63)),
    (31, (0., .028, -5., .93, 0., 1., .92)),
    (34, (0., 0., 0., 1., 0., 1., 1.)),
)


def drive(owner, path, control, prop, expression, index=None):
    channel = owner.driver_add(path) if index is None else owner.driver_add(path, index)
    channel.driver.type = "SCRIPTED"
    variable = channel.driver.variables.new()
    variable.name = "p"
    variable.type = "SINGLE_PROP"
    variable.targets[0].id = control
    variable.targets[0].data_path = f'["{prop}"]'
    channel.driver.expression = expression


def plate(scene, image, name, bounds, location, control=None):
    x, y, w, h = bounds
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata([(x, y, 0), (x, y-h, 0), (x+w, y-h, 0), (x+w, y, 0)], [], [(0, 1, 2, 3)])
    coords = mesh.uv_layers.new()
    for loop, uv in zip(coords.data, ((0, 1), (0, 0), (1, 0), (1, 1))):
        loop.uv = uv
    obj = bpy.data.objects.new(name, mesh)
    scene.collection.objects.link(obj)
    obj.location = location

    material = bpy.data.materials.new(name)
    material.use_nodes = True
    material.surface_render_method = "BLENDED"
    nodes, links = material.node_tree.nodes, material.node_tree.links
    nodes.clear()
    texture = nodes.new("ShaderNodeTexImage")
    texture.image = image
    paint = nodes.new("ShaderNodeEmission")
    clear = nodes.new("ShaderNodeBsdfTransparent")
    mask = nodes.new("ShaderNodeMixShader")
    output = nodes.new("ShaderNodeOutputMaterial")
    links.new(texture.outputs["Color"], paint.inputs["Color"])
    links.new(clear.outputs[0], mask.inputs[1])
    links.new(paint.outputs[0], mask.inputs[2])
    links.new(mask.outputs[0], output.inputs["Surface"])
    if control:
        uv_node = nodes.new("ShaderNodeTexCoord")
        mapping = nodes.new("ShaderNodeMapping")
        mapping.inputs["Scale"].default_value = (1/32, 1/25, 1)
        links.new(uv_node.outputs["UV"], mapping.inputs["Vector"])
        links.new(mapping.outputs[0], texture.inputs["Vector"])
        cell = "(floor(p*24+0.5)%24*33+16)"
        drive(mapping.inputs["Location"], "default_value", control, "stride", f"{cell}%32/32", 0)
        drive(mapping.inputs["Location"], "default_value", control, "stride", f"(24-floor({cell}/32))/25", 1)
        alpha = nodes.new("ShaderNodeMath")
        alpha.operation = "MULTIPLY"
        links.new(texture.outputs["Alpha"], alpha.inputs[0])
        drive(alpha.inputs[1], "default_value", control, "opacity", "p")
        links.new(alpha.outputs[0], mask.inputs[0])
    else:
        links.new(texture.outputs["Alpha"], mask.inputs[0])
    mesh.materials.append(material)
    return obj


def motion_scene(name, keys, fps, atlas, spruce):
    scene = bpy.data.scenes.new(name)
    camera_for(scene, 250, 258)
    scene.render.fps = fps
    scene.frame_start, scene.frame_end = 1, keys[-1][0]
    track = bpy.data.objects.new("Ruch wiewiórki", None)
    scene.collection.objects.link(track)
    for frame, values in keys:
        for prop, value in zip(PARAMETERS, values):
            track[prop] = value
            track.keyframe_insert(data_path=f'["{prop}"]', frame=frame, group="Ruch między gałęziami")
    action = track.animation_data.action
    slot = track.animation_data.action_slot
    channels = action.layers[0].strips[0].channelbag(slot).fcurves
    for channel in channels:
        for point in channel.keyframe_points:
            point.interpolation = "BEZIER"
            point.handle_left_type = point.handle_right_type = "AUTO_CLAMPED"

    plate(scene, spruce, "Świerk", (0, 0, 180, 230), (56, -13, 0))
    squirrel = plate(scene, atlas, "Wiewiórka", (-32, 54, 64, 64), (104, -221, 1), track)
    drive(squirrel, "location", track, "attach", "104+42*p", 0)
    drive(squirrel, "location", track, "height", "-221+78*p", 1)
    drive(squirrel, "rotation_euler", track, "pitch", "p*0.01745329252", 2)
    by_name = {channel.data_path: channel for channel in channels}
    curves = [
        [by_name[f'["{prop}"]'].evaluate(frame) for prop in PARAMETERS]
        for frame in range(1, scene.frame_end + 1)
    ]
    return scene, curves


def cpp_motion(name, frames):
    rows = []
    for pose in frames:
        rows.append("    {" + ", ".join(f"{value:.6f}f" for value in pose) + "},")
    return (
        f"inline constexpr std::array<Pose, {len(frames)}> {name}{{{{\n"
        + "\n".join(rows) + "\n}};\n"
    )


def run(asset_directory, output):
    assets, output = Path(asset_directory), Path(output)
    atlas = bpy.data.images.load(str(assets / "wiewiorki-kniei" / "wiewiorki.png"), check_existing=False)
    spruce = bpy.data.images.load(str(assets / "forest-canopy" / "forest-spruce.png"), check_existing=False)
    atlas.pack()
    spruce.pack()
    ascent, climb = motion_scene("Wiewiórka wchodzi na pień", CLIMB, 50, atlas, spruce)
    descent, leap = motion_scene("Wiewiórka zeskakuje", LEAP, 55, atlas, spruce)
    climb_seconds = (len(climb) - 1) / ascent.render.fps
    leap_seconds = (len(leap) - 1) / descent.render.fps
    header = (
        "#pragma once\n#include <array>\n\n"
        "// Baked from the editable Blender curves in forest_squirrel_tree_motion.py.\n"
        "namespace forest_squirrel_tree_data {\n"
        "struct Pose {float attach,height,pitch,stride,cover,opacity,shadow;};\n"
        f"inline constexpr float ClimbSeconds={climb_seconds:.6f}f, LeapSeconds={leap_seconds:.6f}f;\n"
        + cpp_motion("Climb", climb) + cpp_motion("Leap", leap) + "}\n"
    )
    (output / "forest_squirrel_tree_data.hpp").write_text(header, encoding="utf-8")
    ascent.frame_set(21)
    descent.frame_set(16)
    bpy.data.libraries.write(str(output / "Wiewiorka-na-drzewie.blend"), {ascent, descent}, fake_user=True, compress=True)
    window = bpy.context.window
    previous_scene = window.scene
    try:
        window.scene = ascent
        ascent.frame_set(21)
        bpy.context.view_layer.update()
        ascent.render.filepath = str(output / "Proba-wspiecia.png")
        started = perf_counter()
        bpy.ops.render.render(write_still=True, scene=ascent.name)
        render_seconds = perf_counter() - started
    finally:
        window.scene = previous_scene
    result = {
        "climb_seconds": climb_seconds,
        "leap_seconds": leap_seconds,
        "climb_samples": len(climb),
        "leap_samples": len(leap),
        "render_seconds": render_seconds,
    }
    (output / "motion.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(result)
