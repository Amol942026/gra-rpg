"""Blender 5.3, isolated 2D scene. Run with ROOT (repo) and OUT (new local directory).
Bake the original painted lid sections on keyed hinges. No meshes, lights or 3D assets.
Two separate bases keep quick looting independent of the hinge, including on the last frame.
"""
from pathlib import Path
from time import perf_counter
import bpy
import numpy as np

start = perf_counter()
out = Path(OUT)
out.mkdir(parents=True, exist_ok=False)
scene = bpy.data.scenes.new("Emberfall · skrzynie i kapliczki")
bpy.context.window.scene = scene
scene.frame_start, scene.frame_end, scene.render.fps = 0, 90, 60

def channel(name, keys):
    control = bpy.data.objects.new(name, None)
    scene.collection.objects.link(control)
    for frame, value in keys:
        control["phase"] = float(value)
        control.keyframe_insert(data_path='["phase"]', frame=frame)
    animation = control.animation_data
    curves = animation.action.layers[0].strips[0].channelbag(animation.action_slot).fcurves
    curve = curves[0]
    for key in curve.keyframe_points:
        key.interpolation = 'BEZIER'
        key.handle_left_type = key.handle_right_type = 'AUTO_CLAMPED'
    curve.update()
    return curve.evaluate

# Latch, hinge, wooden stop and settling. See interaction_sfx.arrange_interaction.
angle = channel("Wieko · obrót", [(0,0),(6,0),(10,.045),(18,.34),(32,.84),(43,1.027),(46,.992),(48,1)])
shine = channel("Błysk · skarb", [(0,0),(12,0),(23,.5),(34,1),(42,.45),(48,0)])
burst = channel("Kapliczka · rozbłysk", [(0,0),(7,.78),(13,1),(21,.85),(43,.65),(66,.38),(90,0)])
rise = channel("Kapliczka · wzlot", [(0,0),(9,.1),(25,.48),(48,.8),(90,1)])
for name, frame in [('Zamek',0),('Zawias',8),('Oparcie',43),('Zatrzymanie',48),('Zanik',90)]:
    scene.timeline_markers.new(name, frame=frame)
scene.frame_set(0)
with (out/'interaction_motion.hpp').open('w', encoding='utf-8', newline='\n') as f:
    f.write('#pragma once\n// Blender 5.3 · tools/media/field_interactions_blender.py · 60 Hz\nnamespace interaction_motion {\n')
    for name, curve, end in [('Shine',shine,48),('Burst',burst,90),('Rise',rise,90)]:
        f.write('inline constexpr float '+name+'[]={\n')
        for i in range(0,end+1,12):
            f.write(' '+','.join('%.5ff'%curve(n) for n in range(i,min(end+1,i+12)))+',\n')
        f.write('};\n')
    f.write('''template<size_t N> inline float sample(const float (&keys)[N],float seconds){
 const float t=std::clamp(seconds*60.f,0.f,float(N-1));
 const int i=std::min(int(t),int(N)-2);
 return keys[i]+(keys[i+1]-keys[i])*(t-i);
}
}
''')

def read(path):
    img = bpy.data.images.load(str(Path(ROOT)/'assets'/path), check_existing=False)
    img.alpha_mode = 'STRAIGHT'
    w, h = img.size
    data = np.empty(w*h*4, np.float32)
    img.pixels.foreach_get(data)
    rgba = data.reshape(h,w,4)[::-1].copy()
    rgba[:,:,:3] *= rgba[:,:,3:]
    img.pack()
    img.use_fake_user = True
    return rgba

main = read('sprites/treasure-chests.png')
rows = [*np.split(main,3), read('media/mokradla-osada/osada.png')[920:1176,360:1128],
        read('media/gran-zacmienia/skrzynia.png')]
# Near hinge, strap at the lip, crown, far lip, rear slope, optional lining Y.
# Each painting has its own anchors. Project the corner along a curved path,
# separately hinging the end cap, outer planks and revealed underside.
poses = [
    ((32,139, 95,164, 63,91, 224,126), (39,138, 85,101, 57,50, 212,65), -.284,None),
    ((34,138, 87,163, 60,100, 214,125), (40,137, 79,102, 54,51, 202,66), -.288,None),
    ((31,135, 89,162, 58,94, 218,124), (40,136, 79,99, 55,50, 202,64), -.284,None),
    ((36,106, 81,133, 52,72, 218,105), (49,110, 82,74, 62,40, 209,51), -.174,None),
    ((35,104, 93,149, 46,81, 219,105), (41,106, 73,65, 53,47, 205,27), -.30,43),
]
S, SS = 136, 2
Y,X = (np.indices((S*SS,S*SS),dtype='f')+.5)*(256/(S*SS))
def sample(src,x,y):
    # Bilinear premultiplied sampling, so transparent fringes never darken the rim.
    x,y = np.clip(x-.5,0,254.999),np.clip(y-.5,0,254.999)
    i,j = x.astype('i'),y.astype('i')
    f,g = (x-i)[...,None],(y-j)[...,None]
    return (src[j,i]*(1-f)+src[j,i+1]*f)*(1-g)+(src[j+1,i]*(1-f)+src[j+1,i+1]*f)*g

