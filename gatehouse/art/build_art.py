"""Draw 1x source art and pack Game Boy Color 2bpp graphics."""
from itertools import chain
from pathlib import Path
from PIL import Image, ImageDraw
from landscapes import WORLD, make_room, palette

ROOT = Path(__file__).resolve().parents[1]
OBJ = [
    ("000000", "251b2d", "baa17d", "fff2cd"),  # skin and hair
    ("000000", "251b2d", "465c78", "a9aab5"),  # scale
    ("000000", "251b2d", "bf6451", "f5b86f"),  # beasts
    ("000000", "222638", "577aa0", "acf2e4"),  # magic
    ("000000", "251b2d", "7e6498", "df9d84"),  # warden
    ("000000", "604459", "fbb873", "fff2ce"),  # axe flash
    ("000000", "85a8ac", "e4d6b5", "fff6da"),  # drifting cloud
    ("000000", "262138", "8279a2", "d1ddb9"),  # boss recovery
]

FONT = {
    'A':["010","101","111","101","101"],'B':["110","101","110","101","110"],
    'C':["011","100","100","100","011"],'D':["110","101","101","101","110"],
    'E':["111","100","110","100","111"],'F':["111","100","110","100","100"],
    'G':["011","100","101","101","011"],'H':["101","101","111","101","101"],
    'I':["111","010","010","010","111"],'J':["001","001","001","101","010"],
    'K':["101","101","110","101","101"],'L':["100","100","100","100","111"],
    'M':["101","111","111","101","101"],'N':["110","101","101","101","101"],
    'O':["010","101","101","101","010"],'P':["110","101","110","100","100"],
    'Q':["010","101","101","110","011"],'R':["110","101","110","101","101"],
    'S':["011","100","010","001","110"],'T':["111","010","010","010","010"],
    'U':["101","101","101","101","111"],'V':["101","101","101","101","010"],
    'W':["101","101","111","111","101"],'X':["101","101","010","101","101"],
    'Y':["101","101","010","010","010"],'Z':["111","001","010","100","111"],
    '0':["111","101","101","101","111"],'1':["010","110","010","010","111"],
    '2':["110","001","010","100","111"],'3':["110","001","010","001","110"],
    '4':["101","101","111","001","001"],'5':["111","100","110","001","110"],
    '6':["011","100","110","101","010"],'7':["111","001","010","010","010"],
    '8':["010","101","010","101","010"],'9':["010","101","011","001","110"],
    '+':["000","010","111","010","000"],'-':["000","000","111","000","000"],
    '/':["001","001","010","100","100"],'>':["100","010","001","010","100"],
    '!':["010","010","010","000","010"],'.':["000","000","000","000","010"],
    ' ':["000"]*5,
}

def lettering(draw, text, x, y, color, scale=1, advance=4):
    for letter in text:
        for row, bits in enumerate(FONT[letter]):
            for col, bit in enumerate(bits):
                if bit == '1':
                    left, top = x + col * scale, y + row * scale
                    draw.rectangle((left, top, left + scale - 1, top + scale - 1), color)
        x += advance * scale

