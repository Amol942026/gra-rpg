"""Prepare registered, editable 2D layers for the alpine field and the owl rig."""
import argparse
import io
from pathlib import Path
from xml.etree import ElementTree as ET
import zipfile

import numpy as np
from PIL import Image, ImageFilter


def cut(source, box):
    part = source.crop(box).convert("RGBA")
    bounds = part.getchannel("A").point(lambda a: 255 if a > 22 else 0).getbbox()
    if not bounds:
        raise ValueError(f"Empty painted cell at {box}")
    return part.crop(bounds)


def fit(image, width, height):
    ratio = min(width / image.width, height / image.height)
    target = (round(image.width * ratio), round(image.height * ratio))
    return image.convert("RGBa").resize(target, Image.Resampling.LANCZOS).convert("RGBA")


def ora(path, size, layers):
    root = ET.Element("image", w=str(size[0]), h=str(size[1]), version="0.0.3", name=path.stem)
    stack = ET.SubElement(root, "stack")
    with zipfile.ZipFile(path, "w") as archive:
        archive.writestr("mimetype", "image/openraster")
        for i, (name, image, x, y) in enumerate(reversed(layers)):
            file = f"data/layer{i}.png"
            stream = io.BytesIO()
            image.save(stream, "PNG")
            archive.writestr(file, stream.getvalue())
            ET.SubElement(stack, "layer", name=name, src=file, x=str(x), y=str(y),
                          visibility="visible", opacity="1.0", attrib={"composite-op":"svg:src-over"})
        archive.writestr("stack.xml", ET.tostring(root, encoding="utf-8"))


def scenery(folder):
    source = Image.open(folder / "scenery-master.png")
    names = ("Schronisko", "Kopuła", "Sosna", "Heliostat", "Łupek", "Brama")
    sizes = ((342,375),(350,391),(346,406),(200,251),(279,198),(345,347))
    layers = []
    for i, (name, size) in enumerate(zip(names, sizes)):
        col, row = i % 3, i // 3
        x, y = col * source.width // 3, row * source.height // 2
        part = cut(source, (x+3, y+3, x+source.width//3-3, y+source.height//2-3))
        sprite = fit(part, *size)
        px, py = 360*col+(360-sprite.width)//2, 460*row+417-sprite.height
        layers.append((name, sprite, px, py))
    ora(folder / "Obiekty.ora", (1080,920), layers)


def owl(folder):
    source = Image.open(folder / "owl-master.png")
    names = ("Pierś i porcelanowa maska", "Lewe skrzydło", "Skrzydła złożone", "Grzbiet")
    layers = []
    for i, name in enumerate(names):
        x, y = (i%2)*source.width//2, (i//2)*source.height//2
        # Exclude the layout rules between the four painted parts.
        part = cut(source, (x+12, y+12, x+source.width//2-12, y+source.height//2-12))
        image = fit(part, 480, 480)
        cell = Image.new("RGBA", (512,512))
        cell.alpha_composite(image,((512-image.width)//2, (512-image.height)//2))
        cell.save(folder / f"owl-{i}.png")
        layers.append((name, cell, 512*(i%2), 512*(i//2)))
    ora(folder / "Miedziana-Sowa.ora", (1024,1024), layers)


def pass_objects(folder):
    source = Image.open(folder / "przelecz-master.png")
    layers = [("Most linowy", source.crop((0, 78, 1536, 453)), 0, 0)]
    details = (("Kopiec szlakowy", (225, 161)), ("Jałowiec graniowy", (267, 156)),
               ("Południk astronomów", (181, 272)))
    for index, (name, dimensions) in enumerate(details):
        part = fit(cut(source, (512*index+2, 502, 512*(index+1)-2, 1024)), *dimensions)
        layers.append((name, part, index*360+(360-part.width)//2, 512+417-part.height))
    ora(folder / "Przelecz.ora", (1536, 1024), layers)


def mineral(source, output):
    # Opposite margins are sampled from the same material; crossfading only in
    # the outer quarters preserves the Schist's sharp central mineral strata.
    rgb = np.asarray(Image.open(source).convert("RGB").resize((768,768)), dtype=np.float32)
    for axis in (0,1):
        rgb = np.swapaxes(rgb, 0, axis)
        band = 96
        weight = (1-np.linspace(0,1,band,dtype=np.float32))[:,None,None]**2 * .5
        edge, opposite = rgb[:band].copy(), rgb[-band:][::-1].copy()
        rgb[:band] = edge*(1-weight)+opposite*weight
        rgb[-band:] = (opposite*(1-weight)+edge*weight)[::-1]
        rgb = np.swapaxes(rgb, 0, axis)
    Image.fromarray(rgb.round().astype(np.uint8)).save(output)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("folder", type=Path)
    args = parser.parse_args()
    scenery(args.folder)
    owl(args.folder)
    pass_objects(args.folder)
