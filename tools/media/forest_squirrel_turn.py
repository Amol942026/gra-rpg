"""Bake registered intermediate headings from the squirrel's flat Blender poses."""
from math import ceil
from pathlib import Path
from time import perf_counter

import bpy
import numpy as np

from forest_squirrel_blender import FEET, FRAMES, FRAMES_ACROSS, HEIGHT, VIEWS, WIDTH
from forest_squirrel_blender import camera_for, pose_point


VIEWS_PER_QUARTER = 16
HEADINGS = 2*VIEWS_PER_QUARTER+1
CELL = 64
COLUMNS = 32
ROWS = ceil(FRAMES*HEADINGS/COLUMNS)
ANCHOR = np.array((32., 54.))
RESAMPLE = 2./3.
Y, X = np.mgrid[:CELL, :CELL].astype(np.float32)
GRID = np.stack((X+.5, Y+.5), axis=-1)

# Correspondences on the original flat neutral poses, in the old cell's pixels.
# Muzzle, eye, ear tips, throat, shoulder, back, belly, hip, tail base, curl,
# long tail tip, then the four paw tips. Hidden tips meet the corresponding leg.
LANDMARKS = np.array((
    ((56,68),(52,61),(49,43),(62,43),(56,73),(51,55),(55,44),(58,67),(59,55),(55,43),
     (55,20),(43,38),(46,78),(66,77),(41,66),(69,66)),
    ((80,64),(70,58),(67,38),(74,35),(72,69),(57,49),(49,41),(59,64),(43,51),(41,46),
     (43,17),(25,41),(59,78),(75,74),(39,68),(50,64)),
    ((92,56),(84,53),(78,35),(82,36),(79,65),(65,53),(54,46),(57,66),(43,57),(40,49),
     (37,20),(23,52),(70,78),(77,74),(41,78),(53,73)),
    ((84,36),(78,32),(74,20),(65,20),(77,49),(69,50),(59,44),(64,62),(54,60),(50,58),
     (43,30),(30,58),(77,66),(72,62),(59,78),(39,72)),
    ((59,33),(61,32),(62,17),(53,17),(59,46),(63,48),(57,44),(58,64),(57,62),(53,57),
     (54,41),(41,63),(71,56),(44,54),(68,75),(45,77)),
), dtype=np.float32)
# The ankle controls keep a thin, planted paw attached while the far leg
# becomes occluded by the body. Tip-only registration can split off the foot.
ANKLES = np.array((
    ((47,72),(64,72),(44,63),(67,62)),
    ((57,67),(74,69),(39,61),(48,59)),
    ((66,69),(74,68),(41,70),(49,65)),
    ((74,60),(70,59),(55,71),(42,66)),
    ((68,53),(48,53),(64,70),(49,71)),
),dtype=np.float32)
PINS = np.array([(x,y) for x in (0.,16.,32.,48.,64.) for y in (0.,64.)] +
                [(x,y) for x in (0.,64.) for y in (16.,32.,48.)], dtype=np.float32)
# The eye and tucked-away foot may be occluded at the end of a turn, so their
# controls have a little more give than the large visible masses.
REGULARIZATION = np.r_[np.array((.09,.15,.13,.18,.11,.08,.08,.09,.08,.08,.055,.06,.10,.19,.10,.19)),
                      np.array((.11,.16,.11,.16)),
                      np.full(len(PINS), .11)]


def sample(pixels, coords):
    """Sample pixel centers with four taps in premultiplied color."""
    h, w, _ = pixels.shape
    px, py = coords[..., 0]-.5, coords[..., 1]-.5
    px, py = np.clip(px,0,w-1), np.clip(py,0,h-1)
    x0, y0 = px.astype(np.int32), py.astype(np.int32)
    x1, y1 = np.minimum(x0+1,w-1), np.minimum(y0+1,h-1)
    fx, fy = (px-x0)[...,None], (py-y0)[...,None]
    top = pixels[y0,x0]*(1-fx)+pixels[y0,x1]*fx
    bottom = pixels[y1,x0]*(1-fx)+pixels[y1,x1]*fx
    return (top*(1-fy)+bottom*fy).astype(np.float32)


