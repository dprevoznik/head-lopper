#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>
#include "room_art.h"
#include "art_data.h"
#include "gatehouse_audio.h"

void load_room_group_0(uint8_t room) BANKED;
void load_room_group_3(uint8_t room) BANKED;

static const uint8_t *const hero_cels[] = {cel_hero_0,cel_hero_1,cel_hero_2,
                                         cel_hero_3,cel_hero_4,cel_hero_5};
static const uint8_t *const beast_cels[][2] = {
    {cel_enemy_0_0,cel_enemy_0_1}, {cel_enemy_1_0,cel_enemy_1_1}
};
static void tone(uint16_t pitch, uint8_t envelope, uint8_t sweep) {
    NR10_REG = sweep;
    NR11_REG = 0x80;
    NR12_REG = envelope;
    NR13_REG = (uint8_t)pitch;
    NR14_REG = 0x80 | ((pitch >> 8) & 7);
}

static void noise(uint8_t envelope, uint8_t pitch) {
    NR41_REG = 0;
    NR42_REG = envelope;
    NR43_REG = pitch;
    NR44_REG = 0x80;
}

static uint8_t oam, last_oam, camera_lift;

static void cel(const uint8_t *shape, int16_t x, int16_t y, uint8_t width, uint8_t flip) {
    int16_t sx,sy;
    uint8_t attr;
    while (*shape!=255 && oam<40) {
        sx=x+(flip ? width-8-shape[0] : shape[0]);
        sy=y+shape[1]+camera_lift;
        if (sx > -8 && sx < 160 && sy > -8 && sy < 144) {
            attr = shape[3] | (flip ? S_FLIPX : 0);
            set_sprite_tile(oam,shape[2]);
            set_sprite_prop(oam,attr);
            move_sprite(oam,sx+8,sy+16);
            ++oam;
        }
        shape+=4;
    }
}

enum { TITLE, RUN, DEAD, PAUSED };
enum { ROAD, GAP, LEDGE, EMBER, BEAST, KNIGHT, LOW_SPAN, HIGH_SPAN, UPPER_LEDGE, BOAR, CRAB, SENTRY };
#define FLOOR 112
#define PERCH 88
#define RING 128
#define BACKTRACK 832
#define BLEND_COLUMNS 24
// Keep both landscapes resident until the last mixed column is out of reach.
#define REGION_HISTORY (BACKTRACK/8 + 21 + BLEND_COLUMNS)
#define MAX_HEALTH 3
#define HIT_GRACE 72
extern uint8_t scenery_tiles[2][320], scenery_attrs[2][320], scenery_buffer;
extern const uint8_t scenery_palettes[2][3];
static const palette_color_t road_palette[]={RGB(4,5,7),RGB(12,8,7),RGB(23,15,10),RGB(31,26,16)};
static const palette_color_t journal_palette[]={RGB(2,5,6),RGB(3,7,8),RGB(13,19,17),RGB(31,28,20)};
static const palette_color_t epitaph_palette[]={RGB(6,3,5),RGB(10,4,6),RGB(23,11,10),RGB(31,25,17)};
#define PLAYFIELD_MAP ((uint8_t *)0x9800u)
#define OVERLAY_MAP ((uint8_t *)0x9c00u)
#define OVERLAY_WIDTH 18
static uint8_t lane[RING], backdrop[RING], clear_columns, pattern, remaining;
// Store both edges so walking and drawing use the same eight-pixel incline.
static uint8_t left_edge[RING], right_edge[RING];
static uint8_t elevation, target_elevation, plateau;
static uint8_t span_column, span_gap, obstacles_until_span, health, invincible;
static uint8_t state, scene, phase, frame, wind;
static uint8_t grounded, grace, buffered, swing, old_buttons, x, facing_left, attack_left, walking, origin_in_history;
static int16_t feet, speed_y;
static uint16_t seed, scroll, behind, idle_ticks;
static uint8_t previous_family, region_age, blend_step, blend_at[RING], buffer_scene[2];
static const uint8_t horizon_edge[14]={1,2,3,4,6,7,9,11,13,15,16,18,19,21};
static uint32_t score,best, camera_frontier, run_distance, best_distance, rival;
static uint8_t enemy_time[RING], enemy_right[RING], encounter_due, overlay_visible, fell, run_records, show_details;
static uint16_t run_seed=0x715d, generated_columns;
static uint8_t route_tier, bridge_form, opening_gap;
static uint8_t chain, chain_distance, contract, collected;
enum { HUNT, GATHER };
#define CHAIN_WINDOW 42
#define EMBER_FLAG 0x80

static uint8_t random_byte(void) {
    seed ^= seed << 7;
    seed ^= seed >> 9;
    seed ^= seed << 8;
    return (uint8_t)seed;
}

static void add_score(uint8_t amount) {
    if (score <= 999999UL-amount) score+=amount;
    else score=999999UL;
}

// A chain expires by distance explored, so lining up a jump costs nothing.
static void reward(uint8_t action, uint8_t base) {
    if (chain<4) ++chain;
    chain_distance=CHAIN_WINDOW;
    add_score(base+4*(chain-1));
    if (action==contract && ++collected==3) {
        add_score(30);
        contract^=1;
        collected=0;
    }
}

