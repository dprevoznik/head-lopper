"""The pass, drawn as 160x128 panels with tile-friendly color ramps."""
from random import Random
from PIL import Image, ImageDraw

HUD = [("171925", "46516d", "88bac7", "ffdd98"), ("171925", "45505c", "667782", "b8b8b8")]

# Name, in-world title, pit bounds, and up to two one-way ledges (left, right, y).
WORLD = [
    ("WOODS", "THE WOODS", (0, 0), [(59, 91, 96)]),
    ("COAST", "THE COAST", (67, 88), [(31, 49, 96), (100, 128, 96)]),
    ("FALLS", "BELLWATER FALLS", (55, 106), [(70, 86, 96)]),
    ("BRIDGE", "THE BROKEN SPAN", (72, 115), [(87, 99, 96)]),
    ("FEN", "LANTERN FEN", (0, 0), [(83, 112, 96)]),
    ("CAIRNS", "THE STANDING STONES", (0, 0), [(39, 62, 96), (105, 129, 88)]),
    ("REST", "THE HIGH OVERLOOK", (0, 0), []),
    ("GATE", "THE GATEHOUSE", (0, 0), []),
    ("BOSS", "THE CROWNLESS KING", (0, 0), []),
    ("SPIRES", "CRIMSON TOWER", (0,0), []),
    ("GALLERY", "THE LENS GALLERY", (0,0), []),
    ("BELFRY", "THE CINDER BELFRY", (0,0), []),
]

# Sky, far land, near rock, moss or deck, accent.
RAMPS = [
    ["20283f 475572 8393a1 d7c5a9","20263a 384861 657488 9b9b9f","1b202d 343747 555d70 808295","1b202d 394c4a 63755d a6aa7a","242739 565d6d a49183 edc28c"],
    ["382e4c 705673 b28184 efbc9b","27283d 504965 82647a c18d87","242132 463b51 70586b a78486","241f2d 50504c 79735a baff94","3a2a4b 78546e be8680 ffdb9e"],
    ["1b3043 365a70 76a6a6 d6e0b6","223246 365b64 5e8783 a3b2a0","192a37 334b54 507274 8da199","202f3a 395c55 668478 aabd87","213c58 43828f 79c3c2 c5f4de"],
    ["222638 414760 888293 e5bdaa","282739 4d4b64 7f7889 b4999e","202334 383b51 63657c 9a8790","241d30 533c4c 93635e d6a17c","2d2539 6c5060 b7796d f2cb91"],
    ["202e42 42635e 829477 ccba83","1b3040 314e4e 587064 9da483","182630 2c4240 51634f 899777","172728 364b41 657153 9b9e66","283642 8c5a44 d28c55 ffde9b"],
    ["272739 504761 89798d d8b3a0","292a3f 49495f 746a87 ae91a1","1e2131 3d4054 67687e a191a0","282334 414a49 675f62 b08a7e","292743 624d73 a98aa2 f7ce9c"],
    ["30374d 746a7d d49b88 ffd798","31334b 58536b a27883 dba195","242b41 46465e 776078 b48a91","222537 404a4a 666959 a39a73","312942 805f78 c89191 ffe1a3"],
    ["282b41 4c516b 8b8190 d2b096","242738 44485e 697186 a6a0a2","191d2b 363849 565a72 87899c","202130 39374a 625870 9c8794","242133 8f4a54 d37d60 ffd38a"],
    ["31223d 624053 a26066 f2ac80","291b31 583346 865164 cc827c","1e1b2b 3e2f48 63485e a57180","211d2b 422e43 725466 a77b86","301c36 903f56 e47b5a ffcb81"],
]

# Opening coast, wooded bluffs, and sandstone approach.
RAMPS[:3] = [
    ["42677c 79b7d2 bce0e0 fff3d7","254656 45756f 729788 abbf9c","192b32 294c43 507258 9ca679","292b35 816046 c29862 f5d99e","272b35 79614a b79268 ebdac0"],
    ["426f9e 74b9e6 bbdfee fff3da","194764 226aaa 4496cc c9edf1","202934 475049 8c7256 e7cc9a","20242f 705141 b8885a fce0a0","292c34 6c655d d8ccb0 fff4d9"],
    ["456d91 8cbfe2 c8e1ee fff2d2","28414e 56777c 7e9b8d aec4ab","382c32 a16b4e d6955f f5c782","332936 8a5947 c28b5d ffdf9d","402b35 a85b49 df935b ffcc87"],
]

