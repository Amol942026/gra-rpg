"""Author and bake the ordinary melee actions of two articulated marsh foes."""
from pathlib import Path
from time import perf_counter

import bpy


LEECH = (
    ("squeeze", "reach", "lift"),
    ((0., 0., 0., 0.), (.17, .22, -1., 2.), (.36, .49, -2., 4.),
     (.40, .45, 0., 5.), (.50, -.09, 13., 1.5), (.56, -.07, 10., .8),
     (.69, .12, 1., 0.), (.85, .06, 0., 0.), (1., 0., 0., 0.)),
)
KEEPER = (
    ("weight", "upper", "lower", "lean", "spread", "azimuth", "wrist_azimuth", "side_clearance", "drop", "impact_form", "body_drop"),
    # The elbow and wrist are driven from the right shoulder's fixed paint socket.
    # Fold the forearm earlier than the shoulder to reach an overhead guard.
    ((0., 0., 0., 0., 0., 0., 0., 0., 0.0, 0.0, 0., 0.), (.07, .39, .46, .60, -1., .06, .25, .27, 0.29, 0.0, 0., 0.),
     (.14, .86, 1.12, 1.48, -4., .05, .24, .23, 1.0, 0.0, 0., 0.), (.22, 1., 1.50, 1.89, -7., .04, .23, .20, 1.0, 0.0, 0., 0.),
     (.30, 1., 1.64, 2.17, -8., .04, .21, .17, 1.0, 0.0, 0., 0.), (.38, 1., 1.92, 2.45, -8., .04, .18, .13, 1.0, 0.0, 0., 0.),
     (.418, 1., 2.08, 2.60, -7., .03, .16, .10, 1.0, 0.0, 0., 0.), (.445, 1., 2.21, 2.76, -4., .03, .15, .09, 1.0, 0.0, 0., .25),
     (.463, 1., 2.32, 2.84, 3., .03, .13, .07, 1.0, 0.0, 0., 1.1), (.474, 1., 2.42, 2.90, 9., .02, .11, .06, 1.0, 0.0, 0., 2.2),
     (.482, 1., 2.45, 2.93, 16., .02, .09, .05, 1.0, .12, .12, 3.9), (.488, 1., 2.41, 2.89, 21., .02, .08, .04, 1.0, .26, .36, 5.8),
     (.492, 1., 2.28, 2.76, 24., .01, .06, .04, 1.0, .43, .63, 7.8), (.496, 1., 1.72, 2.48, 28., .01, .03, .04, 1.0, .72, .90, 9.1),
     (.50, 1., 1.15, 1.27, 29., 0., 0., 0., 1.0, 1.0, 1., 10.5), (.56, 1., 1.21, 1.25, 30., 0., 0., 0., 1.0, 1.0, 1., 12.),
     (.66, .98, .83, 1.00, 20., .15, .29, .32, .81, 1.0, 1., 6.), (.78, .78, .31, .46, 6., .18, .36, .40, .46, 1.0, 1., .8),
     (.91, .30, .08, .13, 1., .10, .19, .21, .1, 1.0, 0., 0.), (1., 0., 0., 0., 0., 0., 0., 0., 0.0, 1.0, 0., 0.)),
)
KEEPER_TEMPO = (
    ("source_phase",),
    # Stretch the turn and downswing while keeping contact on the halfway key.
    ((0., 0.), (.065, .07), (.13, .14), (.196, .22), (.255, .30),
     (.31, .38), (.337, .418), (.365, .445), (.386, .463), (.404, .474),
     (.420, .482), (.434, .488), (.448, .492), (.477, .496), (.50, .50),
     (.56, .56), (.66, .66), (.78, .78), (.91, .91), (1., 1.)),
)
KEEPER_RETURN = (
    ("weight", "elbow_out", "forearm_out"),
    # Let the elbow lead down the flank before folding the wrist into the rest pose.
    ((.50, 0., 1.22, .67), (.54, 0., 1.16, .74), (.56, .12, 1.09, .75),
     (.61, .47, .90, .76), (.665, .83, .79, .69), (.70, 1., .71, .61),
     (.76, 1., .56, .42), (.85, 1., .32, .23),
     (.93, 1., .10, .05), (.985, 1., 0., 0.), (1., 1., 0., 0.)),
)
KEEPER_MANTLE = (
    ("expose_sleeve", "brush_moss"),
    ((0., 0., 0.), (.017, 0., .04), (.035, .10, .26),
     (.064, .34, .73), (.096, .71, 1.), (.135, 1., .84),
     (.191, 1., .37), (.26, 1., 0.), (.65, 1., 0.),
     (.72, 1., .13), (.77, 1., .59), (.81, .91, .65), (.85, .74, .53),
     (.90, .43, .31), (.949, .12, .09), (.987, 0., 0.), (1., 0., 0.)),
)
LEECH_SAMPLES, KEEPER_SAMPLES = 61, 181


