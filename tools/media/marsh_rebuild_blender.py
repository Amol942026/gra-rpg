"""Animate the new marsh paintings as connected planar meshes through Blender MCP."""
import importlib.util
import math
from pathlib import Path
import struct
import sys
import time

import bpy
import gpu
from gpu_extras.batch import batch_for_shader
import numpy as np


CELLS = {0: (140, 100, 70, 92), 3: (204, 164, 102, 159)}
SIDE = 13
STEPS = 12
MARGIN = 12
# Forward displacement and lift for the body, front pair and rear pair, then
# torso pitch in degrees (nose down is positive).
TOAD_HOP = np.array((
    (0, 0, 0, 0, 0, 0, 0),
    (-2, -2.5, -3, 0, -3.5, 0, 3),
    (-3, -4, -6, 0, -7, 0, 5),
    (-2, -1, -4, 3, -16, 0, -2),
    (1, 6, -6, 10, -24, 0, -10),
    (4, 12, -8, 18, -25, 2, -12),
    (6, 15, -7, 22, -22, 8, -9),
    (7, 15, -5, 22, -9, 16, -5),
    (7, 13, -4, 20, 9, 23, -1),
    (6, 10, 3, 15, 14, 20, 4),
    (5, 5, 16, 8, 14, 14, 8),
    (3, 1, 23, 2, 12, 8, 10),
    (1, -2, 18, 0, 10, 4, 8),
    (-1, -3, 17.5, 0, 8, 1, 5),
    (-1, -2, 10.5, 1, 5, 0, 2),
    (0, -.6, 2, 0.5, 2, 0, 0),
    (0, 0, 0, 0, 0, 0, 0),
))


def hop_key(phase):
    key = min(15, int(phase * 16))
    t = phase * 16 - key
    return (1-t)*TOAD_HOP[key]+t*TOAD_HOP[key+1]


def module(repo, name):
    spec = importlib.util.spec_from_file_location(name, repo/"tools/media"/f"{name}.py")
    mod = importlib.util.module_from_spec(spec)
    sys.modules[name] = mod
    spec.loader.exec_module(mod)
    return mod


def smooth(x):
    x = np.clip(x, 0, 1)
    return x*x*(3-2*x)


def cross(p, q):
    return p[...,0]*q[...,1]-p[...,1]*q[...,0]


def silhouette(image):
    a = np.empty(image.size[0]*image.size[1]*4, "f4")
    image.pixels.foreach_get(a)
    return a.reshape(image.size[1],image.size[0],4)


