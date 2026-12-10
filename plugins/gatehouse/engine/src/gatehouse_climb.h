#ifndef GATEHOUSE_CLIMB_H
#define GATEHOUSE_CLIMB_H
#include <gb/gb.h>
#include <stdint.h>

#define CLIMB_BASE 384
#define CLIMB_SUMMIT 128
#define CLIMB_EXIT_X 150
#define CLIMB_APPROACH_COLUMNS 30
#define CLIMB_GATE_COLUMN 12

enum { CLIMB_WOODS, CLIMB_COAST, CLIMB_TOWER };

extern uint16_t climb_camera;
extern uint8_t climb_family;

void summit_sky_row(uint8_t y,uint8_t origin,uint8_t *tiles,uint8_t *attrs) BANKED;
void climb_load_tiles(void) BANKED;
void climb_approach(uint8_t step, uint8_t family, uint8_t top, uint8_t summit, uint8_t route,
                    uint8_t *tiles, uint8_t *attrs) BANKED;
void climb_begin(uint8_t family, uint8_t route, uint16_t origin, uint8_t floor_y, uint8_t lift) BANKED;
uint16_t climb_support(uint8_t x, uint16_t landing, int16_t before, int16_t feet) BANKED;
void climb_view(int16_t feet) BANKED;
uint8_t climb_banner_x(uint16_t height) BANKED;

#endif