static void record(uint8_t write) {
    volatile uint8_t *save=(volatile uint8_t *)0xa000;
    uint32_t value;
    if (*(const uint8_t *)0x149==0) return;
    ENABLE_RAM_MBC5;
    SWITCH_RAM_MBC5(0);
    if (write) {
        save[0]=0;
        save[1]=(uint8_t)best;
        save[2]=(uint8_t)(best>>8);
        save[3]=(uint8_t)(best>>16);
        save[4]=save[1]^save[2]^save[3]^0x67;
        save[0]=0xb7;
    } else if (save[0]==0xb7 && save[4]==(uint8_t)(save[1]^save[2]^save[3]^0x67)) {
        value=save[1]|((uint32_t)save[2]<<8)|((uint32_t)save[3]<<16);
        if (value<=999999UL) best=value;
    }
    // Separate tag keeps the distance record compatible with score-only saves.
    if (write) {
        save[8]=0;
        for (uint8_t i=0;i<4;++i) save[9+i]=(uint8_t)(best_distance>>(8*i));
        save[13]=0x35^save[9]^save[10]^save[11]^save[12];
        save[8]=0xda;
    } else if (save[8]==0xda && save[13]==(uint8_t)(0x35^save[9]^save[10]^save[11]^save[12])) {
        best_distance=0;
        for (uint8_t i=0;i<4;++i) best_distance|=(uint32_t)save[9+i]<<(8*i);
    }
    if (!write && save[16]==0xcd && save[19]==(uint8_t)(0x29^save[17]^save[18])) {
        uint16_t saved_seed=save[17]|((uint16_t)save[18]<<8);
        if (saved_seed) run_seed=saved_seed;
    }
    DISABLE_RAM_MBC5;
}

static void save_route_seed(void) {
    volatile uint8_t *save=(volatile uint8_t *)0xa000;
    if (*(const uint8_t *)0x149==0) return;
    ENABLE_RAM_MBC5;
    SWITCH_RAM_MBC5(0);
    save[16]=0;
    save[17]=(uint8_t)run_seed;
    save[18]=(uint8_t)(run_seed>>8);
    save[19]=0x29^save[17]^save[18];
    save[16]=0xcd;
    DISABLE_RAM_MBC5;
}

static uint8_t ground_y(uint8_t slot,uint8_t pixel) {
    uint8_t left=left_edge[slot], right=right_edge[slot];
    if (left<right) return FLOOR-8*left-pixel-1;
    if (left>right) return FLOOR-8*right-8+pixel;
    return FLOOR-8*left;
}

// Guarded shelves survive enemy defeats and stay fixed when backtracking.
static uint8_t guarded_shelf[RING], pressure, shelf_run, landing_rest, span_guard;
static uint16_t next_milestone;
static uint8_t pending_patrols, patrol_delay;
static const uint8_t patrol_spacing[]={45,39,34,30,28,26,24,23,22,21,20,19,18};

static uint8_t shelf_height(uint8_t slot) {
    uint8_t kind=lane[slot];
    uint8_t floor_y=ground_y(slot,4);
    if (guarded_shelf[slot]) return floor_y-24;
    kind &= ~EMBER_FLAG;
    if (kind==LOW_SPAN) return floor_y-16;
    if (kind==HIGH_SPAN || kind==UPPER_LEDGE) return floor_y-40;
    if (kind==LEDGE || kind==EMBER) return floor_y-24;
    return 0;
}

static uint8_t has_floor(uint8_t kind) {
    kind &= ~EMBER_FLAG;
    return kind!=GAP && kind!=LOW_SPAN && kind!=HIGH_SPAN;
}

// Five-tile landings give the player room to stop and choose the next jump.
static uint8_t viaduct_tile(void) {
    uint8_t column=span_column++;
    uint8_t middle_start=6+opening_gap;
    uint8_t middle_end=middle_start+(bridge_form==2 ? 7 : 4);
    uint8_t middle_kind=bridge_form==1 ? LOW_SPAN : HIGH_SPAN;
    if (column<=5) return LOW_SPAN;
    if (column<middle_start) return GAP;
    if (column<=middle_end) {
        if (column==middle_start+2) return middle_kind|EMBER_FLAG;
        return middle_kind;
    }
    if (column<=middle_end+span_gap) return GAP;
    if (column==middle_end+span_gap+5) {
        span_column=0;
        obstacles_until_span=route_tier>=2 ? 1+random_byte()%2 : 2+random_byte()%3;
        clear_columns=12;
        landing_rest=6;
        span_guard=pressure>=3;
    }
    return LOW_SPAN;
}

// The skyline crosses first. Encounters and terrain follow the ground beneath it.
static uint8_t ground_region(void) {
    if (blend_step && blend_step<=BLEND_COLUMNS/2) return buffer_scene[scenery_buffer^1];
    return scene;
}

static uint8_t regional_enemy(void) {
    uint8_t room=ground_region();
    return room==ROOM_WOODS ? BOAR : room==ROOM_COAST ? CRAB : SENTRY;
}

