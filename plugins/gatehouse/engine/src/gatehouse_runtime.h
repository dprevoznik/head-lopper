#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include "art_data.h"

void load_room_group_0(uint8_t room) BANKED;
void load_room_group_1(uint8_t room) BANKED;
void load_room_group_3(uint8_t room) BANKED;
void load_room_group_2(uint8_t room) BANKED;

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

static void set_hud_tiles(uint8_t x, uint8_t y, uint8_t count, const uint8_t *tiles) {
    VBK_REG = 0;
    set_win_tiles(x,y,count,1,tiles);
}

static void print_hud(uint8_t x, uint8_t y, uint8_t width, const char *text) {
    static const char glyphs[] = UI_GLYPHS;
    uint8_t row[20], j;
    char c;
    for (uint8_t i=0; i<width; ++i) {
        c = *text;
        if (c) ++text;
        j=0;
        while (glyphs[j] && glyphs[j] != c) ++j;
        row[i] = glyphs[j] ? j : 0;
    }
    set_hud_tiles(x,y,width,row);
}

static uint8_t oam, last_oam, camera_lift;

static void cel(const uint8_t *shape, int16_t x, int16_t y, uint8_t width, uint8_t flip) {
    int16_t sx,sy;
    uint8_t attr;
    while (*shape!=255 && oam<40) {
        sx=x+(flip ? width-8-shape[0] : shape[0]);
        sy=y+shape[1]+camera_lift;
        if (sx > -8 && sx < 160 && sy > -8 && sy < 128) {
            attr = shape[3] | (flip ? S_FLIPX : 0);
            set_sprite_tile(oam,shape[2]);
            set_sprite_prop(oam,attr);
            move_sprite(oam,sx+8,sy+16);
            ++oam;
        }
        shape+=4;
    }
}

enum { TITLE, RUN, DEAD };
enum { ROAD, GAP, LEDGE, EMBER, BEAST, KNIGHT, LOW_SPAN, HIGH_SPAN, UPPER_LEDGE, BOAR, CRAB, SENTRY };
enum { SURFACE=56, STONE, ABYSS, SHELF, RAMP, SKY, GOLD_SKY };
#define FLOOR 112
#define PERCH 88
#define RING 128
#define BACKTRACK 832
#define STRIDE 96
#define COAST_SCORE 50
#define TOWER_SCORE 150
extern uint8_t scenery_tiles[320], scenery_attrs[320];
static const uint8_t masonry[] = {
    255,255, 255,127, 109,0, 255,0, 239,0, 239,0, 239,0, 0,0,
    247,0, 247,0, 247,0, 0,0, 127,0, 127,0, 127,0, 0,0,
    0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0, 0,0,
    255,255, 255,127, 126,0, 126,0, 60,0, 24,0, 0,0, 0,0,
    1,1, 3,2, 7,4, 15,8, 31,16, 63,32, 127,64, 255,128,
    255,0, 255,0, 255,0, 255,0, 255,0, 255,0, 255,0, 255,0,
    0,255, 0,255, 0,255, 0,255, 0,255, 0,255, 0,255, 0,255
};
static uint8_t lane[RING], backdrop[RING], clear_columns, pattern, remaining;
// Store both edges so walking and drawing use the same eight-pixel incline.
static uint8_t left_edge[RING], right_edge[RING];
static uint8_t elevation, target_elevation, plateau;
static uint8_t span_column, span_gap, obstacles_until_span, next_tower, tower_entered;
static uint8_t state, scene, into_scene, phase, frame;
static uint8_t grounded, grace, buffered, swing, old_buttons, x, redraw, facing_left, attack_left, walking, origin_in_history;
static int16_t feet, speed_y;
static uint16_t seed, scroll, behind;
static uint32_t score,best, camera_frontier, run_distance, best_distance, rival;
static uint8_t enemy_time[RING], enemy_right[RING], encounter_due, banner_notice;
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
    redraw=1;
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
    DISABLE_RAM_MBC5;
}

