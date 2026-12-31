"""Warstwy 2D Zarodnika. W Blenderze przez MCP wywołaj export(katalog, plansze).
Używa sześciu warstw RGBA z rozdzielonego projektu Krity. Zapisuje kolejne
widoki kapelusza, kory i twarzy oraz osobne warstwy kończyn w jednym atlasie.
"""
from pathlib import Path
import math
import bpy
import numpy as np

VIEWS, COLS, PITCH, CELL = 192, 14, 144, 140


def smooth(a, b, x):
    s = np.clip((x-a)/(b-a), 0, 1)
    return s*s*(3-2*s)


def plate(image):
    w, h = image.size
    raw = np.empty(h*w*4, np.float32)
    image.pixels.foreach_get(raw)
    out = raw.reshape(h, w, 4)[::-1].copy()
    if not image.is_float and image.colorspace_settings.name=='sRGB':
        c = out[:,:,:3]
        c[:] = np.where(c<=.04045, c/12.92, ((c+.055)/1.055)**2.4)
    return out


def fetch(art, x, y):
    h, w, _ = art.shape
    u, v = np.clip(x*(w-1), 0, w-1.01), np.clip(y*(h-1), 0, h-1.01)
    i, j = u.astype('i'), v.astype('i')
    dx, dy = (u-i)[..., None], (v-j)[..., None]
    return (art[j,i]*(1-dx)+art[j,i+1]*dx)*(1-dy)+(art[j+1,i]*(1-dx)+art[j+1,i+1]*dx)*dy


def view_baker(parts):
    # Wspólny kontur. Każdy punkt kory ma własne stałe miejsce wokół pnia.
    # Odcinki łączą się wyłącznie w wąskich szwach namalowanego materiału.
    y,x = (np.indices((CELL*2, CELL*2), dtype='f')+.5)/(2*CELL)
    x = (x-.5)*2
    radius = np.interp(y, [0,.013,.055,.12,.19,.25,.285,.32,.35,.37,.398,.43,.48,
                          .55,.66,.72,.79,.86,.92,.966,.985,1],
                         [.02,.17,.34,.53,.76,.875,.898,.893,.845,.76,.64,.65,.696,
                          .759,.814,.828,.78,.712,.58,.395,.27,.03])
    # Kotwice na rondzie, oczach i u podstawy korzeni. Odrębne małe
    # grzybki z boku nie mogą wyznaczać szerokości całego przekroju.
    level = [0,.03,.13,.245,.31,.38,.42,.49,.59,.72,.86,.93,.975,1]
    widths = [
        [.012,.128,.255,.393,.448,.346,.273,.295,.36,.404,.337,.252,.148,.019],
        [.012,.128,.254,.398,.46,.39,.31,.336,.39,.416,.341,.275,.155,.018],
        [.012,.136,.284,.401,.425,.348,.291,.29,.315,.374,.31,.232,.13,.021]]
    centers = [
        [.5,.5,.5,.49,.47,.389,.379,.377,.377,.42,.485,.5,.5,.5],
        [.49,.486,.488,.495,.5,.5,.5,.492,.49,.49,.48,.48,.49,.5],
        [.57,.567,.54,.504,.5,.52,.53,.53,.55,.55,.54,.53,.5,.5]]
    strips = [(np.interp(y,level,c),np.interp(y,level,r)) for c,r in zip(centers,widths)]

    def rotate(yaw):
        # Obrót płaskich pasów. Zmiana kierunku nie miesza klatek animacji.
        s = x/radius
        az = np.arcsin(np.clip(s,-1,1))
        lon = az-yaw
        a = np.arccos(np.clip(np.cos(lon),-1,1))
        front = np.sin(lon)*.94
        profile = np.sin(a-1.54)*.98
        rear = -np.sin(lon)*.94
        def strip(n, u):
            c,r = strips[n]
            px = c+np.clip(u,-.915,.915)*r
            sample = fetch(parts[n],px,y)
            bad = sample[:,:,3]<.85
            # Omijamy prześwity między kapeluszem, korzeniami i hubami.
            for k in (.86,.64,.32):
                if not bad.any():
                    break
                sample[bad]=fetch(parts[n],(c+(px-c)*k)[bad],y[bad])
                bad = sample[:,:,3]<.85
            return sample[:,:,:3]
        f = smooth(.84,1.03,a)[...,None]
        b = smooth(2.17,2.39,a)[...,None]
        rgb = (strip(0,front)*(1-f) + strip(2,profile)*f)*(1-b)+strip(1,rear)*b
        rim = .006*np.sin(lon*7+65*y)+.005*np.sin(15*lon-97*y)+.009*np.cos(196*y+lon)
        contour = (radius-abs(x)+rim)*CELL
        coverage = smooth(-.72,.72,contour)
        rgb *= (1-.28*smooth(.71,1.,abs(s))+.08*np.cos(az+1.15))[...,None]
        return np.dstack((rgb,coverage))
    return rotate,x,y


