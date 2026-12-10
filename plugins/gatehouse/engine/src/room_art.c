#include "room_art.h"
#include <string.h>

uint8_t scenery_tiles[2][320], scenery_attrs[2][320], scenery_buffer;
palette_color_t playfield_palettes[32];
const uint8_t scenery_palettes[2][3]={{0,1,2},{4,6,7}};

const uint8_t crossing_tiles[] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    170, 0, 0, 0, 170, 0, 0, 0, 170, 0, 0, 0, 170, 0, 0, 0,
    170, 0, 85, 0, 170, 0, 85, 0, 170, 0, 85, 0, 170, 0, 85, 0,
    255, 0, 85, 0, 255, 0, 85, 0, 255, 0, 85, 0, 255, 0, 85, 0,
    255, 0, 255, 0, 255, 0, 255, 0, 255, 0, 255, 0, 255, 0, 255, 0,
    85, 170, 255, 0, 85, 170, 255, 0, 85, 170, 255, 0, 85, 170, 255, 0,
    85, 170, 170, 85, 85, 170, 170, 85, 85, 170, 170, 85, 85, 170, 170, 85,
    0, 255, 170, 85, 0, 255, 170, 85, 0, 255, 170, 85, 0, 255, 170, 85,
    0, 255, 0, 255, 0, 255, 0, 255, 0, 255, 0, 255, 0, 255, 0, 255,
    170, 255, 0, 255, 170, 255, 0, 255, 170, 255, 0, 255, 170, 255, 0, 255,
    170, 255, 85, 255, 170, 255, 85, 255, 170, 255, 85, 255, 170, 255, 85, 255,
    255, 255, 85, 255, 255, 255, 85, 255, 255, 255, 85, 255, 255, 255, 85, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    142, 0, 113, 0, 134, 0, 56, 0, 66, 0, 145, 0, 36, 0, 72, 0,
    251, 4, 191, 64, 253, 2, 247, 8, 255, 0, 127, 128, 239, 16, 255, 0,
    8, 247, 247, 0, 247, 0, 0, 0, 64, 191, 191, 0, 191, 0, 0, 0,
};

void load_room_art(const RoomArt *art) {
    uint8_t bank=scenery_buffer ? 0 : 1;
    VBK_REG=bank;
    set_bkg_data(bank ? 0 : 64,art->tile_count,art->tiles);
    VBK_REG=0;
    memcpy(scenery_tiles[scenery_buffer],art->map,320);
    memcpy(scenery_attrs[scenery_buffer],art->attrs,320);
    for (uint8_t i=0;i<3;++i) {
        uint8_t palette=scenery_palettes[scenery_buffer][i];
        memcpy(playfield_palettes+4*palette,art->palettes+4*i,4*sizeof(palette_color_t));
        set_bkg_palette(palette,1,playfield_palettes+4*palette);
    }
}

#include "upload_tiles.h"
static const uint8_t masonry[] = {
    255,255, 255,127, 109,0, 255,0, 239,0, 239,0, 239,0, 0,0,
    247,0, 247,0, 247,0, 0,0, 127,0, 127,0, 127,0, 0,0,
    0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0,
    255,255, 255,127, 126,0, 126,0, 60,0, 24,0, 0,0, 0,0,
    1,1, 3,2, 7,4, 15,8, 31,16, 63,32, 127,64, 255,128,
    255,0, 255,0, 255,0, 255,0, 255,0, 255,0, 255,0, 255,0,
    0,255, 0,255, 0,255, 0,255, 0,255, 0,255, 0,255, 0,255
};

void load_game_tiles(void) {
    VBK_REG=0;
    set_sprite_data(0,sizeof(sprite_tiles_0)/16,sprite_tiles_0);
    set_bkg_data(0,sizeof(ui_tiles)/16,ui_tiles);
    set_bkg_data(SURFACE,sizeof(masonry)/16,masonry);
    VBK_REG=1;
#ifdef EXTRA_OBJECT_TILES
    set_sprite_data(0,sizeof(sprite_tiles_1)/16,sprite_tiles_1);
#endif
    set_bkg_data(SKY_BLEND_TILE,sizeof(crossing_tiles)/16,crossing_tiles);
    set_bkg_data(MENU_DIGITS,sizeof(overlay_tiles)/16,overlay_tiles);
    VBK_REG=0;
}