static uint8_t next_tile(void) {
    uint8_t choice;
    if (clear_columns) { --clear_columns; return ROAD; }
    if (!remaining) {
        if (!span_column && pressure<12 && score>=next_milestone) {
            ++pressure;
            next_milestone+=250;
            route_tier=pressure<4 ? pressure : 4;
        }
        if (!obstacles_until_span) {
            if (!span_column) {
                span_column=1;
                // Each landscape favors its own crossing, with occasional variations.
                bridge_form=ground_region()==ROOM_COAST ? 1 : ground_region()==ROOM_WOODS ? 2 : 0;
                if (!(random_byte()&3)) bridge_form=random_byte()%3;
                opening_gap=1+(bridge_form==1);
                span_gap=1+(random_byte()%(route_tier>=2 ? 3 : 2));
            }
            return viaduct_tile();
        }
        --obstacles_until_span;
        if (pressure && random_byte()<48+8*pressure) {
            // A continuous upper shelf bypasses a single guard on solid ground.
            shelf_run=12;
            clear_columns=12;
            return ROAD;
        }
        choice=random_byte()%4;
        pattern=choice==0 ? LEDGE : choice==1 ? BEAST : GAP;
        if (route_tier>=2 && choice==1 && (random_byte()&1)) pattern=KNIGHT;
        remaining=pattern==GAP ? 2+(route_tier>=1 && (random_byte()&1))+(route_tier>=4)
                  : pattern==LEDGE ? 14 : 1;
    }
    if (--remaining==0) {
        clear_columns=10+(random_byte()%7)+(4-route_tier);
        landing_rest=5;
    }
    if (pattern==LEDGE && remaining>=4 && remaining<=8) {
        return remaining==6 ? UPPER_LEDGE|EMBER_FLAG : UPPER_LEDGE;
    }
    return pattern;
}

static void fill_slot(uint8_t slot) {
    if (generated_columns<420) ++generated_columns;

    left_edge[slot]=elevation;
    // Traverse one elevation band per road tile. Obstacles always have level lips.
    if (!shelf_run && clear_columns>=3 && generated_columns>=9) {
        if (elevation==target_elevation && !plateau) {
            uint8_t room=ground_region();
            uint8_t roll=random_byte();
            if (room==ROOM_COAST) {
                target_elevation=roll&3;
                plateau=7+random_byte()%7;
            } else {
                target_elevation=room==ROOM_WOODS ? (elevation+1+roll%4)%5 : 2+roll%3;
                plateau=3+random_byte()%7;
            }
        }
        if (elevation<target_elevation) ++elevation;
        else if (elevation>target_elevation) --elevation;
        else --plateau;
    }
    right_edge[slot]=elevation;
    uint8_t open_road=clear_columns;
    uint8_t protected_landing=landing_rest;
    lane[slot]=next_tile();
    enemy_time[slot]=enemy_right[slot]=0;
    if (encounter_due) --encounter_due;
    guarded_shelf[slot]=0;
    uint8_t spawn=0;
    if (shelf_run) {
        guarded_shelf[slot]=1;
        spawn=shelf_run==6;
        if (pressure>=2 && shelf_run==3) lane[slot]=LEDGE|EMBER_FLAG;
        if (!--shelf_run) {
            clear_columns=12;
            landing_rest=5;
        }
    } else if (landing_rest) {
        --landing_rest;
    } else if (open_road>=5 && lane[slot]==ROAD && generated_columns>=14) {
        spawn=!encounter_due || span_guard;
        span_guard=0;
    }
    if (spawn) {
        lane[slot]=regional_enemy();
        encounter_due=patrol_spacing[pressure];
    }
    // Each original enemy earns one follow-up on the next suitable stretch.
    // Use fresh columns only so backtracking cannot spawn extra enemies.
    uint8_t kind=lane[slot];
    if (spawn || kind==BEAST || kind==KNIGHT) {
        if (pending_patrols<255) ++pending_patrols;
        patrol_delay=3;
    } else if (patrol_delay) {
        --patrol_delay;
    } else if (pending_patrols && !protected_landing && kind==ROAD && open_road>=3) {
        lane[slot]=regional_enemy();
        --pending_patrols;
        patrol_delay=3;
    }
    blend_at[slot]=blend_step;
    if (blend_step && ++blend_step>BLEND_COLUMNS) blend_step=0;
    backdrop[slot]=phase|(scenery_buffer<<7);
    if (++phase==40) phase=0;
}

