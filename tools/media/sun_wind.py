"""Prolog, ataki, topnienie lodu i wskaźniki postaci. Płaskie krzywe w Blenderze 5.3."""
from pathlib import Path
import bpy

def bake(folder):
    folder=Path(folder)
    project=folder/'wiatr.blend'
    header=folder/'sun_wind.hpp'
    if project.exists() or header.exists():
        raise FileExistsError(folder)
    scene=bpy.data.scenes.new("Grań, pustynia i Obserwatorium | ruch 2D")
    bpy.context.window.scene=scene
    cam=bpy.data.cameras.new("Widok płaski")
    cam.type,cam.ortho_scale='ORTHO',12
    scene.camera=bpy.data.objects.new(cam.name,cam)
    scene.collection.objects.link(scene.camera)
    scene.camera.location=(0,0,10)
    scene.render.fps=60
    scene.frame_start,scene.frame_end=1,301
    lines=['#pragma once','// Blender 5.3 · tools/media/sun_wind.py','namespace sun_wind {',
           'template<unsigned N> inline float at(const float (&a)[N],float t){',
           ' const float x=std::clamp(t,0.f,1.f)*(N-1);const int i=std::min(int(x),int(N)-2);',
           ' return a[i]+(a[i+1]-a[i])*(x-i);','}']
    # Klatki opisują położenie skrzydeł, pracę tułowia, osiadanie i ruch szczęki.
    for name,length,keys in [
        # Obrót ramienia i nieco opóźniona praca łokcia podczas swobodnego biegu.
        ('armSwing',60,[(0,-49),(7,-42),(16,-10),(24,17),(30,22),(37,14),(46,-19),(54,-44),(60,-49)]),
        ('armBend',60,[(0,64),(6,60),(16,69),(24,84),(32,91),(40,82),(51,72),(60,64)]),
        # Wyrzut ognia, drugi jęzor i oddzielające się od niego rozżarzone iskry.
        ('emberJet',39,[(0,0),(3,.44),(8,.98),(12,.83),(16,1),(24,.71),(31,.26),(39,0)]),
        # Wskaźniki. Początek i koniec każdej pulsacji mają tę samą fazę.
        ('pulse',105,[(0,0),(12,.07),(18,1),(29,.12),(38,.54),(52,.06),(86,0),(105,0)]),
        ('current',174,[(0,0),(41,.46),(97,1),(143,.24),(174,0)]),
        ('sprout',220,[(0,0),(63,.17),(98,.85),(128,1),(196,.03),(220,0)]),
        # Wybuch w miejscu trafienia i nagrzewanie pęknięć w Kalderze.
        ('burst',24,[(0,.13),(2,.47),(5,.76),(12,.91),(24,1)]),
        ('ash',24,[(0,.67),(2,1),(6,.8),(15,.31),(24,0)]),
        ('fracture',72,[(0,.03),(18,.19),(45,.48),(62,.84),(72,1)]),
        ('wash',35,[(0,.01),(3,.52),(9,.89),(23,1),(30,.61),(35,0)]),
        ('stroke',20,[(0,-33),(3,-20),(6,23),(8,46),(11,34),(15,-3),(18,-29),(20,-33)]),
        ('press',20,[(0,.16),(4,0),(7,.48),(10,1),(14,.62),(20,.16)]),
        ('sit',300,[(0,0),(7,.77),(14,1),(283,1),(293,.64),(300,0)]),
        ('thaw',105,[(0,0),(10,.021),(24,.135),(54,.52),(86,.921),(105,1)]),
        # Osobne krzywe profilu ust i jęzorów lodu na zboczu.
        ('lipDrop',12,[(0,0),(2,.35),(4,.84),(6,1),(9,.55),(12,0)]),
        # Wydma. Dłoń nad piaskiem, cofnięcie łokcia, zgarnięcie piasku
        # przed siebie i ciężkie uderzenie dokładnie w chwili kontaktu (42/64).
        ('duneLift',64,[(0,0),(7,.055),(22,.81),(28,1),(33,.88),(39,.21),(42,0),(50,.17),(64,0)]),
        ('duneReach',64,[(0,0),(18,-.07),(26,.04),(34,.48),(42,1),(45,.96),(54,.38),(64,0)]),
        ('duneClasp',64,[(0,0),(14,.35),(27,.85),(37,.19),(42,0),(51,.40),(64,0)]),
        # Skarabeusz. Tylne odnóża utrzymują ciężar, przednie unoszą się
        # i uderzają w chwili emisji fali (85/125), potem pancerz osiada.
        ('shellRise',125,[(0,0),(23,.17),(58,.85),(72,1),(77,.90),(85,0),(99,.09),(125,0)]),
        ('shellSlam',125,[(0,0),(79,0),(85,1),(90,.77),(101,.08),(108,.21),(125,0)]),
        ('clawLift',125,[(0,0),(22,.045),(54,.63),(74,1),(79,.72),(85,0),(125,0)]),
        ('lipReach',12,[(0,0),(2,.52),(4,.87),(6,1),(10,.43),(12,0)]),
        ('iceTail',105,[(0,0),(12,.048),(32,.267),(59,.584),(82,.827),(98,.974),(105,1)]),
        ('jaw',12,[(0,0),(2,.43),(5,1),(7,.84),(10,.24),(12,0)])]:
        ctrl=bpy.data.objects.new(name,None)
        scene.collection.objects.link(ctrl)
        for t,k in keys:
            ctrl.location.y=k
            ctrl.keyframe_insert('location',index=1,frame=t+1)
        for layer in ctrl.animation_data.action.layers:
            for strip in layer.strips:
                for bag in strip.channelbags:
                    for curve in bag.fcurves:
                        for p in curve.keyframe_points:
                            p.handle_left_type=p.handle_right_type='AUTO_CLAMPED'
                        curve.update()
        values=[]
        for i in range(length+1):
            scene.frame_set(i+1)
            values.append(round(ctrl.location.y,5))
        assert values[0]==keys[0][1] and values[-1]==keys[-1][1]
        lines.append('inline constexpr float '+name+'[]={')
        for i in range(0,len(values),12):
            lines.append(' '+','.join(str(v)+'f' for v in values[i:i+12])+',')
        lines.append('};')
    scene.frame_set(1)
    bpy.data.libraries.write(str(project),{scene},fake_user=True,compress=True)
    header.write_text(chr(10).join(lines+['}','']), encoding='utf8')
