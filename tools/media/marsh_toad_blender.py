"""Key and validate the Ropucha's independently articulated legs."""
import math
import struct

import bpy
import numpy as np


WIDTH, HEIGHT = 40, 48
PIVOT = (20, 14)
THIGH, SHIN = 18., 21.
NAMES = ("Udo", "Podudzie", "Stopa")
UPPER_ARM, FOREARM = 12., 15.
FRONT_NAMES = ("Ramię", "Przedramię", "Przednia łapa")
# Rearward travel, lift off the ground and angle of the foot from vertical.
STEPS = (
    (0, 0, 74), (-2.5, 0, 72), (-6, 0, 61), (-11, 0, 33),
    (-24, 0, -6), (-34, 3, -39), (-31, 11, -67), (-16, 19, -61),
    (2, 22, -44), (7, 20, -33), (8, 15, -15), (7, 9, 2),
    (5, 5, 25), (2, 0, 56), (0, 0, 70), (0, 0, 74),
)
# Wrist reach, outward spacing and drop from the shoulder, then toe reach and drop.
# Gather under the chest, sweep forward before the apex, and brace until contact.
FORE_STEPS = (
    (7, 5, 18, 10, 4), (7, 5, 16.9, 9.8, 5), (5.7, 5.6, 13.9, 8, 6.5),
    (3.6, 6.5, 10.8, 6, 8.6), (1.5, 7, 7.7, 5, 9.8), (2.5, 7.25, 7.1, 6.2, 9.2),
    (6.4, 8, 8.9, 8.5, 8.4), (13.3, 9.1, 11.5, 11.9, 7.85), (19.5, 9.7, 14.1, 14.3, 7.45),
    (23, 8.4, 16, 15.7, 7), (24, 6.65, 18.3, 16, 6.1), (22.4, 5.75, 19.2, 15.5, 5.1),
    (17, 6.7, 17, 14.25, 4.5), (11.3, 7.55, 12.8, 12.3, 4.2), (7.25, 6.6, 13.65, 10.7, 4),
    (6.4, 5.2, 16.5, 9.9, 4),
)


def export_front_keys(output):
    track=np.asarray(FORE_STEPS,dtype="<f4")
    lag=track.copy()
    for k in range(1,15):
        blend=.31*math.sin(math.pi*k/15)**2
        lag[k]=(1-blend)*track[k]+blend*track[k-1]
    keys=np.stack((track,lag),axis=1)
    following=np.roll(keys,-1,axis=0)
    outgoing=following-keys
    incoming=np.roll(outgoing,1,axis=0)
    # A periodic monotone cubic keeps the wrists moving through the keys
    # while preserving the authored extremes and the closing stance.
    product=incoming*outgoing
    tangent=np.divide(2*product,incoming+outgoing,out=np.zeros_like(product),where=product>0)
    next_tangent=np.roll(tangent,-1,axis=0)
    t=np.arange(4,dtype="f4")[None,:,None,None]/4
    a=keys[:,None]
    b=following[:,None]
    curve=a+(b-a)*(t*t*(3-2*t))
    curve+=t*(1-t)*((1-t)*tangent[:,None]-t*next_tangent[:,None])
    samples=np.ascontiguousarray(curve.reshape(64,2,5),dtype="<f4")
    (output/"toad-front.bin").write_bytes(b"TFL2"+samples.tobytes())
    return samples


def export_keys(output):
    # Keep the common crouch at the seam; the right foot trails slightly
    # during the push and toe recovery.
    authored=np.asarray(STEPS,dtype="f4")
    authored[:,2]=np.radians(authored[:,2])
    lead=authored.copy()
    follow=authored.copy()
    for k in range(1,16):
        blend=.43*math.sin(math.pi*k/16)**2
        follow[k]=(1-blend)*authored[k]+blend*authored[k-1]
    keys=np.stack((lead,follow),axis=1)
    with (output/"toad-hind.bin").open("wb") as f:
        f.write(struct.pack("<4s",b"THL1"))
        f.write(keys.astype("<f4").tobytes())
    return keys


def hip_point(actor,delta,cell):
    x,y=np.array(cell)*(12/actor.w,12/actor.h)
    col,row=int(x),int(y)
    u,v=x-col,y-row
    corners=actor.mesh+delta
    a,c=corners[row,col],corners[row+1,col+1]
    b=corners[row+1,col] if v>=u else corners[row,col+1]
    return (1-max(u,v))*a+abs(u-v)*b+min(u,v)*c


