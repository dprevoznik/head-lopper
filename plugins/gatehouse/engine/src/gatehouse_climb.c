#pragma bank 255
#include <gb/cgb.h>
#include "gatehouse_climb.h"
#include "room_art.h"

enum { ROOT_FACE=232, SAND_FACE=236, TOWER_FACE=240, OPEN_SKY=244,
       MIST, FOAM, WATER, FOLIAGE, RIDGE, CRAG, FAR_WATER, FAR_TREES, FAR_KEEP, FAR_SAIL };
#define CLIMB_ATTR (8 | 3)
#define SKY_ATTR (8 | 2)
#define PLAYFIELD ((uint8_t *)0x9800u)
#define PLATFORM_COUNT 9

// Tile patterns use shared indices for shadow, rock, rim and highlight.
static const uint8_t climb_tiles[][16] = {
    {0xfe,0x00,0xf7,0x08,0xd5,0x00,0xff,0x44,0x6f,0x10,0xfb,0x00,0xdf,0x20,0x77,0x08},
    {0xff,0xff,0xdb,0x24,0x81,0x00,0x42,0x00,0x24,0x00,0x18,0x00,0x08,0x00,0x00,0x00},
    {0x7f,0x17,0x7f,0x25,0x37,0x03,0x3f,0x11,0x1f,0x08,0x1f,0x04,0x0f,0x02,0x0f,0x00},
    {0xde,0x11,0xff,0x42,0x67,0x10,0xc7,0x20,0xdd,0x02,0xff,0x45,0x78,0x04,0xdf,0x20},
    {0xef,0x10,0xff,0x83,0xbb,0x04,0xff,0x18,0xf7,0x08,0xdf,0x20,0xff,0x41,0xf3,0x0c},
    {0xff,0xff,0xf7,0x08,0xcd,0x02,0xff,0x15,0x67,0x00,0x3e,0x08,0x0c,0x00,0x00,0x00},
    {0x3f,0x0f,0x7f,0x10,0x3f,0x03,0x3f,0x04,0x1f,0x04,0x3f,0x10,0x1f,0x02,0x0f,0x00},
    {0xf7,0x00,0xff,0x0c,0x7b,0x84,0xff,0x02,0xbf,0x00,0x7f,0x8c,0xff,0x20,0xde,0x01},
    {0xff,0x00,0xef,0x00,0xef,0x44,0xff,0x00,0xff,0x00,0xf7,0x44,0xf7,0x00,0xff,0x00},
    {0xff,0xff,0xff,0x00,0xef,0x00,0xef,0x44,0xff,0x00,0xff,0x00,0xf7,0x40,0xff,0x00},
    {0xe0,0xe0,0xe0,0x00,0xe0,0x00,0xe0,0x00,0xe0,0x00,0xe0,0x00,0xe0,0x00,0xe0,0x00},
    {0xff,0x00,0xef,0x40,0xef,0x00,0xef,0x00,0xff,0x00,0xf7,0x04,0xf7,0x00,0xff,0x00},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0x0e,0x0e,0x7f,0x7f,0xff,0xff,0,0},
    {0x7a,0xff,0xa5,0xff,0x18,0xff,0x42,0xbd,0x18,0xe7,0x00,0xff,0x00,0xff,0x00,0xff},
    {0x21,0xde,0x00,0xff,0x08,0xf7,0x00,0xff,0x00,0xff,0x88,0x77,0x00,0xff,0x00,0xff},
    {0x10,0x10,0x38,0x38,0x38,0x7c,0x7c,0x7c,0x44,0xfe,0xfe,0xfe,0x10,0xff,0x10,0xff},
    {0,0,0,0,1,1,3,3,7,7,15,15,31,63,63,127},
    {0,0,1,0,7,0,7,0,15,0,63,0,127,0,255,0},
    {0,0x00,0,0x70,0,0x00,0,0x03,0,0x00,0,0x30,0,0x00,0,0x0c},
    {0x04,0,0x24,0,0x2e,0,0x7e,0,0x7f,0,0xff,0,0xff,0,0xff,0},
    {0,0,0x2a,0,0x3e,0,0x3e,0,0x3a,0,0x3e,0,0x3e,0,0xff,0},
    {0x08,0,0x18,0,0x38,0,0x78,0,0x08,0,0x7e,0,0x3c,0,0,0},
};

