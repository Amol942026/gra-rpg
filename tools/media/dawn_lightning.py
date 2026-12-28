"""Trzy wyładowania nad doliną. Wywołanie przez lokalny MCP jak dawn_finale.py."""
import math
from pathlib import Path

import bpy


# Współrzędne obrazu doliny. Dwie pierwsze ścieżki każdego drzewa biegną
# od punktu uderzenia w przeciwnych kierunkach. Boczne zaczynają się w węźle
# rodzica, aby złoty front nie przeskakiwał między gałęziami.
WEST = [
    [(572,193),(550,176),(556,165),(539,161),(526,143),(531,136),(511,118),(515,112),(497,87)],
    [(572,193),(561,198),(565,215),(586,224),(581,238),(603,247),(602,258),(622,279)],
    [(556,165),(566,149),(578,148),(595,119),(622,106),(627,96)],
    [(595,119),(592,101),(602,83)],
    [(526,143),(505,139),(498,129),(475,128),(457,114)],
    [(565,215),(538,216),(521,204),(506,210),(489,201),(470,202)],
    [(521,204),(516,188),(499,176)],
    [(586,224),(606,217),(613,202),(635,196),(642,176),(681,164)],
    [(635,196),(654,204),(677,194)],
    [(602,258),(588,259),(578,272),(556,276)],
]
EAST = [
    [(1181,184),(1191,167),(1214,163),(1210,156),(1236,130),(1231,120),(1253,112),(1267,89)],
    [(1181,184),(1196,194),(1185,207),(1162,211),(1156,229),(1135,239),(1140,244),(1119,269)],
    [(1210,156),(1189,142),(1176,147),(1161,127),(1149,125),(1141,105),(1122,96)],
    [(1161,127),(1168,110),(1162,95)],
    [(1181,184),(1166,183),(1141,169),(1131,174),(1117,163)],
    [(1236,130),(1258,134),(1277,126),(1284,131),(1319,116)],
    [(1185,207),(1209,205),(1224,188),(1259,186),(1272,172),(1304,169)],
    [(1224,188),(1223,173),(1235,161)],
    [(1156,229),(1136,223),(1126,210),(1096,208),(1072,192),(1046,193)],
    [(1096,208),(1076,220),(1054,216)],
]
CENTER = [
    [(888,181),(867,170),(875,146),(857,140),(858,125),(887,107),(882,100),(888,83)],
    [(888,181),(879,197),(849,204),(857,219),(843,233),(852,238),(841,261),(852,267),(840,304)],
    [(875,146),(903,130),(917,135),(941,114),(956,114),(985,87)],
    [(941,114),(939,105),(952,84)],
    [(858,125),(832,112),(818,117),(812,107),(779,98)],
    [(867,170),(842,160),(807,163),(797,151),(769,147),(747,126),(719,124)],
    [(807,163),(794,175),(767,178),(749,192)],
    [(879,197),(905,200),(930,175),(946,178),(976,155),(1001,155),(1017,141)],
    [(946,178),(970,193),(987,186),(1009,198)],
    [(843,233),(828,227),(817,236),(797,229),(781,244),(749,246)],
    [(841,261),(873,243),(888,247),(904,222),(931,213)],
    [(888,247),(913,250),(932,271)],
]

# Klatka, położenie czubka odłamka. Zaczynają razem w świetle Serca.
TAKES = [
    ("Zachód", WEST, [(20,908,416),(33,774,417),(46,608,367),(56,545,277),(64,572,193)]),
    ("Wschód", EAST, [(20,908,416),(39,979,440),(60,1102,412),(79,1227,358),
                      (92,1240,264),(103,1181,184)]),
    ("Środek", CENTER, [(20,908,416),(43,871,369),(70,844,342),(97,886,306),
                        (114,931,306),(128,944,263),(142,888,181)]),
]