def foot_angle(c,s,side,pitch,lift,shin):
    forward=.72*math.sin(pitch)
    outward=side*.16*abs(forward)
    toe=np.array((c*forward+s*outward,.40+.46*math.cos(pitch)+.16*(s*forward-c*outward)))
    toe/=np.linalg.norm(toe)
    # The 2D card shows the top of the paw. Keep its toe below the ankle
    # while borrowing the lateral direction of the folding shin.
    guide=np.array((shin[0],max(.31,shin[1])))
    guide/=np.linalg.norm(guide)
    t=np.clip((lift-1.)/9.,0.,1.)
    follow=t*t*(3-2*t)*.56
    direction=(1-follow)*toe+follow*guide
    return math.atan2(-direction[0],direction[1])


def hind_support(side,phase):
    phase=(phase-(.018 if side>0 else 0.))%1.
    edge=(phase-.18)/.16 if phase<.5 else (phase-.72)/.13
    t=max(0.,min(1.,edge))
    support=t*t*(3-2*t)
    return phase,1-support if phase<.5 else support


def rear_paw_occlusion(s):
    t=max(0.,min(1.,(-s-.90)/.08))
    return t*t*(3.-2.*t)


def hind_paw_basis(actor,side,pitch,support):
    s=math.sin(actor.a)
    rear=max(0.,-s)**2
    splay=side*(.32-.10*rear+(.36-.12*rear)*support)*(1.-.86*rear_paw_occlusion(s))
    return paw_plane(actor,splay,(1-support)*(.11+.13*math.sin(pitch)))


def solve(actor,delta,side,step,phase=0.,dorsal=False):
    c,s=math.cos(actor.a),math.sin(actor.a)
    advance,lift,pitch=step
    hip=hip_point(actor,delta,(70-23*c+side*17*s,64+.22*(-23*s-side*17*c)))
    target=np.array((70+(advance-27)*c+side*18*s,83+.23*(-27*s-side*18*c)+advance*s*.52-lift))
    span=target-hip
    span[1]=max(8.,span[1])
    angle=None
    if dorsal:
        phase,support=hind_support(side,phase)
        toes=hind_paw_basis(actor,side,pitch,support)[:,1]
        angle=math.atan2(-toes[0],toes[1])
        if support>0:
            rear=max(0.,-s)**2
            travel=(phase if phase<.5 else phase-1.)*60/(66*.92/77)
            lateral=side*(22.+11.5*rear)
            ground=np.array((70+(-20-travel)*c+lateral*s,86.5+.23*(-20*s-lateral*c)-travel*s*.52))
            pad=9.5-(2.75*rear+2.*rear_paw_occlusion(s))*support
            span=(1-support)*span+support*(ground-pad*toes-hip)
    reach=np.linalg.norm(span)
    axis=span/reach if reach>.001 else np.array((0.,1.))
    length=np.clip(reach,SHIN-THIGH+.25,THIGH+SHIN-.25)
    along=(THIGH**2-SHIN**2+length**2)/(2*length)
    bend=-side*math.sqrt(THIGH**2-along**2)
    knee=hip+along*axis+bend*np.array((axis[1],-axis[0]))
    ankle=hip+axis*length
    nodes=np.stack((hip,knee,ankle))
    lengths=np.linalg.norm(np.diff(nodes,axis=0),axis=1)
    if not np.allclose(lengths,(THIGH,SHIN),rtol=0,atol=.0001):
        raise ValueError("Ropucha limb no longer follows its fixed lengths")
    angles=(math.atan2(hip[0]-knee[0],knee[1]-hip[1]),
            math.atan2(knee[0]-ankle[0],ankle[1]-knee[1]),
            foot_angle(c,s,side,pitch,lift,(ankle-knee)/SHIN) if angle is None else angle)
    return nodes,angles


def front_support(side,phase,dorsal=False):
    phase=(phase-(.018 if side>0 else 0.))%1.
    land=.59 if dorsal else .62
    release=.197 if dorsal else .181
    edge=(phase-.025)/release if phase<.5 else (phase-land)/(.785-land)
    t=max(0.,min(1.,edge))
    support=t*t*(3-2*t)
    return phase,1-support if phase<.5 else support


def paw_plane(actor,splay,tilt):
    c,s=math.cos(actor.a),math.sin(actor.a)
    magnitude=math.hypot(1.,splay)
    ahead,depth=(c+splay*s)/magnitude,(s-splay*c)/magnitude
    return np.array(((depth,ahead),(-.52*ahead,.52*depth+tilt)))


def front_paw_basis(actor,side,toe_drop,support):
    return paw_plane(actor,side*(.15+.19*support),(1-support)*.019*toe_drop)


