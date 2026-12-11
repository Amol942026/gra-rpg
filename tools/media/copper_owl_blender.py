"""Editable cutout actions and their sampled controls for the Copper Owl."""
import json
import math
from pathlib import Path

import bpy

from forest_squirrel_blender import camera_for
from forest_squirrel_tree_motion import plate


BODY = ("stroke", "wrist", "sweep", "fold", "pitch", "grip", "height", "bank")
LEGS = ("leftLeg", "rightLeg", "toes")
SPINE = ("surge", "neck", "tail")
SWAY = ("leftSway", "rightSway")
FIELDS = BODY + LEGS + SPINE + SWAY
FLIGHT_SECONDS = {"Beat": .43, "Glide": .37}
# Real-time tangents shared by the powered and gliding clips at their join.
FLIGHT_TANGENT = {"stroke": 76, "wrist": 16, "pitch": 18, "height": -8,
                  "surge": -9, "neck": -12, "tail": -15, "sweep": 8,
                  "leftLeg": -40, "rightLeg": -36, "toes": 16, "leftSway": 25, "rightSway": 19}
BODY_ROWS = (0, 23, 47, 63, 76, 92, 109, 128, 140, 158, 177, 192, 224)
NECK_JOINT, TAIL_JOINT = 76, 158
NECK_BLEND, TAIL_BLEND = (23,128), (140,192)
WING_ROOT_TWIST, WING_TIP_TWIST, WING_WRIST_TWIST = 13.6, -17.85, .2635
# Leg angles are measured from gravity, positive towards the beak. The toes flex
# independently below the scaled tarsus. Height is measured in game pixels.
NEUTRAL = (7,-6,19,.045,52,.18,44,0)
CREST = (24,8,30,.19,27,.10,151,-3)
DROP = (22,-5,50,.44,41,.16,158,-3)
STRIKE = (39,12,15,.035,8,1,80,0)
PERCH = (2,1,18,.99,4,.27,0,0)
REST = (-17,-16,28,.76,9,.12,0,53)
CLIPS = {
    "Beat": ("Lot patrolowy", [(0,NEUTRAL),(.15,(35,-12,32,.17,56,.14,42,0)),
        (.29,(51,10,37,.21,61,.12,39,0)),(.40,(37,26,21,.075,62,.13,38.5,0)),
        (.54,(-9,27,9,.018,50,.19,43,0)),(.65,(-31,5,7,0,43,.26,48.5,0)),
        (.79,(-21,-20,14,.05,45,.29,50.5,0)),(.91,(-3,-17,18,.065,49,.22,46.6,0)),(1,NEUTRAL)]),
    "Glide": ("Szybowanie", [(0,NEUTRAL),(.26,(12,-2,13,.018,56,.17,43,0)),
        (.52,(8,3,9,.008,59,.18,42.5,0)),(.79,(3,-8,14,.027,50,.19,45.5,0)),(1,NEUTRAL)]),
    "Rise": ("Wybicie", [(0,NEUTRAL),(.13,(47,-12,28,.15,29,.28,35,3)),
        (.23,(53,18,18,.045,20,.36,40,6)),(.38,(-25,20,9,.01,24,.29,66,11)),
        (.54,(13,-19,26,.17,34,.16,82,15)),(.65,(49,5,30,.19,32,.14,94,17)),
        (.80,(-21,22,10,.015,25,.12,124,13)),(1,CREST)]),
    "High": ("Krążenie nad celem", [(0,CREST),(.12,(42,2,31,.14,28,.10,151,-4)),
        (.28,(-20,17,12,.02,30,.08,157,-9)),(.46,(26,-12,26,.13,32,.08,159,-12)),
        (.55,(44,9,29,.13,33,.08,157,-11)),(.70,(-16,18,14,.035,34,.09,163,-8)),
        (.83,(2,-11,32,.19,37,.11,162,-5)),(1,DROP)]),
    "Dive": ("Pikowanie i cios szponami", [(0,DROP),(.28,(24,-13,70,.60,53,.13,153,-4)),
        (.52,(16,-16,58,.38,45,.54,140,-2)),(.70,(13,-12,32,.13,29,.90,122,1)),
        (.83,(26,-1,18,.05,13,1.04,103,1)),(1,STRIKE)]),
    "Recover": ("Wyhamowanie", [(0,STRIKE),(.18,(49,22,10,.015,-3,1.07,77,-1)),
        (.46,(-10,19,11,.03,12,.65,91,-2)),(.72,(-17,-9,21,.11,28,.30,65,0)),(1,NEUTRAL)]),
    "Exposed": ("Oszołomienie na śniegu", [(0,(-19,-24,42,.49,-11,.68,0,9)),
        (.38,(-10,-19,29,.66,-8,.45,0,4)),(.72,(0,-9,21,.78,-3,.32,0,-1)),
        (1,(9,-5,18,.69,4,.29,0,0))]),
    # Additive values. The last sample is exactly zero in all channels.
    "Hurt": ("Trafienie", [(0,(0,)*8),(.23,(22,-25,-7,-.12,-17,.30,6,19)),
        (.49,(7,14,9,.09,-11,.15,4,12)),(.75,(-9,9,3,.05,4,-.08,-1,-5)),(1,(0,)*8)]),
    "Release": ("Utrata sił i lądowanie strażniczki", [(0,NEUTRAL),
        (.17,(-15,-28,36,.22,16,.33,34,13)),(.35,(22,-8,35,.20,22,.19,30,30)),
        (.52,(18,25,21,.06,28,.26,35,23)),(.68,(42,16,15,.04,12,.84,20,13)),
        (.803,(31,8,17,.24,1,.76,0,8)),(.91,(7,-6,22,.69,3,.39,0,3)),(1,PERCH)]),
    "Fall": ("Śmierć przywołanej sowy", [(0,NEUTRAL),(.16,(-10,-24,36,.21,22,.38,38,8)),
        (.32,(12,-12,36,.24,17,.29,33,18)),(.50,(4,9,30,.21,15,.17,24,31)),
        (.68,(-15,-8,24,.31,12,.13,12,44)),(.803,(-25,-22,22,.50,10,.12,0,56)),
        (.92,(-19,-18,27,.69,9,.12,0,54)),(1,REST)]),
}