static void paint_column(uint16_t column,uint8_t *map) {
    uint8_t slot=column&(RING-1);
    uint8_t tiles[18], attrs[18];
    uint8_t buffer=backdrop[slot]>>7;
    uint8_t column_phase=backdrop[slot]&63;
    uint8_t mirror=column_phase>=20;
    uint8_t source=mirror ? 39-column_phase : column_phase;
    uint8_t step=blend_at[slot];
    uint8_t sky_tile=SKY_BLEND_TILE+(step>>1);
    uint16_t index=source;
    for (uint8_t y=0;y<14;++y,index+=20) {
        // The new skyline arrives before the treeline and the ground.
        uint8_t layer=buffer;
        if (step && step<horizon_edge[y]) layer^=1;
        tiles[y]=scenery_tiles[layer][index]+(layer ? 64 : 0);
        attrs[y]=scenery_palettes[layer][scenery_attrs[layer][index]]
                 | (layer ? 0 : 8) | (mirror ? S_FLIPX : 0);
        // Use one continuous sky behind both silhouettes. The drifting cloud
        // sprites still cross it, independent of the eight-pixel artwork grid.
        if (step && map==PLAYFIELD_MAP && !scenery_attrs[layer][index] &&
            scenery_tiles[layer][index]==scenery_tiles[layer][0]) {
            tiles[y]=sky_tile;
            attrs[y]=8|5;
        }
    }
    for (uint8_t y=14;y<18;++y) { tiles[y]=ABYSS; attrs[y]=3; }
    if (has_floor(lane[slot])) {
        uint8_t left=left_edge[slot], right=right_edge[slot];
        uint8_t top=14-(left>right?left:right);
        tiles[top]=left==right ? SURFACE : RAMP;
        attrs[top]=3|(left>right ? S_FLIPX : 0);
        for (uint8_t y=top+1;y<18;++y) {
            uint8_t material=buffer;
            if (step && step<12+(y-top)+((column+y*3)&7)) material^=1;
            uint8_t room=buffer_scene[material];
            tiles[y]=room==ROOM_WOODS ? SOIL_TILE : room==ROOM_COAST ? SAND_TILE : BLOCK_TILE;
            attrs[y]=3|8;
        }
    }
    uint8_t height=shelf_height(slot);
    if (height) { tiles[height>>3]=SHELF; attrs[height>>3]=3; }
    uint8_t map_x=column&31;
    VBK_REG=1; set_tiles(map_x,0,1,18,map,attrs);
    VBK_REG=0; set_tiles(map_x,0,1,18,map,tiles);
    // Camera lift reveals these sky rows above the top of the map.
    VBK_REG=1;
    for (uint8_t i=0;i<5;++i) attrs[i]=step && map==PLAYFIELD_MAP ? 8|5 : scenery_palettes[buffer][0];
    set_tiles(map_x,27,1,5,map,attrs);
    VBK_REG=0;
    for (uint8_t i=0;i<5;++i) tiles[i]=step && map==PLAYFIELD_MAP ? sky_tile : buffer_scene[buffer]==ROOM_SPIRES ? GOLD_SKY : SKY;
    set_tiles(map_x,27,1,5,map,tiles);
}

static void load_scenery(void) {
    if (scene<3) load_room_group_0(scene);
    else load_room_group_3(scene-ROOM_SPIRES);
}

static void advance_region(void) {
    if (region_age<255) ++region_age;
    if (region_age<REGION_HISTORY) return;
    if (region_age<255 && (region_age&7)) return;
    if (random_byte() >= (region_age-REGION_HISTORY)/2+12) return;
    uint8_t family=scene==ROOM_WOODS ? 0 : scene==ROOM_COAST ? 1 : 2;
    uint8_t departed=family;
    family=(family+1+(random_byte()&1))%3;
    // A return journey stays possible, but favor the unseen third landscape.
    if (family==previous_family && (random_byte()&3)) family=3-departed-family;
    previous_family=departed;
    scene=family==0 ? ROOM_WOODS : family==1 ? ROOM_COAST : ROOM_SPIRES+random_byte()%3;
    region_age=0;
    scenery_buffer^=1;
    buffer_scene[scenery_buffer]=scene;
    blend_step=1;
    load_scenery();
    palette_color_t a=playfield_palettes[4*scenery_palettes[scenery_buffer^1][0]+(buffer_scene[scenery_buffer^1]==ROOM_SPIRES ? 2 : 1)];
    palette_color_t b=playfield_palettes[4*scenery_palettes[scenery_buffer][0]+(scene==ROOM_SPIRES ? 2 : 1)];
    for (uint8_t n=0;n<4;++n) {
        uint16_t color=0;
        for (uint8_t shift=0;shift<=10;shift+=5) {
            uint16_t channel=(((a>>shift)&31)*(3-n)+((b>>shift)&31)*n)/3;
            color|=channel<<shift;
        }
        playfield_palettes[20+n]=color;
    }
    set_bkg_palette(5,1,playfield_palettes+20);
}

static void reset_run(void) {
    camera_frontier=run_distance=0;
    rival=best_distance;
    fell=show_details=0;
    seed=run_seed;
    generated_columns=elevation=plateau=camera_lift=0;
    target_elevation=2+random_byte()%3;
    contract=random_byte()&1;
    chain=chain_distance=collected=0;
    frame=0;
    health=MAX_HEALTH;
    invincible=wind=0;
    music_step=music_tick=0;
    silence_music();
    previous_family=255;
    region_age=REGION_HISTORY-48;
    blend_step=0;
    scenery_buffer=0;
    scroll=behind=0;
    phase=remaining=scene=swing=buffered=0;
    scene=random_byte()%3;
    if (scene==2) scene=ROOM_SPIRES+random_byte()%3;
    buffer_scene[0]=scene;
    facing_left=attack_left=walking=0;
    origin_in_history=1;
    span_column=0;
    clear_columns=20+random_byte()%9;
    pending_patrols=patrol_delay=0;
    encounter_due=14+random_byte()%3;
    obstacles_until_span=random_byte()%3;
    x=44; feet=FLOOR*16; speed_y=0; grounded=1; grace=5;
    pressure=route_tier=shelf_run=landing_rest=span_guard=0;
    next_milestone=250;
    score=0;
    for (uint8_t i=0;i<RING;++i) lane[i]=ROAD;
    for (uint8_t i=0;i<=20;++i) fill_slot(i);
    DISPLAY_OFF;
    load_scenery();
    for (uint8_t i=0;i<=20;++i) paint_column(i,PLAYFIELD_MAP);
    move_bkg(0,0);
    DISPLAY_ON;
}

