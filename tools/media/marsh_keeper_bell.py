"""Paint a bronze bell as stacked 2D layers and bake its opening angles."""
from argparse import ArgumentParser
from io import BytesIO
from pathlib import Path
from xml.etree.ElementTree import Element, SubElement, tostring
from zipfile import ZipFile

import numpy as np
from PIL import Image
from scipy import ndimage as ndi


CELL = (36, 42)
COLUMNS, ROWS = 8, 4
DENSITY = 2
SAMPLES = 4
LAYERS = ("Korpus i zawieszenie", "Masywna krawędź", "Wnętrze dzwonu", "Serce dzwonu")
HIGHLIGHT = Path(__file__).resolve().parents[2]/"art/creatures/marsh-turn/keeper-bell-highlight.png"


def soft_edge(distance):
    return np.clip(.5 + distance*SAMPLES, 0, 1)


def paint_layers(source, opening):
    y, x = (np.indices((CELL[1]*SAMPLES,CELL[0]*SAMPLES), dtype="f4")+.5)/SAMPLES
    x -= 18.
    a = source[..., 3]
    _, nearest = ndi.distance_transform_edt(a < 95, return_indices=True)
    old = source.astype("f4")[tuple(nearest)]
    old = (old[..., :3]*255/np.maximum(old[..., 3:4],1)) @ np.float32((.21,.72,.07))
    texture = ndi.map_coordinates(old-ndi.gaussian_filter(old,1.5), (y,x+18), order=1)
    texture = np.clip(texture, -16, 16)

    def ellipse(at_x, at_y, rx, ry):
        return (1-np.hypot((x-at_x)/rx,(y-at_y)/ry))*min(rx,ry)

    def layer(color, coverage):
        rgba = np.dstack((np.broadcast_to(color,(*y.shape,3)),255*coverage))
        return Image.fromarray(np.clip(np.rint(rgba),0,255).astype("u1")).resize(
            (CELL[0]*DENSITY,CELL[1]*DENSITY),Image.Resampling.LANCZOS)

    # The crown, waist and flare are separate arcs in the painted wall.
    radius = np.interp(y,(9,11,14,17,22,26,29,31),(3.7,7.2,8.8,8.5,9.1,11.1,13.1,14.2))
    crown = 9.0+.54*(x/6.)**2
    wall = soft_edge(np.minimum(radius-abs(x),np.minimum(y-crown,31.-y)))
    hook = soft_edge(ellipse(0.,7.7,4.0,4.1))
    hook *= 1-soft_edge(ellipse(.10,6.85,1.40,1.63))
    across = np.clip(x/radius,-1,1)
    shoulder = np.exp(-((y-13.4+.35*across)/2.2)**2)
    round_light = np.exp(-((across+.43)/.49)**2)
    reflected = np.exp(-((across-.82)/.18)**2)
    arcs = y-.14*x*x/radius
    gold = 26*np.exp(-((arcs-15.1)/.49)**2)+32*np.exp(-((arcs-26.5)/.63)**2)
    bronze = np.array((45.,56.,48.))+round_light[...,None]*np.array((58.,54.,30.))
    bronze += (shoulder*(.33+.67*round_light))[...,None]*np.array((35.,31.,18.))
    bronze += reflected[...,None]*np.array((11.,15.,11.))
    bronze += (gold*(.45+.55*round_light)+texture*.76)[...,None]*np.array((1.20,1.,.66))
    bronze -= np.exp(-((arcs-27.8)/.55)**2)[...,None]*np.array((15.,14.,11.))
    hook_color = np.array((76.,75.,49.))+np.clip((1.4-x)*7,0,43)[...,None]
    body = layer(np.where(wall[...,None]>.15,bronze,hook_color),np.maximum(wall,hook))

    center = 30.5-.8*(opening-.5)
    r = 2.45+4.55*opening
    rim_distance = ellipse(0.,center,14.15,r)
    bevel = np.exp(-((rim_distance-.35)/.70)**2)
    shine = np.exp(-((x+5.5)/8.)**2)
    front = np.clip(.5+(y-center)/r,0,1)
    lip = np.array((63.,61.,42.))+shine[...,None]*np.array((32.,25.,9.))
    lip += (front*bevel*(.36+.64*shine))[...,None]*np.array((83.,70.,39.))
    lip += texture[...,None]*.35
    rim = layer(lip,soft_edge(rim_distance))

    # The inner back wall catches a little light, deepening into the bowl.
    inner = ellipse(0.,center-.18,11.95,max(1.0,r-1.19))
    back = np.clip(.5-(y-center)/max(1.,r-1.19),0,1)
    inside = np.array((20.,24.,21.))+back[...,None]*(.46+.54*shine[...,None])*np.array((40.,38.,22.))
    inside += texture[...,None]*.16
    cavity = layer(inside,soft_edge(inner))

    height = .68+1.10*opening
    clapper_y = center+.13*r
    clapper = soft_edge(ellipse(.85,clapper_y,1.5,height))*soft_edge(inner-.27)
    metal = np.array((56.,52.,37.))+np.exp(-((x+.05)/.8)**2-((y-clapper_y+.65)/1.4)**2)[...,None]*np.array((64.,54.,30.))
    heart = layer(metal,clapper)
    return body,rim,cavity,heart


def flatten(layers):
    canvas = Image.new("RGBA", layers[0].size)
    for layer in layers:
        canvas.alpha_composite(layer)
    return canvas


def bake(source):
    width,height = (d*DENSITY for d in CELL)
    atlas = Image.new("RGBA",(width*COLUMNS,height*ROWS))
    highlight = Image.open(HIGHLIGHT).convert("RGBA")
    for i in range(COLUMNS*ROWS):
        body, *lower = paint_layers(source,i/(COLUMNS*ROWS-1))
        cell = np.asarray(flatten((body,highlight,*lower))).copy()
        cell[..., 3][cell[..., 3]<8] = 0
        # The game's shader adds bronze over the cloak in premultiplied alpha.
        cell[..., :3] = np.rint(cell[..., :3].astype("f4")*cell[..., 3:4]/255).astype("u1")
        atlas.paste(Image.fromarray(cell),((i%COLUMNS)*width,(i//COLUMNS)*height))
    return atlas


def save_master(layers, path):
    root = Element("image", w=str(layers[0].width), h=str(layers[0].height))
    stack = SubElement(root, "stack")
    with ZipFile(path,"w") as ora:
        ora.writestr("mimetype","image/openraster")
        def write_png(name, image):
            buffer = BytesIO()
            image.save(buffer,format="PNG")
            ora.writestr(name,buffer.getvalue())
        for i,(name,layer) in enumerate(reversed(list(zip(LAYERS,layers)))):
            source = f"data/{i}.png"
            SubElement(stack,"layer",name=name,src=source,x="0",y="0",opacity="1.0",
                       visibility="visible",attrib={"composite-op":"svg:src-over"})
            write_png(source,layer)
        ora.writestr("stack.xml",tostring(root,encoding="utf-8"))
        write_png("mergedimage.png",flatten(layers))


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("atlas", type=Path)
    parser.add_argument("--master", type=Path)
    args = parser.parse_args()
    source = np.asarray(Image.open(args.source).convert("RGBA"))
    bake(source).save(args.atlas)
    if args.master:
        save_master(paint_layers(source,.55),args.master)