def hero(pose):
    im = Image.new("L",(48,32))
    d = ImageDraw.Draw(im)
    phase = pose in (2,4)
    body = -1 if pose == 3 else 0
    step = 2 if pose in (1,2,3) else 0
    d.polygon([(10,28),(11+step,23),(16,22),(17,30),(12,31),(9,30)],1)
    d.polygon([(17,24),(22,22),(22+step,28),(24+step,29),(24+step,31),(18,31)],1)
    d.line((12,26,12,28),2)
    d.line((20+step,26,21+step,28),2)
    d.polygon([(11,17),(23,17),(25,25),(22,27),(11,26),(8,24)],1)
    d.polygon([(11,19),(22,19),(23,24),(11,24)],2)
    for x,y in [(12,21),(16,22),(20,21),(15,24),(19,24)]:
        d.point((x,y),3)
    d.polygon([(8,13+body),(12,9+body),(22,10+body),(26,14+body),(26,18),
               (22,22),(10,21),(7,17)],1)
    d.polygon([(8,14),(13,11),(23,11),(25,15),(23,19),(10,18)],2)
    d.line((10,16,14,16),1)
    d.line((19,16,23,14),1)
    d.polygon([(12,10+body),(13,5+body),(18,3+body),(23,5+body),
               (25,9+body),(24,12+body),(25,15+body),(20,19+body),(15,18+body),
               (13,14+body),(8,14+body),(10,10+body)],1)
    d.polygon([(12,10+body),(14,6+body),(18,4+body),(22,6+body),
               (22,8+body),(17,8+body),(14,12+body),(9,13+body)],3)
    d.polygon([(18,8+body),(22,8+body),(24,11+body),(20,12+body),(17,10+body)],2)
    d.polygon([(17,11+body),(23,11+body),(23,15+body),(20,18+body),(16,17+body),
               (14,14+body)],3)
    d.line((19,13+body,18,16+body),2)
    d.point((21,9+body),1)
    if pose == 4:
        d.line((12,16,1,10),1,width=3)
        d.line((12,16,2,10),2)
        d.polygon([(1,5),(7,4),(7,12),(1,14)],1)
        d.line((2,6,2,12),3,width=2)
    elif pose == 5:
        d.line((23,15,39,13),1,width=4)
        d.line((23,15,39,13),2,width=2)
        d.polygon([(36,7),(43,8),(46,10),(46,16),(43,19),(36,19)],1)
        d.polygon([(42,9),(45,11),(45,16),(42,17),(41,14)],3)
    else:
        d.line((26,19,30,7+phase),1,width=3)
        d.line((27,18,30,7+phase),2)
        d.polygon([(28,5+phase),(35,3+phase),(36,11+phase),(31,13+phase),
                   (28,11+phase)],1)
        d.line((34,5+phase,35,10+phase),3,width=2)
    return im

def monster(kind, phase=0):
    im = Image.new("L",(16,24))
    d = ImageDraw.Draw(im)
    d.polygon([(1,23),(2,18),(1,15),(1,10),(4,6),(3,4),(7,6),(11,6),
               (14,9),(15,14),(13,18),(15,23),(11,23),(8,20),(6,23)],1)
    d.polygon([(2,12),(5,8),(10,7),(13,10),(13,13),(8,16),(3,16)],2)
    d.polygon([(1,11),(3,10),(6,11),(1,14)],3)
    d.point((7,10),3)
    d.line((3,15,10,15),1)
    d.line((3,21-phase,6,20-phase),2)
    d.line((11,21,14,22),2)
    if kind == 1:
        d.polygon([(0,14),(6,12),(9,15),(8,20),(4,22),(0,19)],1)
        d.polygon([(1,15),(6,13),(8,16),(6,20),(3,20),(1,18)],2)
        d.line((3,15,4,19),3)
    return im

def encounter_icon(name):
    # A compact silhouette leaves room on each scanline for the hero and axe.
    pixels={
        "boar": [
            "       1  1", "     11211211", "    1222222221", "  1122322222221",
            " 122222222222221","1123122222222221","1221122211222211","133112222222211",
            " 1311222222211","  11112222111","     121  121","     111  111"],
        "crab": [
            " 1 1       1 1","12121     12121","12221 1 1 12221"," 121 13131 121",
            "  11122222111","   123333221","  12222222221"," 1122222222211",
            "12 112222211 21","1 12 11111 21 1","  1         1"],
        "banner": [
            "  3"," 131","  13333333331","  1222223321","  122223321",
            "  1232332221","  12233222221","  11111111111","  1","  1","  1","  1","  1","  1","  1"," 111"],
        "pike": ["                "]*6+["   1","  131","1333332222222221","  111"]
    }[name]
    im=Image.new("L",(16,16))
    for y,row in enumerate(pixels,16-len(pixels)):
        for x,c in enumerate(row):
            if c!=" ": im.putpixel((x,y),int(c))
    return im