static void move_player(uint8_t held) {
    uint8_t pixels=1+(frame&1);
    uint8_t direction=held&(J_LEFT|J_RIGHT);
    walking=0;
    if (direction!=J_LEFT && direction!=J_RIGHT) return;
    facing_left=direction==J_LEFT;
    while (pixels--) {
        uint16_t next=scroll+x+(facing_left?-1:1);
        uint8_t near_slot=(next>>3)&(RING-1);
        int16_t surface=ground_y(near_slot,next&7)*16;
        if (has_floor(lane[near_slot]) && feet>surface+16) break;
        if (facing_left) {
            if (x>60 || (behind>=BACKTRACK || (origin_in_history && scroll==behind))) {
                if (x<=12) break;
                --x;
            } else {
                --scroll;
                ++behind;
                if ((scroll&7)==7) paint_column(scroll>>3,PLAYFIELD_MAP);
            }
        } else if (x<88) {
            ++x;
        } else {
            uint8_t first_visit=!behind;
            if (behind) --behind;
            else ++camera_frontier;
            ++scroll;
            if (first_visit && scroll>BACKTRACK) origin_in_history=0;
            if (!(scroll&7)) {
                uint16_t edge=(scroll>>3)+20;
                if (first_visit) {
                    advance_region();
                    fill_slot(edge&(RING-1));
                    if (chain_distance && !--chain_distance) chain=0;
                    add_score(1);

                }
                paint_column(edge,PLAYFIELD_MAP);
            }
        }
        if (grounded && has_floor(lane[near_slot]) && feet>=surface-16 && feet<=surface+16) feet=surface;
        walking=1;
    }

}

static void die(void) {
    state=DEAD;
    run_records=0;
    if (score>best) {
        best=score;
        run_records=1;
    }
    if (run_distance>best_distance) {
        best_distance=run_distance;
        run_records|=2;
    }
    record(1);
    noise(0xd4,0x48);
}

static void take_hit(void) {
    if (invincible) return;
    --health;
    if (!health) { die(); return; }
    invincible=HIT_GRACE;
    noise(0xa3,0x58);
    tone(1350,0x82,0x2b);
}

static uint8_t special_enemy(uint8_t kind) {
    return kind>=BOAR && kind<=SENTRY;
}

// Both drawing and collision use the same position throughout the attack.
static int8_t charge_offset(uint8_t slot) {
    uint8_t t=enemy_time[slot];
    if (lane[slot]!=BOAR || t<29) return 0;
    int8_t offset=t<41 ? (t-28)*2 : t<65 ? 65-t : 0;
    return enemy_right[slot] ? offset : -offset;
}

static uint8_t enemy_floor(uint8_t slot,int8_t offset) {
    uint16_t pos=slot*8u+4+offset;
    uint8_t y=ground_y((pos>>3)&(RING-1),pos&7);
    if (lane[slot]==CRAB) {
        uint8_t t=enemy_time[slot];
        if (t>=27 && t<=59) {
            uint8_t arc=t-27;
            y-=((uint16_t)arc*(32-arc))>>3;
        }
    }
    return y;
}

static void update_distance(void) {
    uint32_t position=camera_frontier-behind+x;
    if (position>44 && position-44>run_distance) {
        uint32_t previous=run_distance;
        run_distance=position-44;
        if (rival && previous<=rival && run_distance>rival) {
            tone(1870,0xb3,0x14);
        }
    }
}

