#include "room_art.h"
#include "gatehouse_memory.h"
#include <string.h>

uint8_t scenery_buffer;
#ifdef GATEHOUSE_STANDALONE
uint8_t scenery_tiles[2][320], scenery_attrs[2][320];
#else
#define scenery_tiles (gatehouse_buffers.scenery_tiles)
#define scenery_attrs (gatehouse_buffers.scenery_attrs)
#endif
palette_color_t playfield_palettes[32];
const uint8_t scenery_palettes[2][3]={{0,1,2},{4,6,7}};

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