def agatha():
    im = Image.new("L",(16,16))
    d = ImageDraw.Draw(im)
    d.polygon([(1,9),(1,4),(4,2),(11,2),(14,5),(15,12),(12,15),
               (10,15),(9,13),(6,14),(3,15),(3,10)],1)
    d.polygon([(3,6),(5,3),(11,4),(13,8),(12,13),(7,13),(5,11),(2,10)],2)
    d.line((4,4,4,12),1)
    d.line((10,4,12,10),1)
    d.line((6,6,7,7),3)
    d.line((10,6,11,7),3)
    d.polygon([(8,7),(10,10),(7,10)],2)
    d.line((7,11,10,11),1)
    d.point((6,13),3)
    return im

def spark(kind):
    im = Image.new("L",(16,16))
    d = ImageDraw.Draw(im)
    if kind == 0:
        d.arc((-5,-6,15,15),315,100,2,width=3)
        d.arc((-5,-5,14,14),325,98,3,width=1)
        d.line((2,12,7,13),1)
    else:
        d.ellipse((3,3,12,12),1)
        d.polygon([(4,8),(5,5),(9,4),(11,7),(9,10),(4,9)],2)
        d.point((5,7),3)
    return im

def encode(pixels):
    data = []
    for y in range(8):
        low = high = 0
        for i in pixels[y*8:y*8+8]:
            low, high = low*2+(i&1), high*2+(i>>1)
        data.extend([low,high])
    return tuple(data)

def tile(im,x,y):
    return tuple(im.crop((x,y,x+8,y+8)).tobytes())

def rgb555(hexcode):
    r,g,b = bytes.fromhex(hexcode)
    return (r>>3) | ((g>>3)<<5) | ((b>>3)<<10)

def preview(im, palettes, object_palette=None):
    result = Image.new("RGBA", im.size)
    for y in range(im.height):
        for x in range(im.width):
            pix = im.getpixel((x,y))
            if object_palette is not None and pix == 0:
                continue
            pal = object_palette if object_palette is not None else pix//4
            result.putpixel((x,y), (*bytes.fromhex(palettes[pal][pix%4]),255))
    return result

def array(type_name,name,values,per_line=16):
    rows = ["    "+", ".join(str(value) for value in values[i:i+per_line])+"," 
            for i in range(0,len(values),per_line)]
    return f"static const {type_name} {name}[] = {{\n" + "\n".join(rows) + "\n};\n"

def king(pose):
    im = Image.new("L", (40,48))
    d = ImageDraw.Draw(im)
    slump = 6 if pose == 2 else 0
    wind = 5 if pose == 1 else 0
    d.polygon([(1,45),(4,20),(11,17),(27,16),(34,20),(38,44),
               (33,46),(27,42),(19,47),(11,44),(6,47)],1)
    d.polygon([(4,43),(6,24),(10,21),(12,28),(9,43),(18,44),
               (24,36),(30,24),(34,26),(36,41),(32,43),(27,40),(22,45)],2)
    d.line((6,35,8,24,11,22),3)
    d.line((32,24,34,31,35,38),3)
    d.polygon([(10,27),(13,20+slump),(21,17+slump),(29,21+slump),
               (31,30),(27,36),(24,33),(16,37),(11,33)],1)
    d.polygon([(13,27),(17,23+slump),(22,25+slump),(26,22+slump),
               (29,28+slump),(25,34),(20,31),(15,34)],2)
    d.line((16,32,20,29,23,32,26,29),3)
    for x,y in [(13,35),(16,38),(19,36),(23,38),(27,36)]:
        d.line((x,y,x+1,y+3),1)
    d.polygon([(12,43),(15,37),(19,38),(18,44),(20,47),(10,47)],1)
    d.polygon([(24,39),(30,36),(30,43),(34,46),(33,47),(24,47)],1)
    d.line((13,44,17,44),2)
    d.line((26,44,31,44),2)
    d.polygon([(6,20),(10,17),(11,8+slump),(6,2+slump),(12,4+slump),
               (16,9+slump),(19,6+slump),(26,7+slump),(30,2+slump),(36,1+slump),
               (32,7+slump),(30,13+slump),(30,20+slump),(24,26+slump),(16,24+slump),
               (12,19+slump)],1)
    d.polygon([(10,4+slump),(15,9+slump),(13,13+slump),(9,8+slump)],3)
    d.polygon([(29,9+slump),(33,3+slump),(30,10+slump),(28,13+slump)],3)
    d.polygon([(14,12+slump),(19,9+slump),(25,10+slump),(29,13+slump),
               (27,20+slump),(24,24+slump),(17,22+slump),(13,17+slump)],2)
    d.line((15,14+slump,19,15+slump),3,width=2)
    d.line((23,15+slump,27,13+slump),3,width=2)
    d.line((20,14+slump,21,18+slump),1)
    d.line((17,20+slump,25,20+slump),1)
    d.point((18,20+slump),3)
    d.point((24,20+slump),3)
    d.polygon([(30,23-wind),(36,17-wind),(39,24-wind),(38,31-wind),
               (33,34-wind),(29,29-wind)],1)
    d.polygon([(32,24-wind),(36,20-wind),(38,25-wind),(35,30-wind),(32,28-wind)],2)
    d.line((35,22-wind,37,25-wind),3)
    return im