static void simulate(uint8_t held,uint8_t pressed) {
    int16_t before;
    uint8_t slot, ground;
    int16_t shelf, surface;
    if (invincible) --invincible;
    move_player(held);
    update_distance();
    slot=((uint16_t)(scroll+x)>>3)&(RING-1);
    ground=has_floor(lane[slot]);
    shelf=shelf_height(slot)*16;
    surface=ground_y(slot,(scroll+x)&7)*16;
    if (pressed&J_A) buffered=6;
    if (pressed&J_B && !swing) {
        swing=24;
        attack_left=facing_left;
        noise(0x83,0x34);
    }
    if (buffered && grace) {
        speed_y=-73; grounded=grace=buffered=0;
        tone(1350,0xa2,0x16);
    }
    if (!(held&J_A) && speed_y < -34) speed_y=-34;
    before=feet;
    speed_y+=4;
    if ((held&J_DOWN) && speed_y>0 && !grounded) speed_y+=4;
    feet+=speed_y;
    grounded=0;
    if (speed_y>=0) {
        if (shelf && before<=shelf && feet>=shelf) {
            grounded=1; feet=shelf;
        } else if (ground && before<=surface && feet>=surface) {
            grounded=1; feet=surface;
        }
    }
    if ((lane[slot]==EMBER || (lane[slot]&EMBER_FLAG)) && feet>=shelf-160 && feet<=shelf) {
        lane[slot]=lane[slot]==EMBER ? LEDGE : lane[slot]&~EMBER_FLAG;
        reward(GATHER,12);
        tone(1840,0xb2,0x16);
    }
    if (grounded) { grace=5; speed_y=0; }
    else if (grace) --grace;
    if (buffered) --buffered;
    if (feet>=132*16) { fell=1; die(); return; }
    // Only columns within axe reach can touch the runner.
    for (int8_t i=-8;i<=8;++i) {
        uint8_t target=(slot+i)&(RING-1);
        int16_t dx=(int16_t)i*8+4-((scroll+x)&7);
        uint8_t kind=lane[target];
        if (kind!=BEAST && kind!=KNIGHT && !special_enemy(kind)) continue;
        uint8_t t=enemy_time[target];
        if (special_enemy(kind) && (t || (dx>=-52 && dx<=52))) {
            if (!t) enemy_right[target]=dx<0;
            t=enemy_time[target]=t==100 ? 0 : t+1;
            if (t==1) {
                if (kind==BOAR) tone(1200,0x63,0x23);
                else if (kind==CRAB) tone(1580,0x53,0x16);
                else tone(1740,0x64,0x29);
            }
            if (kind==BOAR && t==29) noise(0x92,0x53);
            if (kind==CRAB && t==27) tone(1430,0x84,0x15);
            if (kind==CRAB && t==59) noise(0x62,0x43);
            if (kind==SENTRY && t==35) noise(0x83,0x24);
        }
        int8_t offset=charge_offset(target);
        dx+=offset;
        int16_t bottom=enemy_floor(target,offset)*16;
        int16_t head=bottom-(kind==KNIGHT || kind==SENTRY ? 22 : kind==CRAB ? 10 : kind==BOAR ? 12 : 15)*16;
        if (feet-24*16>=bottom) continue;
        int16_t front=enemy_right[target] ? -dx : dx;
        uint8_t thrust=kind==SENTRY && t>=35 && t<=47;
        if ((kind==BEAST || kind==BOAR || kind==CRAB) && (held&J_DOWN) && speed_y>0 && before<=head && feet>=head && dx>=-8 && dx<=8) {
            lane[target]=ROAD;
            feet=head;
            speed_y=-73;
            grace=grounded=0;
            reward(HUNT,16);
            tone(1670,0xb2,0x16);
            break;
        }
        if (feet<head) continue;
        int16_t reach=attack_left ? -dx : dx;
        uint8_t blocking=kind==SENTRY && front>=0 && t<48;
        if (!blocking && swing<=20 && swing>=14 && reach>=-1 && reach<=29) {
            lane[target]=ROAD; reward(HUNT,kind==KNIGHT || kind==SENTRY ? 24 : 16); noise(0xb2,0x24);
        } else if ((dx>=-6 && dx<=6) || (thrust && front>0 && front<=21)) {
            take_hit();
            if (state==DEAD) return;
        }
    }
    if (swing) --swing;
}

static void actors(void) {
    uint8_t pose=swing>20 ? 4 : swing>=14 ? 5 : !grounded ? 3 : walking ? 1+((frame>>3)&1) : 0;
    uint8_t left=swing ? attack_left : facing_left;
    oam=0;
    if (state!=DEAD && (state==PAUSED || !invincible || !(frame&4))) cel(hero_cels[pose],x-(left?31:17),(feet>>4)-32,48,left);
    if (swing>=14 && swing<=20 && state==RUN) cel(cel_slash,x+(left?-33:17),(feet>>4)-25,16,left);
    uint32_t camera=camera_frontier-behind;
    if (rival && rival+44>=camera && rival+44-camera<160) {
        uint8_t bx=(uint8_t)(rival+44-camera);
        uint16_t pos=scroll+bx;
        uint8_t slot=(pos>>3)&(RING-1);
        uint8_t y=has_floor(lane[slot]) ? ground_y(slot,pos&7) : shelf_height(slot);
        cel(cel_banner,bx-2,(y?y:FLOOR)-16,16,0);
    }
    for (int8_t i=-3;i<24;++i) {
        uint8_t slot=((scroll>>3)+i)&(RING-1);
        uint8_t kind=lane[slot];
        int16_t sx=(int16_t)i*8-(scroll&7)-4;
        if (kind==EMBER || (kind&EMBER_FLAG)) cel(cel_magic,sx,shelf_height(slot)-16-((frame>>3)&1),16,0);
        if (special_enemy(kind)) {
            uint8_t t=enemy_time[slot], right=enemy_right[slot];
            int8_t offset=charge_offset(slot);
            uint8_t y=enemy_floor(slot,offset);
            sx+=offset;
            if (t && t<25 && (t&4)) cel(cel_magic,sx,y-28,16,0);
            if (kind==SENTRY) {
                cel(beast_cels[1][t>=48],sx,y-24,16,right);
                if (t>=35 && t<=47) cel(cel_pike,sx+(right?13:-13),y-19,16,right);
            } else cel(kind==BOAR ? cel_boar : cel_crab,sx,y-16+(t && t<25 && (t&4) ? 1 : 0),16,right);
        }
        if (kind>=BEAST && kind<=KNIGHT) cel(beast_cels[kind-BEAST][(frame>>4)&1],sx,ground_y(slot,4)-24,16,0);
    }
    // The far layer drifts independently and moves at a quarter of camera speed.
    uint8_t parallax=((camera>>2)+wind)&255;
    int16_t cloud=(uint8_t)(30-parallax);
    if (cloud>232) cloud-=256;
    cel(cel_drift_cloud,cloud,12-(camera_lift>>1),24,0);
    int16_t bird=(uint8_t)(154-parallax);
    if (bird>248) bird-=256;
    cel(cel_drift_bird,bird,28-(camera_lift>>1)+((frame>>4)&1),8,0);
    for (uint8_t i=oam;i<last_oam;++i) hide_sprite(i);
    last_oam=oam;
}

