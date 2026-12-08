"""Author and bake floating leaves and a two-dimensional frog jump."""

from pathlib import Path
import math

import bpy

from marsh_melee_blender import bake


FLOAT = (
    ("drift_across", "drift_along", "heave", "roll"),
    ((-.16,-.6,.1,-.44,-.7), (0.,0.,.39,0.,.08), (.16,.65,.74,.72,1.),
     (.31,1.,.24,.57,.53), (.49,.32,-.37,-.31,-.43), (.63,-.58,-.74,-.67,-1.),
     (.84,-.6,.1,-.44,-.7), (1.,0.,.39,0.,.08), (1.16,.65,.74,.72,1.)),
)
LEAP = (
    ("distance", "height", "extension", "pitch"),
    ((0.,0.,0.,-.25,0.), (.07,.016,0.,-.27,-2.), (.18,.117,.49,.59,-11.),
     (.34,.315,.89,1.,-6.), (.47,.473,1.,.94,1.), (.61,.642,.91,.80,9.),
     (.79,.839,.59,.65,19.), (.92,.962,.20,.55,13.), (1.,1.,0.,.48,7.)),
)


def add_card(scene, path, title):
    image = bpy.data.images.load(str(path), check_existing=False)
    image.pack()
    card = bpy.data.objects.new(title, None)
    scene.collection.objects.link(card)
    card.empty_display_type = "IMAGE"
    card.empty_display_size = 1.6
    card.data = image
    return card


def run(project, header, cards):
    project, header, cards = map(Path,(project,header,cards))
    if project.exists() or header.exists():
        raise FileExistsError("Use fresh Blender project and export paths")
    floating, bob = bake("Mokradła | liście na fali", FLOAT, 105)
    floating.render.fps = 20
    assert bob[0]==bob[-1]
    leap, poses = bake("Mokradła | skok między jeziorkami", LEAP, 61)
    leap.render.fps = 60
    assert poses[0][:2]==(0.,0.) and poses[-1][:2]==(1.,0.)
    assert all(a[0]<b[0] for a,b in zip(poses,poses[1:]))
    for index,name in enumerate(("liscie","lilia-biala","lilia-rozowa")):
        card = add_card(floating,cards/(name+".png"),name)
        for frame in range(1,106):
            x,y,z,roll = bob[(frame+(index*28-1)) % 104]
            card.location = ((index-1)*1.75+.085*x,.09*y+.06*z,0.)
            card.rotation_euler.z = math.radians(3*roll)
            card.keyframe_insert(data_path="location",frame=frame)
            card.keyframe_insert(data_path="rotation_euler",frame=frame)
    for index,name in enumerate(("zaba-spoczynek","zaba-wybicie","zaba-lot")):
        card = add_card(leap,cards/(name+".png"),name)
        for frame,(distance,height,extension,pitch) in enumerate(poses,1):
            card.location = (distance*5,.25+height*1.25,0.)
            card.rotation_euler.z = math.radians(-pitch)
            shown = index==(2 if extension>.66 else 1 if extension>.15 else 0)
            card.color = (1,1,1,1 if shown else 0)
            for name in ("location","rotation_euler","color"):
                card.keyframe_insert(data_path=name,frame=frame)
    floating.frame_set(21)
    leap.frame_set(25)
    lines = ["#pragma once", "", "// Baked by tools/media/marsh_pond_life_blender.py.",
             "namespace marsh_pond_motion {", "inline constexpr float LilyPeriod=5.2f;"]
    for key,frames in (("Lily",bob),("Leap",poses)):
        lines.append(f"inline constexpr float {key}[][4]={{")
        lines.extend(" {" + ",".join(f"{value:.6f}f" for value in frame) + "}," for frame in frames)
        lines.append("};")
    header.write_text("\n".join([*lines,"}",""]),encoding="utf-8")
    bpy.data.libraries.write(str(project),{floating,leap},fake_user=True,compress=True)
    return {"lily_samples":len(bob),"jump_samples":len(poses),"project":str(project),"packed_cards":6}
