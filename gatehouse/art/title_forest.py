"""Compose the 160x144 title illustration and pack it into native CGB tiles."""
from pathlib import Path
from landscapes import woodland, palette, crimson_room
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "plugins/gatehouse/engine/src/title_forest_data.h"
# Use the playable Woods artwork and its daylight, rock and evergreen ramps.
woods = palette(0)
sky = woods[0][1]
palettes = [
    (sky,"ffedbc","273345","637579"),
    (sky,*woods[1][1:]),
    (sky,*woods[2][:3]),
    (woods[1][1],woods[1][2],woods[2][1],woods[2][2]),
    tuple(woods[2]),
    ("273d48","425d65","739295","f4daa2"),
    (sky,woods[1][1],"774b53","b67667"),
    (woods[1][2],woods[2][0],woods[2][1],woods[1][1]),
]
palettes = [[tuple(bytes.fromhex(c)) for c in p] for p in palettes]
sky,gold,ink,bronze = palettes[0]
fog_shadow,fog_mid,fog_light,ivory = palettes[5]
dark,mid = palettes[4][:2]
im = Image.new("RGB",(160,144),sky)
d = ImageDraw.Draw(im)
land = Image.new("P",(160,120),1)
land.putpalette([n for ramp in woods for c in ramp for n in bytes.fromhex(c)])
woodland(ImageDraw.Draw(land), watch_arch=False)
im.paste(land.convert("RGB"),(0,17))
# The Crimson Tower's flared crown and blue lens are recognizable at a distance.
# Sample its central keep, tracing the exterior to exclude its original skyline.
tower = crimson_room("SPIRES").crop((55,17,113,113))
colors = {8:"553f4f",9:"774b53",10:"986065",11:"b67667",16:"553f4f",18:"79b7d2"}
cutout = Image.new("RGBA",tower.size)
for y in range(tower.height):
    row=[x for x in range(tower.width) if tower.getpixel((x,y)) in colors]
    for x in row:
        cutout.putpixel((x,y),(*bytes.fromhex(colors[tower.getpixel((x,y))]),255))
def keep(x,y,w,h):
    sprite=cutout.resize((w,h),Image.Resampling.NEAREST)
    im.paste(sprite,(x,y),sprite)
# A cool, exposed ridge separates the warm keep from the foreground evergreens.
d.polygon([(49,101),(64,92),(72,86),(87,85),(99,91),(110,103),
           (121,112),(59,115)],fill=palettes[1][1])
brick=tuple(bytes.fromhex("774b53"))
d.rectangle((74,79,87,86),fill=brick)
for x in range(75,87,4):
    d.rectangle((x,77,x+1,80),fill=brick)
keep(64,64,16,24)
keep(84,72,11,16)

# Three low banks of mist. The central pocket is dark enough for the dimmest prompt.
d.polygon([(0,109),(15,112),(32,110),(49,114),(63,114),(73,111),
           (95,112),(110,109),(130,110),(147,105),(159,106),
           (159,143),(0,143)],fill=fog_light)
d.polygon([(0,117),(16,117),(28,115),(44,115),(58,118),(79,119),
           (93,116),(110,117),(123,113),(141,113),(159,110),
           (159,143),(0,143)],fill=fog_mid)
d.polygon([(0,136),(20,136),(35,132),(47,131),(56,128),(76,128),
           (91,130),(111,128),(121,130),(142,127),(159,128),
           (159,143),(0,143)],fill=fog_shadow)
# Use a cut-metal serif wordmark with a warm bevel and a deep offset edge.
fontfile="/usr/share/fonts/truetype/dejavu/DejaVuSerifCondensed-Bold.ttf"
def word(word,top,size):
    font=ImageFont.truetype(fontfile,size)
    mask=Image.new("1",(160,50)); pen=ImageDraw.Draw(mask)
    pen.text((1,-font.getbbox(word)[1]),word,font=font,fill=1)
    mask=mask.crop(mask.getbbox()); x=(160-mask.width)//2
    for dx,dy,c in [(1,3,ink),(-1,1,ink),(1,0,ink),(0,-1,ink),(0,1,bronze),(0,0,gold)]:
        im.paste(c,(x+dx,top+dy),mask)
word("HEAD",12,25)
word("LOPPER",33,29)
prompt=ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf",10)
d.fontmode="1"
d.text((80,135),"PRESS START",fill=ivory,font=prompt,anchor="mm")

def distance(a,b):
    return sum((c-d)**2 for c,d in zip(a,b))

def encode(values):
    data=[]
    for y in range(8):
        row=values[8*y:8*y+8]
        for plane in (0,1):
            data.append(sum(((v>>plane)&1)<<(7-i) for i,v in enumerate(row)))
    return tuple(data)

tiles=[]; tilemap=[]; attrs=[]; sway=[]
for y in range(18):
    for x in range(20):
        pixels=list(im.crop((x*8,y*8,x*8+8,y*8+8)).getdata())
        choices=[5] if y>=15 else [0,1,2,3,4,6,7,5]
        p=min(choices,key=lambda i:sum(min(distance(c,k) for k in palettes[i]) for c in pixels))
        values=[min(range(4),key=lambda n:distance(c,palettes[p][n])) for c in pixels]
        def index(pattern):
            if pattern not in tiles: tiles.append(pattern)
            return tiles.index(pattern)
        pattern=encode(values)
        mirrored=tuple(int(f"{byte:08b}"[::-1],2) for byte in pattern)
        flip=pattern not in tiles and mirrored in tiles
        tilemap.append(index(mirrored if flip else pattern))
        attrs.append(p | (32 if flip else 0))
        # Flex the edges of selected pine boughs by one pixel.
        if (x,y) in [(0,8),(2,10),(14,10),(17,7),(19,11)]:
            bent=values[:]
            for row in (2,3,4):
                start=row*8
                bent[start+1:start+7]=values[start:start+6]
            if flip:
                bent=[v for row in range(8) for v in reversed(bent[row*8:row*8+8])]
            sway.append((x,y,tilemap[-1],index(encode(bent))))
assert len(tiles)<256, len(tiles)
def array(f,name,items):
    f.write("static const uint8_t "+name+"[] = {\n")
    for i in range(0,len(items),16):
        f.write("    "+",".join(map(str,items[i:i+16]))+",\n")
    f.write("};\n")
with OUT.open("w") as f:
    f.write("/* Generated by gatehouse/art/title_forest.py */\n")
    array(f,"forest_tiles",[n for t in tiles for n in t]);array(f,"forest_map",tilemap)
    array(f,"forest_attrs",attrs);array(f,"boughs",[n for t in sway for n in t])
    f.write("static const palette_color_t forest_colors[] = {\n")
    for pal in palettes:
        f.write("    "+",".join("RGB(%d,%d,%d)"%tuple(c//8 for c in rgb) for rgb in pal)+",\n")
    f.write("};\n")
