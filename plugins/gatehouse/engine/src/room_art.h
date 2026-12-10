#ifndef GATEHOUSE_ROOM_ART_H
#define GATEHOUSE_ROOM_ART_H

#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>

typedef struct {
    const uint8_t *tiles, *map, *attrs;
    const palette_color_t *palettes;
    uint8_t tile_count;
} RoomArt;

extern const uint8_t crossing_tiles[16 * 16];
extern palette_color_t playfield_palettes[32];

/* Called with the artwork's ROM bank mapped. Uploads to the selected scenery buffer. */
enum { SURFACE=56, STONE, ABYSS, SHELF, RAMP, SKY, GOLD_SKY };
enum { MENU_DIGITS=192, MENU_GEM=212, MENU_GEM_EMPTY, MENU_RULE };
enum { SKY_BLEND_TILE=216, SOIL_TILE=229, SAND_TILE, BLOCK_TILE };

void load_game_tiles(void);
void load_room_art(const RoomArt *art);
#endif