static const palette_color_t face_colors[][4] = {
    {RGB(3,6,5),RGB(9,9,6),RGB(18,17,9),RGB(24,29,14)},
    {RGB(7,6,9),RGB(16,10,7),RGB(23,16,9),RGB(31,27,15)},
    {RGB(6,4,9),RGB(12,7,11),RGB(21,12,13),RGB(31,23,13)}
};
static const palette_color_t sky_colors[][4] = {
    {RGB(12,19,17),RGB(9,15,13),RGB(15,22,15),RGB(21,25,18)},
    {RGB(12,21,27),RGB(14,23,28),RGB(9,17,24),RGB(25,29,28)},
    {RGB(19,9,13),RGB(15,7,12),RGB(22,11,12),RGB(28,18,15)}
};

// Each successive ledge rises 32 px. The widest seam is 16 px.
static const uint8_t routes[][PLATFORM_COUNT-1] = {
    {12, 8, 11, 6, 9, 13, 8, 12},
    { 8, 6,  8,12,14, 9, 6, 10},
    {11,13,  9, 5, 8, 5, 9, 13}
};
uint16_t climb_camera;
uint8_t climb_family;
static uint8_t climb_route;
static uint16_t painted_row;

void climb_load_tiles(void) BANKED {
    VBK_REG=1;
    set_bkg_data(ROOT_FACE,sizeof(climb_tiles)/16,(const uint8_t *)climb_tiles);
    VBK_REG=0;
}

static uint8_t face_tile(uint8_t family) {
    return ROOT_FACE+family*4;
}

void climb_approach(uint8_t step, uint8_t family, uint8_t top, uint8_t summit,
                    uint8_t *tiles, uint8_t *attrs) BANKED {
    uint8_t face=face_tile(family);
    if (summit) {
        // The former approach falls away behind the player at the rim.
        uint8_t sky_attr=8|(attrs[0]&7);
        for (uint8_t y=4;y<(step<CLIMB_GATE_COLUMN ? 18 : top);++y) {
            uint8_t landmark=family==CLIMB_COAST ? FAR_WATER : family==CLIMB_WOODS ? FAR_TREES : FAR_KEEP;
            tiles[y]=y>=10 && ((step+y)&3)!=0 ? landmark : OPEN_SKY;
            if (family==CLIMB_COAST && step==8 && y==11) tiles[y]=FAR_SAIL;
            attrs[y]=sky_attr;
        }
        if (step>=CLIMB_GATE_COLUMN) {
            tiles[top]=face+1;
            attrs[top]=CLIMB_ATTR;
        }
        return;
    }
    if (step>=5 && step<=8 && top>4) {
        uint8_t ridge=top-(step-4);
        for (uint8_t y=ridge;y<top;++y) {
            tiles[y]=y==ridge ? face+2 : face+3;
            attrs[y]=CLIMB_ATTR;
        }
    }
    if (step>=10 && step<=16 && top>=8) {
        uint8_t first=step<13 ? top-8 : 0;
        for (uint8_t y=first;y<top;++y) {
            if (step<13 && y!=top-4 && y!=top-8) continue;
            tiles[y]=step<13 ? face+1 : step==13 ? face+2 : face+((y+step)&1 ? 3 : 0);
            attrs[y]=CLIMB_ATTR;
        }
    }
}

static uint8_t ledge_left(uint8_t level) {
    return level==0 ? 0 : level==PLATFORM_COUNT ? 10 : routes[climb_route][level-1];
}

static uint8_t ledge_right(uint8_t level) {
    if (level==0) return 14;
    if (level==PLATFORM_COUNT) return 20;
    return ledge_left(level)+5;
}

