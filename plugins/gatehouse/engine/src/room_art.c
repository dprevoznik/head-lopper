#include "room_art.h"

void load_room_art(const RoomArt *art) {
    VBK_REG=1;
    set_bkg_data(0,art->tile_count,art->tiles);
    set_bkg_tiles(0,0,20,16,art->attrs);
    VBK_REG=0;
    set_bkg_tiles(0,0,20,16,art->map);
    set_bkg_palette(0,8,art->palettes);
}