def pack_landscapes(output, source):
    art_paths = []
    group_files = []
    group_size = 3
    output.append("typedef struct { uint8_t left, right, y; } Ledge;")
    output.append("typedef struct { uint8_t pit_left, pit_right; Ledge ledges[2]; } Terrain;")
    output.append("enum {" + ", ".join(f"ROOM_{r[0]}" for r in WORLD) + ", ROOM_COUNT};")
    terrain = []
    for i, (_, _, pit, ledges) in enumerate(WORLD):
        pads = [*ledges, (0,0,0), (0,0,0)][:2]
        terrain.append(f"    {{{pit[0]}, {pit[1]}, "
                       f"{{{{{pads[0][0]}, {pads[0][1]}, {pads[0][2]}}}, "
                       f"{{{pads[1][0]}, {pads[1][1]}, {pads[1][2]}}}}}}},")
    output.append("static const Terrain terrain[] = {\n" + "\n".join(terrain) + "\n};")
    assert len(WORLD) % group_size == 0

    for start in range(0,len(WORLD),group_size):
        group = start//group_size
        packed = ['/* Generated by art/build_art.py. */', '#pragma bank 255', '#include "room_art.h"']
        for index in range(start,start+group_size):
            colors = palette(index)
            art = make_room(index,lettering)
            # Two rooms share VRAM during a scrolling border. Reserve one
            # palette for the road and one for the HUD.
            active_room = index in (0,1,9,10,11)
            matches = scene_color_matches(colors) if active_room else None
            unique = {}
            ids, attrs = [], []
            for y in range(0,128,8):
                for x in range(0,160,8):
                    px = tile(art,x,y)
                    if active_room:
                        pal = min(range(3), key=lambda k: sum(matches[k][pixel][0] for pixel in px))
                        shades = [matches[pal][pixel][1] for pixel in px]
                    else:
                        rank = [sum(1+(pixel%4==3) for pixel in px if pixel//4==p)
                                for p in range(len(colors))]
                        pal = max(range(len(colors)),key=rank.__getitem__)
                        shades = [pixel%4 for pixel in px]
                    pattern = encode(shades)
                    ids.append(unique.setdefault(pattern,len(unique)))
                    attrs.append(pal if active_room else pal|8)
                    for n,k in enumerate(shades):
                        art.putpixel((x+n%8,y+n//8),pal*4+k)
            if len(unique)>=256:
                raise ValueError(f"Room {WORLD[index][0]} uses {len(unique)} tiles")
            if active_room and len(unique)>192:
                raise ValueError(f"Scrolling room {WORLD[index][0]} exceeds 192 tiles")
            print(f"{WORLD[index][0]}: {len(unique)} background tiles")
            packed += [array("uint8_t",f"tiles_{index}",list(chain.from_iterable(unique))),
                       array("uint8_t",f"map_{index}",ids),array("uint8_t",f"attrs_{index}",attrs),
                       array("palette_color_t",f"palette_{index}",[rgb555(c) for c in chain.from_iterable(colors)])]
            image = preview(art,colors)
            image.save(ROOT/"art"/f"room-{index+1}.png")
            art_paths.append(image)
        packed.append("static const RoomArt rooms[] = {")
        for index in range(start,start+group_size):
            packed.append(f"    {{tiles_{index}, map_{index}, attrs_{index}, palette_{index}, sizeof(tiles_{index})/16}},")
        packed.append("};")
        packed.append(f"void load_room_group_{group}(uint8_t room) BANKED {{ load_room_art(&rooms[room]); }}")
        group_files.append(source/f"rooms_{group}.c")
        group_files[-1].write_text("\n".join(packed)+"\n")
    sheet = Image.new("RGB", (480, 128*(len(WORLD)//3)))
    for index, room in enumerate(art_paths):
        sheet.paste(room, ((index%3)*160,(index//3)*128))
    sheet.resize((sheet.width*2,sheet.height*2), Image.Resampling.NEAREST).save(ROOT/"art"/"landscape-panels.png")
    return group_files


def scene_color_matches(colors):
    """For each native palette, find the closest shade to every source ink."""
    inks = [bytes.fromhex(c) for row in colors for c in row]
    result = []
    for start in (0, 4, 8):
        matches = []
        for rgb in inks:
            costs = [sum(weight * (a-b)**2 for weight,a,b in zip((2,4,1),rgb,target))
                     for target in inks[start:start+4]]
            shade = min(range(4), key=costs.__getitem__)
            matches.append((costs[shade], shade))
        result.append(matches)
    return result


def overlay_art(output):
    # Scenery uses tiles 0-191 in VRAM bank 1. Menu ornaments fit above it.
    tiles = []
    for digit in "0123456789":
        image = Image.new("L", (8,16), 1)
        draw = ImageDraw.Draw(image)
        for y, row in enumerate(FONT[digit]):
            for x, bit in enumerate(row):
                if bit == "1":
                    draw.rectangle((x*2+1,y*2+3,x*2+2,y*2+4),3)
        tiles.extend((encode(tile(image,0,0)),encode(tile(image,0,8))))
    for filled in (True,False):
        image=Image.new("L",(8,8),1)
        ImageDraw.Draw(image).polygon([(4,1),(7,4),(4,7),(1,4)],fill=3 if filled else 1,outline=2 if not filled else 3)
        tiles.append(encode(tile(image,0,0)))
    image=Image.new("L",(8,8),1)
    ImageDraw.Draw(image).line((0,3,7,3),2)
    tiles.append(encode(tile(image,0,0)))
    output.append(array("uint8_t","overlay_tiles",list(chain.from_iterable(tiles))))


def combat_feedback(name):
    if name == "crab_fold":
        icon = encounter_icon("crab")
        frame = Image.new("L", (16, 16))
        frame.paste(icon.crop((0, 8, 16, 16)), (0, 8))
        d = ImageDraw.Draw(frame)
        d.line((1, 12, 3, 9, 5, 10), 1, width=2)
        d.line((10, 10, 12, 9, 14, 12), 1, width=2)
        d.line((2, 11, 4, 10), 3)
        d.line((11, 10, 13, 11), 3)
        return frame
    frame = Image.new("L", (8, 8))
    d = ImageDraw.Draw(frame)
    if name == "hit":
        d.line((0, 6, 7, 1), 3, width=2)
        d.line((2, 0, 3, 3), 2)
        d.point((6, 6), 3)
    elif name == "block":
        d.line((3, 0, 3, 7), 3)
        d.line((0, 3, 7, 3), 3)
        d.rectangle((2, 2, 4, 4), fill=2)
    elif name == "scrape":
        d.line((0, 7, 3, 5), 3)
        d.line((4, 7, 6, 6), 2)
        d.point((6, 3), 3)
    elif name == "brace":
        d.line((1, 7, 4, 2), 2, width=2)
        d.line((3, 2, 6, 0, 5, 4), 3, width=2)
    return frame


def main():
    source = ROOT.parent/"plugins"/"gatehouse"/"engine"/"src"
    sprites = {}
    output = ["/* Generated by art/build_art.py. */\n"]
    fonts = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789+-/>!."
    ui_tiles = []
    for char in fonts:
        im = Image.new("L",(8,8),1)
        draw = ImageDraw.Draw(im)
        for y, bits in enumerate(FONT[char]):
            for x, bit in enumerate(bits):
                if bit == "1":
                    draw.rectangle(((1,3,4)[x],y+1,(2,3,5)[x],y+1+(y==4)),3)
        ui_tiles.append(encode(tile(im,0,0)))
    portrait = agatha()
    output.append(f'#define UI_GLYPHS "{fonts}"\n')
    pack_landscapes(output,source)
    tile_output = ["/* Generated by art/build_art.py. */"]
    tile_output.append(array("uint8_t","ui_tiles",list(chain.from_iterable(ui_tiles))))

    overlay_art(tile_output)

    frames = [(f"hero_{n}",hero(n),0) for n in range(6)]
    frames += [(f"enemy_{kind}_{n}",monster(kind,n),2) for kind in range(2) for n in range(2)]
    frames += [("agatha",portrait,3),("slash",spark(0),5),("head",spark(2),2)]
    frames += [(f"king_{n}",king(n),4 if n==0 else 6 if n==1 else 7) for n in range(3)]
    frames += [(name,encounter_icon(name),pal) for name,pal in (("boar",2),("crab",7),("banner",5),("pike",1))]
    cloud=Image.new("L",(24,8))
    d=ImageDraw.Draw(cloud)
    d.polygon([(0,6),(3,4),(7,4),(10,1),(16,1),(19,3),(22,4),(23,6)],2)
    d.line((6,5,19,5),3)
    d.line((1,7,21,7),1)
    bird=Image.new("L",(8,8))
    ImageDraw.Draw(bird).line([(0,2),(3,4),(4,4),(7,2)],1)
    frames += [("drift_cloud",cloud,6),("drift_bird",bird,1)]
    frames += [(name,combat_feedback(name),pal) for name,pal in
               (("hit",5),("block",5),("scrape",5),("brace",2),("crab_fold",7))]
    sheet = Image.new("RGBA",(144,200))
    for index,(name,im,palette_index) in enumerate(frames):
        display = preview(im,OBJ,palette_index)
        if name.startswith("hero"):
            display.alpha_composite(preview(im,OBJ,1).crop((0,24,im.width,32)),(0,24))
        if index < 6:
            position = ((index%3)*48,(index//3)*32)
        elif index>=22:
            position=((index-22)*24,176)
        elif index>=16:
            position=((index-16)*24,160)
        elif not name.startswith("king"):
            position = (((index-6)%6)*24,64+(index-6)//6*24)
        else:
            position = ((index-13)*48,112)
        sheet.alpha_composite(display,position)
        # Keep the concept sheet complete while packing only the cels used in the run.
        if name.startswith("king") or name in ("agatha","head"):
            continue
        data = []
        for y in range(0,im.height,8):
            for x in range(0,im.width,8):
                p = tile(im,x,y)
                if any(p):
                    pattern = encode(p)
                    idx = sprites.setdefault(pattern,len(sprites))
                    pal = 1 if name.startswith("hero") and y>=24 else palette_index
                    data += [x,y,idx%128,pal|(8 if idx>=128 else 0)]
        output.append(array("uint8_t",f"cel_{name}",data+[255]))
    if len(sprites)>256:
        raise ValueError("Exceeded both sprite tile banks")
    sheet.save(ROOT/"art"/"character-sprites.png")
    sprite_patterns=list(sprites)
    tile_output.append(array("uint8_t","sprite_tiles_0",list(chain.from_iterable(sprite_patterns[:128]))))
    if len(sprites)>128:
        tile_output += ["#define EXTRA_OBJECT_TILES 1", array("uint8_t","sprite_tiles_1",list(chain.from_iterable(sprite_patterns[128:])))]
    output.append(array("palette_color_t","obj_palettes",[rgb555(c) for c in chain.from_iterable(OBJ)]))
    (source/"upload_tiles.h").write_text("\n".join(tile_output))
    (source/"art_data.h").write_text("\n".join(output))
    print(f"{len(sprites)} object tiles, {len(ui_tiles)} HUD tiles")

if __name__ == "__main__":
    main()