def build(out):
    dest = out / "Pieczec-Popiolu.blend"
    scene = bpy.context.scene
    if (bpy.data.filepath or bpy.data.is_dirty or set(scene.objects.keys()) != {"Camera", "Light", "Cube"}
            or dest.exists() or (out / "dawn_storm.hpp").exists()):
        raise RuntimeError("Użyj pustego studia i nowego katalogu eksportu")
    out.mkdir(parents=True, exist_ok=True)
    for obj in list(scene.objects):
        bpy.data.objects.remove(obj, do_unlink=True)
    scene.name = "Pieczęć Popiołu"
    scene.render.engine = 'BLENDER_WORKBENCH'
    scene.display.shading.light = 'FLAT'
    scene.display.shading.color_type = 'OBJECT'
    scene.display.shading.show_specular_highlight = False
    scene.render.film_transparent = True
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGBA'
    scene.render.resolution_x, scene.render.resolution_y = 1200, 510
    scene.render.resolution_percentage = 100
    scene.render.fps = 60
    scene.frame_start, scene.frame_end = 0, 225
    cam = bpy.data.cameras.new("Niebo nad doliną")
    scene.camera = bpy.data.objects.new(cam.name, cam)
    scene.collection.objects.link(scene.camera)
    cam.type, cam.ortho_scale, cam.clip_end = 'ORTHO', 1000, 1200
    scene.camera.location = (890, -262, 500)

    def plate(name, points, color, filled=False):
        c = bpy.data.curves.new(name, "CURVE")
        c.dimensions, c.fill_mode = '2D', 'BOTH' if filled else 'NONE'
        poly = c.splines.new('POLY')
        poly.points.add(len(points)-1)
        for p, (x, y) in zip(poly.points, points):
            p.co = (x, -y, 0, 1)
        poly.use_cyclic_u = filled
        obj = bpy.data.objects.new(c.name, c)
        group.objects.link(obj)
        obj.color = color
        return obj

    nodes, forks, keys, strikes = [], [], [], []
    for name, tree, flight in TAKES:
        group = bpy.data.collections.new(name)
        scene.collection.children.link(group)
        hit, x, y = flight[-1]
        assert tree[0][0] == tree[1][0] == (x,y)
        scene.timeline_markers.new(name, frame=hit)
        strikes.append((len(forks), len(tree), len(keys), hit-flight[0][0]))
        distance = {(x,y): 0.}
        for path in tree:
            for a,b in zip(path, path[1:]):
                assert b not in distance
                distance[b] = distance[a] + math.dist(a,b)
        speed = max(distance.values()) / 55
        for j, path in enumerate(tree):
            first = distance[path[0]]
            radius = (2.65 if tree is CENTER else 2.25) if j < 2 else (1.24 if first < 80 else .85)
            c = plate(name+" · żyła", path, (1,.022,.03,1)).data
            c.bevel_depth, c.bevel_resolution = 1, 0
            c.bevel_factor_mapping_start = 'SPLINE'
            forks.append((len(nodes), len(path)))
            for point, xy in zip(c.splines[0].points, path):
                u = (distance[xy]-first)/(distance[path[-1]]-first)
                point.radius = .12 + radius*(1-u**1.5)
                nodes.append((point.co.x, -point.co.y, point.radius, distance[xy]/speed))
            for pos, k in [(path[0],0.),(path[-1],1.)]:
                c.bevel_factor_start = k
                c.keyframe_insert("bevel_factor_start", frame=hit+3+distance[pos]/speed)
            for f in c.animation_data.action.layers[0].strips[0].channelbags[0].fcurves:
                for p in f.keyframe_points:
                    p.interpolation = 'LINEAR'

        # Osobne uchwyty stycznych zachowują prędkość w zakrętach i przy trafieniu.
        tip = plate(name+" · światło", [(0,0),(-26,-8),(-44,0),(-24,8)], (1,.64,.055,1), True)
        for frame,x,y in flight:
            tip.location = (x,-y,1)
            tip.keyframe_insert("location", frame=frame)
        for f in tip.animation_data.action.layers[0].strips[0].channelbags[0].fcurves:
            points = f.keyframe_points
            for i, p in enumerate(points):
                a, b = points[max(0,i-1)].co, points[min(i+1,len(points)-1)].co
                slope = (b.y-a.y)/(b.x-a.x)
                p.handle_left_type = p.handle_right_type = 'FREE'
                for h, dx in [(p.handle_left,(a.x-p.co.x)/3), (p.handle_right,(b.x-p.co.x)/3)]:
                    h.x, h.y = p.co.x+dx, p.co.y+slope*dx
        for frame in range(flight[0][0],hit+1):
            scene.frame_set(frame)
            v = tip.location.copy()
            keys.append((v.x,-v.y))
            if frame > flight[0][0]:
                tip.rotation_euler.z = math.atan2(v.y+keys[-2][1],v.x-keys[-2][0])
                tip.keyframe_insert("rotation_euler",frame=frame-1)
        for frame,fac in [(19,0),(33,1),(hit,1),(hit+3,0)]:
            tip.scale = (fac,fac,1)
            tip.keyframe_insert("scale",frame=frame)
        assert math.dist(keys[-1],tree[0][0]) < .001

    lines = ["#pragma once", "// Blender 5.3 · tools/media/dawn_lightning.py · 60 Hz",
             "namespace dawn_storm {",
             "struct Node {float x,y,r,arrival;};", "struct Fork {int first,count;};",
             "struct Bolt {int fork,count,flight,frames;};"]
    for kind, name, rows in (("Bolt","Bolts",strikes),("Fork","Forks",forks),
                             ("Node","Nodes",nodes),("Vector2","Flight",keys)):
        lines.append("inline constexpr "+kind+" "+name+"[]={")
        items = ["{"+",".join(str(v) if isinstance(v,int) else f"{v:.3f}f" for v in row)+"}," for row in rows]
        lines.extend(" "+"".join(items[j:j+4]) for j in range(0,len(items),4))
        lines.append("};")
    (out/"dawn_storm.hpp").write_text("\n".join(lines+["}",""]),encoding="utf-8")
    for f in (0, 53, 65, 92, 113, 134, 151, 175, 202):
        scene.frame_set(f)
        scene.render.filepath = str(out/f"niebo-{f:03d}.png")
        bpy.ops.render.render(write_still=True)
    scene.frame_set(53)
    scene.render.filepath = "//klatki/niebo-"
    bpy.ops.wm.save_as_mainfile(filepath=str(dest))


if "OUT" in globals():
    build(Path(OUT))