static void number(char *out,uint32_t n) {
    for (uint8_t i=6;i;--i) { out[i-1]='0'+n%10; n/=10; }
}

// The CGB has no alpha blending. The alternate map puts text on the frozen
// scene while dimming the original palettes across the entire display.
static void overlay_colors(uint8_t dim) {
    palette_color_t colors[32];
    memcpy(colors,playfield_palettes,sizeof(colors));
    if (dim) {
        for (uint8_t i=0;i<32;++i) colors[i]=(colors[i]>>1)&0x3defu;
        memcpy(colors+20,state==DEAD ? epitaph_palette : journal_palette,sizeof(journal_palette));
    }
    set_bkg_palette(0,8,colors);
    for (uint8_t i=0;i<32;++i) colors[i]=dim ? (obj_palettes[i]>>1)&0x3defu : obj_palettes[i];
    set_sprite_palette(0,8,colors);
}

static void overlay_strip(uint8_t row,const uint8_t *tiles) {
    uint8_t attrs[OVERLAY_WIDTH];
    uint8_t left=((scroll>>3)+1+(scroll&7 ? 1 : 0))&31;
    uint8_t top=((uint8_t)-camera_lift>>3)+1;
    uint8_t first=32-left;
    if (first>OVERLAY_WIDTH) first=OVERLAY_WIDTH;
    for (uint8_t i=0;i<OVERLAY_WIDTH;++i) attrs[i]=0x85|(tiles[i]>=MENU_DIGITS ? 8 : 0);
    uint8_t y=(top+row)&31;
    VBK_REG=1;
    set_tiles(left,y,first,1,OVERLAY_MAP,attrs);
    if (first<OVERLAY_WIDTH) set_tiles(0,y,OVERLAY_WIDTH-first,1,OVERLAY_MAP,attrs+first);
    VBK_REG=0;
    set_tiles(left,y,first,1,OVERLAY_MAP,tiles);
    if (first<OVERLAY_WIDTH) set_tiles(0,y,OVERLAY_WIDTH-first,1,OVERLAY_MAP,tiles+first);
}

static void menu_word(uint8_t *line,uint8_t x,const char *text) {
    static const char glyphs[]=UI_GLYPHS;
    while (*text && x<OVERLAY_WIDTH) {
        uint8_t glyph=0;
        while (glyphs[glyph] && glyphs[glyph]!=*text) ++glyph;
        line[x++]=glyphs[glyph] ? glyph : 0;
        ++text;
    }
}

static void overlay_row(uint8_t row,const char *text) {
    uint8_t line[OVERLAY_WIDTH]={0};
    menu_word(line,0,text);
    overlay_strip(row,line);
}

static void menu_value(uint8_t *line,uint8_t x,uint32_t value) {
    char digits[7]="000000";
    if (value>999999UL) value=999999UL;
    number(digits,value);
    char *first=digits;
    while (*first=='0' && first<digits+5) ++first;
    menu_word(line,x,first);
}

static void center_row(uint8_t row,const char *text) {
    uint8_t line[OVERLAY_WIDTH]={0};
    menu_word(line,(OVERLAY_WIDTH-strlen(text))/2,text);
    overlay_strip(row,line);
}

static void menu_music(void) {
    center_row(12,music_enabled ? "SELECT MUSIC ON" : "SELECT MUSIC OFF");
}

static void stat_row(uint8_t row,const char *label,uint32_t value) {
    uint8_t line[OVERLAY_WIDTH]={0};
    menu_word(line,1,label);
    menu_value(line,11,value);
    overlay_strip(row,line);
}