def solve_front(actor,delta,side,step,phase,dorsal=False):
    c,s=math.cos(actor.a),math.sin(actor.a)
    reach,spread,drop,lead,toes_down=step
    swing=15+.31*(reach-7)
    shoulder=hip_point(actor,delta,(70+swing*c+side*17*s,63+.23*(swing*s-side*17*c)))
    span=np.array((c*reach+s*side*spread,drop+.12*(s*reach-c*side*spread)))
    phase,support=front_support(side,phase,dorsal)
    air=np.array((c*lead+side*3*s,max(4.,toes_down+.23*(s*lead-c*side*3))))
    planted=np.array((c+side*.34*s,.10+.34*max(0.,s)-.05*side*c))
    direction=(1-support)*air/np.linalg.norm(air)+support*planted/np.linalg.norm(planted)
    angle=math.atan2(-direction[0],direction[1])
    ca,sa=math.cos(angle),math.sin(angle)
    sole=np.array((ca*1.8*sa-sa*8.,sa*1.8*sa+ca*8.))
    if dorsal:
        along=front_paw_basis(actor,side,toes_down,support)[:,1]
        angle=math.atan2(-along[0],along[1])
        sole=12.5*along
    if support>0:
        travel=((phase+1 if phase<.5 else phase)-.78)*60/(66*.92/77)
        lateral=side*22.
        toes_away=3*max(0.,(.34*side*c-s)/math.sqrt(1.1156)) if dorsal else 0.
        ground=np.array((70+(38-travel)*c+lateral*s,
                         88.5-(13.2 if dorsal else 2)*max(0.,-s)-toes_away+.23*(38*s-lateral*c)-travel*s*.52))
        span=(1-support)*span+support*(ground-sole-shoulder)
    distance=np.linalg.norm(span)
    axis=span/distance if distance>.001 else np.array((0.,1.))
    # Approach full extension without hitting a hard reach limit at speed.
    limit=UPPER_ARM+FOREARM-.6
    cushion=3.2*(1-support**4) if dorsal else 3.2
    short=limit-cushion
    t=max(0.,min(1.,(distance-short)/max(.001,2*cushion)))
    airborne=distance if distance<short else short+cushion*t*(2-t)
    length=max(FOREARM-UPPER_ARM+.4,min(limit,airborne if dorsal else (1-support)*airborne+support*distance))
    along=(UPPER_ARM**2-FOREARM**2+length**2)/(2*length)
    bend=side*math.sqrt(UPPER_ARM**2-along**2)
    elbow=shoulder+along*axis+bend*np.array((axis[1],-axis[0]))
    wrist=shoulder+axis*length
    return np.stack((shoulder,elbow,wrist)),(
        math.atan2(shoulder[0]-elbow[0],elbow[1]-shoulder[1]),
        math.atan2(elbow[0]-wrist[0],wrist[1]-elbow[1]),
        angle)


def plane(scene,material,name,part,end=HEIGHT):
    x,y=PIVOT
    points=((-x,y,0),(-x,y-end,0),(WIDTH-x,y-end,0),(WIDTH-x,y,0))
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(points,[],[(0,1,2,3)])
    mesh.materials.append(material)
    uv=mesh.uv_layers.new(name="Wycinek malowanej nogi")
    tip=1.-end/HEIGHT
    for loop,(u,v) in zip(uv.data,((0,1),(0,tip),(1,tip),(1,1))):
        loop.uv=((part+u)/3,v)
    obj=bpy.data.objects.new(name,mesh)
    scene.collection.objects.link(obj)
    return obj


def add_legs(scene,actor,poses,material,keys,dorsal=False):
    if dorsal:
        phase=np.arange(64,dtype="f4")*len(keys)/64
        first=phase.astype(int)
        blend=(phase-first)[:,None,None]
        keys=(1-blend)*keys[first]+blend*keys[(first+1)%len(keys)]
    add_limbs(scene,actor,poses,material,keys,NAMES,(THIGH,SHIN),solve,dorsal)
    scene.frame_end=65
    scene.camera.data.ortho_scale*=1.15
    scene.frame_set(1)


def add_front_legs(scene,actor,poses,material,keys,dorsal=False):
    add_limbs(scene,actor,poses,material,keys,FRONT_NAMES,(UPPER_ARM,FOREARM),solve_front,dorsal)
    scene.frame_set(1)


