#pragma bank 255
#include <gb/cgb.h>
#include "gatehouse_climb.h"
#include "room_art.h"

enum { ROOT_FACE=232, SAND_FACE=236, TOWER_FACE=240, OPEN_SKY=244,
       MIST, FOAM, WATER, FOLIAGE, RIDGE, CRAG, FAR_WATER, FAR_TREES, FAR_KEEP, FAR_SAIL };
#define CLIMB_ATTR (8 | 3)
#define SKY_ATTR (8 | 2)
#define PLAYFIELD ((uint8_t *)0x9800u)
#define PLATFORM_COUNT ((CLIMB_BASE-CLIMB_SUMMIT)/32)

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

// Each successive ledge rises 32 px. The widest seam is 16 px.
static const uint8_t routes[][PLATFORM_COUNT-1] = {
    {12, 8, 11, 6, 9, 13, 8},
    { 8, 6,  8,12,14, 9, 6},
    {11,13,  9, 5, 8, 5, 9}
};
uint16_t climb_camera;
uint8_t climb_family;
static uint8_t climb_route;
static uint16_t painted_row;
static uint8_t map_origin, base_floor, sky_attr;

void climb_load_tiles(void) BANKED {
    VBK_REG=1;
    set_bkg_data(ROOT_FACE,sizeof(climb_tiles)/16,(const uint8_t *)climb_tiles);
    VBK_REG=0;
}

static uint8_t face_tile(uint8_t family) {
    return ROOT_FACE+family*4;
}

void climb_approach(uint8_t step, uint8_t family, uint8_t top, uint8_t summit, uint8_t route,
                    uint8_t *tiles, uint8_t *attrs) BANKED {
    uint8_t face=face_tile(family);
    if (summit) return;
    // Draw the actual first footholds while they scroll in on the road.
    uint8_t col=step-1;
    if (col>=14) {
        for (uint8_t y=top;y<18;++y) {
            tiles[y]=ABYSS;
            attrs[y]=3;
        }
    }
    for (uint8_t level=1;level<=3 && level*4<=top;++level) {
        uint8_t left=routes[route][level-1];
        if (col>=left && col<left+5) {
            tiles[top-level*4]=face+1;
            attrs[top-level*4]=CLIMB_ATTR;
        }
    }
}

static uint8_t ledge_left(uint8_t level) {
    return level==0 ? 0 : level==PLATFORM_COUNT ? 10 : routes[climb_route][level-1];
}

static uint8_t ledge_right(uint8_t level) {
    if (level==0) return 14;
    if (level==PLATFORM_COUNT) return 21;
    return ledge_left(level)+5;
}

static void draw_row(uint16_t row, uint8_t *map) {
    uint8_t tiles[21],attrs[21];
    uint8_t map_y=(row+(base_floor-CLIMB_BASE)/8)&31;
    uint8_t face=face_tile(climb_family);
    for (uint8_t col=0;col<21;++col) {
        uint8_t tile=OPEN_SKY, attr=sky_attr;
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
        if (row>CLIMB_SUMMIT/8 && row<CLIMB_BASE/8 && col>=wall) {
            tile=col==wall ? face+2 : face+((row+col)&1 ? 3 : 0);
            attr=CLIMB_ATTR;
        }
        if (row>=CLIMB_BASE/8 || (row>=CLIMB_SUMMIT/8 && !(row&3))) {
            uint8_t level=row>=CLIMB_BASE/8 ? 0 : (CLIMB_BASE/8-row)>>2;
            if (col>=ledge_left(level) && col<ledge_right(level)) {
                tile=row>CLIMB_BASE/8 ? face : face+1;
                attr=CLIMB_ATTR;
            }
        }
        if (row>CLIMB_SUMMIT/8 && row<CLIMB_SUMMIT/8+5 && col>=16) {
            tile=face+3;
            attr=CLIMB_ATTR;
        }
        tiles[col]=tile;
        attrs[col]=attr;
    }
    if (row<CLIMB_SUMMIT/8) summit_sky_row(map_y,map_origin,tiles,attrs);
    uint8_t start=map_origin&31;
    uint8_t width=start>11 ? 32-start : 21;
    VBK_REG=1;
    set_tiles(start,map_y,width,1,map,attrs);
    if (width<21) set_tiles(0,map_y,21-width,1,map,attrs+width);
    VBK_REG=0;
    set_tiles(start,map_y,width,1,map,tiles);
    if (width<21) set_tiles(0,map_y,21-width,1,map,tiles+width);
}

void climb_begin(uint8_t family, uint8_t route, uint16_t origin, uint8_t floor_y, uint8_t lift) BANKED {
    climb_family=family;
    climb_route=route;
    map_origin=(uint8_t)origin;
    base_floor=floor_y;
    climb_camera=CLIMB_BASE-floor_y-lift;
    painted_row=climb_camera>>3;
    VBK_REG=1;
    get_tiles(map_origin&31,0,1,1,PLAYFIELD,&sky_attr);
    sky_attr=(sky_attr&7)|8;
    VBK_REG=0;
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

void climb_view(int16_t feet) BANKED {
    int16_t target=feet-base_floor;
    // Keep the summit at the same screen height as the outgoing road.
    if (target<CLIMB_SUMMIT-base_floor) target=CLIMB_SUMMIT-base_floor;
    if (climb_camera>(uint16_t)target) {
        uint16_t next=climb_camera>3 ? climb_camera-3 : 0;
        climb_camera=next>(uint16_t)target ? next : (uint16_t)target;
    }
    uint16_t row=climb_camera>>3;
    if (row<painted_row) {
        draw_row(row,PLAYFIELD);
        painted_row=row;
    }
    SCY_REG=(uint8_t)(climb_camera+base_floor-CLIMB_BASE);
}

uint8_t climb_banner_x(uint16_t height) BANKED {
    uint8_t level=(height+16)/32;
    if (level>PLATFORM_COUNT) level=PLATFORM_COUNT;
    return ledge_left(level)*8+12;
}