def bake(name, data, samples):
    channels, keys = data
    scene = bpy.data.scenes.new(name)
    scene.frame_end = samples
    scene.render.fps = samples - 1
    control = bpy.data.objects.new(name, None)
    scene.collection.objects.link(control)
    for progress, *values in keys:
        for channel, value in zip(channels, values):
            control[channel] = value
            control.keyframe_insert(data_path=f'["{channel}"]', frame=1+progress*(samples-1))
    tracks = {}
    for layer in control.animation_data.action.layers:
        for strip in layer.strips:
            for bag in strip.channelbags:
                for curve in bag.fcurves:
                    tracks[curve.data_path] = curve
                    for point in curve.keyframe_points:
                        point.handle_left_type = point.handle_right_type = "AUTO_CLAMPED"
    samples = [tuple(tracks[f'["{channel}"]'].evaluate(frame) for channel in channels)
               for frame in range(1, samples+1)]
    return scene, samples


def keeper_layers(plates):
    scene = bpy.data.scenes.new("Dzwonnik Topieli | warstwy ciosu")
    scene.render.fps = 30
    scene.render.resolution_x, scene.render.resolution_y = 248, 272
    scene.render.resolution_percentage = 100
    scene.render.film_transparent = True
    scene.view_settings.view_transform = "Standard"
    strips = scene.sequence_editor_create().strips

    def layer(title, channel, folder):
        if plates is None:
            strip = strips.new_effect(title, "COLOR", channel=channel, frame_start=1, length=1)
        else:
            images = sorted((plates / folder).glob("*.png"))
            if len(images) < 2:
                raise ValueError(f"Missing rendered frames for {title}")
            strip = strips.new_image(title, str(images[0]), channel=channel, frame_start=1)
            for image in images[1:]:
                strip.elements.append(image.name)
        strip.blend_type = "ALPHA_OVER"
        return strip

    coat = layer("Tułów i dzwon", 1, "tulow-i-dzwon")
    sleeve = layer("Prawe ramię atakujące", 2, "ramie")
    if coat.frame_final_end != sleeve.frame_final_end:
        raise ValueError("Coat and sleeve sequences must cover the same frames")
    scene.frame_end = int(sleeve.frame_final_end) - 1
    scene.frame_set(min(34, scene.frame_end))
    return scene, sleeve.channel > coat.channel


