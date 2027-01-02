"""Fit two separate coat studies to the same padded 2D flank charts."""
from pathlib import Path
import sys
from PIL import Image
from game_import import import_pack
from asset_tools import sha, write_json

def pack(folder):
    source = folder/'siersc-krita.png'
    image=Image.open(source).convert('RGBA')
    atlas=Image.new('RGBA',(1024,512))
    assert abs(image.width-2*image.height)<=2
    for side in range(2):
        x=side*image.width//2
        flank=image.crop((x+4,0,x+image.width//2-4,image.height))
        atlas.paste(flank.resize((512,512),Image.Resampling.LANCZOS),(side*512,0))
    dest=folder/'pelts.png'
    atlas.save(dest)
    pack=dict(id='podszerstek',files=[dict(path=dest.name,source=str(dest),sha256=sha(dest),role='Wolf and boar flank materials')],
              provenance=dict(concept='Original Emberfall pelts. GPT Image, ComfyUI RealESRGAN_x2plus and Krita.',
              source_hash=sha(source), master=sha(folder/'siersc.png'), project=sha(folder/'siersc.kra'),
              assembly='tools/media/pelt_layers.py'))
    write_json(folder/'pelts-manifest.json',pack)
    import_pack(folder/'pelts-manifest.json')

if __name__ == '__main__':
    assert '--no-audio' in sys.argv
    pack(Path(sys.argv[1]))