static void run_card(void) {
    if (show_details) {
        center_row(2,"RUN STATS");
        center_row(3,"");
        stat_row(4,"DISTANCE",run_distance>>3);
        stat_row(5,"BEST DIST",best_distance>>3);
        stat_row(6,"HP /3",health);
        stat_row(7,contract==HUNT ? "HUNT /3" : "EMBERS /3",collected);
        stat_row(8,"CHAIN",chain);
        center_row(9,"");
        center_row(10,state==DEAD ? fell ? "FELL INTO PIT" : "OUT OF HEALTH" : "");
        center_row(11,"");
        center_row(12,state==PAUSED ? "B TITLE SCREEN" : "");
        center_row(13,"DOWN BACK");
        if (state==PAUSED) center_row(14,"");
        return;
    }
    uint8_t line[OVERLAY_WIDTH]={0};
    char digits[7]="000000";
    number(digits,score);
    uint8_t leading=0;
    while (leading<5 && digits[leading]=='0') ++leading;
    uint8_t left=(OVERLAY_WIDTH-(6-leading))/2;
    center_row(2,state==PAUSED ? "PAUSED" : "RUN OVER");
    center_row(3,"");
    center_row(4,state==DEAD && (run_records&1) ? "NEW BEST" : "SCORE");
    for (uint8_t row=0;row<2;++row) {
        memset(line,0,sizeof(line));
        for (uint8_t i=leading;i<6;++i) line[left+i-leading]=MENU_DIGITS+2*(digits[i]-'0')+row;
        overlay_strip(5+row,line);
    }
    center_row(7,"");
    if (state==PAUSED) {
        memset(line,0,sizeof(line));
        for (uint8_t i=0;i<MAX_HEALTH;++i) line[7+i]=i<health ? MENU_GEM : MENU_GEM_EMPTY;
        overlay_strip(8,line);
    } else {
        char record_line[12]="BEST 000000";
        number(record_line+5,best);
        uint8_t i=5;
        while (i<10 && record_line[i]=='0') ++i;
        memmove(record_line+5,record_line+i,12-i);
        center_row(8,record_line);
    }
    center_row(9,state==DEAD && (run_records&2) && !(run_records&1) ? "DISTANCE BEST" : "");
    memset(line,MENU_RULE,sizeof(line));
    overlay_strip(10,line);
    if (state==PAUSED) {
        center_row(11,"START RESUME");
        menu_music();
    } else {
        center_row(11,"START NEW RUN");
        center_row(12,"B REMATCH");
    }
    center_row(13,"DOWN STATS");
    if (state==PAUSED) center_row(14,"B TITLE SCREEN");
}

static void show_overlay(void) {
    uint16_t first=scroll>>3;
    for (uint8_t i=0;i<=20;++i) paint_column(first+i,OVERLAY_MAP);
    if (state==TITLE) {
        overlay_row(4,"   HEAD LOPPER");
        overlay_row(6,"   THE ENDLESS");
        overlay_row(7,"       PASS");
        overlay_row(10,"   START TO PLAY");
    } else {
        run_card();
    }
    wait_vbl_done();
    overlay_colors(1);
    LCDC_REG|=LCDCF_BG9C00;
    overlay_visible=1;
}

static void hide_overlay(void) {
    LCDC_REG&=~LCDCF_BG9C00;
    overlay_colors(0);
    overlay_visible=0;
}

#ifndef GATEHOUSE_ENTRY
#define GATEHOUSE_ENTRY void main(void)
#endif
GATEHOUSE_ENTRY {
    DISPLAY_OFF;
    cpu_fast();
    SPRITES_8x8;
    load_game_tiles();
    memcpy(playfield_palettes+12,road_palette,sizeof(road_palette));
    memcpy(playfield_palettes+20,journal_palette,sizeof(journal_palette));
    overlay_colors(0);
    NR52_REG=0x80; NR50_REG=0x55; NR51_REG=0xff;
    for (uint8_t i=0;i<40;++i) hide_sprite(i);
    LCDC_REG&=~LCDCF_BG9C00;
    SHOW_BKG; HIDE_WIN; SHOW_SPRITES;
    initialize_music();
    record(0);
    reset_run();
    while (1) {
        uint8_t held,pressed;
        wait_vbl_done();
        held=joypad(); pressed=held&~old_buttons; old_buttons=held;
        if (state==PAUSED) {
            if (pressed&(J_START|J_A)) {
                state=RUN;
                hide_overlay();
                music_tick=0;
            } else if (pressed&J_B) {
                state=TITLE;
                hide_overlay();
                reset_run();
                actors();
                show_overlay();
            } else if (pressed&J_SELECT) {
                music_enabled^=1;
                if (!show_details) menu_music();
            } else if (pressed&J_DOWN) {
                show_details^=1;
                run_card();
            }
            continue;
        }
        if (state==RUN) {
            if (pressed&J_START) {
                state=PAUSED;
                show_details=0;
                silence_music();
                actors();
                show_overlay();
                continue;
            }
            ++frame;
            if (!(frame&7)) ++wind;
            play_music();
            simulate(held,pressed);
            if (state==DEAD) silence_music();
        } else {
            ++idle_ticks;
            if (state==DEAD && (pressed&J_DOWN) && overlay_visible) {
                show_details^=1;
                run_card();
            } else if ((pressed&J_START) || (state==DEAD && (pressed&J_B))) {
                if (pressed&J_START) {
                    uint16_t next=seed^((uint16_t)DIV_REG<<8)^idle_ticks^sys_time;
                    if (!next || next==run_seed) next=run_seed==65535u ? 1 : run_seed+1;
                    run_seed=next;
                    save_route_seed();
                }
                state=RUN;
                hide_overlay();
                reset_run();
            }
        }
        // Keep the tile-aligned card anchored to the camera that drew it.
        if (!overlay_visible) {
            int16_t desired=66-(feet>>4);
            if (desired<0) desired=0;
            if (desired>40) desired=40;
            if (camera_lift<desired) camera_lift+=(desired-camera_lift>2 ? 2 : 1);
            else if (camera_lift>desired) --camera_lift;
            move_bkg(scroll,-camera_lift);
        }
        actors();
        if ((state==TITLE || state==DEAD) && !overlay_visible) show_overlay();
    }
}
