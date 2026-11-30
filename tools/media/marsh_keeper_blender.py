"""Key the Bell Keeper's rigid planar sleeve segments."""
import math
from pathlib import Path
import struct

import bpy
from mathutils import Vector
from numpy import array, empty, flatnonzero, frombuffer, rint, uint8


def pulse(t, start, peak, end):
    def smooth(x):
        x = min(1., max(0., x))
        return x*x*(3.-2.*x)
    return smooth((t-start)/(peak-start))*smooth((end-t)/(end-peak))


def angles(clip, t):
    if clip == 0:
        phase = t*math.tau
        counter = -math.cos(phase-.17)
        advance = max(0., -math.cos(phase-.52))
        return .205*counter-.028*math.sin(2*phase), .11*counter+.17*advance*advance
    if clip == 1:
        wind, toll = pulse(t,0,.30,.53), pulse(t,.27,.53,.83)
        return .29*wind+.43*toll, .39*wind-.21*toll
    if clip == 2:
        recoil = pulse(t,0,.21,.84)
        return -.16*recoil, .30*recoil
    drop = min(1., max(0., (t-.18)/.66))
    return .35*drop*drop*(3.-2.*drop), .50*drop*drop*(3.-2.*drop)


def export_keys(output):
    tracks = [(clip, k, angles(clip, k/(16 if clip==0 else 15)))
              for clip in range(4) for k in range(16)]
    sockets = (output/"keeper-sockets.bin").read_bytes()
    if len(sockets) != 512*16:
        raise ValueError("Expected 512 pairs of painted shoulder sockets")
    path = output/"keeper-arms.bin"
    path.write_bytes(b"KAR2"+b"".join(struct.pack("<2f", *value) for _,_,value in tracks)+sockets)
    return tracks, frombuffer(sockets, dtype="<f4").reshape(512,2,2)


def gait_keys(output):
    """Ankle contact, knee bend and the toe roll on a distance-driven cycle."""
    keys = []
    distance = 83.*145/ (175*.92)
    stance = .60
    for i in range(64):
        phase = i/64
        if phase < stance:
            forward, lift = distance*(stance*.5-phase), 0.
        else:
            airtime = (phase-stance)/(1-stance)
            u = airtime*airtime*(3-2*airtime)
            tangent = airtime*(1-airtime)*(1-2*airtime)
            forward = distance*(stance*(u-.5)-(1-stance)*tangent)
            lift = 10.3*math.sin(math.pi*airtime)**2
        heel_phase=phase if phase<.5 else phase-1.
        pitch = .23*pulse(phase,.39,.57,.78)-.18*pulse(heel_phase,-.19,-.04,.12)
        height = 47.-lift
        length = math.hypot(forward,height)
        bend = math.sqrt(max(.2,26.3**2-.25*length**2))
        rest = math.sqrt(26.3**2-.25*47.**2)
        knee = .5*forward + bend*height/length - rest
        knee_lift = .5*lift + bend*forward/length
        keys.append((forward,lift,knee,knee_lift,pitch))
    (output/"keeper-stride.bin").write_bytes(b"KGS1"+b"".join(
        struct.pack("<5f",*key) for key in keys))
    return keys


