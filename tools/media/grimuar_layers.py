"""Pack the four Krita drawings into padded, stable cells for UI and rig."""
from pathlib import Path
import sys
from PIL import Image
from game_import import import_pack
from asset_tools import sha, write_json

def pack(folder):
    source = folder / 'grimuar-krita.png'
    image = Image.open(source).convert('RGBA')
    # Preserve the master's anti-aliased coverage once after detail compositing.
    image.putalpha(Image.open(folder/'grimuar.png').getchannel('A'))
    width, height = image.width//2, image.height//2
    atlas = Image.new('RGBA',(512,512))
    for index in range(4):
        x, y = index%2, index//2
        cell = image.crop((x*width,y*height,(x+1)*width,(y+1)*height))
        cell = cell.crop(cell.getchannel('A').point(lambda a: 255 if a>90 else 0).getbbox())
        assert cell.width>.87*width and cell.height>.64*height
        cell.thumbnail((232,232),Image.Resampling.LANCZOS)
        atlas.paste(cell,(256*x+128-cell.width//2,256*y+128-cell.height//2))
    dest=folder/'codices.png'
    atlas.save(dest)
    pack=dict(id='grimuar', files=[dict(path=dest.name,source=str(dest),sha256=sha(dest),
              role='Open spellbooks in inventory, item selection, shop and off-hand')],
              provenance=dict(concept='Original Emberfall spellbooks, GPT Image, ComfyUI RealESRGAN_x2plus and Krita.',
              source_hash=sha(source), master=sha(folder/'grimuar.png'), project=sha(folder/'grimuar.kra'),
              assembly='tools/media/grimuar_layers.py'))
    write_json(folder/'manifest.json',pack)
    import_pack(folder/'manifest.json')

if __name__ == '__main__':
    assert '--no-audio' in sys.argv
    pack(Path(sys.argv[1]))