static uint8_t ground_y(uint8_t slot,uint8_t pixel) {
    uint8_t left=left_edge[slot], right=right_edge[slot];
    if (left<right) return FLOOR-8*left-pixel-1;
    if (left>right) return FLOOR-8*right-8+pixel;
    return FLOOR-8*left;
}

static uint8_t shelf_height(uint8_t slot) {
    uint8_t kind=lane[slot];
    uint8_t floor_y=ground_y(slot,4);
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
    }
    return LOW_SPAN;
}

static uint8_t next_tile(void) {
    uint8_t choice;
    if (clear_columns) { --clear_columns; return ROAD; }
    if (!remaining) {
        if (!obstacles_until_span) {
            if (!span_column) {
                span_column=1;
                bridge_form=random_byte()%3;
                opening_gap=1+(bridge_form==1);
                span_gap=1+(random_byte()%(route_tier>=2 ? 3 : 2));
            }
            return viaduct_tile();
        }
        --obstacles_until_span;
        choice=random_byte()%4;
        pattern=choice==0 ? LEDGE : choice==1 ? BEAST : GAP;
        if (route_tier>=2 && choice==1 && (random_byte()&1)) pattern=KNIGHT;
        remaining=pattern==GAP ? 2+(route_tier>=1 && (random_byte()&1))+(route_tier>=4)
                  : pattern==LEDGE ? 14 : 1;
    }
    if (--remaining==0) clear_columns=10+(random_byte()%7)+(4-route_tier);
    if (pattern==LEDGE && remaining>=4 && remaining<=8) {
        return remaining==6 ? UPPER_LEDGE|EMBER_FLAG : UPPER_LEDGE;
    }
    return pattern;
}

static void fill_slot(uint8_t slot) {
    if (generated_columns<420) ++generated_columns;
    route_tier=(generated_columns>=72)+(generated_columns>=140)+(generated_columns>=260)+(generated_columns>=400);
    left_edge[slot]=elevation;
    // Traverse one elevation band per road tile. Obstacles always have level lips.
    if (clear_columns>=3 && generated_columns>=9) {
        if (elevation==target_elevation && !plateau) {
            target_elevation=(elevation+1+random_byte()%4)%5;
            plateau=3+random_byte()%7;
        }
        if (elevation<target_elevation) ++elevation;
        else if (elevation>target_elevation) --elevation;
        else --plateau;
    }
    right_edge[slot]=elevation;
    uint8_t open_road=clear_columns;
    lane[slot]=next_tile();
    enemy_time[slot]=enemy_right[slot]=0;
    if (encounter_due) --encounter_due;
    if (!encounter_due && open_road>=5 && lane[slot]==ROAD && generated_columns>=14) {
        lane[slot]=scene==ROOM_WOODS ? BOAR : scene==ROOM_COAST ? CRAB : SENTRY;
        encounter_due=45;
    }
    backdrop[slot]=phase;
    if (++phase==40) phase=0;
}

static void paint_column(uint16_t column) {
    uint8_t slot=column&(RING-1);
    uint8_t tiles[16], attrs[16];
    uint8_t mirror=backdrop[slot]>=20;
    uint8_t source=mirror ? 39-backdrop[slot] : backdrop[slot];
    uint16_t index=source;
    for (uint8_t y=0;y<14;++y,index+=20) {
        tiles[y]=scenery_tiles[index];
        attrs[y]=scenery_attrs[index]^(mirror?S_FLIPX:0);
    }
    tiles[14]=tiles[15]=ABYSS;
    attrs[14]=attrs[15]=3;
    if (has_floor(lane[slot])) {
        uint8_t left=left_edge[slot], right=right_edge[slot];
        uint8_t top=14-(left>right?left:right);
        tiles[top]=left==right ? SURFACE : RAMP;
        attrs[top]=3|(left>right ? S_FLIPX : 0);
        for (uint8_t y=top+1;y<16;++y) { tiles[y]=STONE; attrs[y]=3; }
    }
    uint8_t height=shelf_height(slot);
    if (height) { tiles[height>>3]=SHELF; attrs[height>>3]=3; }
    VBK_REG=1; set_bkg_tiles(column&31,0,1,16,attrs);
    VBK_REG=0; set_bkg_tiles(column&31,0,1,16,tiles);
}