# The sockets travel with the hips. These independent pendulums lag behind the
# lifting stroke. On a dive both legs come underneath the breast before the hit.
LOOSE = (-14,-9,14)
UP = (-30,-24,23)
READY = (-27,-23,14)
CONTACT = (9,12,-16)
FEET = {
    "Beat": [(0,LOOSE),(.18,(-24,-19,20)),(.38,(-31,-25,25)),(.57,(-18,-21,17)),
             (.73,(0,-5,6)),(.84,(-3,0,9)),(1,LOOSE)],
    "Glide": [(0,LOOSE),(.39,(-22,-17,21)),(.71,(-17,-14,18)),(1,LOOSE)],
    "Rise": [(0,LOOSE),(.23,(-6,-1,7)),(.47,(-17,-11,13)),(.77,(-38,-31,27)),(1,UP)],
    "High": [(0,UP),(.49,(-36,-30,29)),(1,READY)],
    "Dive": [(0,READY),(.28,(-21,-16,10)),(.53,(-2,3,-4)),(.74,(16,19,-9)),(1,CONTACT)],
    "Recover": [(0,CONTACT),(.18,(14,17,4)),(.46,(-4,1,12)),(.75,(-25,-18,24)),(1,LOOSE)],
    "Exposed": [(0,(11,16,-7)),(.41,(18,13,-8)),(.76,(6,4,8)),(1,LOOSE)],
    "Hurt": [(0,(0,0,0)),(.27,(-12,10,9)),(.60,(7,-3,-5)),(1,(0,0,0))],
    "Release": [(0,LOOSE),(.34,(-27,4,22)),(.62,(12,2,-4)),(.80,(18,14,-11)),(1,(4,4,-7))],
    "Fall": [(0,LOOSE),(.35,(-24,3,23)),(.62,(-30,-10,39)),(.80,(-43,-30,47)),(1,(-40,-31,44))],
}

