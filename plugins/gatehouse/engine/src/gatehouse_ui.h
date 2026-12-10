#ifndef GATEHOUSE_UI_H
#define GATEHOUSE_UI_H
#include <gb/gb.h>
#include <stdint.h>

enum { TITLE, RUN, DEAD, PAUSED };
enum { LOST_HEALTH, FELL_IN_PIT, MISSED_LEDGE };
#define MAX_HEALTH 3

typedef struct {
    uint32_t score, best, run_distance, best_distance;
    uint8_t left, top, state, fell, show_details;
    uint8_t health, hunt_kills, chain, run_records, music_enabled;
} RunCard;

void ui_draw(const RunCard *current) BANKED;
void ui_health(uint8_t health) BANKED;
#endif
