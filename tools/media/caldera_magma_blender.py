"""Bake the molten surface splash and the rising, burning scoria."""

import math
from pathlib import Path

import bpy

from marsh_melee_blender import bake


DROP = (
    ("lift", "diameter", "opacity", "heat"),
    ((0.00, 0.000, .39, 0.00, .68), (.055, .192, .66, .64, .89),
     (.15, .494, 1.00, 1.00, 1.00), (.30, .812, 1.00, .99, .98),
     (.46, .971, .85, .92, .87), (.57, 1.000, .70, .83, .77),
     (.68, .986, .54, .69, .66), (.80, .941, .33, .45, .55),
     (.93, .853, .15, .19, .40), (1.00, .772, .04, 0.00, .28)),
)

BURST_SECONDS = .32
BURST = (
    ("spread", "crown", "energy", "opacity"),
    ((0.00, .07, .00, .44, .00), (.07, .19, .58, .92, .87),
     (.16, .33, 1.00, 1.00, 1.00), (.30, .52, .78, .87, .97),
     (.48, .72, .43, .61, .81), (.66, .87, .18, .38, .56),
     (.83, .96, .04, .16, .25), (1.00, 1.00, .00, .00, .00)),
)


def image_card(scene, name, image, size):
    card = bpy.data.objects.new(name, None)
    scene.collection.objects.link(card)
    card.empty_display_type = "IMAGE"
    card.empty_display_size = size
    card.data = image
    return card


def run(project, header, cards):
    project, header, cards = map(Path, (project, header, cards))
    if project.exists() or header.exists():
        raise FileExistsError("Use new Blender/export paths")
    scene, frames = bake("Kaldera | rozprysk i wypalenie magmy", DROP, 81)
    scene.render.fps = 60
    surface, burst = bake("Kaldera | korona rozbryzgu", BURST, 25)
    surface.render.fps = round((len(burst) - 1) / BURST_SECONDS)
    for i, name in enumerate(("zuzel", "magma", "zar")):
        image = bpy.data.images.load(str(cards / (name + ".png")), check_existing=False)
        image.pack()
        card = image_card(scene, name, image, 1.4)
        for frame, (rise, size, opacity, heat) in enumerate(frames, 1):
            card.location = ((i - 1) * 1.8 + frame * .006, rise * 2.7, 0.)
            card.scale = (size, size, size)
            card.rotation_euler.z = math.radians(frame * (2.3 - i * .9))
            card.color = (.74 + .26 * heat, .56 + .44 * heat, .48 + .52 * heat, opacity)
            for name in ("location", "scale", "rotation_euler", "color"):
                card.keyframe_insert(data_path=name, frame=frame)
    for i, angle in enumerate((.20, .95, 1.86, 2.77, 3.64, 4.77, 5.57)):
        lobe = image_card(surface, f"Kropla korony {i + 1}", image, .54)
        tilt = .72 + .26 * (i % 3)
        for frame, (spread, rise, energy, opacity) in enumerate(burst, 1):
            lobe.location = (math.cos(angle)*spread*3.1,
                             math.sin(angle)*spread*.96 + rise*tilt*1.76, 0.)
            lobe.scale = (.58 + .42*energy,) * 3
            lobe.rotation_euler.z = angle + spread
            lobe.color = (1., .49 + .45*energy, .23 + .60*energy, opacity)
            for name in ("location", "scale", "rotation_euler", "color"):
                lobe.keyframe_insert(data_path=name, frame=frame)
    assert frames[0][2] == frames[-1][2] == 0 and frames[-1][0] > .7
    assert max(frame[0] for frame in frames) > .995
    assert burst[0][3] == burst[-1][3] == 0 and max(frame[1] for frame in burst) > .97
    scene.frame_set(39)
    surface.frame_set(6)
    lines = ["#pragma once", "", "// Baked by tools/media/caldera_magma_blender.py.",
             "namespace caldera_magma_motion {", f"inline constexpr float BurstSeconds={BURST_SECONDS:.2f}f;"]
    for title, sampled in (("Droplet", frames), ("SurfaceBurst", burst)):
        lines.append(f"inline constexpr float {title}[][4]={{")
        lines.extend(" {" + ",".join(f"{value:.6f}f" for value in frame) + "}," for frame in sampled)
        lines.append("};")
    header.write_text("\n".join([*lines, "}", ""]), encoding="utf-8")
    bpy.data.libraries.write(str(project), {scene, surface}, fake_user=True, compress=True)
    return {"droplet_samples":len(frames), "splash_samples":len(burst),
            "packed_cards":3, "project":str(project)}