class Actor:
    def __init__(self, species, heading, rgba, attachments, articulated=False):
        self.s = species
        self.w,self.h,self.ax,self.ay = CELLS[species]
        self.a = heading*math.tau/128
        self.attachments = attachments
        self.articulated = articulated
        self.y,self.x = np.mgrid[0:self.h:complex(0,SIDE),0:self.w:complex(0,SIDE)]
        self.mesh = np.stack((self.x,self.y),axis=-1)
        yy,xx = np.where(rgba[::-1,:,3]>.39)
        self.outline = np.column_stack((xx,yy)).astype("f4")
        self.lower = self.outline[yy>=np.percentile(yy,82)]
        self.left,self.top = int(xx.min()),int(yy.min())
        self.width,self.height = int(np.ptp(xx)+1),int(np.ptp(yy)+1)
        self.support = []
        # Locate the two actual painted contacts instead of lifting a generic
        # left/right quarter of an independent torso and separate limbs.
        for lo,hi in ((.03,.51),(.51,.98)):
            region = self.lower[(self.lower[:,0]>=self.left+lo*self.width)&
                                (self.lower[:,0]< self.left+hi*self.width)]
            if len(region)==0:
                region=self.lower
            depth=region[:,1].max()
            sole=region[region[:,1]>=depth-2]
            self.support.append((float(np.median(sole[:,0])),float(depth),self.width*(.095 if species==0 else .106)))

        # The deepest painted pixel changes identity when a toe or root
        # appears around the side. Estimate the contact from its whole sole.
        alpha = rgba[::-1, :, 3]
        body = alpha.sum(axis=1)
        bottom = np.searchsorted(np.cumsum(body), .985 * body.sum())
        y, x = np.indices(alpha.shape)
        near_floor = np.exp(-.5 * ((y - bottom) / (4.2 if species == 0 else 6.0))**2)
        middle = self.left + self.width / 2
        right = smooth(.5 + (x - middle) / (self.width * .23))
        self.gait_support = []
        for half in (1 - right, right):
            weight = alpha * near_floor * half
            weight /= weight.sum()
            self.gait_support.append(((weight*x).sum(), (weight*y).sum(), self.support[0][2]))
        self.gait_shape = (self.left, self.top, self.width, self.height)

    def patch(self,x,y,rx,ry):
        return np.exp(-((self.x-x)/rx)**2-((self.y-y)/ry)**2)

    def marks(self,delta,walk=False):
        support = self.gait_support if walk else self.support
        _, top, width, height = self.gait_shape if walk else (self.left,self.top,self.width,self.height)
        feet=[]
        for x,y,r in support:
            dx,dy=self.at(delta,np.array([[x,y]]))[0]
            if walk and self.s==0:
                # The shadow is projected onto the ground even with all paws airborne.
                dy=0.
            feet.extend((x+dx-self.ax,y+dy-self.ay,r))
        fx=self.ax+.26*width*math.cos(self.a)
        fy=top+.36*height
        dx,dy=self.at(delta,np.array([[fx,fy]]))[0]
        return [*feet,fx+dx-self.ax,fy+dy-self.ay]

    def at(self,delta,points):
        px=np.clip(points[:,0]*(SIDE-1)/self.w,0,SIDE-1.001)
        py=np.clip(points[:,1]*(SIDE-1)/self.h,0,SIDE-1.001)
        ix,iy=px.astype(int),py.astype(int)
        tx,ty=(px-ix)[:,None],(py-iy)[:,None]
        return ((1-tx)*(1-ty)*delta[iy,ix]+tx*(1-ty)*delta[iy,ix+1]+
                (1-tx)*ty*delta[iy+1,ix]+tx*ty*delta[iy+1,ix+1])

    def toad_hop(self, phase):
        body_x,body_up,_,_,rear_x,rear_up,pitch=hop_key(phase)
        forward=np.array((math.cos(self.a),.52*math.sin(self.a)))
        across=np.array((math.sin(self.a),-.52*math.cos(self.a)))
        angle=math.radians(pitch)*forward[0]
        rotation=np.array(((math.cos(angle),math.sin(angle)),(-math.sin(angle),math.cos(angle))))
        pivot=np.array((self.ax,57.))
        body=forward*body_x+np.array((0.,-body_up))
        rear_paw=forward*rear_x+np.array((0.,-rear_up))
        straighten=(smooth((phase-.53)/.14)*smooth((.87-phase)/.14),
                    smooth((phase-.10)/.12)*smooth((.48-phase)/.13))
        offset_phase=.022*smooth((phase-.12)/.16)*smooth((1.-phase)/.15)
        result = np.zeros_like(self.mesh)
        total = np.zeros_like(self.x)
        joints=[]
        forepaws=[]
        for i,(x,y,depth,side,_) in enumerate(self.attachments.toad_feet(self.a)):
            pair=i//2
            if pair==1 and self.articulated:
                break
            radius=((20.,17.),(24.,20.))[pair]
            weight=self.patch(x,y,*radius)*(.82+.18*smooth((depth+12.)/24.))
            toe=np.array((x,y))
            offset=toe-pivot
            paw=rear_paw
            landing=0.
            if pair==0:
                # The paws gather and accept weight a fraction of a beat apart.
                timing=phase-side*offset_phase
                _,_,ahead,up,*_=hop_key(timing)
                landing=smooth((timing-.69)/.105)*smooth((.99-timing)/.13)
                paw=forward*ahead+np.array((0.,-up))+across*side*2.9*landing
            correction=(offset+paw-body)@rotation.T-offset
            result += weight[...,None]*correction
            total += weight
            # Carry the elbow or knee toward the line between its socket and
            # leading paw. The toes keep their own contact and flight keys.
            bend=(-5.,8.)[pair]
            knee=toe+forward*bend+np.array((0.,-11.))
            socket=toe+forward*(2*bend)+np.array((0.,-22.))
            target=.48*socket+.52*(toe+correction)-knee
            amount=straighten[pair]
            if pair==0:
                # The supported paw stays low while the elbow folds back.
                target+=landing*(-7.5*forward+np.array((0.,2.8)))
                amount=max(amount,landing)
                wrist=toe-4.5*forward+np.array((0.,-5.))
                tuck=smooth((timing-.19)/.17)*smooth((.69-timing)/.18)
                forepaws.append((toe,wrist,knee,tuck))
            joints.append((knee,target,amount))
        legs=smooth((self.y-63.)/18.)
        result*= (legs/np.maximum(1.,total))[...,None]
        knees=np.zeros_like(result)
        coverage=np.zeros_like(total)
        for knee,target,amount in joints:
            weight=self.patch(*knee,13.,9.)*amount
            knees+=weight[...,None]*(target-self.at(result,knee[None,:])[0])
            coverage+=weight
        knees*= (smooth((self.y-55.)/14.)/np.maximum(1.,coverage))[...,None]
        return (pivot,rotation,body,straighten,forepaws),result+knees

    def turn_forepaws(self,local,paws,phase):
        active=smooth(phase/.12)*smooth((1.-phase)/.10)
        correction=np.zeros_like(local)
        coverage=np.zeros_like(self.x)
        for toe,wrist,elbow,tuck in paws:
            joints=np.stack((toe,wrist,elbow))
            tips=joints+self.at(local,joints)
            foot=tips[0]-tips[1]
            arm=tips[1]-tips[2]
            rest=toe-wrist
            # In flight the toes tuck toward the line of the forearm.
            # During contact the painted upper face points back down at the ground.
            along=(1-.50*tuck)*rest[0]+tuck*.32*(arm[0]-(wrist-elbow)[0])
            down=max(3.4,rest[1])
            desired=math.atan2(along,down)
            actual=math.atan2(foot[0],foot[1])
            angle=active*np.clip(actual-desired,-.55,.55)
            c,s=math.cos(angle),math.sin(angle)
            rotation=np.array(((c,s),(-s,c)))
            distal=self.mesh+local-tips[1]
            weight=self.patch(*toe,11.,8.)*smooth((self.y-65.)/10.)
            # Ease the wrist back under the paw if the reach stretches its
            # silhouette. This moves the painted toes together as a patch.
            span=np.linalg.norm(foot)
            limit=max(7.4,1.12*np.linalg.norm(rest))
            recenter=-active*max(0.,span-limit)*(foot@rotation)/max(.01,span)
            correction+=weight[...,None]*(distal@rotation-distal+recenter)
            coverage+=weight
        return local+correction/np.maximum(1.,coverage)[...,None]

    def pose(self,clip,t):
        frog=self.s==0
        _, top, width, height = self.gait_shape if clip==0 else (self.left,self.top,self.width,self.height)
        support = self.gait_support if clip==0 else self.support
        c,d=math.cos(self.a),math.sin(self.a)
        trunk=self.patch(self.ax,top+height*(.50 if frog else .42),width*.59,height*.36)
        head=self.patch(self.ax+width*c*(.31 if frog else .12),
                        top+height*(.30+.16*d if frog else .24),width*.29,height*.29)
        foot=[self.patch(x,y,width*.19,height*(.29 if frog else .26)) for x,y,_ in support]
        row = self.y/self.h
        limb = smooth((row-(.71 if frog else .62))/(.18 if frog else .24))
        side = (self.x-self.ax)/self.w
        sleeve = smooth((row-.30)/.17)*(1-smooth((row-.75)/.16))
        arms = [smooth((direction*side-.145)/.15)*sleeve for direction in (-1,1)]
        # The trunk is a rigid translating island. Only the cuff and the
        # lower legs use skin weights. Motion cannot leak into the chest.
        rigid = 1-limb
        def pulse(start,peak,end):
            return smooth((t-start)/(peak-start))*smooth((end-t)/(end-peak))
        dx=np.zeros_like(self.x);dy=np.zeros_like(dx)
        posed_arms = np.zeros_like(self.mesh)
        hop_shift = None
        if clip==0:
            if frog:
                hop_shift, posed_arms = self.toad_hop(t)
            else:
                # The cloak carries the weight shift. The two planted feet
                # are rendered from the separate leg tracks.
                sway=math.sin(t*math.tau)
                dx += 1.35*d*sway*rigid
                dy += (.72*c*sway + 1.5*math.cos(2*t*math.tau))*rigid
        elif clip==1:
            wind=pulse(0,.30,.52)
            impact=pulse(.29,.55,.81)
            away=-7*wind+(14 if frog else 12)*impact
            reach=away*rigid
            arm=arms[0]*(.5-.5*c)+arms[1]*(.5+.5*c)
            dx+=c*reach
            dy+=.46*d*reach+rigid*(6*wind-3*impact)
            if frog:
                dx+=c*arm*(-2.8*wind+5.6*impact)
        elif clip==2:
            back=pulse(0,.21,.68)
            settle=pulse(.41,.74,1)
            p=-8.5*back+2.3*settle
            dx+=c*p*rigid
            dy+=(.46*d*p+1.65*back)*rigid
        else:
            knee=smooth(t/.38)
            drop=smooth((t-.20)/.69)
            dy+=knee*(5*trunk+2.6*head)-4.4*drop*foot[1]
            dx+=drop*(3*foot[1]-4.2*foot[0])
        local=np.stack((dx,dy),axis=-1)+posed_arms
        mesh=self.mesh
        if hop_shift is not None:
            pivot,rotation,body,straighten,forepaws=hop_shift
            # Reach tapers with foreshortening. Apply the toe rotation after
            # that reach so a wrist follows its fully posed forearm.
            ahead=(self.x+local[...,0]-self.ax)*c
            front=smooth((ahead-11.)/29.)*straighten[0]*8.5
            rear=0. if self.articulated else smooth((-ahead-8.)/36.)*straighten[1]*19.
            lower=smooth((self.y+local[...,1]-54.)/40.)
            local[...,0]+=c*lower*(front-rear)
            mesh=(self.mesh-pivot)@rotation+pivot+body
            local=self.turn_forepaws(mesh-self.mesh+local@rotation,forepaws,t)-(mesh-self.mesh)
        # Limit only the proposed local deformation. One wound mesh then
        # supplies all pixels, with no inverted faces or second body layer.
        area=self.w*self.h/(SIDE-1)**2
        def face_area(scale):
            p=mesh+local*scale
            a,b,q,e=p[:-1,:-1],p[:-1,1:],p[1:,1:],p[1:,:-1]
            return min(cross(b-a,q-a).min(),cross(q-a,e-a).min())
        if face_area(1.)<area*.36:
            lo,hi=0.,1.
            for _ in range(12):
                mid=(lo+hi)*.5
                if face_area(mid)<area*.36:hi=mid
                else:lo=mid
            local*=lo
        if hop_shift is not None:
            local+=mesh-self.mesh
        if clip==3:
            sign=1 if c>=0 else -1
            # The low toad settles chest-first. It cannot fall through the
            # same upright-to-side arc as the standing keeper.
            angle=(.36*c+.17*(1-abs(c)) if frog else -1.29*sign)*drop
            pivot=np.array([self.ax,self.top+height*.64])
            rotation=np.array(((math.cos(angle),math.sin(angle)),(-math.sin(angle),math.cos(angle))))
            collapsed=(self.mesh+local-pivot)@rotation
            if frog:
                collapsed[...,1]*=1-.28*drop
            local=collapsed+pivot-self.mesh
            floor=(self.outline+self.at(local,self.outline))[:,1].max()
            local[...,1]+=(self.ay-.5-floor)*smooth(t/.28)
        return local


