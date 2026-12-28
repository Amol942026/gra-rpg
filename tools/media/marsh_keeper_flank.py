"""Dzwonnik. Płaski rig ciosu z boku, do uruchomienia w osobnej scenie Blendera.

Wywołaj bake(katalog) przez lokalny MCP. Pierwsze 90 klatek ruchu do
trafienia trwa w grze 1,1 s, drugie 90 odpowiada krótszemu powrotowi.
Kolejność i tempo próbek są wspólne z KeeperTempo. Dodatnia oś X wskazuje
na zewnątrz barku, dodatnia oś Y w dół ekranu. Punkty to lokalne pozycje
łokcia i pięści względem nieruchomego stawu barkowego w pikselach modelu.
"""
from pathlib import Path
import bpy


# Klatka, łokieć XY, pięść XY, przejęcie ruchu z chodu, wpływ celu.
POSES = (
    (0, 18, 31, 27, 67, 0, 0),
    (9, 20, 30, 30, 65, .28, 0),
    (20, 25, 26, 42, 52, 1, 0),
    (32, 30, 17, 57, 27, 1, 0),
    (43, 33, 6, 60, -6, 1, 0),
    (53, 32, -9, 45, -39, 1, 0),
    (62, 24, -23, 12, -61, 1, 0),
    (69, 12, -35, -14, -71, 1, 0),
    (71, 13, -35, -12, -71, 1, 0),
    (74, 19, -29, 8, -61, 1, 0),
    (77, 25, -16, 37, -37, 1, .02),
    (80, 26, 2, 50, 5, 1, .17),
    (83, 24, 21, 39, 46, 1, .46),
    (86, 17, 34, 8, 70, 1, .79),
    (90, 5, 41, -27, 75, 1, 1),
    (98, 5, 41, -27, 75, 1, 1),
    (108, 16, 35, -3, 69, 1, .55),
    (118, 27, 25, 37, 59, 1, .08),
    (125, 29, 23, 50, 54, 1, 0),
    (143, 26, 26, 45, 59, 1, 0),
    (158, 21, 30, 34, 65, .60, 0),
    (173, 18, 31, 27, 67, 0, 0),
    (180, 18, 31, 27, 67, 0, 0),
)

# Z profilu widać przednią krawędź rękawa. Łokieć omija pierś,
# a nadgarstek mija dzwon. Na szczycie i przy trafieniu wraca tor bazowy.
PROFILE = (
    (0, 0, 0), (12, 9, 15), (22, 16, 24), (37, 13, 23),
    (50, 9, 18), (60, 5, 12), (69, 0, 0), (98, 0, 0),
    (112, 7, 12), (133, 16, 27), (149, 15, 23), (161, 8, 14),
    (176, 0, 0), (180, 0, 0),
)

# Jeden kołnierz w obu pozach. X odsłania drewno, Y chowa końce
# rękawa pod mchem, Z przekazuje ruch z kroku na unoszony brzeg.
COLLAR = (
    (0, 0, 0, 0), (6, 0, .10, .18), (14, .07, .55, .72),
    (23, .37, .96, 1), (31, .88, 1, 1), (39, 1, 1, 1),
    (94, 1, 1, 1), (106, .87, 1, 1), (120, .55, 1, 1),
    (132, .35, .91, 1), (145, .10, .62, .85), (157, 0, .30, .45),
    (172, 0, .02, .04), (180, 0, 0, 0),
)


