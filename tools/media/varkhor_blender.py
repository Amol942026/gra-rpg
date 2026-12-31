"""Krzywe 2D Varkhora i dopchnięcia włóczni. Uruchom przez MCP w pustym Blenderze."""
import bpy
import math
from pathlib import Path

def export(directory, sheet):
    directory = Path(directory)
    directory.mkdir(exist_ok=True, parents=True)
    file = directory / "Varkhor.blend"
    if file.exists() or bpy.data.filepath:
        raise RuntimeError("Użyj pustej sesji i nowego katalogu")
    scene = bpy.data.scenes.new("Kaldera • ruch 2D")
    bpy.context.window.scene = scene
    scene.render.fps = 60
    scene.frame_start, scene.frame_end = 0, 120
    scene.render.resolution_x = scene.render.resolution_y = 768
    scene.render.film_transparent = True
    scene.render.image_settings.color_mode = 'RGBA'
    camera = bpy.data.cameras.new("Widok z gry")
    camera.type, camera.ortho_scale = 'ORTHO', 128
    scene.camera = bpy.data.objects.new(camera.name, camera)
    scene.collection.objects.link(scene.camera)
    scene.camera.location.z = 100
    def control(name, pos=(0, 0), parent=None):
        obj = bpy.data.objects.new(name, None)
        scene.collection.objects.link(obj)
        obj.parent = parent
        obj.location.xy = pos
        obj.empty_display_size = 3
        return obj
    board = control("Zbroja • warstwy z Krity", (154, 0))
    board.empty_display_type = 'IMAGE'
    board.data = bpy.data.images.load(str(sheet))
    board.data.pack()
    board.empty_display_size = 128
    def curves(name, steps, points, keys):
        obj = control(name)
        for f, values in points:
            for channel, value in zip(keys, values, strict=True):
                obj[channel] = float(value)
                obj.keyframe_insert(data_path='["%s"]' % channel, frame=f)
        samples = []
        for f in range(steps + 1):
            scene.frame_set(f)
            samples.append([obj[k] for k in keys])
        return samples
    # Podpora, przeniesienie stopy i przeciwskręt tułowia w cyklu dwóch kroków.
    feet_keys = "travelL travelR liftL liftR".split()
    keys = "load twist sway mantle nod yaw upper lower trail".split()
    # Przez pół cyklu podeszwa zostaje na podłożu. W drugiej połowie
    # stopa wraca łukiem, z tą samą prędkością na obu końcach podpory.
    def foot(t):
        if t <= .5:
            return 1-4*t, 0
        u = 2*t-1
        return (-1 + 2*u*u*(3-2*u) - 2*u*(1-u)*(1-2*u),
                math.sin(math.pi*u)**1.55)
    contacts = []
    for i in range(121):
        left, h_l = foot(((i+60) % 120)/120)
        right, h_r = foot((i % 120)/120)
        contacts.append((i, (left, right, h_l, h_r)))
    steps = curves("Buty • podparcie i wymach", 120, contacts, feet_keys)
    points = []
    for i in range(-2, 19):
        t = i * math.pi / 8
        points.append((i*7.5, (math.cos(t*2-.48),
                    math.cos(t-.22), math.sin(t-.36), math.sin(t-.87), math.cos(2*t-1.19),
                    # Przeciwskręt wyprzedza łokieć, potem dłoń. Dół płaszcza nadąża za plecami.
                    7.6*math.cos(t-.14), 5.3*math.cos(t-.37),
                    5.1*math.cos(t-.73), 2.4*math.cos(2*t-1.25))))
    walk = curves("Chód • przeniesienie ciężaru", 120, points, keys)
    walk = [a+b for a,b in zip(steps,walk,strict=True)]
    keys = feet_keys+keys
    lunge = curves("Włócznia • wyrzut i chwyt", 30,
                   [(i,[v]) for i,v in [(0,0),(8,0),(9,.04),(10,.25),(11,.76),(12,1),
                                         (13,.96),(14,.82),(16,.4),(19,.04),(21,0),(30,0)]], ["push"])
    impact = curves("Uderzenie • wtórny ruch zbroi", 60,
                    [(i,[v]) for i,v in [(0,0),(10,-.18),(20,-1),(24,-.65),(27,.64),
                                          (30,1),(39,.38),(48,-.13),(60,0)]], ["follow"])
    # Uchwyty na płaszczyźnie obrazu, w jednostkach sylwetki z gry.
    chest = control("Mostek")
    crown = control("Korona", parent=chest)
    jewel = control("Amulet • środek napierśnika", parent=chest)
    shoulders = [control("Bark "+s, parent=chest) for s in ("L", "P")]
    elbows = [control("Łokieć "+s, parent=o) for s,o in zip(("L", "P"), shoulders)]
    hands = [control("Pięść "+s, parent=o) for s,o in zip(("L", "P"), elbows)]
    clasps = [control("Zapinka płaszcza "+s, parent=chest) for s in ("L", "P")]
    hems = [control("Skraj płaszcza "+s, parent=o) for s,o in zip(("L", "P"), clasps)]
    feet = [control("Stopa "+s) for s in ("L", "P")]
    def place(o, x, y):
        o.location.xy = x, y
        o.keyframe_insert(data_path="location", frame=i)
    for i,(left,right,l,r,d,t,s,m,n,yaw,upper,lower,trail) in enumerate(walk):
        # Widok z przodu. Te same lokalne odległości odtwarza rzut w grze.
        sn,cs = math.sin(math.radians(yaw)),math.cos(math.radians(yaw))
        def local(a,b,h):
            return cs*a+sn*b,-h-.38*(cs*b-sn*a)
        place(chest, s*1.6, 6-1.55*d)
        chest.rotation_euler.z = math.radians(-t*2.3)
        chest.keyframe_insert(data_path="rotation_euler", frame=i)
        place(crown, 0,28-.75*n)
        place(jewel, *local(0,19,-9.6))
        for j,k in enumerate((-1,1)):
            place(shoulders[j], *local(k*22.5,0,-10))
            a,b = k*4.8, -1.6-k*upper
            place(elbows[j], *local(a,b,math.sqrt(16.2**2-a*a-b*b)))
            a,b = k*1.85, 6.4-k*lower
            place(hands[j], *local(a,b,math.sqrt(21**2-a*a-b*b)))
            place(clasps[j], *local(k*15,-12.1,-15))
            place(hems[j], *local(2.6*m,-12-trail,59))
            place(feet[j], k*12, -48+5.25*(l,r)[j]-5.90*(left,right)[j])
    for o in (*shoulders,*elbows,*hands,*clasps,*hems,jewel):
        o.empty_display_type = 'CIRCLE'
        o.empty_display_size = 1.65
    scene.frame_set(0)
    bpy.ops.wm.save_as_mainfile(filepath=str(file))
    def fmt(row):
        return ",".join("%.6ff" % x for x in row)
    data = ["#pragma once", "// tools/media/varkhor_blender.py", "namespace basalt_motion {",
            "struct Step {float " + ",".join(keys) + ";};",
            "inline constexpr Step walk[]={"]
    data.extend(" {"+fmt(row)+"}," for row in walk)
    data.extend(["};", "inline constexpr float follow[]={"+fmt([v[0] for v in impact])+"};", "}"])
    (directory / "varkhor_rig.hpp").write_text("\n".join(data)+"\n", encoding="utf-8")
    (directory / "spear_push.hpp").write_text("#pragma once\n// tools/media/varkhor_blender.py\n"
        "namespace ember::spear_motion::data {\ninline constexpr float push[]={"+
        fmt([max(0,min(1,v[0])) for v in lunge])+"};\n}\n", encoding="utf-8")
    print("Zapisano", file, len(walk), len(lunge), len(impact))

if "DEST" in globals() and "ART" in globals():
    export(DEST, ART)
