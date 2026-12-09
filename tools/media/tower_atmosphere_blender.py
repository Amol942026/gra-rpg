"""Editable 2D motion curves for the observatory window and the hearth."""

from pathlib import Path

import bpy

from marsh_melee_blender import bake


CLIPS = (
    ("Hearth", "Kominek | ciąg powietrza i temperatura żaru", 4.8, 145,
     ("reach", "width", "lean", "heat"),
     ((0., .80, 1.04, -.12, .82), (.083, .91, 1.12, -.22, .78),
      (.144, 1.03, .97, -.08, .86), (.212, .88, .94, .10, .93),
      (.315, .84, 1.08, .31, .96), (.394, .75, 1.16, .24, .84),
      (.468, .90, 1.10, .14, .80), (.538, .98, 1.01, -.17, .88),
      (.624, 1.02, .96, -.25, .94), (.698, .88, 1.06, -.04, .97),
      (.78, .78, 1.18, .20, .90), (.864, .83, 1.05, .33, .85),
      (.932, .92, .99, .12, .78), (1., .80, 1.04, -.12, .82))),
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
    ("River", "Dolina Świtu | falowanie nurtu", 7.6, 93,
     ("light", "curvature", "refraction", "small_ripples"),
     ((0., .85, .82, .86, .70), (.15, 1., .97, .98, .82),
      (.30, .88, .84, .96, 1.), (.43, .76, .71, .84, .88),
      (.61, .93, .93, .98, .77), (.76, .98, .89, .93, .94),
      (.90, .82, .75, .83, .78), (1., .85, .82, .86, .70))),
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
