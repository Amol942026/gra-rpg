"""Re-register the original ridge paintings and prepare editable Krita layers."""
import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

from eclipse_ridge_art import ora


def contact(image, anchor, threshold):
    """Keep the contact under the lowest opaque stone/root in each column."""
    alpha = np.asarray(image.getchannel("A"))
    solid = alpha > 107
    available = solid.any(axis=0)
    bottom = image.height - 1 - np.argmax(solid[::-1], axis=0)
    weight = available * np.clip((bottom - threshold) / 17, 0, 1)
    y = np.arange(112)[:, None] - 44
    offset = y - (bottom - anchor)
    tight = np.exp(-.5 * ((offset + 2.5) / 3.3) ** 2) * weight
    broad = np.exp(-.5 * ((offset + 6) / 8) ** 2) * weight
    def softened(values, radius):
        mask = Image.new("L", (360,112))
        mask.paste(Image.fromarray(np.uint8(255 * values)), ((360-image.width)//2,0))
        return np.asarray(mask.filter(ImageFilter.GaussianBlur(radius))) / 255.
    # Diffuse reflected skylight outside the contact, tight occlusion under the lip.
    opacity = .54*softened(tight,1.3) + .39*softened(broad,6)
    result = Image.new("RGBA", (360,112), (22,28,33,0))
    result.putalpha(Image.fromarray(np.uint8(opacity*255)))
    return result


def make(repo, directory, enlarged):
    art = repo / "assets/media/gran-zacmienia"
    passed = Image.open(art/"przelecz.png").convert("RGBA")
    bush = passed.crop((360,512,720,972))
    dial = passed.crop((720,512,1080,972))
    # The last branch was cut at a source-sheet boundary and scaled with the
    # instrument on the next tile. Its two hard edges have matching twig rows.
    tip = dial.crop((89,297,146,389))
    tip = tip.convert("RGBa").resize((68,110), Image.Resampling.LANCZOS).convert("RGBA")
    whole = Image.new("RGBA",(380,460))
    whole.alpha_composite(bush)
    whole.alpha_composite(tip,(297,282))
    shrub = Image.new("RGBA",(360,460))
    trimmed = whole.crop((60,248,367,422)).convert("RGBa").resize((275,156),Image.Resampling.LANCZOS).convert("RGBA")
    shrub.alpha_composite(trimmed,(85,261))
    dial_tile = Image.new("RGBA",(360,460))
    dial_tile.alpha_composite(dial.crop((148,238,280,423)),(113,238))
    ora(directory/"Przyziemie.ora",(720,460),[
        ("Jałowiec z dołączoną gałęzią",shrub,0,0),("Południk na osi cokołu",dial_tile,360,0)])

    hut = Image.open(art/"obiekty.png").crop((0,0,360,460))
    large = Image.open(enlarged).convert("RGB").resize((708,680),Image.Resampling.LANCZOS)
    # The painting supplies fine structure; the original matte keeps every beam and finial registered.
    large.putalpha(hut.crop((3,83,357,423)).getchannel("A").resize(large.size,Image.Resampling.LANCZOS))
    ora(directory/"Schronisko.ora",(720,920),[("Gonty, belki i kamienna podmurówka",large,6,166)])
    chest = Image.open(art/"skrzynia.png").crop((0,0,256,256))
    sources = [("Schronisko",hut,373,367),("Jałowiec",shrub,390,387),
               ("Cokół południka",dial_tile,395,387),("Skrzynia",chest,170,182)]
    ora(directory/"Styk-ze-skala.ora",(1440,112),[
        (name,contact(im,anchor,threshold),i*360,0) for i,(name,im,anchor,threshold) in enumerate(sources)])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory",type=Path)
    parser.add_argument("enlarged",type=Path)
    args = parser.parse_args()
    make(Path(__file__).resolve().parents[2],args.directory,args.enlarged)