static void draw_row(uint16_t row, uint8_t *map) {
    uint8_t tiles[20],attrs[20];
    uint8_t face=face_tile(climb_family);
    for (uint8_t col=0;col<20;++col) {
        uint8_t tile=OPEN_SKY, attr=SKY_ATTR;
        uint8_t break_line=16+((col*3+col/3)%5);
        if (climb_family==CLIMB_COAST && col<15) {
            if (row>=37) tile=row==37 ? FOAM : WATER;
            else if (row>=16) tile=(row+col)%4==0 ? (uint8_t)OPEN_SKY : (uint8_t)FAR_WATER;
            if (row==17 && col==5) tile=FAR_SAIL;
        } else if (climb_family==CLIMB_WOODS && col<13) {
            if (row>=38 && (col&3)==1) tile=FOLIAGE;
            else if (row>=break_line) tile=row==break_line ? FAR_TREES : RIDGE;
        } else if (climb_family==CLIMB_TOWER && row>=break_line && col<12) {
            tile=row==break_line ? FAR_KEEP : CRAG;
        }
        if (tile==OPEN_SKY && row>=13 && row%7==2 && (col+row)%11<3) tile=MIST;
        uint8_t wall=climb_family==CLIMB_TOWER ? 15 : 16+((row>>2)&1);
        if (row>=9 && row<44 && col>=wall) {
            tile=col==wall ? face+2 : face+((row+col)&1 ? 3 : 0);
            attr=CLIMB_ATTR;
        }
        if (row>=44 || (row>=8 && row<=44 && !(row&3))) {
            uint8_t level=row>=44 ? 0 : (44-row)>>2;
            if (col>=ledge_left(level) && col<ledge_right(level)) {
                tile=row>44 ? face : face+1;
                attr=CLIMB_ATTR;
            }
        }
        if (row>8 && row<13 && col>=16) {
            tile=face+3;
            attr=CLIMB_ATTR;
        }
        tiles[col]=tile;
        attrs[col]=attr;
    }
    VBK_REG=1;
    set_tiles(0,row&31,20,1,map,attrs);
    VBK_REG=0;
    set_tiles(0,row&31,20,1,map,tiles);
}

void climb_begin(uint8_t family, uint8_t route) BANKED {
    climb_family=family;
    climb_route=route;
    climb_camera=CLIMB_BASE-104;
    painted_row=climb_camera>>3;
    for (uint8_t p=0;p<19;++p) draw_row(painted_row+p,PLAYFIELD);
    for (uint8_t i=0;i<4;++i) {
        playfield_palettes[12+i]=face_colors[family][i];
        playfield_palettes[8+i]=sky_colors[family][i];
    }
    set_bkg_palette(2,2,playfield_palettes+8);
    move_bkg(0,climb_camera);
}

uint16_t climb_support(uint8_t x, uint16_t landing, int16_t before, int16_t feet) BANKED {
    for (uint8_t level=0;level<=PLATFORM_COUNT;++level) {
        uint16_t height=CLIMB_BASE-32u*level;
        int16_t surface=(int16_t)(height<<4);
        if (height<=landing && before<=surface && feet>=surface &&
            (x>>3)>=ledge_left(level) && (x>>3)<ledge_right(level)) return height;
    }
    return 0;
}

void climb_view(int16_t feet, uint8_t *map) BANKED {
    if (map!=PLAYFIELD) {
        for (uint8_t p=0;p<19;++p) draw_row((climb_camera>>3)+p,map);
        return;
    }
    int16_t target=feet-104;
    if (target<0) target=0;
    if (climb_camera>(uint16_t)target) {
        uint16_t next=climb_camera>3 ? climb_camera-3 : 0;
        climb_camera=next>(uint16_t)target ? next : (uint16_t)target;
    }
    uint16_t row=climb_camera>>3;
    if (row<painted_row) {
        draw_row(row,map);
        painted_row=row;
    }
    move_bkg(0,climb_camera);
}

uint8_t climb_banner_x(uint16_t height) BANKED {
    uint8_t level=(height+16)/32;
    if (level>PLATFORM_COUNT) level=PLATFORM_COUNT;
    return ledge_left(level)*8+12;
}
