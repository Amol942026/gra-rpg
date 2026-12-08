"""Bake five hand-painted 2D views into a running atlas in Blender."""
from math import cos, exp, floor, pi, radians, sin
from pathlib import Path
from time import perf_counter

import bpy


WIDTH, HEIGHT, FRAMES, FRAMES_ACROSS = 112, 96, 24, 2
FEET = (56, 80)
DIVISIONS = 24

# Reference grid measured on the 1536 by 1024 painting. Each paw is weighted
# from its own joint to its contact point on one continuous UV mesh.
VIEWS = (
    ("Przód", (1024, 0), (1284, 451), (1286, 289), (0., 1.), .151,
     ((1277, 235), (1266, 66), 77),
     ((1240, 330, 1231, 438, 1, -1), (1325, 335, 1356, 438, 1, 1),
      (1224, 309, 1196, 369, -1, -1), (1345, 309, 1374, 365, -1, 1))),
    ("Przedni skos", (512, 0), (795, 447), (778, 299), (.85, .45), .166,
     ((721, 249), (683, 102), 101),
     ((792, 326, 808, 442, 1, -1), (869, 338, 921, 410, 1, 1),
      (724, 314, 696, 382, -1, -1))),
    ("Bok", (0, 0), (267, 427), (274, 313), (1., 0.), .178,
     ((177, 283), (145, 137), 99),
     ((317, 324, 336, 425, 1, -1), (365, 331, 389, 395, 1, 1),
      (197, 309, 186, 416, -1, -1), (223, 333, 249, 380, -1, 1))),
    ("Tylny skos", (0, 512), (261, 922), (274, 759), (.80, -.54), .171,
     ((214, 793), (148, 680), 83),
     ((343, 766, 389, 837, 1, 1), (259, 815, 273, 916, -1, -1),
      (189, 797, 171, 878, -1, 1))),
    ("Tył", (512, 512), (756, 921), (759, 737), (0., -1.), .165,
     ((752, 738), (698, 808), 96),
     ((799, 705, 848, 770, 1, 1), (713, 839, 679, 904, -1, -1),
      (792, 834, 834, 890, -1, 1))),
)

# Lift above the roots, rotation of the back, forepaw reach, hindpaw reach.
# Push, suspension, front contact, then gather the hind legs under the torso.
POSES = (
    (0., 0., 0., 0.), (6., -2., 12., -18.), (15., -5., 25., -35.),
    (23., -4., 40., -29.), (27., -1., 48., -13.), (22., 3., 38., 8.),
    (10., 5., 20., 28.), (2., 3., -4., 42.), (0., 0., -18., 34.),
    (0., -2., -24., 20.), (0., -2., -20., 8.), (0., -1., -9., 0.),
)


def ease(lo, hi, value):
    t = min(1., max(0., (value - lo) / (hi - lo)))
    return t*t*(3.-2.*t)


def pose_at(frame):
    """Interpolate the closed stride without overshooting its contact keys."""
    at = frame * len(POSES) / FRAMES
    index = floor(at)
    t = at-index
    four = [POSES[(index+offset) % len(POSES)] for offset in (-1, 0, 1, 2)]

    def tangent(left, right):
        return 2.*left*right/(left+right) if left*right>0. else 0.

    result = []
    for previous, start, end, following in zip(*four):
        span = end-start
        entering = tangent(start-previous, span)
        leaving = tangent(span, following-end)
        weight = t*t*(3.-2.*t)
        result.append(start + span*weight + t*(1.-t)*(entering*(1.-t)-leaving*t))
    return result


STRIDE = tuple(pose_at(frame) for frame in range(FRAMES))
PAWS = tuple(tuple(pose_at(frame+side*.85*sin(pi*frame/FRAMES)**2)[2:] for side in (-1,1))
             for frame in range(FRAMES))


def rotate(x, y, pivot, angle):
    px, py = pivot
    c, s = cos(angle), sin(angle)
    return px + (x-px)*c - (y-py)*s, py + (x-px)*s + (y-py)*c


def pose_point(view, frame, x, y):
    _, _, feet, center, heading, scale, tail, legs = view
    lift, pitch, _, _ = STRIDE[frame]
    px, py = x, y
    if frame:
        # Rigid torso rotation. Each paw is displaced separately with a
        # gradual falloff at its joint, and the tail pivots at the rump.
        dx = dy = weight_sum = 0.
        for root_x, root_y, foot_x, foot_y, group, side in legs:
            progress = ease(root_y-1, foot_y+2, y)
            center_x = root_x + (foot_x-root_x)*progress
            weight = progress*exp(-.5*((x-center_x)/37.)**2)
            fore, hind = PAWS[frame][side>0]
            motion = fore if group>0 else hind
            stride = (motion*motion+4.)**.5-2.
            toe_lift = min(11., stride*.28)
            local = radians(-motion*.10*heading[0]+side*motion*.04)
            rx, ry = rotate(x, y, (root_x, root_y), local)
            dx += weight*(rx-x+heading[0]*motion*.48+side*stride*.048)
            dy += weight*(ry-y+heading[1]*motion*.32-toe_lift)
            weight_sum += weight
        px += dx/max(1., weight_sum)
        py += dy/max(1., weight_sum)
        (ax, ay), (bx, by), width = tail
        ux, uy = bx-ax, by-ay
        along = min(1.13, max(0., ((x-ax)*ux+(y-ay)*uy)/(ux*ux+uy*uy)))
        across = ((x-ax-ux*along)**2+(y-ay-uy*along)**2)**.5
        weight = ease(.12,.90,along)*(1.-ease(width*.42,width*1.14,across))
        angle = radians(6.7*sin(frame*2*pi/FRAMES)*(.35+.65*abs(heading[0])))
        tx, ty = rotate(x, y, (ax, ay), angle)
        px += weight*(tx-x)
        py += weight*(ty-y)
        px, py = rotate(px, py, center, radians(.88*pitch*heading[0]))
    return (FEET[0]+(px-feet[0])*scale, -(FEET[1]+(py-feet[1]-.82*lift)*scale), 0.)


