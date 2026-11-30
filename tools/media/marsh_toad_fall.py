"""Author Ropucha's side-rest fall in Blender and update only its death clip."""
import hashlib
import json
import math
from pathlib import Path
import time

import bpy
import numpy as np

from marsh_motion_blender import CELLS, SIDE, add_scene, artwork, motion_page
from marsh_turn_bake import save_png


FACINGS, KEYS_PER_CLIP = 128, 16
DEATH_START = 3 * KEYS_PER_CLIP
WIDTH, HEIGHT, AX, AY = CELLS[0]
MOTION = 'motion-0.png'
SUPPORT = 'support-0.bin'


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def blend_curve(scene):
    controller = bpy.data.objects.new('Upadek Ropuchy | przechył, opadnięcie głowy, łapy', None)
    scene.collection.objects.link(controller)
    # The head and the near knee settle after the torso first touches
    # the ground. Keep the head low when the weight stops shifting.
    for index, values in ((0, (0., 0., 0.)), (3, (.13, .22, .10)),
                          (7, (.61, .66, .68)), (11, (.96, 1., .93)),
                          (13, (1.015, .98, 1.)), (15, (1., 1., 1.))):
        controller.location = values
        controller.keyframe_insert(data_path='location', frame=217+4*index)
    action = controller.animation_data.action
    action.name = 'Ropucha | ciężar i bezwład łap podczas upadku'
    curves = {}
    for layer in action.layers:
        for strip in layer.strips:
            for bag in strip.channelbags:
                for curve in bag.fcurves:
                    for point in curve.keyframe_points:
                        point.interpolation = 'BEZIER'
                        point.handle_left_type = point.handle_right_type = 'AUTO_CLAMPED'
                    curve.update()
                    curves[curve.array_index] = curve
    controller.hide_render = True
    return [tuple(curves[channel].evaluate(217+4*i) for channel in range(3))
            for i in range(KEYS_PER_CLIP)]


class Fall:
    def __init__(self, rgba, bearing):
        self.heading = bearing * math.tau / FACINGS
        alpha = rgba[..., 3] >= .44
        ys, xs = np.nonzero(alpha)
        left, right = xs.min(), xs.max() + 1
        top, bottom = ys.min(), ys.max() + 1
        self.height = bottom - top
        self.width = right - left
        self.cx = .5 * (left + right)
        self.top = top
        self.hull = np.column_stack((xs + .5, ys + .5))
        self.ground = self.hull[:, 1].max()
        x, y = np.meshgrid(np.linspace(0., WIDTH, SIDE), np.linspace(0., HEIGHT, SIDE))
        self.grid = np.stack((x, y), axis=-1)

    def pose(self, key):
        roll, drop, fold = key
        facing, face_down = math.cos(self.heading), math.sin(self.heading)
        x, y = self.grid[..., 0], self.grid[..., 1]
        dx = (x-self.cx)/self.width
        height = (y-self.top)/self.height
        head = np.exp(-((dx-.32*facing)/.25)**2 - ((height-.37-.12*face_down)/.34)**2)
        back = np.exp(-((dx+.20*facing)/.39)**2 - ((height-.32)/.39)**2)
        legs = 1./(1.+np.exp(-15.*(height-.69)))
        belly = (y-self.ground) * (.064*roll)
        rump = self.height * .080 * roll * back
        muzzle = self.height * .169 * drop * head
        limb_x = fold * (self.width * .045 * facing - (x-self.cx) * .082) * legs
        limb_y = -self.height * .082 * fold * legs * np.clip(.72+dx*face_down, .22, 1.25)
        # Roll the whole trunk about its belly. The broad dorsal painting
        # keeps its contour. Only the head and lower paw shapes settle locally.
        angle = (.29*facing+.33*face_down) * roll
        c, s = math.cos(angle), math.sin(angle)
        pivot = np.array((self.cx, self.top+self.height*.69))
        points = self.grid + np.stack((limb_x + .043*roll*(x-self.cx)*back,
                                     -belly + muzzle - rump + limb_y), axis=-1) - pivot
        rotated = points @ np.array(((c,s),(-s,c))) + pivot
        delta = rotated - self.grid
        contacts = self.hull + self.sample(delta, self.hull)
        delta[..., 1] += (self.ground - contacts[:, 1].max()) * min(1., roll*4.)
        return np.rint(delta*16.).astype('<i2')

    def sample(self, delta, points):
        # Same diagonal and barycentric weights as the renderer.
        x = points[:, 0] * (SIDE-1)/WIDTH
        y = points[:, 1] * (SIDE-1)/HEIGHT
        row, col = y.astype(int), x.astype(int)
        u, v = x-col, y-row
        a, c = delta[row,col], delta[row+1,col+1]
        b = np.where((v>=u)[:,None], delta[row+1,col], delta[row,col+1])
        return (1-np.maximum(u,v))[:,None]*a + abs(u-v)[:,None]*b + np.minimum(u,v)[:,None]*c

    def marks(self, delta):
        posed = self.hull + self.sample(delta, self.hull)
        center = .5 * (posed[:, 0].min() + posed[:, 0].max())
        marks = []
        for group in (posed[posed[:, 0] <= center], posed[posed[:, 0] > center]):
            y = group[:, 1].max()
            contact = group[group[:, 1] >= y-2.2, 0]
            marks.extend((float(np.median(contact))-AX, y-AY, max(3.4, np.ptp(contact)*.34)))
        focus = np.asarray([[self.cx, self.top + self.height*.45]])
        focus = focus + self.sample(delta, focus) - (AX, AY)
        return np.rint(np.r_[marks, focus[0]]*16).astype('<i2')