static void scenery(void) {
    DISPLAY_OFF;
    if (scene<3) load_room_group_0(scene);
    else if (scene<6) load_room_group_1(scene-3);
    else if (scene<ROOM_SPIRES) load_room_group_2(scene-6);
    else load_room_group_3(scene-ROOM_SPIRES);
    for (uint8_t i=0;i<=20;++i) paint_column((scroll>>3)+i);
    VBK_REG=1;
    fill_bkg_rect(0,27,32,5,0);
    VBK_REG=0;
    fill_bkg_rect(0,27,32,5,scene==ROOM_SPIRES ? GOLD_SKY : SKY);
    move_bkg(scroll,-camera_lift);
    DISPLAY_ON;
}

static void reset_run(void) {
    camera_frontier=run_distance=0;
    rival=best_distance;
    banner_notice=0;
    encounter_due=14;
    seed=run_seed;
    generated_columns=elevation=plateau=camera_lift=0;
    target_elevation=2+random_byte()%3;
    contract=random_byte()&1;
    chain=chain_distance=collected=0;
    frame=0;
    tower_entered=0;
    next_tower=ROOM_SPIRES;
    scroll=behind=0;
    into_scene=phase=remaining=scene=swing=buffered=0;
    facing_left=attack_left=walking=0;
    origin_in_history=1;
    span_column=obstacles_until_span=0;
    clear_columns=18;
    x=44; feet=FLOOR*16; speed_y=0; grounded=1; grace=5;
    score=0; redraw=1;
    for (uint8_t i=0;i<RING;++i) lane[i]=ROAD;
    for (uint8_t i=0;i<=20;++i) fill_slot(i);
    scenery();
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
                if ((scroll&7)==7) paint_column(scroll>>3);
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
                    fill_slot(edge&(RING-1));
                    if (chain_distance && !--chain_distance) chain=0;
                    add_score(1);
                    ++into_scene;
                    if (tower_entered && into_scene==STRIDE) {
                        into_scene=0;
                        scene=next_tower;
                        if (++next_tower==ROOM_COUNT) next_tower=ROOM_SPIRES;
                        scenery();
                    }
                }
                paint_column(edge);
            }
        }
        if (grounded && has_floor(lane[near_slot]) && feet>=surface-16 && feet<=surface+16) feet=surface;
        walking=1;
    }

}

static void die(void) {
    state=DEAD; redraw=1;
    if (score>best) best=score;
    if (run_distance>best_distance) best_distance=run_distance;
    record(1);
    noise(0xd4,0x48);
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
            banner_notice=75;
            redraw=1;
            tone(1870,0xb3,0x14);
        }
    }
    if (banner_notice && !--banner_notice) redraw=1;
}

static void simulate(uint8_t held,uint8_t pressed) {
    int16_t before;
    uint8_t slot, ground;
    int16_t shelf, surface;
    move_player(held);
    update_distance();
    slot=((uint16_t)(scroll+x)>>3)&(RING-1);
    ground=has_floor(lane[slot]);
    shelf=shelf_height(slot)*16;
    surface=ground_y(slot,(scroll+x)&7)*16;
    if (pressed&J_A) buffered=6;
    if (pressed&J_B && !swing) { swing=24; attack_left=facing_left; }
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
    if (feet>=132*16) { die(); return; }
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
        } else if ((dx>=-6 && dx<=6) || (thrust && front>0 && front<=21)) { die(); return; }
    }
    if (swing) --swing;
}

static void actors(void) {
    uint8_t pose=swing>20 ? 4 : swing>=14 ? 5 : !grounded ? 3 : walking ? 1+((frame>>3)&1) : 0;
    uint8_t left=swing ? attack_left : facing_left;
    oam=0;
    if (state!=DEAD) cel(hero_cels[pose],x-(left?31:17),(feet>>4)-32,48,left);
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
    for (uint8_t i=oam;i<last_oam;++i) hide_sprite(i);
    last_oam=oam;
}

