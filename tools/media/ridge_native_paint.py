"""Register the two alpine turnarounds, the masonry and its ice in editable Krita atlases."""
from pathlib import Path
import argparse
import json
import zipfile

import numpy as np
from PIL import Image, ImageFilter, ImageOps

from eclipse_ridge_art import ora
from krita_mcp_client import KritaMCP, start_krita_if_needed
from game_import import import_pack
from asset_tools import sha


def matte(image, white=False):
    a = np.asarray(image.convert("RGBA")).copy()
    if white:
        # The painter supplied a partially opaque white studio matte for the ibex.
        # Recover coverage at pale fur tips before resizing against transparent black.
        rgb = a[:, :, :3].astype(float)
        coverage = np.clip((248.0 - rgb.min(axis=2)) / 22.0, 0, 1)
        rgb = (rgb - (1-coverage[:, :, None])*249) / np.maximum(.01, coverage[:, :, None])
        a[:, :, :3] = np.clip(rgb, 0, 255).astype('uint8')
        a[:, :, 3] = np.rint(coverage*255)
    else:
        a[:, :, 3] = np.clip((a[:, :, 3].astype(float)-14)*255/234, 0, 255)
    layer = Image.fromarray(a)
    box = layer.getchannel("A").getbbox()
    if not box:
        raise ValueError("Empty cutout")
    return layer.crop(box)


def sized(im, w, h):
    s = min(w/im.width, h/im.height)
    return im.convert("RGBa").resize((round(s*im.width),round(s*im.height)),Image.Resampling.LANCZOS).convert("RGBA")


def turnaround(folder, stem, goat):
    original = Image.open(folder/(stem+"-master.png"))
    assert original.size == (1536,1024)
    boundaries = (0,505,989,1536) if goat else (0,510,1020,1536)
    names = ("Przód", "Trzy czwarte z przodu", "Profil", "Trzy czwarte z tyłu", "Tył", "Upadek")
    layers = []
    for i, name in enumerate(names):
        x,y = i%3,i//3
        part = matte(original.crop((boundaries[x],y*512,boundaries[x+1],(y+1)*512)),goat)
        limit = (182,166) if goat else (180,135)
        if i==5: limit = (183,82 if goat else 143)
        part = sized(part,*limit)
        # The scale and ground anchor are fixed for every view and its reflection.
        px = x*192+(192-part.width)//2
        py = y*192+(181-part.height if goat or i==5 else 154-part.height)
        layers.append((name,part,px,py))
    return (576,384),layers


def masonry(folder, detail):
    original = Image.open(folder/"schody-master.png")
    cols=(0,round(original.width*.232),round(original.width*.683),original.width)
    layers=[]
    for i,name in enumerate(("Słup z gwiazdą","Zapora lodowa","Niższa kra")):
        part=matte(original.crop((cols[i],0,cols[i+1],original.height)))
        part=sized(part,244,238)
        layers.append((name,part,i*256+(256-part.width)//2,248-part.height))
    # Photograph-like microdetail stays on the stone surfaces only. Tonal range
    # here leaves room for distinct lit nosings, tread tops and darker risers.
    rock=Image.open(detail).convert("L").resize((256,256),Image.Resampling.LANCZOS)
    tile=ImageOps.colorize(rock,(72,76,80),(193,192,185)).convert("RGBA")
    layers.append(("Łupek na stopniach",tile,768,0))
    return (1024,256),layers


def stair_flight(folder, detail):
    painting = sized(matte(Image.open(folder/"bieg-schodow-master.png")), 1532, 410)
    colors = np.asarray(painting)
    w, h = painting.size
    # Keep the worn stone and the mineral frost independently editable in Krita.
    rock = ImageOps.fit(Image.open(detail).convert("L"), (w, h))
    grain = np.asarray(rock, dtype=float)-np.asarray(rock.filter(ImageFilter.GaussianBlur(2)), dtype=float)
    light = colors[:,:,:3].mean(axis=2)
    coverage = np.clip((light-70)/110, 0, 1)*np.clip(grain, 0, 40)*(colors[:,:,3]>235)
    frost = Image.new("RGBA", (w,h), (204,215,222,0))
    frost.putalpha(Image.fromarray(np.uint8(coverage)))
    return (w+4,h+4),[("Bieg z trzema podestami",painting,2,2),("Szron na krawędziach łupku",frost,2,2)]


def main(folder,run,detail,flight=False):
    start_krita_if_needed()
    files=[]
    if flight:
        pack="gran-schody-astronomow"
        assets=[("schodnia","Bieg Schodów Astronomów","stopnie, gwiezdne podesty i rumosz",stair_flight(folder,detail))]
    else:
        pack="gran-bestie-i-schody"
        assets=[("koziorog","Kozioróg łupkowy","przeciwnik",turnaround(folder,"koziorog",True)),
                ("cma","Ćma zaćmieniowa","przeciwnik",turnaround(folder,"cma",False)),
                ("schody","Schody Astronomów","słupy i lód",masonry(folder,detail))]
    with KritaMCP(run/("krita-schodnia" if flight else "krita")) as client:
        for stem,title,role,spec in assets:
            size,layers=spec
            source=folder/(stem+".ora")
            kra=folder/(stem+".kra")
            png=folder/(stem+".png")
            ora(source,size,layers)
            doc=client.call("krita_document",action="open",path=str(source))["affected_document_id"]
            state=client.call("krita_state",document_id=doc)
            if len(state["layers"])!=len(layers):
                raise ValueError(f"{title}: missing layers")
            client.call("krita_save_export",document_id=doc,kra_path=str(kra),png_path=str(png),overwrite=False)
            client.call("krita_preview",document_id=doc,max_width=400 if flight else 700,max_height=480)
            with zipfile.ZipFile(kra) as archive:
                assert archive.testzip() is None and "maindoc.xml" in archive.namelist()
            with Image.open(png) as result:
                assert result.size==size and result.convert("RGBA").getchannel("A").getextrema()==(0,255)
            files.append(dict(path=png.name,source=str(png),role=role,sha256=sha(png)))
    manifest=run/("stair-flight-manifest.json" if flight else "asset-manifest.json")
    manifest.write_text(json.dumps(dict(id=pack,files=files,provenance={
        "art":"Oryginalne plansze GPT Image i warstwowa Krita", "masonry":"Lokalny ComfyUI, realesr-general-x4v3",
        "motion":"Blender, płaskie siatki deformacji i krzywe animacji", "masters":str(folder)
    }),ensure_ascii=False,indent=2),encoding="utf-8")
    import_pack(manifest)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ("folder","run","detail"): parser.add_argument(name,type=Path)
    parser.add_argument("--stair-flight",action="store_true",help="Import the painted flight after the ice and pillars.")
    args=parser.parse_args()
    main(args.folder,args.run,args.detail,args.stair_flight)