def silhouette_field(alpha):
    solid = alpha>=.5
    reach = 4
    padded = np.pad(solid,reach)
    best = np.full(solid.shape, reach*reach, dtype=np.float32)
    for dy in range(-reach,reach+1):
        for dx in range(-reach,reach+1):
            square = dx*dx+dy*dy
            if not 0<square<reach*reach:
                continue
            y,x = reach+dy,reach+dx
            other = padded[y:y+CELL,x:x+CELL]
            take = (solid!=other)&(best>square)
            best[take] = square
    signed = np.where(solid,1.,-1.)*(np.sqrt(best)-.5)
    # Keep the original painted edge where its subpixel coverage is known.
    return np.where((alpha>0.)&(alpha<1.),alpha-.5,signed).astype(np.float32)


def mix_shape(a, b, weight, body):
    pigment = weight*weight*(3.-2.*weight)
    color_a = a[...,:3]/np.maximum(a[...,3:4],1e-5)
    color_b = b[...,:3]/np.maximum(b[...,3:4],1e-5)
    contrast = np.max(np.abs(color_a-color_b),axis=-1,keepdims=True)
    accent = np.clip((contrast-.12)/.24,0.,1.)*np.minimum(a[...,3:4],b[...,3:4])
    reveal = np.clip((weight-.35)/.30,0.,1.)
    reveal = reveal*reveal*(3.-2.*reveal)
    pigment += accent*(reveal-pigment)
    rgb = a[...,:4]*(1.-pigment) + b[...,:4]*pigment
    coverage = np.clip(.5+(1.-weight)*a[...,4]+weight*b[...,4],0.,1.)
    # Close subpixel seams at the knees and the tail root. This leaves
    # intentional openings of more than two pixels between the paws.
    closed = np.maximum(coverage,neighbors(neighbors(coverage,np.maximum),np.minimum))
    straight = rgb[...,:3]/np.maximum(rgb[...,3:4],1e-5)
    result = np.empty_like(rgb)
    coverage = np.where(rgb[...,3]>.025,closed,coverage)
    coverage = keep_body_contour(coverage,body)
    result[...,:3] = np.clip(straight,0.,1.)*coverage[...,None]
    result[...,3] = coverage
    return result


def neighbors(channel, combine):
    padded = np.pad(channel,1)
    return combine.reduce((channel,padded[1:-1,:-2],padded[1:-1,2:],
                           padded[:-2,1:-1],padded[2:,1:-1]))


def keep_body_contour(coverage, body):
    """Keep the coverage connected to the trunk through thin skin or fur."""
    core = ((GRID-body)**2).sum(axis=-1)<25.
    connected = np.where(core,coverage,0.)
    for _ in range(2*CELL):
        padded = np.pad(connected,1)
        surrounding = tuple(padded[y:y+CELL,x:x+CELL] for y in range(3) for x in range(3))
        following = np.minimum(coverage,np.maximum.reduce(surrounding))
        if np.array_equal(following,connected):
            return following
        connected = following
    return connected


def field_image(rgba):
    return np.dstack((rgba,silhouette_field(rgba[...,3])))


def mirror_axis(rgba, controls):
    """Use one centered outline at the cardinal poses shared by both halves."""
    alpha = rgba[...,3]>.35
    has_coverage = alpha.any(axis=1)
    rows = np.flatnonzero(has_coverage)
    left = alpha[rows].argmax(axis=1)
    right = CELL-alpha[rows,::-1].argmax(axis=1)
    centers = np.interp(np.arange(CELL),rows,(left+right)*.5)-ANCHOR[0]
    padded = np.pad(centers,3,mode="edge")
    offsets = np.convolve(padded,[1/16,2/16,3/16,4/16,3/16,2/16,1/16],mode="valid")
    # Bound asymmetric tail motion at the seam. The shared cardinal view
    # itself is reflection invariant, including its antialiased edge.
    offsets = np.clip(offsets,-5.,5.)
    center_card = sample(rgba,GRID+np.stack((offsets,np.zeros_like(offsets)),axis=-1)[:,None])
    centered_landmarks = controls.copy()
    centered_landmarks[:,0] -= np.interp(controls[:,1]-.5,np.arange(CELL),offsets)
    card = field_image(center_card)
    body = np.array((ANCHOR[0],.5*(centered_landmarks[5,1]+centered_landmarks[7,1])))
    corrected = mix_shape(card,card[:,::-1],.5,body)
    return field_image(corrected),centered_landmarks


