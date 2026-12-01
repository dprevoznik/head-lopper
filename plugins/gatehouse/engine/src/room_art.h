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

/* Called with the LCD off and the artwork's ROM bank mapped. */
void load_room_art(const RoomArt *art);
#endif