# Travel along the flight heading (pixels), neck counter-pitch and tail trim
# (degrees). The chest leads, the tail follows and the face keeps its sightline.
CRUISE = (0,-29,3)
STILL = (0,0,0)
TRIM = {
    "Beat": [(0,CRUISE),(.19,(-2.6,-32,-3)),(.37,(-3.8,-38,-8)),
             (.48,(-1.6,-33,1)),(.61,(3.5,-23,10)),(.70,(4.4,-20,11)),
             (.82,(2.7,-23,2)),(.91,(1.2,-26,1)),(1,CRUISE)],
    "Glide": [(0,CRUISE),(.29,(-.8,-33,-2)),(.54,(.3,-35,-1)),
              (.81,(1,-28,6)),(1,CRUISE)],
    "Rise": [(0,CRUISE),(.28,(-2,-8,11)),(.67,(3,-15,-9)),(1,(0,-11,5))],
    "High": [(0,(0,-11,5)),(.53,(.8,-17,-3)),(1,(0,-16,2))],
    "Dive": [(0,(0,-16,2)),(.32,(1.5,-11,-7)),(.67,(1,-6,6)),(.89,STILL),(1,STILL)],
    "Recover": [(0,STILL),(.28,(-2,3,8)),(.68,(2,-13,-5)),(1,CRUISE)],
    "Exposed": [(0,STILL),(1,STILL)],
    "Hurt": [(0,STILL),(.24,(-1.4,7,3)),(.54,(.4,-4,-6)),(1,STILL)],
    "Release": [(0,CRUISE),(.26,(0,-6,5)),(.40,STILL),(1,STILL)],
    "Fall": [(0,CRUISE),(.20,(-1,-9,4)),(.37,STILL),(1,STILL)],
}


# Lateral angles in the bird's own frame. The claws trail the stroke with a
# small delay between hips, settle in the glide, and align before impact.
PENDULUM = {
    "Beat": [(0,(0,0)),(.24,(6,4)),(.40,(7,7)),(.68,(-7,-3)),(.80,(-5,-6)),(1,(0,0))],
    "Glide": [(0,(0,0)),(.27,(3,2)),(.50,(2,3)),(.76,(-2,-1)),(1,(0,0))],
    "Rise": [(0,(0,0)),(.32,(5,3)),(.68,(-5,-3)),(1,(0,0))],
    "High": [(0,(0,0)),(.36,(4,2)),(.72,(-2,-3)),(1,(0,0))],
    "Recover": [(0,(0,0)),(.29,(3,1)),(.58,(-4,-2)),(1,(0,0))],
}


def ease_between(value, start, end):
    t = min(1., max(0., (value - start) / (end - start)))
    return t*t*(3-2*t)


