"""Eksport z otwartego Miron.blend. Dane atlasu pochodzą z layout.json obok pliku KRA."""
import json
from math import degrees
from pathlib import Path

import bpy


def bake(layers_file, header):
    """Próbkuj pozycje i kąty lokalne bez utrwalania skali ani deformacji."""
    scene = bpy.context.scene
    if scene.render.fps != 36 or scene.render.fps_base != 1:
        raise ValueError("Animacja pracowni wymaga 36 próbek na sekundę")
    layers = json.loads(Path(layers_file).read_text(encoding="utf-8-sig"))["meta"]
    parts = {tuple(o["pivot_image"]): o for o in scene.objects if "pivot_image" in o}
    waist, sleeve, arm, coat, head, hand, counter = (parts[tuple(row[6:])] for row in layers)
    if hand.parent != arm or arm.parent != coat or head.parent != coat:
        raise ValueError("Utracone połączenie łokcia, ramienia lub szyi")
    motion = scene.objects["Liście w zielniku, płomień świecy, obiekty na podstawkach"]
    start = scene.frame_current
    gestures, air = [], []
    try:
        for i in range(scene.frame_end + 1):
            scene.frame_set(i + 1)
            x, y = coat["pivot_image"]
            channels = [coat.location.x - x, -coat.location.y - y]
            channels += [-degrees(obj.rotation_euler.z) for obj in (coat, head, arm, hand, sleeve)]
            gestures.append([round(v * 256) for v in channels])
            if i <= 288:
                air.append([round(v * 120) for v in (*motion.location, motion.rotation_euler.z)])
    finally:
        scene.frame_set(start)
    if len(air) != 289 or any(row[0] != row[-1] for row in (air, gestures)):
        raise ValueError("Początek i koniec każdej pętli muszą się pokrywać")

    lines = [
        "#pragma once",
        "// Blender 5.3, planar animation. Last sample closes each loop.",
        "namespace atelier_motion {",
        "struct Layer {int u,v,width,height,x,y;float pivotX,pivotY;};",
        "struct Gesture {short dx,dy,coat,head,upper,coin,ledger;}; // 1/256 px or degree, local to the parent",
        "struct Air {signed char herbs,flame,rise,angle;}; // 1/120",
    ]
    for kind, key, rows, step in (("Layer", "layers", layers, 1),
                                  ("Gesture", "frames", gestures, 4), ("Air", "accents", air, 4)):
        lines.append(f"inline constexpr {kind} {key}[]={{")
        for i in range(0, len(rows), step):
            fields = ("{" + ",".join(map(str, row)) + "}" for row in rows[i:i + step])
            lines.append(" " + ",".join(fields) + ",")
        lines.append("};")
    with Path(header).open("x", encoding="utf-8") as out:
        out.write("\n".join(lines + ["}", ""]))