static void number(char *out,uint32_t n) {
    for (uint8_t i=6;i;--i) { out[i-1]='0'+n%10; n/=10; }
}

static void hud(void) {
    char live[]="RUN 000000";
    char high[]="BEST 000000";
    if (!redraw) return;
    redraw=0;
    number(live+4,score); number(high+5,best);
    if (state==TITLE) {
        print_hud(0,0,20,"HEAD LOPPER  / START");
        print_hud(0,1,20,"A JUMP   B AXE");
    } else if (state==DEAD) {
        print_hud(0,0,2,"R "); print_hud(2,0,6,live+4); print_hud(8,0,1," "); print_hud(9,0,11,high);
        print_hud(0,1,20,"START NEW  B REMATCH");
    } else {
        print_hud(0,0,2,"R ");
        print_hud(2,0,6,live+4);
        print_hud(8,0,1," ");
        print_hud(9,0,11,high);
        char meter[]="0/3   CHAIN 0";
        meter[0]='0'+collected;
        meter[12]='0'+chain;
        if (banner_notice) { print_hud(0,1,20,"DISTANCE RECORD!"); return; }
        print_hud(0,1,7,contract==HUNT ? "HUNT" : "EMBERS");
        print_hud(7,1,13,meter);
    }
}

#ifndef GATEHOUSE_ENTRY
#define GATEHOUSE_ENTRY void main(void)
#endif
GATEHOUSE_ENTRY {
    uint8_t attrs[20];
    DISPLAY_OFF;
    cpu_fast();
    SPRITES_8x8;
    VBK_REG=0;
    set_sprite_data(0,sizeof(sprite_tiles_0)/16,sprite_tiles_0);
    set_bkg_data(0,sizeof(ui_tiles)/16,ui_tiles);
    set_bkg_data(SURFACE,sizeof(masonry)/16,masonry);
    VBK_REG=1;
#ifdef EXTRA_OBJECT_TILES
    set_sprite_data(0,sizeof(sprite_tiles_1)/16,sprite_tiles_1);
#endif
    for (uint8_t i=0;i<20;++i) attrs[i]=5;
    set_win_tiles(0,0,20,1,attrs); set_win_tiles(0,1,20,1,attrs);
    VBK_REG=0;
    set_sprite_palette(0,sizeof(obj_palettes)/sizeof(palette_color_t)/4,obj_palettes);
    move_win(7,128);
    NR52_REG=0x80; NR50_REG=0x55; NR51_REG=0xff;
    for (uint8_t i=0;i<40;++i) hide_sprite(i);
    SHOW_BKG; SHOW_WIN; SHOW_SPRITES;
    seed=0x715d;
    record(0);
    reset_run();
    while (1) {
        uint8_t held,pressed;
        wait_vbl_done();
        ++frame;
        held=joypad(); pressed=held&~old_buttons; old_buttons=held;
        if (state==RUN) {
            simulate(held,pressed);
            if (state==RUN && score>=TOWER_SCORE && !tower_entered) {
                tower_entered=1;
                scene=ROOM_SPIRES;
                encounter_due=0;
                next_tower=ROOM_GALLERY;
                into_scene=0;
                scenery();
            } else if (state==RUN && scene==ROOM_WOODS && score>=COAST_SCORE) {
                scene=ROOM_COAST;
                encounter_due=0;
                into_scene=0;
                scenery();
            }
        }
        else if ((pressed&J_START) || (state==DEAD && (pressed&J_B))) {
            if (pressed&J_START) {
                uint16_t next=seed^(((uint16_t)DIV_REG<<8)|frame);
                if (!next || next==run_seed) next=run_seed==65535u ? 1 : run_seed+1;
                run_seed=next;
            }
            state=RUN; reset_run();
        }
        int16_t desired=66-(feet>>4);
        if (desired<0) desired=0;
        if (desired>40) desired=40;
        if (camera_lift<desired) camera_lift+=(desired-camera_lift>2 ? 2 : 1);
        else if (camera_lift>desired) --camera_lift;
        move_bkg(scroll,-camera_lift);
        actors(); hud();
    }
}