def body_plate(scene, image):
    body = plate(scene, image, "Mostek, kark i sterówki", (-36.5,40,73,110), (0,56,.04))
    mesh = body.data
    mesh.clear_geometry()
    vertices = [(73*(u-.5), 40-row*110/224, 0) for row in BODY_ROWS for u in (0,.5,1)]
    faces = [(3*r+c, 3*r+c+3, 3*r+c+4, 3*r+c+1)
             for r in range(len(BODY_ROWS)-1) for c in (0,1)]
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    uv = mesh.uv_layers.active or mesh.uv_layers.new()
    for loop in mesh.loops:
        row, col = divmod(loop.vertex_index, 3)
        uv.data[loop.index].uv = (col*.5, 1-BODY_ROWS[row]/224)
    body.shape_key_add(name="Nieugięty pancerz")
    hinges = []
    for name, joint, weight in (
        ("Kark", NECK_JOINT, lambda r: 1-ease_between(r,*NECK_BLEND)),
        ("Sterówki", TAIL_JOINT, lambda r: ease_between(r,*TAIL_BLEND)),
    ):
        # A sine and a cosine displacement implement a rigid planar rotation.
        # Only the collar and tail coverts blend it into the fixed breast.
        sine = body.shape_key_add(name=name+" • sinus")
        cosine = body.shape_key_add(name=name+" • kosinus")
        sine.slider_min = cosine.slider_min = -1
        pivot_y = 40-joint*110/224
        for i,(x,y,z) in enumerate(vertices):
            w = weight(BODY_ROWS[i//3])
            sine.data[i].co = (x-w*(y-pivot_y), y+w*x, z)
            cosine.data[i].co = (x+w*x, y+w*(y-pivot_y), z)
        hinges.append((sine,cosine))
    return body, hinges


def wing_plate(scene, image, side):
    wing=plate(scene,image,"Lotki "+str(side),(-100,25,107,55),(0,0,0))
    mesh=wing.data
    mesh.clear_geometry()
    vertices=[]
    for i in range(9):
        x=107*(i/8-.936)
        vertices.extend([(x,25,0),(x,-30,0)])
    faces=[(2*i,2*i+1,2*i+3,2*i+2) for i in range(8)]
    mesh.from_pydata(vertices,[],faces)
    mesh.update()
    uv=mesh.uv_layers.active or mesh.uv_layers.new()
    for loop in mesh.loops:
        ix=loop.vertex_index
        uv.data[loop.index].uv=((ix//2)/8,1-ix%2)
    wing.shape_key_add(name="Spoczynek")
    wrist=wing.shape_key_add(name="Ugięcie nadgarstka")
    wrist.slider_min=-1
    for i,vertex in enumerate(vertices):
        reach=max(0,(.936-(i//2)/8)-.40)
        wrist.data[i].co.y=vertex[1]+reach*60
    twist=wing.shape_key_add(name="Skręt pokryw i lotek")
    response=wing.shape_key_add(name="Opóźnienie skrętu przy nadgarstku")
    response.slider_min=-1
    for i,(x,y,z) in enumerate(vertices):
        u,v=(i//2)/8,i%2
        reach=(.936-u)/.92
        outer=ease_between(reach,.08,.88)
        chord=v-.5+.32*reach
        def rolled(wrist_angle):
            angle=math.radians(WING_ROOT_TWIST+(WING_TIP_TWIST-WING_ROOT_TWIST)*outer
                               -WING_WRIST_TWIST*wrist_angle*outer)
            fore=-chord*(44*math.cos(angle)-52*math.sin(angle)-44)
            up=-chord*(52*math.cos(angle)+44*math.sin(angle)-52)
            return -side*.68*fore,up-.73*.52*fore
        dx,dy=rolled(0);sx,sy=rolled(30)
        twist.data[i].co=(x+dx,y+dy,z)
        response.data[i].co=(x+sx-dx,y+sy-dy,z)
    return wing,wrist,twist,response


def leg_plates(scene, image, side):
    # One continuous painting split at the toe knuckles. Both parts share the
    # exact UV row, so flexion does not open a crack or duplicate the tines.
    parts=[]
    for name,y0,y1,top in (("Skok",0,38,7),("Palce",38,64,0)):
        obj=plate(scene,image,f"{name} {side}",(-13,top,26,(y1-y0)*.87),(0,0,0))
        for corner in obj.data.uv_layers.active.data:
            corner.uv.y=1-(y0+(1-corner.uv.y)*(y1-y0))/64
        parts.append(obj)
    shin,toes=parts
    toes.parent=shin
    toes.location=(0,7-38*.87,.001)
    return shin,toes


def build(sprites, output, render_stills=True):
    sprites,output=Path(sprites),Path(output)
    photos=[bpy.data.images.load(str(sprites/n)) for n in ("tulow-1.png","skrzydlo-0.png","szpony-1.png")]
    for image in photos: image.pack()
    scenes={}; samples={}
    previous=bpy.context.window.scene
    try:
        for key,(title,marks) in CLIPS.items():
            scene=bpy.data.scenes.new("Sowa • "+title); scenes[key]=scene
            camera_for(scene,320,350);scene.camera.data.ortho_scale=356
            scene.camera.location.x=0;scene.camera.location.y=94
            scene.render.resolution_x=320;scene.render.resolution_y=350
            scene.render.resolution_percentage=100;scene.render.film_transparent=True
            scene.render.fps=60;scene.frame_start=1;scene.frame_end=61
            scene.render.fps_base=FLIGHT_SECONDS.get(key,1.)
            ctrl=bpy.data.objects.new("Stawy • "+title,None);scene.collection.objects.link(ctrl)
            body,hinges=body_plate(scene,photos[0])
            wings=[];feet=[]
            for side in (-1,1):
                wing,wrist,twist,response=wing_plate(scene,photos[1],side)
                wing.parent=body;wing.location=(side*13,1,side*.02)
                shin,toes=leg_plates(scene,photos[2],side)
                shin.parent=body;shin.location=(side*9+5,-39,-.012)
                wings.append((wing,wrist,twist,response));feet.append((shin,toes))
            for fields,keys in ((BODY,marks),(LEGS,FEET[key]),(SPINE,TRIM[key]),
                                (SWAY,PENDULUM.get(key,[(0,(0,0)),(1,(0,0))]))):
                for u,values in keys:
                    frame=1+round(u*60)
                    for field,value in zip(fields,values):
                        ctrl[field]=float(value);ctrl.keyframe_insert(data_path=f'["{field}"]',frame=frame,group=title)
                if key in FLIGHT_SECONDS:
                    # Preserve the physical tangent in the sampled game clips
                    # as well as in the Blender curves at all three loop joins.
                    for frame,sign in ((2,1),(60,-1)):
                        for field,value in zip(fields,keys[0][1]):
                            ctrl[field]=value+sign*FLIGHT_TANGENT.get(field,0)*FLIGHT_SECONDS[key]/60
                            ctrl.keyframe_insert(data_path=f'["{field}"]',frame=frame,group=title)
            action=ctrl.animation_data.action
            channels=action.layers[0].strips[0].channelbag(ctrl.animation_data.action_slot).fcurves
            for channel in channels:
                for point in channel.keyframe_points:
                    point.interpolation="BEZIER"
                    point.handle_left_type=point.handle_right_type="AUTO_CLAMPED"
                if key in FLIGHT_SECONDS:
                    field=channel.data_path.split('"')[1]
                    slope=FLIGHT_TANGENT.get(field,0)*FLIGHT_SECONDS[key]/60
                    for point in (channel.keyframe_points[0],channel.keyframe_points[-1]):
                        x,y=point.co
                        point.handle_left_type=point.handle_right_type="FREE"
                        point.handle_left=(x-.3,y-.3*slope);point.handle_right=(x+.3,y+.3*slope)
            for u,_ in marks: scene.timeline_markers.new(title,frame=1+round(u*60))
            bpy.context.window.scene=scene
            rows=[]
            for frame in range(1,62):
                scene.frame_set(frame);row=[float(ctrl[f]) for f in FIELDS];rows.append(row)
                picture=[a+b for a,b in zip(NEUTRAL+LOOSE+CRUISE+(0,0),row)] if key=="Hurt" else row
                st,wr,sw,fold,pitch,grip,height,roll,left,right,curl,surge,neck,tail,lateral_l,lateral_r=picture
                fallen=max(0,min(1,((frame-1)/60-.38)/(.803-.38))) if key=="Fall" else 0
                fallen=fallen*fallen*(3-2*fallen)
                body.location=(surge*.68,56+height-surge*.73*.52,.04)
                body.rotation_euler.z=-math.radians(pitch*.68*(1-fallen)+roll+23*fallen)
                body.keyframe_insert("location",frame=frame);body.keyframe_insert("rotation_euler",frame=frame)
                for (sine,cosine),angle in zip(hinges,(neck,tail)):
                    angle=-math.radians(.68*angle)
                    sine.value=math.sin(angle);cosine.value=math.cos(angle)-1
                    sine.keyframe_insert("value",frame=frame);cosine.keyframe_insert("value",frame=frame)
                for i,side in enumerate((-1,1)):
                    wing,wrist,twist,response=wings[i];shin,toes=feet[i]
                    wing.scale=(-side*(1-fold*.72),1-fold*.26,1)
                    wing.rotation_euler.z=side*math.radians(st-fold*68)
                    wrist.value=max(-1,min(1,wr/34))
                    twist.value=max(0,min(1,-neck/27))*(1-fold)
                    response.value=max(-1,min(1,twist.value*wr/30))
                    leg_bank=roll*.34*(1-fallen)-(70 if i==0 else 54)*fallen
                    shin.rotation_euler.z=math.radians((left,right)[i]*.80+(lateral_l,lateral_r)[i]*.68-leg_bank)-body.rotation_euler.z
                    toes.rotation_euler.z=math.radians(curl*.82)
                    toes.scale.x=.94+.15*grip
                    for part in (wing,shin,toes):part.keyframe_insert("rotation_euler",frame=frame)
                    wing.keyframe_insert("scale",frame=frame);toes.keyframe_insert("scale",frame=frame)
                    wrist.keyframe_insert("value",frame=frame)
                    twist.keyframe_insert("value",frame=frame);response.keyframe_insert("value",frame=frame)
            samples[key]=rows;scene.frame_set(30)
        bpy.data.libraries.write(str(output/"Miedziana-Sowa-walka.blend"),set(scenes.values()),fake_user=True,compress=True)
    finally:
        bpy.context.window.scene=previous
    (output/"poses.json").write_text(json.dumps(samples),encoding="utf-8")
    header=["#pragma once","#include <array>","// Flat articulation curves sampled from the Blender actions.",
            "namespace copper_owl_motion {","struct Pose { float "+",".join(FIELDS)+"; };",
            "using Clip=std::array<Pose,61>;",
            "inline constexpr std::array<int,"+str(len(BODY_ROWS))+"> BodyRows={"+",".join(map(str,BODY_ROWS))+"};",
            f"inline constexpr int NeckRow={NECK_JOINT}, TailRow={TAIL_JOINT};",
            f"inline constexpr int NeckStart={NECK_BLEND[0]}, NeckEnd={NECK_BLEND[1]}, TailStart={TAIL_BLEND[0]}, TailEnd={TAIL_BLEND[1]};",
            f"inline constexpr float WingRootTwist={WING_ROOT_TWIST}f, WingTipTwist={WING_TIP_TWIST}f, WingWristTwist={WING_WRIST_TWIST}f;",
            f"inline constexpr float BeatSeconds={FLIGHT_SECONDS['Beat']}f, GlideSeconds={FLIGHT_SECONDS['Glide']}f;"]
    for key,rows in samples.items():
        header.append("inline constexpr Clip "+key+"={{")
        header.extend(" {"+",".join(f"{n:.5f}f" for n in row)+"}," for row in rows)
        header.append("}};")
    header.append("}")
    (output/"copper_owl_flight.hpp").write_text("\n".join(header)+"\n",encoding="utf-8")
    if not render_stills:
        return
    try:
        for key,frame in (("Beat",40),("Glide",33),("Dive",60),("Release",23),("Fall",61)):
            scene=scenes[key]
            bpy.context.window.scene=scene
            scene.frame_set(frame)
            scene.render.threads_mode="FIXED";scene.render.threads=2
            scene.render.resolution_percentage=60
            if hasattr(scene,"eevee"): scene.eevee.taa_render_samples=4
            scene.render.filepath=str(output/(key+".png"))
            bpy.ops.render.render(write_still=True)
    finally:
        bpy.context.window.scene=previous