def woodland(d, *, watch_arch=True):
    # Cool, receding escarpments frame a sunlit notch between the nearer pines.
    mountain_range(d,[(-8,63),(24,38),(45,47),(68,33),(99,55),(130,43),(168,57)],1)
    d.polygon([(0,66),(25,53),(48,59),(76,49),(107,61),(131,54),(160,62),
               (160,115),(0,115)],ink(1,2))
    for x,top,width in [(2,45,16),(22,58,10),(42,66,8),(119,55,12),(145,35,17),(157,61,10)]:
        d.polygon([(x-2,113),(x,top),(x+2,top+7),(x+3,113)],ink(2,0))
        for dy in (0,9,18,27):
            w=width*(dy+18)//45
            y=top+dy
            d.polygon([(x,y-4),(x+w,y+12),(x+3,y+10),(x+5,y+13),
                       (x-w,y+11),(x-w+4,y+7)],ink(2,1))
            d.line([(x-w+2,y+9),(x-2,y+2),(x,y-1)],ink(2,2))
    if not watch_arch:
        return
    # A broken watch arch, backlit through its doorway.
    d.polygon([(61,92),(63,70),(68,65),(73,64),(76,58),(80,61),
               (84,63),(90,65),(93,74),(93,94)],ink(1,1))
    d.polygon([(69,91),(70,76),(75,70),(80,69),(85,75),(85,92)],ink(1,2))
    d.line([(64,71),(69,66),(74,65),(77,60)],ink(1,3))
    d.line([(81,65),(87,68),(89,73)],ink(1,2))


