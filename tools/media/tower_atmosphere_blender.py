"""Editable 2D motion curves for the observatory window and the hearth."""

from pathlib import Path

import bpy

from marsh_melee_blender import bake


CLIPS = (
    ("Hearth", "Kominek | puls żaru i płomieni", 3.2, 97,
     ("reach", "width", "lean", "heat"),
     ((0., .80, .93, -.28, .76), (.068, .91, .86, -.15, .95),
      (.16, 1., .78, .24, 1.), (.25, .79, .92, .50, .72),
      (.35, .91, 1.07, .27, .88), (.495, .73, 1.02, -.38, .68),
      (.58, .86, .88, -.54, .82), (.66, .96, .85, -.30, .98),
      (.73, .90, .92, .10, .89), (.81, .71, 1., .35, .67),
      (.91, .86, 1.10, .03, .82), (1., .80, .93, -.28, .76))),
    ("Wings", "Dolina Świtu | uderzenie skrzydeł", .86, 33,
     ("sweep", "spread", "tail", "pitch"),
     ((0., .14, .91, .04, -.11), (.16, -.73, .73, .25, -.18),
      (.36, -1., .71, .32, -.08), (.55, -.39, .87, .04, .08),
      (.72, .76, .86, -.24, .20), (.85, .66, 1., -.13, .11),
      (1., .14, .91, .04, -.11))),
    ("Valley", "Dolina Świtu | prąd i wysokość chmur", 8., 65,
     ("high_cloud", "near_cloud", "current", "glint"),
     ((0., .11, -.16, .86, .72), (.18, .66, -.5, .99, .90),
      (.35, .38, .26, .91, .81), (.57, -.31, .68, 1., 1.),
      (.77, -.59, .25, .94, .81), (1., .11, -.16, .86, .72))),
)


def run(project, header, images):
    project, header, images = map(Path, (project, header, images))
    if project.exists() or header.exists():
        raise FileExistsError("Use new Blender and export paths")
    scenes = []
    lines = ["#pragma once", "", "// Baked by tools/media/tower_atmosphere_blender.py.",
             "namespace tower_atmosphere_motion {"]
    sizes = {}
    for symbol, title, seconds, count, channels, keys in CLIPS:
        scene, frames = bake(title, (channels, keys), count)
        scene.render.fps = 30
        scene.render.fps_base = 30 * seconds / (count - 1)
        scene.render.film_transparent = True
        assert all(abs(a-b)<1e-6 for a,b in zip(frames[0], frames[-1]))
        for i, name in enumerate(("Plomien.png", "Polano.png") if symbol=="Hearth" else
                                 ("Chmury.png",) if symbol=="Valley" else ()):
            image = bpy.data.images.load(str(images/name), check_existing=False)
            image.pack()
            card = bpy.data.objects.new(image.name, None)
            card.empty_display_type = "IMAGE"
            card.empty_display_size = 3.2
            card.data = image
            scene.collection.objects.link(card)
            for frame, (first,second,third,fourth) in enumerate(frames,1):
                if symbol=="Hearth" and i==0:
                    card.location=(.22*third,1.3,0)
                    card.scale=(second,first,1)
                    card.color=(1,.76+.24*fourth,.64+.36*fourth,fourth)
                elif symbol=="Valley":
                    card.location=((frame-1)*.067,first*.16,0)
                    card.color=(1,1,1,.76+.12*fourth)
                else:
                    card.location=(0,-.52,.04)
                for path in ("location","scale","color"):
                    card.keyframe_insert(data_path=path,frame=frame)
        scenes.append(scene)
        sizes[symbol]=len(frames)
        lines += [f"inline constexpr float {symbol}Period={seconds:.4f}f;",
                  f"inline constexpr float {symbol}[][4]={{"]
        lines.extend(" {"+",".join(f"{value:.6f}f" for value in frame)+"}," for frame in frames)
        lines.append("};")
    header.write_text("\n".join([*lines,"}",""]),encoding="utf-8")
    bpy.data.libraries.write(str(project),set(scenes),fake_user=True,compress=True)
    return {"project":str(project),"curves":sizes}