def project(p, q):
    hx,hy,fx,fy,cx,cy,rx,ry = p
    # Inverse coordinates for the end cap and the front. Both share the
    # crown-to-lip edge. The inside face emerges only after passing edge-on.
    def basis(bx,by,dx,dy):
        det = bx*dy-by*dx
        if abs(det)<.01: det = .01
        return (((X-fx)*dy-(Y-fy)*dx)/det, ((Y-fy)*bx-(X-fx)*by)/det)
    u,v = basis(rx-fx,ry-fy,cx-fx,cy-fy)
    a,b = basis(hx-fx,hy-fy,cx-fx,cy-fy)
    side = u<0
    a,b = np.where(side,a,0),np.where(side,b,v)
    u = np.where(side,0,u)
    h,k,x,y,c,d,r,s = q
    return x+(h-x)*a+(c-x)*b+(r-x)*u, y+(k-y)*a+(d-y)*b+(s-y)*u, b>=0

def animate(closed,opened,p0,p1,slope,t,lining_y):
    theta = t*1.14
    w = np.sin(theta)/np.sin(1.14)
    p = p0*(1-w)+p1*w
    # The forward edge first swings out and clears the lock, then draws back.
    p[[2,6]] += 7*np.sin(np.pi*t)
    p[4] -= 4*np.sin(np.pi*t)
    x,y,top = project(p,p0)
    front = sample(closed,x,y)
    hx,hy,fx,fy,_,_,rx,ry = p
    # Fixed hinge, foreshortened underside between the two rails.
    depth = fy-hy-(fx-hx)*slope
    z = ((Y-hy)-(X-hx)*slope)/min(depth,-.01)
    h,k,u,v,_,_,r,s = p1
    dx = (X-hx-z*(fx-hx))*(r-u)/(rx-fx)
    # The ridge source was clipped at its top. Keep the entire crown in
    # frame and sample its lining from the original, wider opening.
    inner_y = v if lining_y is None else lining_y
    inside = sample(opened,h+z*(u-h)+dx,k+z*(inner_y-k)+dx*slope)
    inside *= ((z>=-.035)&(z<=1.05)&(dx>=-2)&(depth<0))[...,None]
    lid = np.where(top[...,None],front,inside)
    lid[(Y>hy+(X-hx)*slope+np.maximum(depth,0)+2)|(Y>hy+2)&(X<hx)] = 0
    return lid

sheet = np.zeros((15*S,14*S,4),np.float32)
def put(index,rgba):
    row,col = divmod(index,14)
    pixels = rgba.reshape(S,SS,S,SS,4).mean(axis=(1,3))
    # Compensate for the game's final bilinear pass in the interior.
    # A single kernel for every pose keeps grain and brass detail coherent.
    mid = pixels[1:-1,1:-1]
    neighbors = (pixels[:-2,1:-1]+pixels[2:,1:-1]+pixels[1:-1,:-2]+pixels[1:-1,2:])*.25
    amount = 1.15*np.clip((neighbors[:,:,3:]-0.85)/.15,0,1)*mid[:,:,3:]
    detail = (mid[:,:,:3]-neighbors[:,:,:3])*amount
    bound = mid[:,:,:3]*.75
    mid[:,:,:3] += np.clip(detail,-bound,bound)
    sheet[row*S:(row+1)*S,col*S:(col+1)*S] = pixels

for i,(row,(closed,opened,slope,lining)) in enumerate(zip(rows,poses)):
    c,o,e = np.split(row,3,axis=1)
    p0,p1 = np.array(closed,'f'),np.array(opened,'f')
    for n,src in enumerate((o,e)):
        base = sample(src,X,Y)
        base[Y < p1[1]+(X-p1[0])*slope-1] = 0
        put(i*42+n,base)
    for n in range(40):
        put(i*42+2+n,animate(c,o,p0,p1,slope,angle(n+7),lining))

sheet[:,:,:3] /= np.maximum(sheet[:,:,3:],.00001)
cells = sheet[:,:,3].reshape(15,S,14,S)
assert max(cells[:,[0,-1]].max(),cells[:,:,:,[0,-1]].max()) < .02, "atlas bleed"
target = bpy.data.images.new("Wieka · 60 Hz",width=sheet.shape[1],height=sheet.shape[0],alpha=True)
target.alpha_mode = 'STRAIGHT'
target.pixels.foreach_set(np.ascontiguousarray(sheet[::-1]).ravel())
target.filepath_raw = str(out/'chest-hinges.png')
target.file_format = 'PNG'
target.save()
target.pack()
target.use_fake_user=True
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Interakcje.blend'),compress=True)
print("render",round(perf_counter()-start,3),"seconds",target.size[:],out)