def make_material(image):
    material = bpy.data.materials.new("Futro · malowane widoki")
    material.use_nodes = True
    material.surface_render_method = "BLENDED"
    nodes, links = material.node_tree.nodes, material.node_tree.links
    nodes.clear()
    texture = nodes.new("ShaderNodeTexImage")
    texture.image = image
    texture.extension = "CLIP"
    alpha = nodes.new("ShaderNodeMapRange")
    alpha.interpolation_type = "SMOOTHSTEP"
    alpha.inputs["From Min"].default_value = .24
    alpha.inputs["From Max"].default_value = .85
    paint = nodes.new("ShaderNodeEmission")
    transparent = nodes.new("ShaderNodeBsdfTransparent")
    mask = nodes.new("ShaderNodeMixShader")
    out = nodes.new("ShaderNodeOutputMaterial")
    links.new(texture.outputs["Alpha"], alpha.inputs["Value"])
    links.new(texture.outputs["Color"], paint.inputs["Color"])
    links.new(alpha.outputs["Result"], mask.inputs[0])
    links.new(transparent.outputs[0], mask.inputs[1])
    links.new(paint.outputs[0], mask.inputs[2])
    links.new(mask.outputs[0], out.inputs[0])
    return material


def grid(view):
    x, y = view[1]
    edge = DIVISIONS+1
    points = [(x+512*col/DIVISIONS, y+512*row/DIVISIONS)
              for row in range(edge) for col in range(edge)]
    faces = [(row*edge+col, (row+1)*edge+col, (row+1)*edge+col+1, row*edge+col+1)
             for row in range(DIVISIONS) for col in range(DIVISIONS)]
    return points, faces


def layer(scene, view, material, frame, location):
    points, faces = grid(view)
    positions = [pose_point(view, frame, x, y) for x, y in points]
    for face in faces:
        a, b, c, d = (positions[i] for i in face)
        for start, side, end in ((a, b, c), (a, c, d)):
            cross = (side[0]-start[0])*(end[1]-start[1]) - (side[1]-start[1])*(end[0]-start[0])
            if cross <= 0.:
                raise ValueError(f"Folded painted mesh in {view[0]} at frame {frame}")
    mesh = bpy.data.meshes.new(view[0])
    mesh.from_pydata(positions, [], faces)
    uv = mesh.uv_layers.new(name="Malowane odniesienie")
    for loop in mesh.loops:
        x, y = points[loop.vertex_index]
        uv.data[loop.index].uv = (x/1536., 1.-y/1024.)
    mesh.materials.append(material)
    obj = bpy.data.objects.new(view[0], mesh)
    obj.location = location
    scene.collection.objects.link(obj)
    return obj, points


def camera_for(scene, width, height):
    data = bpy.data.cameras.new("Kamera ortograficzna")
    data.type = "ORTHO"
    data.sensor_fit = "HORIZONTAL"
    data.ortho_scale = width
    camera = bpy.data.objects.new(data.name, data)
    camera.location = (width/2, -height/2, 20)
    scene.collection.objects.link(camera)
    scene.camera = camera
    scene.render.engine = "BLENDER_EEVEE"
    scene.render.resolution_x = width
    scene.render.resolution_y = height
    scene.render.resolution_percentage = 100
    scene.render.film_transparent = True
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"
    scene.render.image_settings.color_depth = "8"
    scene.view_settings.view_transform = "Standard"


def run(paint_path, output):
    output = Path(output)
    image = bpy.data.images.load(str(paint_path), check_existing=False)
    image.pack()
    material = make_material(image)
    atlas = bpy.data.scenes.new("Atlas kierunków 2D")
    camera_for(atlas, WIDTH*len(VIEWS)*FRAMES_ACROSS, HEIGHT*(FRAMES//FRAMES_ACROSS))
    for frame in range(FRAMES):
        row, group = divmod(frame, FRAMES_ACROSS)
        for index, view in enumerate(VIEWS):
            layer(atlas, view, material, frame, (WIDTH*(group*len(VIEWS)+index),-HEIGHT*row,0))
    atlas.render.filepath = str(output/"wiewiorki.png")
    start = perf_counter()
    bpy.ops.render.render(write_still=True, scene=atlas.name)
    render_seconds = perf_counter()-start

    animation = bpy.data.scenes.new("Bieg wiewiórki · pięć kierunków")
    camera_for(animation, WIDTH*len(VIEWS), HEIGHT)
    animation.render.fps = 60
    animation.frame_start, animation.frame_end = 1, FRAMES+1
    for index, view in enumerate(VIEWS):
        obj, points = layer(animation, view, material, 0, (WIDTH*index,0,0))
        obj.shape_key_add(name="Krok neutralny")
        for frame in range(1, FRAMES):
            key = obj.shape_key_add(name=f"Faza {frame:02d}")
            for vertex, (x, y) in zip(key.data, points):
                vertex.co = pose_point(view, frame, x, y)
            for sample, value in ((frame,0.), (frame+1,1.), (frame+2,0.)):
                key.value = value
                key.keyframe_insert(data_path="value", frame=sample)
    animation.frame_set(1)
    bpy.context.window.scene = animation
    bpy.data.libraries.write(str(output/"Wiewiorki-kniei.blend"), {animation, atlas},
                             fake_user=True, compress=True)
    print({"render_seconds": render_seconds, "directions": len(VIEWS), "frames": FRAMES,
           "rgba_atlas": str(output/"wiewiorki.png")})