def direction_uv(mesh,yaw,side,part):
    index=round(yaw*64/math.tau)%64
    col,row=index%8,index//8
    u=(2*col+(side+1)//2)/16
    v=1-(2*row+part+1)/16
    tile=1/16
    uv=mesh.uv_layers.new(name="Widok części")
    for loop,point in zip(uv.data,((u,v+tile),(u,v),(u+tile,v),(u+tile,v+tile))):
        loop.uv=point


def add_legs(scene,actor,poses,paint,keys):
    c,s=math.cos(actor.a),math.sin(actor.a)
    width=.79+.21*s*s
    for side in (-1,1):
        depth=-side*c
        shin=bpy.data.meshes.new(f"Podudzie {side:+d}")
        shin.from_pydata([(-20,40,0),(-20,-16,0),(20,-16,0),(20,40,0)],[],[(0,1,2,3)])
        foot=shin.copy()
        for part,mesh in enumerate((shin,foot)):
            mesh.materials.append(paint)
            direction_uv(mesh,actor.a,side,part)
        panels=[bpy.data.objects.new(f"{part} {side:+d}",mesh)
                for part,mesh in zip(("Podudzie","Stopa"),(shin,foot))]
        for panel in panels:
            scene.collection.objects.link(panel)
        x,y=102.+12.*c+side*21.*s,144.+4.8*depth
        anchors=array([(x,y-26),(x,y)])
        for i,pose in enumerate(poses):
            clip,k=divmod(i,16)
            knee,ankle=anchors+actor.at(pose,anchors)
            if clip==0:
                along,lift,bend,height,pitch=keys[(4*k+(32 if side>0 else 0))%64]
                knee+=array((c*bend,.52*s*bend-height))
                ankle+=array((c*along,.52*s*along-lift))
            else:
                pitch=0.
            dx,dy=ankle-knee
            angle=math.atan2(-dx,dy)
            foot_angle=angle if clip==3 else pitch*c
            frame=1+clip*72+4*k
            for j,panel in enumerate(panels):
                panel.location=(ankle[0]-actor.ax,actor.ay-ankle[1],-.245+.068*depth+.011*j)
                panel.rotation_euler.z=-(foot_angle if j else angle)
                panel.scale=(width,1. if j else math.hypot(dx,dy)/26.,1.)
                for prop in ("location","rotation_euler","scale"):
                    panel.keyframe_insert(data_path=prop,frame=frame)
    scene.frame_set(1)


def arm_plane(scene, paint, name, side, part, width, yaw):
    x, y = (26.+3.*side*part, 16.+36.*part)
    vertices = [(-x*width,y,0),(-x*width,y-104.,0),((52.-x)*width,y-104.,0),((52.-x)*width,y,0)]
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(vertices,[],[(0,1,2,3)])
    mesh.materials.append(paint)
    direction_uv(mesh,yaw,side,part)
    obj = bpy.data.objects.new(name,mesh)
    scene.collection.objects.link(obj)
    return obj


def guide_sleeve(angle, outward, limit, lateral):
    outward_angle = outward * angle
    margin = .14
    if outward_angle >= limit + margin:
        return angle
    # Preserve the slope at the limit so the arm settles into the guide
    # without a kink when the next step swings outward again.
    corrected = limit + margin * math.exp((outward_angle - limit - margin) / margin)
    return angle + lateral * (outward * corrected - angle)


def load_cloak_edges(directory):
    """Read the same registered silhouette rows as the game renderer."""
    directory = Path(directory)
    table = (directory / "views-3.bin").read_bytes()
    tag, species, views, pages, _ = struct.unpack_from("<4s4H", table)
    if tag != b"MVI1" or species != 3 or views != 512 or len(table) != 12 + 14 * views:
        raise ValueError("Nieprawidłowy indeks sylwetek płaszcza Dzwonnika")
    atlas = []
    for page in range(pages):
        image = bpy.data.images.load(str(directory / f"views-3-{page}.png"), check_existing=False)
        width, height = image.size
        pixels = empty(width * height * 4, dtype="f4")
        image.pixels.foreach_get(pixels)
        atlas.append(rint(pixels.reshape(height, width, 4)[::-1, :, 3] * 255).astype(uint8))
        bpy.data.images.remove(image)
    edges = []
    for page, x, y, width, height, left, top in struct.iter_unpack("<7H", table[12:]):
        rows = []
        for row in range(64, 137, 8):
            ends = []
            for source in range(row - 1, row + 2):
                if top <= source < top + height:
                    solid = flatnonzero(atlas[page][y + source - top, x:x + width] >= 156)
                    if len(solid):
                        ends.append((left + solid[0] + .5, left + solid[-1] + .5))
            rows.append(array(ends).mean(axis=0) if ends else (74., 130.))
        edges.append(rows)
    return array(edges)


def posed_cloak_edge(actor, pose, edges, side):
    view = actor.a * len(edges) / math.tau
    first = math.floor(view)
    blend = view - first
    column = 1 if side > 0 else 0
    x = edges[first % len(edges), :, column] * (1 - blend) + edges[(first + 1) % len(edges), :, column] * blend
    points = array(list(zip(x, range(64, 137, 8))))
    return points + actor.at(pose, points)


def clear_sleeve(edge, joint, link, requested, side, weight, forearm):
    outward = -side

    def clears(angle):
        c, s = math.cos(outward * angle), math.sin(outward * angle)
        dx, dy = link[0] * c - link[1] * s, link[0] * s + link[1] * c

        def margin(along):
            x, y = joint[0] + along * dx, joint[1] + along * dy
            contour = edge[-1, 0]
            if y <= edge[0, 1]:
                contour = edge[0, 0]
            else:
                for i in range(1, len(edge)):
                    if y <= edge[i, 1]:
                        a, b = edge[i - 1], edge[i]
                        contour = a[0] + (b[0] - a[0]) * (y - a[1]) / max(.01, b[1] - a[1])
                        break
            return side * (x - contour)

        return margin(1.) > (5. if forearm else 2.5) and (not forearm or margin(.62) > 3.)

    low, high = requested * outward, .82 if forearm else 1.08
    if low >= high or clears(low):
        return requested
    for _ in range(8):
        mid = (low + high) * .5
        if clears(mid):
            high = mid
        else:
            low = mid
    return requested + (outward * high - requested) * weight


def shader_math(tree):
    def scalar(operation, left, right):
        node = tree.nodes.new("ShaderNodeMath")
        node.operation = operation
        for i, value in enumerate((left, right)):
            if isinstance(value, (int, float)):
                node.inputs[i].default_value = value
            else:
                tree.links.new(value, node.inputs[i])
        return node.outputs[0]
    return scalar


def smooth_ramp(tree, value, low, high):
    fade = tree.nodes.new("ShaderNodeMapRange")
    fade.interpolation_type = "SMOOTHSTEP"
    fade.clamp = True
    fade.inputs["From Min"].default_value = low
    fade.inputs["From Max"].default_value = high
    tree.links.new(value, fade.inputs["Value"])
    return fade.outputs[0]


def depth_alpha(tree, weight, front):
    scalar = shader_math(tree)
    texture = next(node for node in tree.nodes if node.type == "TEX_IMAGE")
    surface = next(node for node in tree.nodes if node.type == "MIX_SHADER")
    # The fall keeps its original depth composition.
    living = tree.nodes.new("ShaderNodeValue").outputs[0]
    living.default_value = 1.
    living.keyframe_insert(data_path="default_value", frame=1)
    living.keyframe_insert(data_path="default_value", frame=216)
    living.default_value = 0.
    living.keyframe_insert(data_path="default_value", frame=217)
    weight = scalar("MULTIPLY", weight, living)
    alpha = texture.outputs["Alpha"]
    front_alpha = scalar("MULTIPLY", alpha, weight)
    opacity = front_alpha
    if not front:
        remainder = scalar("MULTIPLY", alpha, scalar("SUBTRACT", 1., weight))
        divisor = scalar("MAXIMUM", .0001, scalar("SUBTRACT", 1., front_alpha))
        opacity = scalar("DIVIDE", remainder, divisor)
    tree.links.new(opacity, surface.inputs[0])


def sleeve_depth_material(paint, upper, edge, front):
    material = paint.copy()
    material.name = "Rękaw | przed płaszczem" if front else "Rękaw | pod płaszczem"
    tree = material.node_tree
    scalar = shader_math(tree)
    uv = tree.nodes.new("ShaderNodeTexCoord")
    uv.object = upper
    split = tree.nodes.new("ShaderNodeSeparateXYZ")
    tree.links.new(uv.outputs["Object"], split.inputs[0])
    # Both planes share the posed upper-arm axis, including across the elbow.
    local_row = scalar("SUBTRACT", 16., split.outputs["Y"])
    depth_alpha(tree, smooth_ramp(tree, local_row, edge, edge+3.), front)
    return material


def split_near_sleeve(scene, upper, lower, paint, depth):
    """Draw complementary regions of one articulated sleeve around the cloak."""
    near = min(1., max(0., (depth - .04) / .72))
    if near == 0.:
        return
    edge = 104. - 79. * near * near * (3. - 2. * near)
    rear = sleeve_depth_material(paint, upper, edge, False)
    front = sleeve_depth_material(paint, upper, edge, True)
    for panel in (upper, lower):
        panel.data.materials[0] = rear
        mesh = panel.data.copy()
        mesh.materials[0] = front
        layer = bpy.data.objects.new(panel.name + " | przed płaszczem", mesh)
        scene.collection.objects.link(layer)
        layer.parent = panel
        layer.location.z = .35


def split_mantle(scene, torso, sockets):
    """Keep the original shoulder paint on a foreground UV layer."""
    paint = torso.material_slots[0].material
    materials = []
    for front in (False, True):
        layer = paint.copy()
        layer.name = "Płaszcz | naramienniki" if front else "Płaszcz | warstwa pod rękawami"
        tree = layer.node_tree
        scalar = shader_math(tree)
        texture = next(node for node in tree.nodes if node.type == "TEX_IMAGE")
        w, h = (float(n) for n in texture.image.size)
        uv = tree.nodes.new("ShaderNodeTexCoord")
        components = tree.nodes.new("ShaderNodeSeparateXYZ")
        tree.links.new(uv.outputs["UV"], components.inputs[0])
        u = scalar("MODULO", scalar("MULTIPLY", components.outputs["X"], w), w/8.)
        v = scalar("MODULO", scalar("MULTIPLY", scalar("SUBTRACT", 1., components.outputs["Y"]), h), h/8.)
        covers = []
        for x, y in sockets:
            offset = scalar("SUBTRACT", u, float(x))
            across = scalar("ABSOLUTE", offset, 0.)
            hem = scalar("SUBTRACT", 22.25, scalar("MULTIPLY", .014, scalar("MULTIPLY", offset, offset)))
            down = scalar("SUBTRACT", scalar("SUBTRACT", v, float(y)), hem)
            side = scalar("SUBTRACT", 1., smooth_ramp(tree, across, 19.5, 24.5))
            edge = scalar("SUBTRACT", 1., smooth_ramp(tree, down, -.6, .7))
            covers.append(scalar("MULTIPLY", side, edge))
        depth_alpha(tree, scalar("MAXIMUM", *covers), front)
        materials.append(layer)
    overlay = torso.copy()
    overlay.name = "Płaszcz | malowane naramienniki"
    overlay.location.z += .32
    scene.collection.objects.link(overlay)
    for obj, layer in zip((torso, overlay), materials):
        obj.material_slots[0].link = "OBJECT"
        obj.material_slots[0].material = layer


def add_arms(scene, actor, poses, material, arm_data, cloak_edges=None, torso=None):
    tracks, sockets = arm_data
    c,s = math.cos(actor.a),math.sin(actor.a)
    profile = c*c
    width = .77+.23*s*s
    turn = min(1., max(0., (abs(s) - .08) / .86))
    side_ready = .82 * turn * turn * (3. - 2. * turn)
    heading = round(actor.a*512/math.tau) % 512
    for index, side in enumerate((-1,1)):
        shoulder = sockets[heading,index]
        upper = arm_plane(scene,material,f"Ramię {side:+.0f}",side,0,width,actor.a)
        lower = arm_plane(scene,material,f"Przedramię {side:+.0f}",side,1,width,actor.a)
        lower.parent=upper
        lower.location=(3.*side*width,-36.,.015)
        for index,(clip,k,(swing,bend)) in enumerate(tracks):
            src=Vector(shoulder)
            if clip != 3:
                src.x -= 9.*c*profile
            axis=Vector((0.,15.))
            # The shoulder follows the exported body. The arm planes inherit
            # its translation and rotation through two fixed-length links.
            delta=actor.at(poses[index],array([tuple(src),tuple(src+axis)]))
            at=src+Vector(delta[0])
            down=axis+Vector(delta[1]-delta[0])
            base=math.atan2(-down.x,down.y) if clip==3 else 0.
            if clip==3:
                a=base+math.copysign(swing,base)
                b=a+math.copysign(bend,base)
            else:
                if clip==0:
                    swing,bend=tracks[(k+(8 if side>0 else 0))%16][2]
                    profile_swing=1.-.58*profile
                    swing,bend=swing*profile_swing,bend*profile_swing
                else:
                    swing,bend=side*swing,side*bend
                spread=.45+.105*max(0.,-s)
                a=-side*s*spread+.14*c*profile+swing*(-c+.20*side*s)
                b=a+.24*side*s+.025*c*profile+bend*(-c+.32*side*s)
                if clip==0:
                    t=min(1.,max(0.,(abs(s)-.24)/(.76-.24)))
                    lateral=t*t*(3.-2.*t)
                    outward=-side*math.copysign(1.,s)
                    a=guide_sleeve(a,outward,.39,lateral)
                    b=guide_sleeve(b,outward,.16,lateral)
                    if cloak_edges is not None:
                        exterior = side * math.copysign(1., s)
                        edge = posed_cloak_edge(actor, poses[index], cloak_edges, exterior)
                        a = clear_sleeve(edge, at, (3. * side * width, 36.), a, exterior, side_ready, False)
                        ca, sa = math.cos(a), math.sin(a)
                        elbow = (at[0] + 3. * side * width * ca - 36. * sa,
                                 at[1] + 3. * side * width * sa + 36. * ca)
                        b = clear_sleeve(edge, elbow, (side * width, 37.), b, exterior, side_ready, True)
            frame=1+clip*72+4*k
            upper.location=(at.x-actor.ax,actor.ay-at.y,-.13-.06*side*c)
            upper.rotation_euler.z=-a
            lower.rotation_euler.z=-(b-a)
            upper.keyframe_insert(data_path="location",frame=frame)
            upper.keyframe_insert(data_path="rotation_euler",frame=frame)
            lower.keyframe_insert(data_path="rotation_euler",frame=frame)
        split_near_sleeve(scene, upper, lower, material, -side*c)
    if torso is not None and abs(c)>.04:
        roots = [(x-9.*c*profile, y) for x, y in sockets[heading]]
        split_mantle(scene, torso, roots)
    scene.frame_set(1)