def steady_support(actors):
    """Remove pixel-level jumps in the foot sockets as the silhouette turns."""
    originals=np.asarray([a.support for a,_ in actors])
    target=np.zeros_like(originals)
    total=0.
    for shift in range(-5,6):
        weight=math.exp(-.5*(shift/2.1)**2)
        target+=weight*np.roll(originals,shift,axis=0)
        total+=weight
    for (actor,_),support in zip(actors,target/total):
        actor.support=support


def steady_gait(actors):
    """Fit support and upper-body landmarks on the same closed yaw curve."""
    feet = np.array([actor.gait_support for actor, _ in actors])
    body = np.array([actor.gait_shape for actor, _ in actors])
    # A periodic bending penalty leaves broad turns and stance differences
    # intact. The wrap between the last heading and east shares the curve.
    def fit(points, cutoff):
        bands = np.arange(len(points)//2 + 1)
        response = 1 / (1 + (bands / cutoff)**4)
        response = response.reshape((-1,) + (1,) * (points.ndim - 1))
        return np.fft.irfft(np.fft.rfft(points, axis=0) * response, n=len(points), axis=0)

    for (actor, _), support, shape in zip(actors, fit(feet, 7.), fit(body, 8.)):
        actor.gait_support = support
        actor.gait_shape = shape


def bake_walk(painter, direct, shader, buffer, texture, actor, output, index, delta):
    w,h=actor.w,actor.h
    width,height=w+2*MARGIN,h+2*MARGIN
    sub=3
    p=actor.mesh+delta+MARGIN
    positions=np.column_stack((p[...,0].ravel()*2/width-1,1-p[...,1].ravel()*2/height,np.zeros(SIDE**2))).astype("f4")
    uv=np.column_stack((actor.x.ravel()/w,1-actor.y.ravel()/h)).astype("f4")
    tris=[(a,a+1,a+SIDE+1) if t==0 else (a,a+SIDE+1,a+SIDE)
          for row in range(SIDE-1) for col in range(SIDE-1) for t in (0,1) for a in (row*SIDE+col,)]
    fb=buffer[0]
    with fb.bind():
        gpu.state.viewport_set(0,0,width*sub,height*sub)
        fb.clear(color=(0,0,0,0),depth=1.)
        shader.bind()
        shader.uniform_sampler("paint",texture)
        shader.uniform_float("light",1)
        shader.uniform_float("partId",1)
        shader.uniform_float("clipLine",(0.,0.,1.))
        shader.uniform_float("wrapPaint",(0.,0.,0.))
        batch_for_shader(shader,"TRIS",{"point":positions,"brush":uv,"delta":np.zeros_like(uv)},indices=tris).draw(shader)
        raw=fb.read_color(0,0,width*sub,height*sub,4,0,"UBYTE")
        raw=np.frombuffer(raw,"u1").reshape(height*sub,width*sub,4)[::-1]
        frame=direct.resolve(raw,height,width,sub)
    if frame[:2,:,3].any() or frame[-2:,:,3].any() or frame[:,:2,3].any() or frame[:,-2:,3].any():
        raise ValueError(f"Clipped walking silhouette {actor.s}/{index}")
    painter(output/f"{index:04}.png",frame)


def run(repo, output, project, motion_only=False, species=(0, 3)):
    repo,output,project=map(Path,(repo,output,project))
    start=time.perf_counter()
    render=module(repo,"marsh_compass_blender")
    direct=module(repo,"marsh_direct_bake")
    save=module(repo,"marsh_turn_bake").save_png
    author=module(repo,"marsh_motion_blender")
    attachments=module(repo,"marsh_layered_pose")
    keeper=module(repo,"marsh_keeper_blender") if 3 in species else None
    toad=module(repo,"marsh_toad_blender") if 0 in species and (output/"toad-hind.png").is_file() else None
    toad_keys=toad.export_keys(output) if toad else None
    hind_dorsal=bool(toad and (output/"toad-hind-dorsal.png").is_file())
    hind_path="toad-hind-dorsal.png" if hind_dorsal else "toad-hind.png"
    toad_paint=author.artwork(output/hind_path,"Tylne nogi Ropuchy")[0] if toad else None
    front=bool(toad and (output/"toad-front.png").is_file())
    dorsal=front and (output/"toad-front-dorsal.png").is_file()
    front_keys=toad.export_front_keys(output) if front else None
    front_path="toad-front-dorsal.png" if dorsal else "toad-front.png"
    front_paint=author.artwork(output/front_path,"Przednie nogi Ropuchy")[0] if front else None
    arm_keys=keeper.export_keys(output) if keeper else None
    arm_paint=author.artwork(output/"keeper-sleeves.png","Rękawy Dzwonnika")[0] if keeper else None
    leg_keys=keeper.gait_keys(output) if keeper else None
    leg_paint=author.artwork(output/"keeper-feet.png","Nogi Dzwonnika")[0] if keeper else None
    shader=render.program()
    created=[]
    results={}
    depth=gpu.state.depth_test_get()
    blend=gpu.state.blend_get()
    viewport=gpu.state.viewport_get()
    try:
        gpu.state.blend_set("NONE")
        gpu.state.depth_test_set("NONE")
        for s in species:
            w,h=CELLS[s][:2]
            project_bearings=tuple(range(8,128,16))
            if s==0 and hind_dorsal:
                project_bearings=(*project_bearings,96)
            since=time.perf_counter()
            raw=output/"frames"/str(s)
            walk=output/"walk"/str(s)
            walk.mkdir(exist_ok=True,parents=True)
            target=render.target((w+2*MARGIN)*3,(h+2*MARGIN)*3)
            palette=np.zeros((h*8,w*8,4),'u1')
            poses=np.zeros((128,64,SIDE,SIDE,2),dtype='<i2')
            marks=[]
            walk_marks=[]
            mats={}
            actors=[]
            for b in range(128):
                p=raw/f"{b*4:03}.png"
                img=bpy.data.images.load(str(p),check_existing=False)
                img.colorspace_settings.name="Non-Color"
                image=silhouette(img)
                bpy.data.images.remove(img)
                if s==3:
                    pose_source=bpy.data.images.load(str(output/"rig-poses"/p.name),check_existing=False)
                    pose_source.colorspace_settings.name="Non-Color"
                    basis=silhouette(pose_source)
                    bpy.data.images.remove(pose_source)
                else:
                    basis=image
                actors.append((Actor(s,b,basis,attachments,s==0 and toad is not None),image))
            steady_support(actors)
            steady_gait(actors)
            for b,(a,image) in enumerate(actors):
                if not motion_only:
                    texture=gpu.types.GPUTexture((w,h),format="RGBA16F",
                                                 data=gpu.types.Buffer("FLOAT",image.size,image.ravel()))
                    for i in range(STEPS):
                        delta=a.pose(0,i/STEPS)
                        walk_marks.append(a.marks(delta,walk=True))
                        bake_walk(save,direct,shader,target,texture,a,walk,b*STEPS+i,delta)
                for clip in range(4):
                    for frame in range(16):
                        delta=a.pose(clip,frame/(16 if clip==0 else 15))
                        marks.append(a.marks(delta,walk=clip==0))
                        poses[b,16*clip+frame]=np.rint(delta*16).astype('<i2')
                torso = poses[b,:48,3:7,5:8].astype("f4")/16.
                core = a.mesh[3:7,5:8]+torso
                width = np.linalg.norm(core[:,0,-1]-core[:,0,0],axis=-1)
                height = np.linalg.norm(core[:,-1,0]-core[:,0,0],axis=-1)
                if np.any(abs(width-2*w/(SIDE-1))>.10) or np.any(abs(height-3*h/(SIDE-1))>.10):
                    raise ValueError(f"Torso stretched at heading {b} on actor {s}")
                row,col=divmod(b%64,8)
                palette[row*h:(row+1)*h,col*w:(col+1)*w]=(image[::-1]*255+.5).astype("u1")
                if b%64==63:
                    path=output/f"neutral-{s}-{b//64}.png"
                    save(path,palette)
                    mats[b//64]=author.artwork(path,f"Rysunki {s} | {b//64}")[0]
            if s==0 and front:
                chest=output/"toad-chest"/"0"
                for page in range(2):
                    palette.fill(0)
                    for bearing in project_bearings:
                        if bearing//64!=page:
                            continue
                        cell=bearing%64
                        img=bpy.data.images.load(str(chest/f"{bearing*4:03}.png"),check_existing=False)
                        img.colorspace_settings.name="Non-Color"
                        row,col=divmod(cell,8)
                        palette[row*h:(row+1)*h,col*w:(col+1)*w]=(silhouette(img)[::-1]*255+.5).astype("u1")
                        bpy.data.images.remove(img)
                    path=output/f"chest-neutral-{page}.png"
                    save(path,palette)
                    mats[page]=author.artwork(path,f"Tułów Ropuchy | {page}")[0]
            rg=poses.transpose(1,2,0,3,4).copy().view("u1").reshape(64*SIDE,128*SIDE,4)
            save(output/f"motion-{s}.png",rg)
            (output/f"support-{s}.bin").write_bytes(b"MRP2"+bytes((s,SIDE,128,64))+
                bytes(128*SIDE**2*4)+np.rint(np.array(marks)*16).astype("<i2").tobytes())
            if not motion_only:
                (output/f"walk-support-{s}.bin").write_bytes(struct.pack("<4sHH",b"MWS1",s,len(walk_marks))+
                    np.rint(np.array(walk_marks)*16).astype("<i2").tobytes())
            for b in project_bearings:
                paint=mats[b//64]
                if s==0 and toad and not front:
                    paint=author.artwork(output/"packed"/f"neutral-0-{b//64}.png","Tors Ropuchy i przednie łapy")[0]
                scene,torso=author.add_scene(s,b,paint,poses[b].astype("f4")/16.)
                if s==0 and toad:
                    toad.add_legs(scene,actors[b][0],poses[b]/16.,toad_paint,toad_keys,hind_dorsal)
                    if front:
                        toad.add_front_legs(scene,actors[b][0],poses[b]/16.,front_paint,front_keys,dorsal)
                        scene.render.fps=48
                if s==3:
                    keeper.add_arms(scene, actors[b][0], poses[b]/16., arm_paint, arm_keys, torso=torso)
                    keeper.add_legs(scene, actors[b][0], poses[b]/16., leg_paint, leg_keys)
                created.append(scene)
            results[s]=round(time.perf_counter()-since,3)
        bpy.data.libraries.write(str(project),set(created),compress=True,fake_user=True)
        return {"render_seconds":results,"total_seconds":round(time.perf_counter()-start,3),
                "walk_cels":0 if motion_only else len(results)*128*STEPS,
                "views":len(results)*512,"action_poses":len(results)*128*64}
    finally:
        gpu.state.depth_test_set(depth)
        gpu.state.blend_set(blend)
        gpu.state.viewport_set(*viewport)
