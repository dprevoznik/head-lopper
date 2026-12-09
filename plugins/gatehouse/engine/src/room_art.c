#include "room_art.h"
#include <string.h>

uint8_t scenery_tiles[320], scenery_attrs[320];

void load_room_art(const RoomArt *art) {
    VBK_REG=1;
    set_bkg_data(0,art->tile_count,art->tiles);
    memcpy(scenery_attrs,art->attrs,320);
    VBK_REG=0;
    memcpy(scenery_tiles,art->map,320);
    set_bkg_palette(0,8,art->palettes);
}