def run(project, header, plates=None):
    project, header = Path(project), Path(header)
    if project.exists() or header.exists():
        raise FileExistsError("Expected fresh Blender project and export")
    start = perf_counter()
    leech_scene, leech = bake("Pijawka denna | skurcz i wypad", LEECH, LEECH_SAMPLES)
    keeper_scene, keeper = bake("Dzwonnik Topieli | zamach wzdłuż prawego boku", KEEPER, KEEPER_SAMPLES)
    keeper_scene["Zachowanie uniesienia łokcia"] = .83
    keeper_scene["Łuk nadgarstka względem łokcia"] = (10., -32., 31., -12.)
    keeper_scene["Promienie cienia przy barku"] = (3., 9.5)
    keeper_scene["Ustawienie łokcia i łuk pięści przy trafieniu"] = (.493, .155, 36.)
    keeper_scene["Prowadzenie łokcia w bok i nad pięść"] = (.78, .68)
    keeper_scene["Ramię obrotu płaszcza, głębokość i tłumienie przysiadu"] = (88., .085, .59)
    tempo_scene, tempo = bake("Dzwonnik Topieli | tempo ciosu", KEEPER_TEMPO, KEEPER_SAMPLES)
    return_scene, recovery = bake("Dzwonnik Topieli | powrót ręki po boku", KEEPER_RETURN, KEEPER_SAMPLES)
    mantle_scene, mantle = bake("Dzwonnik Topieli | odgarnięcie i opadanie mchu", KEEPER_MANTLE, KEEPER_SAMPLES)
    mantle_scene["Odchylenie mchu na bok i w górę"] = (8., 11.)
    layers, sleeve_in_front = keeper_layers(Path(plates) if plates else None)
    assert leech[22][0] > .47 and leech[30][1] > 12.
    chamber, impact = keeper[87], keeper[90]
    assert chamber[1] > 2.4 and chamber[2] > 2.8 and 0. < chamber[5] < .2
    assert 1.10 < impact[1] < 1.20 and impact[5] == impact[6] == 0.
    assert impact[-2] == 1. and keeper[85][-2] < .01
    assert impact[-1] == 10.5 and keeper[100][-1] > impact[-1]
    assert all(a[0] <= b[0] for a, b in zip(tempo, tempo[1:])) and tempo[90] == (.5,)
    assert recovery[90][0] == 0. and recovery[-1] == (1., 0., 0.)
    assert mantle[0] == mantle[-1] == (0., 0.) and mantle[45][0] == mantle[125][0] == 1.
    assert 0. < mantle[169][0] < mantle[145][0] < 1. and mantle[145][1] > .5
    prefix = "#pragma once\n\n// Sampled from the Blender melee clips by tools/media/marsh_melee_blender.py.\n"
    lines = [prefix, "namespace marsh_art::melee_data {",
             f"inline constexpr bool KeeperStrikeSleeveForeground = {str(sleeve_in_front).lower()};",
             f"inline constexpr float KeeperStrikeLift = {keeper_scene['Zachowanie uniesienia łokcia']:.2f}f;"]
    moss = ", ".join(f"{value:.2f}f" for value in mantle_scene["Odchylenie mchu na bok i w górę"])
    lines.append(f"inline constexpr float KeeperMossBrush[] = {{{moss}}};")
    for name, property_name in (
        ("WristArc", "Łuk nadgarstka względem łokcia"),
        ("ShoulderShade", "Promienie cienia przy barku"),
        ("ContactForm", "Ustawienie łokcia i łuk pięści przy trafieniu"),
        ("ElbowGuide", "Prowadzenie łokcia w bok i nad pięść"),
        ("TorsoLean", "Ramię obrotu płaszcza, głębokość i tłumienie przysiadu"),
    ):
        values = ", ".join(f"{value:.3f}f" for value in keeper_scene[property_name])
        lines.append(f"inline constexpr float KeeperStrike{name}[] = {{{values}}};")
    for name, data, samples in (("Leech", LEECH, leech), ("Keeper", KEEPER, keeper),
                                ("KeeperTempo", KEEPER_TEMPO, tempo), ("KeeperReturn", KEEPER_RETURN, recovery),
                                ("KeeperMantle", KEEPER_MANTLE, mantle)):
        lines.append(f"struct {name}Key {{float {','.join(data[0])};}};")
        lines.append(f"inline constexpr {name}Key {name}[]={{")
        lines.extend(" {" + ",".join(f"{value:.5f}f" for value in key) + "}," for key in samples)
        lines.append("};")
    lines.append("}")
    header.write_text("\n".join(lines)+"\n", encoding="utf-8")
    bpy.context.window.scene = layers if plates else keeper_scene
    if plates:
        viewport = next((area for area in bpy.context.screen.areas if area.type == "VIEW_3D"), None)
        if viewport:
            viewport.type = "SEQUENCE_EDITOR"
            viewport.spaces.active.view_type = "SEQUENCER_PREVIEW"
    default = bpy.data.scenes.get("Scene")
    if default:
        bpy.data.scenes.remove(default)
    bpy.ops.wm.save_as_mainfile(filepath=str(project), compress=True)
    return {"export_seconds": round(perf_counter()-start, 3), "samples_per_clip": [LEECH_SAMPLES, KEEPER_SAMPLES],
            "project": str(project),
            "scenes": [leech_scene.name, keeper_scene.name, tempo_scene.name, return_scene.name, mantle_scene.name, layers.name],
            "foreground_sleeve": sleeve_in_front, "layer_frames": layers.frame_end if plates else 0}