def register(controls, a, b):
    """Two inverse maps sharing one set of intermediate anatomical controls."""
    pins = np.concatenate((controls,PINS))
    shifts = np.concatenate((np.column_stack((a-controls,b-controls)),np.zeros((len(PINS),4))))
    def kernel(points):
        span = (points[...,None,:]-pins)/np.array((9.6,8.6),dtype=np.float32)
        return np.exp(-.5*np.sum(span*span,axis=-1))
    values = np.linalg.solve(kernel(pins)+np.diag(REGULARIZATION),shifts)
    warped = kernel(GRID)@values
    return GRID+warped[...,:2],GRID+warped[...,2:]


def rig_landmarks(view, phase):
    feet = np.asarray(VIEWS[view][2])
    scale = VIEWS[view][5]
    pins = np.concatenate((LANDMARKS[view],ANKLES[view]))
    original = feet+(pins-np.array(FEET))/scale
    points = np.array([(cx,-cy) for x,y in original
                       for cx,cy,_ in [pose_point(VIEWS[view],phase,x,y)]],dtype=np.float32)
    return ANCHOR+(points-np.array(FEET))*RESAMPLE


def references(sheet, phase):
    row, group = divmod(phase,FRAMES_ACROSS)
    cards = []
    for view in range(len(VIEWS)):
        x,y = (group*len(VIEWS)+view)*WIDTH,row*HEIGHT
        rgba = sheet[y:y+HEIGHT,x:x+WIDTH].copy()
        rgba[...,:3] *= rgba[...,3:4]
        card = sample(rgba,np.array(FEET)+(GRID-ANCHOR)/RESAMPLE)
        marks = rig_landmarks(view,phase)
        if view in (0,len(VIEWS)-1):
            cards.append(mirror_axis(card,marks))
        else:
            cards.append((field_image(card),marks))
    return cards


def flat_turn_preview(image):
    """An editable, orthographic turn through the packed poses."""
    scene = bpy.data.scenes.new("Wiewiórka · obrót 2D")
    camera_for(scene,CELL,CELL)
    scene.render.fps = 60
    scene.frame_start,scene.frame_end = 1,2*(HEADINGS-1)
    mesh = bpy.data.meshes.new("Płaska karta animacji")
    mesh.from_pydata([(0,0,0),(0,-CELL,0),(CELL,-CELL,0),(CELL,0,0)],[],[(0,1,2,3)])
    flat = bpy.data.objects.new("Wiewiórka",mesh)
    scene.collection.objects.link(flat)
    uv = mesh.uv_layers.new()
    for loop,value in zip(uv.data,((0,CELL),(0,0),(CELL,0),(CELL,CELL))):
        loop.uv = (value[0]/(CELL*COLUMNS),value[1]/(CELL*ROWS))
    material = bpy.data.materials.new("Wiewiórka · arkusz obrotu")
    material.use_nodes = True
    material.surface_render_method = "BLENDED"
    mesh.materials.append(material)
    nodes,links = material.node_tree.nodes,material.node_tree.links
    nodes.clear()
    coords = nodes.new("ShaderNodeTexCoord")
    atlas_uv = nodes.new("ShaderNodeVectorMath")
    atlas_uv.operation = "ADD"
    multiplier = nodes.new("ShaderNodeVectorMath")
    multiplier.operation = "MULTIPLY"
    origin = nodes.new("ShaderNodeCombineXYZ")
    texture = nodes.new("ShaderNodeTexImage")
    texture.image = image
    transparent = nodes.new("ShaderNodeBsdfTransparent")
    pigment = nodes.new("ShaderNodeEmission")
    mask = nodes.new("ShaderNodeMixShader")
    out = nodes.new("ShaderNodeOutputMaterial")
    links.new(coords.outputs["UV"],multiplier.inputs[0])
    links.new(multiplier.outputs["Vector"],atlas_uv.inputs[0])
    links.new(origin.outputs[0],atlas_uv.inputs[1])
    links.new(atlas_uv.outputs["Vector"],texture.inputs["Vector"])
    links.new(texture.outputs["Color"],pigment.inputs["Color"])
    links.new(texture.outputs["Alpha"],mask.inputs[0])
    links.new(transparent.outputs[0],mask.inputs[1])
    links.new(pigment.outputs[0],mask.inputs[2])
    links.new(mask.outputs[0],out.inputs[0])
    for frame in range(scene.frame_start,scene.frame_end+1):
        angle = frame-1
        flipped = angle>=HEADINGS
        cell = 2*(HEADINGS-1)-angle if flipped else angle
        column,row = cell%COLUMNS,cell//COLUMNS
        origin.inputs[0].default_value = (column+int(flipped))/COLUMNS
        origin.inputs[1].default_value = (ROWS-row-1)/ROWS
        multiplier.inputs[1].default_value = (-1. if flipped else 1.,1.,1.)
        for socket in (origin.inputs[0],origin.inputs[1],multiplier.inputs[1]):
            socket.keyframe_insert(data_path="default_value",frame=frame)
    scene.frame_set(1)
    return scene