def reveal_front_leg(scene,layers,material,amount):
    overlay=material.copy()
    overlay.name="Przednia noga na tle tułowia"
    tree=overlay.node_tree
    mix=next(node for node in tree.nodes if node.type=="MIX_SHADER")
    brush=next(node for node in tree.nodes if node.type=="TEX_IMAGE")
    uv=tree.nodes.new("ShaderNodeTexCoord")
    split=tree.nodes.new("ShaderNodeSeparateXYZ")
    tree.links.new(uv.outputs["UV"],split.inputs[0])
    fade=tree.nodes.new("ShaderNodeMapRange")
    fade.interpolation_type="SMOOTHSTEP"
    fade.inputs["From Min"].default_value=1.-43./(2*HEIGHT)
    fade.inputs["From Max"].default_value=1.-27./(2*HEIGHT)
    fade.inputs["To Min"].default_value=amount
    fade.inputs["To Max"].default_value=0.
    tree.links.new(split.outputs["Y"],fade.inputs["Value"])
    opacity=tree.nodes.new("ShaderNodeMath")
    opacity.operation="MULTIPLY"
    tree.links.new(fade.outputs[0],opacity.inputs[0])
    tree.links.new(brush.outputs["Alpha"],opacity.inputs[1])
    tree.links.new(opacity.outputs[0],mix.inputs[0])
    for layer in layers:
        part=layer.copy()
        part.name="Widoczność przed tułowiem"
        part.animation_data_clear()
        part.parent=layer
        part.location=(0.,0.,.28)
        part.rotation_euler=(0.,0.,0.)
        part.material_slots[0].link="OBJECT"
        part.material_slots[0].material=overlay
        scene.collection.objects.link(part)


def add_limbs(scene,actor,poses,material,keys,names,lengths,solver,dorsal=False):
    front=names==FRONT_NAMES
    foot_end=PIVOT[1]+15.-9.6*rear_paw_occlusion(math.sin(actor.a)) if dorsal and not front else HEIGHT
    for i,side in enumerate((-1,1)):
        name="Lewa" if i==0 else "Prawa"
        layers=[plane(scene,material,f"{name} | {part}",k,foot_end if k==2 else HEIGHT)
                for k,part in enumerate(names)]
        if dorsal:
            palm=layers[2]
            if (side<0)==front:
                for loop in palm.data.uv_layers.active.data:
                    loop.uv.x=5./3-loop.uv.x
            palm.shape_key_add(name="Karta grzbietu")
        for child,parent,length in zip(layers[1:],layers,lengths):
            child.parent=parent
            child.location=(0.,-length,.008)
        depth=-side*math.cos(actor.a)
        if front:
            depth=float(np.clip(depth+.50*math.sin(actor.a),-1.,1.))
            t=float(np.clip((depth-.05)/.59,0.,1.))
            if t>0:
                reveal_front_leg(scene,layers,material,t*t*(3-2*t))
        layer_depth=-.19 if front else -.25
        rotations=None
        frame_step=64//len(keys)
        for k in range(len(keys)+1):
            sample=k%len(keys)
            pose,remainder=divmod(sample*frame_step,4)
            blend=remainder/4
            delta=(1-blend)*poses[pose]+blend*poses[(pose+1)%16]
            step=keys[sample,i]
            phase=sample/len(keys)
            nodes,angles=solver(actor,delta,side,step,phase,dorsal)
            if rotations is None:
                rotations=np.asarray(angles)
            else:
                rotations+=np.remainder(np.asarray(angles)-rotations+math.pi,math.tau)-math.pi
            frame=1+frame_step*k
            x,y=nodes[0]
            layers[0].location=(x-actor.ax,actor.ay-y,layer_depth+.05*depth)
            layers[0].keyframe_insert(data_path="location",frame=frame)
            local=np.diff(np.concatenate(([0.],rotations)))
            for layer,angle in zip(layers,local):
                layer.rotation_euler.z=-angle
                layer.keyframe_insert(data_path="rotation_euler",frame=frame)
            if dorsal:
                if front:
                    _,support=front_support(side,phase,True)
                    basis=front_paw_basis(actor,side,step[-1],support)
                else:
                    _,support=hind_support(side,phase)
                    basis=hind_paw_basis(actor,side,step[-1],support)
                edit=palm.shape_key_add(name=f"Rzut podłoża {k:02}")
                c,s=math.cos(angles[2]),math.sin(angles[2])
                to_local=np.array(((c,s),(-s,c)))@basis
                for src,target in zip(palm.data.vertices,edit.data):
                    x,y=to_local@np.array((src.co.x,-src.co.y))
                    target.co=(x,-y,0)
                for at,value in ((frame-1,0),(frame,1),(frame+1,0)):
                    edit.value=value
                    edit.keyframe_insert(data_path="value",frame=at)
        for layer in layers:
            action=layer.animation_data.action
            action.name=f"{layer.name} | wybicie, lot i podparcie"
            for timeline in action.layers:
                for strip in timeline.strips:
                    for bag in strip.channelbags:
                        for curve in bag.fcurves:
                            for point in curve.keyframe_points:
                                point.interpolation="LINEAR"
        if dorsal:
            for timeline in palm.data.shape_keys.animation_data.action.layers:
                for strip in timeline.strips:
                    for bag in strip.channelbags:
                        for curve in bag.fcurves:
                            for point in curve.keyframe_points:
                                point.interpolation="LINEAR"