def bake(directory):
    dest = Path(directory)
    dest.mkdir(parents=True, exist_ok=True)
    scene = bpy.context.scene
    scene.name = "Dzwonnik – cios znad głowy"
    scene.frame_start, scene.frame_end = 0, 180
    scene.render.fps = 82
    scene.render.film_transparent = True
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGBA'
    for marker in list(scene.timeline_markers):
        scene.timeline_markers.remove(marker)
    for obj in list(scene.objects):
        bpy.data.objects.remove(obj, do_unlink=True)
    cam = bpy.data.cameras.new("Kamera 2D")
    cam.type, cam.ortho_scale = 'ORTHO', 200
    scene.camera = bpy.data.objects.new(cam.name, cam)
    scene.collection.objects.link(scene.camera)
    scene.camera.location.z = 150
    scene.render.resolution_x = scene.render.resolution_y = 500
    scene.render.resolution_percentage = 100

    def handle(name, size):
        obj = bpy.data.objects.new(name, None)
        obj.empty_display_type, obj.empty_display_size = 'CIRCLE', size
        scene.collection.objects.link(obj)
        return obj

    shoulder = handle("Bark – stała kotwica", 7)
    collar = handle("Mech – odsłonięcie, podwinięcie, nacisk", 2)
    for f, opening, tuck, engage in COLLAR:
        collar.location = opening, tuck, engage
        collar.keyframe_insert(data_path="location", frame=f)
    profile = handle("Profil – odsunięcie łokcia i pięści", 3)
    for f, arm, fist_shift in PROFILE:
        profile.location = arm, fist_shift, 0
        profile.keyframe_insert(data_path="location", frame=f)
    elbow, fist = handle("Łokieć", 5), handle("Pięść", 8)
    elbow.parent = fist.parent = shoulder
    for f, ex, ey, fx, fy, carry, aim in POSES:
        for obj, x, y in ((elbow, ex, ey), (fist, fx, fy)):
            obj.location = x, -y, 0
            obj.keyframe_insert(data_path="location", frame=f)
        for name, value in (("ruch", carry), ("cel", aim)):
            shoulder[name] = float(value)
            shoulder.keyframe_insert(data_path=f'["{name}"]', frame=f)
    # W skrócie perspektywicznym łokieć podąża po jednej stronie osi
    # bark–pięść. Równomiernie zmieniaj ugięcie, także przy krótkim zasięgu.
    for f, pole in ((68, -.260), (70, -.254), (88, .226), (90, .235)):
        shoulder["zgięcie"] = pole
        shoulder.keyframe_insert(data_path='["zgięcie"]', frame=f)
    action = shoulder.animation_data.action
    curves = action.layers[0].strips[0].channelbag(shoulder.animation_data.action_slot).fcurves
    for key in curves.find('["zgięcie"]').keyframe_points:
        key.interpolation = 'LINEAR'
    for f, name in ((0, "Krok"), (43, "Wznos"), (69, "Nad głową"),
                    (90, "Kontakt"), (125, "Powrót bokiem"), (173, "Spoczynek")):
        scene.timeline_markers.new(name, frame=f)
    for f in range(69, 90):
        scene.frame_set(f)
        x, y = fist.location.x, -fist.location.y
        pole = shoulder["zgięcie"]
        elbow.location = .46*x + pole*y, -(.46*y - pole*x), 0
        elbow.keyframe_insert(data_path="location", frame=f)
    rows = []
    for f in range(181):
        scene.frame_set(f)
        rows.append((elbow.location.x, -elbow.location.y, fist.location.x,
                     -fist.location.y, shoulder["ruch"], shoulder["cel"],
                     profile.location.x, profile.location.y, *collar.location))
    scene.frame_set(69)
    assert rows[90][:8] == rows[98][:8] == (5, 41, -27, 75, 1, 1, 0, 0)
    assert all(0 <= v <= 1 for row in rows for v in row[8:])
    header = ("#pragma once\n\n// Blender 2D – tools/media/marsh_keeper_flank.py\n"
              "namespace marsh_art::keeper {\n"
              "struct FlankKey {float ex,ey,fx,fy,carry,aim,profileElbow,profileFist,openSeam,tuck,engage;};\n"
              "inline constexpr FlankKey Flank[]={\n")
    header += "".join(" {" + ",".join(f"{n:.5f}f" for n in row) + "},\n" for row in rows)
    (dest / "marsh_keeper_flank.hpp").write_text(header + "};\n}\n", encoding="utf-8", newline="\n")
    bpy.ops.wm.save_as_mainfile(filepath=str(dest / "Bark.blend"))