def run(source, output):
    source,output = Path(source),Path(output)
    image = bpy.data.images.load(str(source),check_existing=False)
    w,h = image.size
    expected = (WIDTH*len(VIEWS)*FRAMES_ACROSS,HEIGHT*(FRAMES//FRAMES_ACROSS))
    if (w,h) != expected:
        raise ValueError(f"Incorrect source grid {(w,h)}")
    raw = np.empty(w*h*4,dtype=np.float32)
    image.pixels.foreach_get(raw)
    source_pixels = raw.reshape(h,w,4)[::-1]
    pixels = np.zeros((ROWS*CELL,COLUMNS*CELL,4),dtype=np.float32)
    start = perf_counter()
    interval = VIEWS_PER_QUARTER//2
    for phase in range(FRAMES):
        sources = references(source_pixels,phase)
        for direction in range(HEADINGS):
            first,inner = divmod(direction,interval)
            a,marks_a = sources[first]
            if not inner:
                ready = a[...,:4]
            else:
                b,marks_b = sources[first+1]
                weight = inner/interval
                shared = marks_a*(1.-weight)+marks_b*weight
                map_a,map_b = register(shared,marks_a,marks_b)
                ready = mix_shape(sample(a,map_a),sample(b,map_b),weight,.5*(shared[5]+shared[7]))
            offset = phase*HEADINGS+direction
            x,y = (offset%COLUMNS)*CELL,(offset//COLUMNS)*CELL
            patch = pixels[y:y+CELL,x:x+CELL]
            patch[...,:3] = ready[...,:3]/np.maximum(ready[...,3:4],1e-5)
            patch[...,3] = ready[...,3]
    saved = bpy.data.images.new("Wspólny kontur wiewiórki",width=COLUMNS*CELL,height=ROWS*CELL,alpha=True)
    saved.colorspace_settings.name = "sRGB"
    saved.pixels.foreach_set(np.ascontiguousarray(pixels[::-1]).ravel())
    saved.file_format = "PNG"
    saved.filepath_raw = str(output/"wiewiorki.png")
    saved.save()
    bake_seconds = perf_counter()-start
    saved.pack()
    preview = flat_turn_preview(saved)
    bpy.context.window.scene = preview
    bpy.data.libraries.write(str(output/"Wiewiorki-obrot.blend"),{preview},fake_user=True,compress=True)
    print({"render_seconds":bake_seconds,"headings":HEADINGS,"frames":FRAMES,
           "rgba_atlas":str(output/"wiewiorki.png")})