def oriented_area(coords):
    a, b, c, d = coords[..., :-1, :-1, :], coords[..., :-1, 1:, :], coords[..., 1:, 1:, :], coords[..., 1:, :-1, :]
    def cross(p, q):
        return p[..., 0]*q[..., 1]-p[..., 1]*q[..., 0]
    return min(cross(b-a,c-a).min(), cross(c-a,d-a).min())


def run(assets, output, project):
    assets, output, project = Path(assets), Path(output), Path(project)
    if project.exists():
        raise FileExistsError(project)
    start = time.perf_counter()
    receipt = json.loads((assets/'motion-receipt.json').read_text(encoding='utf8'))
    frog = receipt['species'][0]
    original = np.rint(motion_page(assets/MOTION, frog['decoded_geometry_sha256'])*16.).astype('<i2')
    poses = original.copy()
    support = (assets/SUPPORT).read_bytes()
    start_marks = 8+FACINGS*SIDE*SIDE*4
    assert len(support)==start_marks+FACINGS*KEYS_PER_CLIP*4*16 and support[:4]==b'MRP2'
    before_marks = np.frombuffer(support[start_marks:], '<i2').reshape(FACINGS, 4*KEYS_PER_CLIP, 8)
    marks = before_marks.copy()
    existing = set(bpy.data.user_map())
    try:
        template = bpy.data.scenes.new('Ropucha | krzywe ciężaru')
        keys = blend_curve(template)
        images = []
        materials = []
        for page in range(2):
            material, image = artwork(assets/f'neutral-0-{page}.png', f'Skóra Ropuchy | {page+1}')
            pixels = np.empty(image.size[0]*image.size[1]*4, 'f4')
            image.pixels.foreach_get(pixels)
            images.append(pixels.reshape(image.size[1], image.size[0],4)[::-1])
            materials.append(material)
        floors, proportions_before, proportions_after = [], [], []
        for heading in range(FACINGS):
            col, row = (heading%8)*WIDTH, ((heading%64)//8)*HEIGHT
            fall = Fall(images[heading//64][row:row+HEIGHT,col:col+WIDTH], heading)
            # Retain the exact opening pose from the shipped action bank.
            for step, key in enumerate(keys[1:], 1):
                quantized = fall.pose(key)
                poses[heading,DEATH_START+step] = quantized
                marks[heading,DEATH_START+step] = fall.marks(quantized/16.)
            for samples, into in ((original, proportions_before), (poses, proportions_after)):
                moved = fall.hull + fall.sample(samples[heading,-1]/16., fall.hull)
                into.append(float(np.ptp(moved[:, 1])/fall.height))
            # Ground the final pose against the same alpha contour as the game.
            floors.append(float(abs(moved[:, 1].max()-fall.ground)))
        grid_x, grid_y = np.meshgrid(np.linspace(0.,WIDTH,SIDE), np.linspace(0.,HEIGHT,SIDE))
        grid = np.stack((grid_x,grid_y),axis=-1)
        death = poses[:,DEATH_START:]/16.
        next_heading = np.roll(death,-1,axis=0)
        # Bounds for intermediate keys and bearings, including the wrap to east.
        boundary = np.concatenate((death,.5*(death+next_heading)))
        minimum_area = min(oriented_area(grid+boundary),
                           oriented_area(grid+.5*(boundary[:,:-1]+boundary[:,1:])))
        opening_area = oriented_area(grid+death[:,0])
        new_area = oriented_area(grid+boundary[:,1:])
        if minimum_area <= 12. or new_area <= 20. or max(floors) >= .06:
            raise ValueError(f'Fall mesh or ground support: {minimum_area=}, {opening_area=}, '
                             f'{new_area=}, max floor drift={max(floors)}')
        if min(proportions_after) <= .71 or np.median(proportions_after) <= np.median(proportions_before)+.11:
            raise ValueError(f'Toad body relief: min={min(proportions_after)}, '
                             f'old/new medians={np.median(proportions_before),np.median(proportions_after)}')
        assert np.array_equal(poses[:,:DEATH_START+1],original[:,:DEATH_START+1])
        assert np.array_equal(marks[:,:DEATH_START+1],before_marks[:,:DEATH_START+1])
        output.mkdir(parents=True, exist_ok=True)
        png = np.ascontiguousarray(poses.transpose(1,2,0,3,4)).view('u1').reshape(64*SIDE,FACINGS*SIDE,4)
        save_png(output/MOTION,png)
        (output/SUPPORT).write_bytes(support[:start_marks]+marks.tobytes())
        hash_geometry = hashlib.sha256(poses.tobytes()).hexdigest()
        decoded = motion_page(output/MOTION, hash_geometry)
        scenes = {template}
        for heading in (0,16,32,48,64,80,96,112):
            scene, _ = add_scene(0,heading,materials[heading//64],decoded[heading])
            scene.frame_set(277)
            scenes.add(scene)
        bpy.data.libraries.write(str(project),scenes,compress=True,fake_user=True)
        frog['decoded_geometry_sha256'] = hash_geometry
        files = {name:digest(output/name) for name in (MOTION,SUPPORT)}
        frog['files'].update(files)
        for record in frog.values():
            if isinstance(record,dict) and 'files' in record:
                record['files'].update({name:sha for name,sha in files.items() if name in record['files']})
        frog['death'] = {'source': 'Blender side-rest curves', 'project':str(project),
                         'visible_height_ratio': [min(proportions_after), max(proportions_after)]}
        (output/'motion-receipt.json').write_text(json.dumps(receipt,indent=2,ensure_ascii=False)+'\n',encoding='utf8')
        return {'seconds':round(time.perf_counter()-start,3), 'directions':FACINGS,
                'before_median_height_ratio':float(np.median(proportions_before)),
                'after_median_height_ratio':float(np.median(proportions_after)),
                'min_height_ratio':min(proportions_after), 'max_ground_drift_px':max(floors),
                'min_triangle_area_px2':float(minimum_area/2), 'geometric_sha256':hash_geometry,
                'project':str(project),'project_sha256':digest(project)}
    finally:
        bpy.data.batch_remove(ids=set(bpy.data.user_map())-existing)