def harbor(d):
    # Broad bands of water leave a calm silhouette around one square-rigged ship.
    d.rectangle((0,53,159,127),ink(1,2))
    d.polygon([(0,53),(13,48),(25,50),(37,46),(60,53)],ink(0,0))
    d.polygon([(109,53),(122,49),(131,50),(145,44),(159,48),(159,54)],ink(0,0))
    for y in (56,61,69,79,90,104):
        for x in range((y*7)%23-12,160,27):
            d.line((x,y,x+6+y//20,y),ink(1,3))
    x=83
    d.polygon([(52,68),(69,70),(94,68),(110,62),(104,72),(95,77),(70,78),(59,75)],ink(2,0))
    d.line((61,71,99,71),ink(2,2))
    d.line((x,69,x,22),ink(2,0))
    d.polygon([(84,22),(98,24),(84,27)],ink(2,1))
    for y,w in ((30,12),(45,17)):
        d.line((x-w-2,y,x+w+1,y-1),ink(2,0))
        d.polygon([(x-w,y+1),(x+w,y),(x+w-3,y+9),(x+w-6,y+12),
                   (x-2,y+10),(x-w+2,y+12),(x-w+4,y+6)],ink(0,3))
        d.line((x+w-3,y+2,x+w-6,y+9),ink(0,2))
    d.line((82,27,59,67),ink(0,0))
    d.line((85,28,105,64),ink(0,0))
    d.polygon([(103,44),(106,61),(96,63)],ink(0,3))
    for x,y in ((7,82),(27,87),(142,81)):
        d.rectangle((x-2,y,x+2,115),ink(2,1))
        d.line((x-2,y,x+1,y),ink(2,3))
        d.line((x-2,y+5,x+2,y+4),ink(2,2))
    d.arc((7,72,27,91),12,160,ink(2,0))


def coastal_room(index, rng):
    image = Image.new("L", (160,128), ink(0,1))
    d = ImageDraw.Draw(image)
    for x,y,w in [(5,23,28),(55,14,23),(111,31,40)]:
        d.ellipse((x,y,x+w,y+6),ink(0,3))
        d.ellipse((x+5,y-4,x+w-5,y+6),ink(0,3))
    if index == 1:
        harbor(d)
    else:
        if index == 0:
            woodland(d)
        else:
            mountain_range(d,[(-4,72),(23,43),(47,56),(72,48),(104,69),(134,45),(165,64)],1)
            for x,y,w in [(3,78,44),(49,60,64),(117,78,49)]:
                d.polygon([(x-5,128),(x,y),(x+w,y),(x+w+6,128)],ink(2,2),outline=ink(2,0))
                for post in range(x+4,x+w-3,9):
                    d.rectangle((post,y-5,post+3,y+3),ink(2,3))
                d.rounded_rectangle((x+w//2-7,y+13,x+w//2+7,127),radius=7,fill=ink(2,0))
                d.line((x,y+8,x+w,y+8),ink(2,1))
    return image

# Sky, distant silhouettes, glazed stone, playable masonry, and lamps.
RAMPS.extend([
    ["61304a ba5346 f5984e ffe091","392440 77384c a84943 d77753","25172d 782e44 c6473c ff9955","18152a 703344 bd6449 ffd682","202239 465377 54babe a6ffdc"],
    ["221830 432342 754253 ac7254","201928 422744 7c4050 ae6359","211627 603043 995047 d08250","171427 643547 b96a4b ffe392","21172e 79384e f69843 ffe48e"],
    ["302045 6d3556 c35049 ff9761","251b34 50304c 8f4159 cb6850","21182c 6b3147 aa493e e77548","181529 643648 b96749 ffd58a","231a34 485172 63aba6 bff4af"],
])

def crimson_room(key):
    image=Image.new("L",(160,128),ink(0,2 if key=="SPIRES" else 1))
    d=ImageDraw.Draw(image)
    if key=="SPIRES":
        d.ellipse((20,12,50,42),ink(0,3))
        for x,y in [(-4,65),(25,84),(51,68),(117,61),(145,75)]:
            d.polygon([(x-10,112),(x-4,y+9),(x-8,y),(x+8,y),(x+4,y+9),(x+12,112)],ink(1,1))
        d.polygon([(0,94),(18,83),(39,87),(50,78),(76,85),(98,80),(130,90),(159,78),(159,118),(0,118)],ink(1,2))
        for x,y,w in [(83,22,20),(137,45,13)]:
            d.polygon([(x-w-9,118),(x-w+7,y+16),(x+w-6,y+16),(x+w+10,118)],ink(2,2),outline=ink(2,0))
            d.polygon([(x+3,y+16),(x+w-6,y+16),(x+w+10,118),(x+9,118)],ink(2,1))
            for slit in (-6,0,6):
                d.polygon([(x+slit-1,y+42),(x+slit,y+38),(x+slit+1,y+42),(x+slit+1,y+48),(x+slit-1,y+49)],ink(2,0))
            for dy in (32,58):
                d.arc((x-w,y+dy-8,x+w,y+dy+4),0,180,ink(2,0),2)
            d.polygon([(x-w-4,y),(x+w+4,y),(x+w-5,y+18),(x-w+5,y+18)],ink(2,0))
            d.ellipse((x-w-4,y-4,x+w+4,y+5),ink(2,3))
            for tooth in range(x-w+2,x+w,6):
                d.polygon([(tooth,y+4),(tooth+4,y+4),(tooth+2,y+10)],ink(2,2))
            d.ellipse((x-4,y+23,x+4,y+30),ink(4,0))
            d.ellipse((x-2,y+24,x+2,y+27),ink(4,2))
    elif key=="GALLERY":
        for x in range(-18,165,48):
            d.rounded_rectangle((x,18,x+44,120),radius=20,fill=ink(2,2),outline=ink(2,0),width=2)
            d.rounded_rectangle((x+5,25,x+39,125),radius=16,fill=ink(1,0))
            for rise in (0,7):
                d.arc((x+2,19+rise,x+41,58+rise),190,349,ink(2,3))
            d.line((x+8,50,x+8,98),ink(1,1))
            d.line((x+35,50,x+35,98),ink(1,1))
            d.polygon([(x+22,30),(x+33,47),(x+22,64),(x+11,47)],ink(2,1))
            d.ellipse((x+16,42,x+28,52),ink(4,2))
            d.rectangle((x+21,44,x+23,50),ink(4,0))
            for y in range(62,112,14):
                d.line((x,y,x+4,y),ink(2,0))
    else:
        d.ellipse((87,14,126,53),ink(0,3))
        for x,y in [(18,22),(66,38),(126,18)]:
            d.polygon([(x-16,116),(x-12,y),(x-6,y-10),(x-4,116)],ink(2,1))
            d.polygon([(x+8,116),(x+7,y),(x+14,y-8),(x+18,116)],ink(2,0))
            d.line((x-11,y,x+13,y),ink(2,2),4)
            d.line((x-11,y+2,x+7,y+18),ink(2,1))
            d.line((x+10,y+2,x-6,y+18),ink(2,1))
            d.line((x-12,y+2,x-13,106),ink(2,3))
            d.line((x,y,x,y+14),ink(1,0))
            d.polygon([(x-4,y+13),(x+4,y+13),(x+6,y+24),(x+10,y+29),(x-10,y+29),(x-6,y+24)],ink(2,2),outline=ink(2,0))
            d.arc((x-8,y+23,x+8,y+29),0,175,ink(2,3))
            d.ellipse((x-2,y+29,x+2,y+33),ink(4,2))
    return image

def palette(room):
    ramps = [tuple(row.split()) for row in RAMPS[room]]
    return ramps + HUD + [ramps[4]]

def ink(p, s):
    return p * 4 + s

def mountain_range(d, points, p, bottom=119):
    d.polygon([(-4,bottom), *points, (164,bottom)], ink(p,1))
    for i in range(1,len(points)-1,2):
        x,y=points[i]
        end_x,end_y=points[i+1]
        shoulder=x+(end_x-x)//2
        d.polygon([(x,y),(shoulder,y+12),(end_x,end_y),(end_x-7,end_y+8),
                   (shoulder-4,y+21),(x-5,y+14)], ink(p,2))
        d.line((x+2,y+9,shoulder,y+20,shoulder+3,y+26),ink(p,0))

def clouds(d, rng, upper=52):
    for _ in range(19):
        x,y=rng.randrange(-15,156),rng.randrange(13,upper)
        length=rng.randrange(9,40)
        d.line((x,y,x+length,y),ink(0,2))
        if length>24:
            d.line((x+7,y-2,x+length-4,y-2),ink(0,2))

def hatch(d, rng, polygon, p, points=50):
    mask=Image.new("1",(160,128))
    ImageDraw.Draw(mask).polygon(polygon,1)
    for _ in range(points):
        x,y=rng.randrange(160),rng.randrange(26,114)
        if not mask.getpixel((x,y)):
            continue
        dx,dy=rng.choice([(3,-6),(5,-5),(2,-4),(6,-3)])
        if 0<=x+dx<160 and 0<=y+dy<128 and mask.getpixel((x+dx,y+dy)):
            d.line((x,y,x+dx,y+dy),ink(p,rng.choice([0,2,2])))

def ridge(d,rng):
    clouds(d,rng,47)
    mountain_range(d,[(-6,88),(16,47),(41,72),(63,36),(82,62),(107,40),(132,65),(150,41),(166,74)],1)
    for poly in [[(-4,69),(8,62),(33,72),(52,106),(67,112),(-4,127)],
                 [(83,128),(95,97),(113,88),(128,48),(149,36),(163,30),(163,127)]]:
        d.polygon(poly,ink(2,1))
        d.line(poly[0:len(poly)-2],ink(2,2),width=2)
        hatch(d,rng,poly,2,115)
    d.line((137,56,125,74,127,82,114,103),ink(2,3))
    d.line((151,43,145,59,148,73,137,82),ink(2,0),width=2)

def falls(d,rng):
    mountain_range(d,[(-9,74),(10,40),(42,69),(60,37),(81,55),(95,36),(117,65),(140,44),(166,79)],1)
    right=[(72,24),(161,13),(163,106),(123,118),(92,106),(103,71),(83,66)]
    left=[(-2,35),(28,42),(44,65),(37,81),(54,101),(60,128),(-3,128)]
    for poly in (right,left):
        d.polygon(poly,ink(2,1))
        d.line(poly[:-1],ink(2,2),width=3)
        hatch(d,rng,poly,2,200)
    d.polygon([(115,26),(139,24),(135,47),(138,67),(130,121),(106,127),
               (113,101),(109,80),(117,61),(112,44)],ink(4,2))
    for x in (115,119,124,128,132):
        d.line([(x+2,28),(x,48),(x+1,61),(x-3,79),(x-2,91),(x-6,118)],ink(4,3 if x%2==0 else 1))
    for x,y,r in [(116,111,14),(124,121,20),(101,122,17),(130,104,9),(102,109,11)]:
        d.ellipse((x-r,y-5,x+r,y+7),ink(4,2))
        d.arc((x-r,y-5,x+r,y+7),183,348,ink(4,3))

def bridge(d,rng):
    mountain_range(d,[(-8,93),(14,63),(28,84),(50,47),(71,71),(96,52),(120,80),(137,43),(168,79)],1)
    for i in (22,46,127,150):
        height=25 if i%3 else 36
        d.polygon([(i-10,114),(i-8,76),(i-4,height),(i+5,height-4),(i+8,77),(i+11,114)],ink(2,1))
        d.line((i-3,height,i-7,78,i-9,112),ink(2,2),width=2)
        d.line((i+4,height,i+4,60,i+7,104),ink(2,0))
        for y in range(52,108,9):
            d.line((i-7,y,i+6,y),ink(2,0))
    d.line((8,80,32,92,55,96,70,99),ink(3,2))
    d.line((117,101,129,95,156,85),ink(3,2))
    for x,y in [(7,79),(29,89),(50,93),(67,97),(120,100),(142,90),(154,86)]:
        d.line((x,y,x,112),ink(3,0),width=2)

def fen(d,rng):
    mountain_range(d,[(-9,93),(15,58),(34,72),(57,55),(82,84),(101,51),(137,69),(153,48),(166,68)],1)
    d.rectangle((0,84,160,112),ink(1,1))
    for _ in range(55):
        x,y=rng.randrange(160),rng.randrange(84,114)
        d.line((x,y,x+rng.randrange(2,14),y),ink(1,2 if y%2 else 0))
    for x,y,bend in [(7,43,1),(32,57,-1),(61,47,1),(123,45,-1),(149,34,-1)]:
        d.polygon([(x-3,105),(x-3,y+24),(x+7*bend,y+5),(x+15*bend,y),
                   (x+9*bend,y+9),(x+3,y+28),(x+5,106)],ink(2,0))
        d.line((x,y+40,x+13*bend,y+26,x+20*bend,y+24),ink(2,0),width=2)
        d.line((x,y+58,x-10*bend,y+45,x-16*bend,y+44),ink(2,0),width=2)
    for x,y in [(13,80),(46,94),(73,74),(115,89),(149,72)]:
        d.rectangle((x-2,y-2,x+2,y+3),ink(4,1))
        d.point((x,y),ink(4,3))
        d.point((x+1,y),ink(4,2))

def cairns(d,rng):
    clouds(d,rng,48)
    mountain_range(d,[(-5,87),(15,43),(29,63),(51,37),(76,76),(100,32),(128,60),(148,48),(166,85)],1)
    d.polygon([(0,106),(26,87),(57,103),(104,92),(135,79),(160,97),(160,128),(0,128)],ink(3,1))
    for x,y,w in [(8,71,15),(36,51,16),(80,35,30),(115,59,20),(148,48,16)]:
        poly=[(x-w//2,111),(x-w//2+1,y+16),(x-2,y),(x+w//2,y+5),(x+w//2+2,110)]
        d.polygon(poly,ink(2,1))
        d.line(poly[:4],ink(2,2),width=2)
        d.line((x+4,y+7,x+2,y+42,x+5,109),ink(2,0))
        d.line((x-3,y+20,x+2,y+23,x-3,y+27),ink(4,2))
        d.point((x-1,y+32),ink(4,3))

def overlook(d,rng):
    clouds(d,rng,60)
    d.ellipse((78,24,118,64),ink(0,3))
    mountain_range(d,[(-6,87),(15,50),(37,71),(57,40),(78,70),(104,47),(124,68),(148,37),(166,71)],1)
    mountain_range(d,[(-6,90),(16,70),(34,81),(56,59),(75,86),(106,70),(132,88),(153,63),(166,80)],2)
    d.polygon([(0,100),(21,87),(34,91),(51,108),(85,105),(116,111),(141,93),(159,101),(159,128),(0,128)],ink(3,1))
    for x in range(3,158,6):
        y=rng.randrange(104,111)
        d.line((x,y,x+2,y-3),ink(3,2))
    for x,y,w in [(129,89,12),(137,73,14),(147,64,16),(153,68,9)]:
        d.rectangle((x-w//2,y,x+w//2,111),ink(2,0))
        for dx in range(-w//2,w//2,4):
            d.rectangle((x+dx,y-4,x+dx+2,y),ink(2,0))
    d.polygon([(65,112),(71,103),(84,103),(89,112)],ink(3,0))
    d.polygon([(72,103),(73,99),(76,96),(76,102),(80,98),(83,104)],ink(4,2))
    d.line((76,101,77,103),ink(4,3),width=2)
    d.line((76,95,74,91,77,88,75,85),ink(1,3))

def gate(d,rng,boss):
    mountains=[(-4,77),(12,47),(26,59),(46,36),(70,75),(106,57),(128,74),(148,44),(166,71)]
    mountain_range(d,mountains,1)
    left,right=(20,140) if boss else (41,119)
    d.rectangle((0,32,left,112),ink(2,1))
    d.rectangle((right,32,159,112),ink(2,1))
    d.rectangle((left,23,right,48),ink(2,1))
    for x in range(1,159,12):
        y=16 if left<=x<right else 25
        d.rectangle((x,y,x+6,y+9),ink(2,1))
        d.line((x,y,x+6,y),ink(2,2))
    for y in range(32,112,8):
        edges=[(0,left),(right,159)] if y>=48 else [(0,159)]
        for lo,hi in edges:
            d.line((lo,y,hi,y),ink(2,0))
            for x in range(lo+(8 if y//8%2 else 0),hi,16):
                d.line((x,y,x,y+7),ink(2,0))
                d.line((x+1,y+1,min(x+8,hi),y+1),ink(2,2))
    if boss:
        for x in (35,123):
            d.rectangle((x-4,61,x+4,112),ink(2,1))
            d.line((x-4,62,x-4,111),ink(2,2))
            d.rectangle((x-7,56,x+7,61),ink(2,1))
        d.polygon([(68,49),(91,49),(91,69),(80,82),(68,69)],ink(3,0))
        d.polygon([(72,49),(88,49),(88,67),(80,76),(72,67)],ink(4,1))
        d.line((75,53,80,62,85,53),ink(4,3))
        d.ellipse((107,24,131,48),ink(0,3))
    else:
        d.ellipse((40,37,120,88),ink(2,2),width=4)
        d.line((42,67,42,111),ink(2,2),width=4)
        d.line((118,67,118,111),ink(2,2),width=4)
    for x in [12,146]:
        d.line((x,83,x,98),ink(4,2),width=2)
        d.polygon([(x-4,83),(x-3,76),(x,70),(x+1,77),(x+4,73),(x+4,82),(x,85)],ink(4,2))
        d.line((x,77,x,82),ink(4,3),width=2)
    hatch(d,rng,[(0,26),(left,26),(left,113),(0,113)],2,90)
    hatch(d,rng,[(right,26),(160,26),(160,113),(right,113)],2,90)

def make_room(index, lettering):
    key,title,(pit_l,pit_r),ledges=WORLD[index]
    if key in ("SPIRES","GALLERY","BELFRY"):
        return crimson_room(key)
    rng=Random(133+index*424)
    if index < 3:
        return coastal_room(index, rng)
    im=Image.new("L",(160,128),ink(0,1))
    d=ImageDraw.Draw(im)
    d.rectangle((0,38,159,112),ink(0,2))
    if key not in ("REST","BOSS"):
        d.ellipse((113,15,137,39),ink(0,3))
    for x,y in [(37,22),(46,29),(89,16),(104,25),(150,12)]:
        d.point((x,y),ink(0,3))
    if key=="GATE" or key=="BOSS":
        gate(d,rng,key=="BOSS")
    else:
        {"RIDGE":ridge,"FALLS":falls,"BRIDGE":bridge,"FEN":fen,"CAIRNS":cairns,"REST":overlook}[key](d,rng)
    return im
