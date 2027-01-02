"""Pack the four Krita drawings into padded, stable cells for the ridge."""
from pathlib import Path
import sys
from PIL import Image
from game_import import import_pack
from asset_tools import sha, write_json

def pack(folder):
    source = folder / 'zaspy-krita.png'
    image = Image.open(source).convert('RGBA')
    # Preserve the master's anti-aliased coverage once after detail compositing.
    image.putalpha(Image.open(folder/'zaspy.png').getchannel('A'))
    width, height = image.width//2, image.height//2
    atlas = Image.new('RGBA',(1024,512))
    for index in range(4):
        x, y = index%2, index//2
        cell = image.crop((x*width,y*height,(x+1)*width,(y+1)*height))
        cell = cell.crop(cell.getchannel('A').point(lambda a: 255 if a>4 else 0).getbbox())
        assert cell.width>.82*width and cell.height>.31*height
        cell.thumbnail((492,236),Image.Resampling.LANCZOS)
        atlas.paste(cell,(512*x+256-cell.width//2,256*y+128-cell.height//2))
    dest=folder/'drifts.png'
    atlas.save(dest)
    pack=dict(id='zaspy', files=[dict(path=dest.name,source=str(dest),sha256=sha(dest),
              role='Wind-carved snowdrifts on high shelves of Eclipse Ridge')],
              provenance=dict(concept='Original Emberfall snowdrifts, GPT Image, ComfyUI RealESRGAN_x2plus and Krita.',
              source_hash=sha(source), master=sha(folder/'zaspy.png'), project=sha(folder/'zaspy.kra'),
              assembly='tools/media/ridge_snow_layers.py'))
    write_json(folder/'manifest.json',pack)
    import_pack(folder/'manifest.json')

if __name__ == '__main__':
    assert '--no-audio' in sys.argv
    pack(Path(sys.argv[1]))
