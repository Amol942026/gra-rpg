"""Pack the Krita master into opaque joint overlaps and fixed size RGBA cells."""
from pathlib import Path
import sys
from PIL import Image, ImageChops, ImageDraw
from game_import import import_pack
from asset_tools import sha, write_json

def pack(folder):
    source = folder / 'samir-krita.png'
    image = Image.open(source).convert('RGBA')
    assert image.size == (1536, 1024)
    # Keep a single copy of the contour coverage after the detail layer.
    alpha = Image.open(folder / 'samir.png').getchannel('A')
    image.putalpha(alpha)
    def plate(name, polygon):
        mask = Image.new('L', image.size)
        ImageDraw.Draw(mask).polygon(polygon, fill=255)
        part = image.copy()
        part.putalpha(ImageChops.multiply(alpha, mask))
        part = part.crop((864, 0, 1536, 1020)).resize((224,340), Image.Resampling.LANCZOS)
        part.save(folder / (name + '.png'))
        return part

    # Paired cuts share some cloth inside the scarf, tunic and boots.
    layers = [
        plate('podstawa', [(880,807),(1293,807),(1300,745),(1536,745),(1536,1024),(880,1024)]),
        plate('flet', [(870,175),(1086,175),(1078,300),(1055,430),(1041,541),(1005,735),(870,735)]),
        plate('kaftan', [(1059,169),(1139,119),(1200,120),(1316,181),(1440,390),(1310,554),
                          (1304,847),(1198,861),(1002,844),(1045,523),(1058,390),(1074,301),(1076,230),(1041,231)]),
        plate('turban', [(1032,0),(1290,0),(1290,115),(1221,145),(1190,162),(1138,177),(1065,144),(1032,134)]),
    ]
    sheet = Image.new('RGBA',(4*232,348))
    for i,layer in enumerate(layers):
        sheet.paste(layer,(4+i*232,4))
    sheet.save(folder/'samir-idle.png')
    image.crop((16,0,816,800)).resize((384,384),Image.Resampling.LANCZOS).save(folder / 'samir-face.png')
    pack = dict(id='samir', files=[], provenance=dict(
        concept='Emberfall, Samir. Original GPT Image design, ComfyUI RealESRGAN_x2plus and Krita.',
        source_hash=sha(source), master=sha(folder/'samir.png'), project=sha(folder/'samir.kra'),
        assembly='tools/media/samir_layers.py', motion='tools/media/samir_motion.py'))
    for name,role in [('samir-face.png','speaking portrait'),('samir-idle.png','four hinged RGBA layers')]:
        p=folder/name
        pack['files'].append(dict(path=name,source=str(p),sha256=sha(p),role=role))
    write_json(folder/'manifest.json',pack)
    import_pack(folder/'manifest.json')

if __name__ == '__main__':
    assert '--no-audio' in sys.argv
    pack(Path(sys.argv[1]))
