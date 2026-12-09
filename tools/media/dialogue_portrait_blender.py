"""Bake editable 2D speech curves for the painted dialogue portraits."""

from pathlib import Path

import bpy

from marsh_melee_blender import bake


ARTICULATIONS = (
    ("Open", "Samogłoska otwarta", (.99, .015, .18, .56), .42),
    ("Spread", "Rozciągnięte wargi", (.51, .16, .08, .90), .46),
    ("Rounded", "Zaokrąglone usta", (.77, -.31, .93, .12), .50),
    ("Teeth", "Dolna warga i zęby", (.31, .06, .06, 1.), .40),
    ("Consonant", "Lekka artykulacja", (.29, -.02, .10, .22), .45),
    ("Closed", "Zwarcie warg", (1., 0., 0., 0.), .50),
)


def run(project, header, images):
    project, header, images = map(Path, (project, header, images))
    if project.exists() or header.exists():
        raise FileExistsError("Use new Blender and export paths")
    channels = ("jaw", "width", "roundness", "teeth")
    scenes = []
    bound_images = []
    for label in ("eldrin", "wedrowiec", "miron"):
        image = bpy.data.images.load(str(images/(label+".png")), check_existing=False)
        image.pack()
        bound_images.append(image)
    lines = ["#pragma once", "", "// Baked by tools/media/dialogue_portrait_blender.py.",
             "namespace dialogue_articulation {", "inline constexpr float Shapes[6][25][4]={"]
    for name, title, shape, pivot in ARTICULATIONS:
        scene, frames = bake("Dialog | "+title, (channels, (
            (0., 0., 0., 0., 0.),
            (.25, *(v*.50 for v in shape)),
            (pivot, *shape),
            (.66, *(v*.83 for v in shape)),
            (.83, *(v*.28 for v in shape)),
            (1., 0., 0., 0., 0.),
        )), 25)
        scene.render.fps = 24
        scene.render.film_transparent = True
        for i, image in enumerate(bound_images):
            card = bpy.data.objects.new(image.name, None)
            card.empty_display_type = "IMAGE"
            card.empty_display_size = 3.2
            card.location.x = (i-1)*3.34
            card.data = image
            scene.collection.objects.link(card)
        scenes.append(scene)
        lines += [" { // "+name]
        lines.extend("  {"+",".join(f"{value:.6f}f" for value in frame)+"}," for frame in frames)
        lines.append(" },")
    header.write_text("\n".join([*lines,"};","}",""]),encoding="utf-8")
    bpy.data.libraries.write(str(project),set(scenes),fake_user=True,compress=True)
    return {"project":str(project),"curves":len(scenes),"samples_per_curve":25}