def export(directory, source):
    directory,source = Path(directory),Path(source)
    directory.mkdir(parents=True,exist_ok=False)
    scene = bpy.data.scenes.new("Zarodnik • obrót, podpora, wymach")
    bpy.context.window.scene = scene
    scene.render.fps = 60
    scene.frame_start,scene.frame_end = 0,VIEWS
    scene.render.resolution_x = scene.render.resolution_y = 768
    scene.render.film_transparent = True
    scene.render.image_settings.color_mode = 'RGBA'
    scene.view_settings.view_transform = 'Standard'
    cam = bpy.data.cameras.new("Widok 2D")
    cam.type,cam.ortho_scale='ORTHO',144
    scene.camera=bpy.data.objects.new(cam.name,cam)
    scene.collection.objects.link(scene.camera)
    scene.camera.location.z=100
    def bone(name,layer=None):
        obj = bpy.data.objects.new(name, None)
        scene.collection.objects.link(obj)
        if layer is not None:
            obj.empty_display_type='IMAGE'
            obj.data=layers[layer]
        return obj
    layers = [bpy.data.images.load(str(source/('part%d.png'%i))) for i in range(6)]
    for image in layers:
        image.pack()
    parts = [plate(im) for im in layers]
    root = bone("Kierunek, kołysanie i przeniesienie ciężaru")
    body = bone("Kapelusz i pień",0)
    body.empty_display_size=71
    hands = [bone("Ręka "+s,3) for s in ("P","L")]
    legs = [bone("Stopa "+s,4) for s in ("P","L")]
    spores = bone("Owocniki",5)
    spores.empty_display_size=19
    def place(obj,frame,x,y,z,angle,size):
        obj.location = (x,y,z)
        obj.rotation_euler.z = math.radians(angle)
        obj.empty_display_size=size
        for path in ("location","rotation_euler"):
            obj.keyframe_insert(data_path=path,frame=frame)
    for i in range(VIEWS+1):
        a=i*math.tau/VIEWS
        t=a*4
        fx,fz=math.sin(a),math.cos(a)
        root['azymut']=a
        root.keyframe_insert(data_path='["azymut"]',frame=i)
        place(body,i,1.35*fz*math.sin(t),8-1.85*math.cos(2*t),3,-2.8*fz*math.sin(t),71)
        place(spores,i,20*fx+7*fz,3+9*fz,3+fz*2,12*fx,19)
        for j,k in enumerate((-1,1)):
            swing=k*math.sin(t)
            place(legs[j],i,k*11*fz+fx*swing*10,-31+6*max(0,k*math.cos(t))+.52*(k*11*fx-fz*swing*10),0,8*swing,33)
            place(hands[j],i,k*28*fz-fx*13*swing,-10+12*k*fx,3-k*fx,14*swing,44)
    rotate,x,y = view_baker(parts)
    atlas = np.zeros((PITCH*COLS,PITCH*COLS,4),dtype='f')
    for i in range(VIEWS+3):
        if i<VIEWS:
            scene.frame_set(i)
            pixels = rotate(root['azymut'])
        else:
            pixels = fetch(parts[i-VIEWS+3],.5+.5*x,y)
        alpha=pixels[:,:,3:]
        pixels[:,:,:3] *= alpha
        draw = pixels.reshape(CELL,2,CELL,2,4).mean(axis=(1,3))
        u,v=(i%COLS)*PITCH+2,(i//COLS)*PITCH+2
        atlas[v:v+CELL,u:u+CELL] = draw
    tex=bpy.data.images.new('Zarodnik • kierunki i części',width=atlas.shape[1],height=atlas.shape[0],alpha=True,float_buffer=True)
    tex.alpha_mode='PREMUL'
    tex.pixels.foreach_set(atlas[::-1].ravel())
    tex.update()
    tex.save_render(str(directory/'zarodnik.png'),scene=scene)
    scene.frame_set(0)
    bpy.data.images.remove(tex)
    bpy.ops.wm.save_as_mainfile(filepath=str(directory/'Zarodnik.blend'))
    print("Zapisano", VIEWS, "kierunków i 3 warstwy kończyn i zarodników")
