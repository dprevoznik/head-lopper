#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include "art_data.h"

#define FLOOR 112
#define MAX_ENEMIES 3
#define MAX_HEADS 3
#define ATTACK_LENGTH 28
#define ACTIVE_FIRST 9
#define ACTIVE_LAST 13
#define PULSE_LENGTH 24
#define COOLDOWN (30u * 60u)
#define MAX_HEALTH 4
#define KING_HEALTH 6

enum { INTRO, PLAYING, FALLEN, CLEARED };
enum { BEAST, SHIELD, WARDEN };
enum { HUNT, WINDUP, CHARGE, OPEN };
enum { KING_RUSH, KING_STOMP };
enum { MSG_ROUTE=ROOM_COUNT, MSG_EXIT, MSG_PULSE, MSG_RECHARGING, MSG_RESTED, MSG_KING };

typedef struct {
    int16_t x;
    uint8_t kind, health, mode, timer, stun, hit, swing;
    int8_t direction;
} Enemy;

typedef struct {
    int16_t x, y;
    int8_t direction, rise;
    uint8_t life;
} Head;

void load_room_group_0(uint8_t room) BANKED;
void load_room_group_1(uint8_t room) BANKED;
void load_room_group_2(uint8_t room) BANKED;

static const uint8_t *const hero_cels[] = {cel_hero_0,cel_hero_1,cel_hero_2,
                                         cel_hero_3,cel_hero_4,cel_hero_5};
static const uint8_t *const beast_cels[][2] = {
    {cel_enemy_0_0,cel_enemy_0_1}, {cel_enemy_1_0,cel_enemy_1_1}
};
static const uint8_t *const king_cels[] = {cel_king_0,cel_king_1,cel_king_2};
static const char *const hints[] = {
    " A JUMP  B AXE", " JUMP THE CRACK", " USE THE LEDGE",
    " THE SPAN IS OUT", " UP+B AGATHA", " WATCH BOTH SIDES",
    " REST AT THE FIRE", " UP+B AGATHA", " JUMP THE SHOCK"
};

static Enemy enemies[MAX_ENEMIES];
static Head heads[MAX_HEADS];
static uint8_t room, state, frame, health, kills, attack, pulse, hurt, wave;
static uint8_t oam, last_oam, status_flash;
static uint8_t checkpoint_kills, rested, last_hud_king;
static uint8_t king_attack, king_turn, shock_life;
static int8_t shock_direction;
static int16_t shock_x, safe_x;
static uint16_t cooldown, room_age, last_tick;
static int16_t px, py, velocity;
static int8_t facing, knockback;
static uint8_t previous_buttons, on_ground, exit_open;
static uint8_t last_hud_health, last_hud_charge, last_hud_message, last_hud_kills;
static uint8_t state_drawn;

static int16_t distance(int16_t a, int16_t b) {
    return a > b ? a-b : b-a;
}

static uint8_t over_pit(int16_t x) {
    return x>=terrain[room].pit_left && x<terrain[room].pit_right;
}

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

static void hud_portrait(uint8_t charge) {
    uint8_t row[2];
    row[0]=UI_PORTRAIT;
    row[1]=UI_PORTRAIT+1;
    set_hud_tiles(0,0,2,row);
    row[0]=UI_PORTRAIT+2;
    row[1]=UI_PORTRAIT+3;
    set_hud_tiles(0,1,2,row);
    row[0]=charge==8?5:6;
    row[1]=row[0];
    VBK_REG=1;
    set_win_tiles(0,0,2,1,row);
    set_win_tiles(0,1,2,1,row);
    VBK_REG=0;
}

static void draw_hud(void) {
    uint8_t charge, message, bar, king_hp;
    char label[18];
    const char *text;
    if (state!=PLAYING) {
        if (state_drawn == state) return;
        state_drawn=state;
        hud_portrait(8);
        if (state==INTRO) {
            print_hud(2,0,18," HEAD LOPPER");
            print_hud(2,1,18," START TO ENTER");
        } else if (state==FALLEN) {
            print_hud(2,0,18," NORGAL FELL");
            print_hud(2,1,18," START TO RETRY");
        } else {
            print_hud(2,0,18," PASS CLEARED!");
            print_hud(2,1,18," START FOR REPLAY");
        }
        return;
    }
    charge = cooldown ? (uint8_t)((COOLDOWN-cooldown)/225u) : 8;
    king_hp=enemies[0].health;
    if (pulse) message=MSG_PULSE;
    else if (status_flash) message=MSG_RECHARGING;
    else if (room==ROOM_BOSS) message=MSG_KING;
    else if (room==ROOM_REST && !rested) message=MSG_ROUTE;
    else if (room==ROOM_REST && px<122) message=MSG_RESTED;
    else if (terrain[room].pit_right && px<terrain[room].pit_right+2) message=MSG_ROUTE;
    else if (exit_open) message=MSG_EXIT;
    else message=MSG_ROUTE;
    if (charge != last_hud_charge) {
        last_hud_charge=charge;
        hud_portrait(charge);
        bar=UI_BAR+charge;
        set_hud_tiles(19,0,1,&bar);
    }
    if (health != last_hud_health || kills != last_hud_kills) {
        last_hud_health=health;
        last_hud_kills=kills;
        label[0]=' ';
        label[1]='H'; label[2]='P'; label[3]=' ';
        for (uint8_t i=0; i<MAX_HEALTH; ++i) label[4+i]=i<health?'+':'-';
        label[8]=' '; label[9]=' '; label[10]='L'; label[11]='O';
        label[12]='P'; label[13]=' '; label[14]=kills>=10?'0'+kills/10:' ';
        label[15]='0'+kills%10; label[16]='\0';
        print_hud(2,0,17,label);
    }
    if (message != last_hud_message || (message==MSG_KING && king_hp!=last_hud_king)) {
        last_hud_message=message;
        last_hud_king=king_hp;
        if (message==MSG_KING) {
            label[0]=' '; label[1]='K'; label[2]='I'; label[3]='N'; label[4]='G'; label[5]=' ';
            for (uint8_t i=0;i<KING_HEALTH;++i) label[6+i]=i<king_hp?'+':'-';
            label[12]='\0';
            text=label;
        } else {
            text=message==MSG_PULSE ? " AGATHA SAYS HAH!" :
                 message==MSG_EXIT ? " EXIT RIGHT  >" :
                 message==MSG_RECHARGING ? " PULSE RECHARGING" :
                 message==MSG_RESTED ? " WARMTH RESTORED" : hints[room];
        }
        print_hud(2,1,18,text);
    }
}

static void cel(const uint8_t *shape, int16_t x, int16_t y, uint8_t width, uint8_t flip) {
    int16_t sx,sy;
    uint8_t attr;
    while (*shape!=255 && oam<40) {
        sx=x+(flip ? width-8-shape[0] : shape[0]);
        sy=y+shape[1];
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

static void draw_actors(void) {
    uint8_t pose, facing_left, anim;
    int16_t x, y, radius;
    oam=0;
    facing_left=facing<0;
    if (attack) {
        pose = attack > ATTACK_LENGTH-ACTIVE_FIRST ? 4
             : attack >= ATTACK_LENGTH-ACTIVE_LAST ? 5 : 0;
    } else if (!on_ground) {
        pose=3;
    } else if (previous_buttons & (J_LEFT|J_RIGHT)) {
        pose=1+((frame>>3)&1);
    } else {
        pose=0;
    }
    if (state!=FALLEN && (!hurt || !(frame&4))) {
        x=px-(facing_left?31:17);
        cel(hero_cels[pose],x,(py>>4)-32,48,facing_left);
        if (pose==5 && attack>=ATTACK_LENGTH-11) {
            cel(cel_slash,px+(facing_left?-35:21),(py>>4)-24,16,facing_left);
        }
    }
    for (uint8_t i=0; i<MAX_ENEMIES; ++i) {
        Enemy *e=&enemies[i];
        if (!e->health || (e->hit && (frame&2))) continue;
        if (e->kind==WARDEN) {
            anim=e->stun || e->mode==OPEN ? 2 : e->mode==WINDUP || e->mode==CHARGE ? 1 : 0;
            cel(king_cels[anim],e->x-20,FLOOR-48,40,e->direction>0);
        } else {
            anim=e->mode==HUNT || e->mode==CHARGE ? (frame>>3)&1 : 0;
            cel(beast_cels[e->kind][anim],e->x-8,FLOOR-24,16,e->direction>0);
        }
        if ((e->mode==WINDUP && !(frame&4)) || (e->stun && !(frame&8))) {
            if (e->kind==WARDEN) {
                y=king_attack==KING_STOMP && !e->stun?FLOOR-14:FLOOR-62;
            } else {
                y=FLOOR-36;
            }
            cel(cel_magic,e->x-8,y,16,0);
        }
    }
    if (shock_life) cel(cel_magic,shock_x-8,FLOOR-15,16,0);
    if (pulse) {
        radius=10+(PULSE_LENGTH-pulse)*2;
        y=(py>>4)-22;
        cel(cel_agatha,px-8,y-18,16,0);
        cel(cel_magic,px-radius-8,y,16,0);
        cel(cel_magic,px+radius-8,y-2,16,0);
    }
    for (uint8_t i=0; i<MAX_HEADS; ++i) {
        if (heads[i].life) cel(cel_head,heads[i].x-8,(heads[i].y>>4)-8,16,heads[i].direction<0);
    }
    for (uint8_t i=oam; i<last_oam; ++i) hide_sprite(i);
    last_oam=oam;
}

static void spawn(uint8_t index, uint8_t kind, int16_t x, int8_t direction) {
    Enemy *e=&enemies[index];
    e->x=x;
    e->kind=kind;
    e->health=kind==WARDEN?KING_HEALTH:1;
    e->mode=HUNT;
    e->direction=direction;
    e->timer=e->stun=e->hit=e->swing=0;
}

static void enter_room(uint8_t index) {
    room=index;
    checkpoint_kills=kills;
    DISPLAY_OFF;
    if (room<3) load_room_group_0(room);
    else if (room<6) load_room_group_1(room-3);
    else load_room_group_2(room-6);
    for (uint8_t i=0; i<MAX_ENEMIES; ++i) enemies[i].health=0;
    for (uint8_t i=0; i<MAX_HEADS; ++i) heads[i].life=0;
    px=safe_x=20;
    py=FLOOR<<4;
    wave=exit_open=attack=pulse=hurt=status_flash=rested=0;
    shock_life=king_turn=0;
    king_attack=KING_RUSH;
    facing=1;
    velocity=0;
    room_age=0;
    knockback=0;
    on_ground=1;
    state_drawn=255;
    last_hud_health=last_hud_charge=last_hud_message=last_hud_kills=last_hud_king=255;
    switch (room) {
        case ROOM_CRAG: spawn(0,BEAST,139,-1); break;
        case ROOM_RIDGE: spawn(0,BEAST,138,-1); break;
        case ROOM_BRIDGE: spawn(0,SHIELD,146,-1); break;
        case ROOM_FEN: spawn(0,BEAST,139,-1); break;
        case ROOM_CAIRNS: spawn(0,SHIELD,112,-1); spawn(1,BEAST,150,-1); break;
        case ROOM_GATE: spawn(0,BEAST,137,-1); break;
        case ROOM_BOSS: spawn(0,WARDEN,122,-1); break;
    }
    draw_actors();
    draw_hud();
    DISPLAY_ON;
}

static void damage_player(int8_t direction) {
    if (!health || hurt || pulse) return;
    if (--health==0) {
        state=FALLEN;
        noise(0xB4,0x65);
        return;
    }
    hurt=57;
    knockback=direction*2;
    velocity=-35;
    attack=0;
    on_ground=0;
    noise(0xA2,0x43);
}

static void lop(Enemy *e) {
    Head *h=&heads[kills%MAX_HEADS];
    h->x=e->x;
    h->y=(e->kind==WARDEN?FLOOR-34:FLOOR-18)<<4;
    h->direction=e->x<px?-1:1;
    h->rise=-60;
    h->life=40;
    ++kills;
    noise(0xB2,0x26);
}

static void use_pulse(void) {
    if (cooldown) {
        status_flash=48;
        tone(1540,0x61,0);
        return;
    }
    cooldown=COOLDOWN;
    pulse=PULSE_LENGTH;
    shock_life=0;
    tone(1720,0xB4,0x3A);
    for (uint8_t i=0; i<MAX_ENEMIES; ++i) {
        Enemy *e=&enemies[i];
        if (!e->health || distance(e->x,px)>61) continue;
        e->stun=e->kind==WARDEN?76:110;
        e->mode=OPEN;
        e->timer=48;
        e->direction=e->x<px?-1:1;
        if (!over_pit(e->x+e->direction*8)) e->x+=e->direction*8;
    }
}

static void swing(void) {
    int16_t reach;
    if (attack > ATTACK_LENGTH-ACTIVE_FIRST || attack < ATTACK_LENGTH-ACTIVE_LAST) return;
    if ((py>>4)<FLOOR-22) return;
    for (uint8_t i=0; i<MAX_ENEMIES; ++i) {
        Enemy *e=&enemies[i];
        reach=(e->x-px)*facing;
        if (!e->health || e->swing || reach < -3 || reach > (e->kind==WARDEN?43:31)) continue;
        e->swing=1;
        if (e->kind!=BEAST && !e->stun && e->mode!=OPEN) {
            tone(1890,0xA2,0);
            continue;
        }
        if (--e->health) {
            e->hit=13;
            e->mode=OPEN;
            e->stun=0;
            e->timer=22;
            e->x+=facing*9;
            noise(0xA2,0x35);
        } else {
            lop(e);
        }
    }
}

static void move_player(uint8_t buttons, uint8_t pressed) {
    int16_t old_y=py;
    int16_t floor;
    const Terrain *ground=&terrain[room];
    int8_t move=!!(buttons&J_RIGHT) - !!(buttons&J_LEFT);
    if (!attack && move) facing=move;
    if (!attack && !hurt && move) px+=move;
    if (hurt>44) px+=knockback;
    else if (attack && (frame&1)) px+=move;
    if (px<8) px=8;
    if (px>151) px=151;

    if ((pressed&J_A) && on_ground && !attack) {
        velocity=-76;
        on_ground=0;
        tone(1510,0x83,0x12);
    }
    py+=velocity;
    floor=(over_pit(px)?148:FLOOR)<<4;
    for (uint8_t i=0;i<2;++i) {
        const Ledge *ledge=&ground->ledges[i];
        if (px>=ledge->left && px<ledge->right && velocity>=0 && old_y<=((int16_t)ledge->y<<4)) {
            floor=(int16_t)ledge->y<<4;
        }
    }
    if (py>=floor) {
        if (over_pit(px) && floor==(148<<4)) {
            hurt=pulse=0;
            damage_player(0);
            px=safe_x;
            py=FLOOR<<4;
            velocity=0;
            on_ground=1;
            return;
        }
        py=floor;
        velocity=0;
        on_ground=1;
        if (floor==(FLOOR<<4) && !hurt) safe_x=px;
    } else {
        velocity+=5;
        on_ground=0;
    }
    if ((pressed&J_B) && !attack) {
        if (buttons&J_UP) {
            use_pulse();
        } else {
            attack=ATTACK_LENGTH;
            for (uint8_t i=0; i<MAX_ENEMIES; ++i) enemies[i].swing=0;
            tone(1320,0x81,0x21);
        }
    }
}

static void move_enemy(Enemy *e) {
    int16_t gap, old_x=e->x;
    uint8_t king=e->kind==WARDEN;
    uint8_t melee=king?53:25;
    if (!e->health) return;
    if (room==ROOM_BRIDGE && px<120 && e->mode==HUNT && e->x>=140) return;
    if (e->hit) --e->hit;
    if (e->stun) {
        --e->stun;
        return;
    }
    gap=distance(e->x,px);
    if (e->mode==HUNT) {
        e->direction=e->x>px?-1:1;
        if (gap <= melee) {
            e->mode=WINDUP;
            if (king) {
                king_attack=king_turn++&1;
                e->timer=e->health>3?46:36;
            } else {
                e->timer=24;
            }
        } else if ((frame & (e->kind==SHIELD ? 3 : 1))==0) {
            e->x+=e->direction;
        }
    } else if (e->mode==WINDUP) {
        if (--e->timer==0) {
            if (king && king_attack==KING_STOMP) {
                shock_x=e->x;
                shock_direction=e->direction;
                shock_life=72;
                e->mode=OPEN;
                e->timer=68;
                noise(0xD4,0x67);
            } else {
                e->mode=CHARGE;
                e->timer=king?(e->health>3?23:28):14;
                if (king) noise(0xA3,0x56);
            }
        }
    } else if (e->mode==CHARGE) {
        e->x+=e->direction*(king && e->health<=3?3:e->kind==SHIELD?1:2);
        if (distance(e->x,px)<(king?18:11) && (py>>4)>FLOOR-17) {
            damage_player(e->direction);
        }
        if (--e->timer==0) {
            e->mode=OPEN;
            e->timer=king?74:42;
        }
    } else if (--e->timer==0) {
        e->mode=HUNT;
    }
    if (over_pit(e->x)) e->x=old_x;
    if (e->x<0) e->x=0;
    if (e->x>159) e->x=159;
}

static void update_shock(void) {
    if (!shock_life) return;
    shock_x+=shock_direction*3;
    --shock_life;
    if (shock_x<-8 || shock_x>167) shock_life=0;
    else if (distance(shock_x,px)<9 && (py>>4)>FLOOR-16) damage_player(shock_direction);
}

static void update_play(uint8_t buttons, uint8_t pressed, uint16_t elapsed) {
    uint8_t alive=0;
    ++room_age;
    if (hurt) --hurt;
    if (pulse) --pulse;
    cooldown = cooldown > elapsed ? cooldown - elapsed : 0;
    if (status_flash) --status_flash;
    if (attack) --attack;
    move_player(buttons,pressed);
    if (state!=PLAYING) return;
    swing();
    update_shock();
    for (uint8_t i=0; i<MAX_ENEMIES; ++i) {
        move_enemy(&enemies[i]);
        if (enemies[i].health) ++alive;
    }
    if (state!=PLAYING) return;
    for (uint8_t i=0; i<MAX_HEADS; ++i) {
        Head *h=&heads[i];
        if (!h->life) continue;
        --h->life;
        h->y+=h->rise;
        h->rise+=5;
        h->x+=h->direction;
        if (h->y>(FLOOR-4)<<4) {
            h->y=(FLOOR-4)<<4;
            h->rise=0;
        }
    }
    if (room==ROOM_REST && !rested && px>=74 && px<=84) {
        rested=1;
        health=MAX_HEALTH;
        tone(1660,0x94,0x15);
    }
    if ((room==ROOM_FEN || room==ROOM_GATE) && !wave && (room_age>=106 || !alive)) {
        spawn(1,room==ROOM_GATE?SHIELD:BEAST,2,1);
        spawn(2,BEAST,155,-1);
        wave=1;
        alive+=2;
    }
    if (room==ROOM_BOSS && !wave && enemies[0].health==3) {
        spawn(1,BEAST,1,1);
        wave=1;
        ++alive;
    }
    if (!alive && !exit_open) {
        tone(1790,0xC3,0x15);
        if (room==ROOM_BOSS) {
            shock_life=0;
            state=CLEARED;
        } else {
            exit_open=1;
        }
    }
    if (exit_open && px>=149 && (buttons&J_RIGHT)) enter_room(room+1);
}

#ifndef GATEHOUSE_ENTRY
#define GATEHOUSE_ENTRY void main(void)
#endif

GATEHOUSE_ENTRY {
    uint8_t buttons, pressed, line[20];
    uint16_t elapsed, tick;
    DISPLAY_OFF;
    cpu_fast();
    SPRITES_8x8;
    VBK_REG=0;
    set_sprite_data(0,sizeof(sprite_tiles_0)/16,sprite_tiles_0);
    set_bkg_data(0,sizeof(ui_tiles)/16,ui_tiles);
    VBK_REG=1;
#ifdef EXTRA_OBJECT_TILES
    set_sprite_data(0,sizeof(sprite_tiles_1)/16,sprite_tiles_1);
#endif
    for (uint8_t i=0; i<20; ++i) line[i]=5;
    set_win_tiles(0,0,20,1,line);
    set_win_tiles(0,1,20,1,line);
    VBK_REG=0;
    set_sprite_palette(0,sizeof(obj_palettes)/sizeof(palette_color_t)/4,obj_palettes);
    move_win(7,128);
    NR52_REG=0x80;
    NR50_REG=0x55;
    NR51_REG=0xFF;
    for (uint8_t i=0; i<40; ++i) hide_sprite(i);
    SHOW_BKG;
    SHOW_WIN;
    SHOW_SPRITES;
    health=MAX_HEALTH;
    state=INTRO;
    enter_room(0);
    last_tick=sys_time;
    while (1) {
        wait_vbl_done();
        tick=sys_time;
        elapsed=tick-last_tick;
        last_tick=tick;
        ++frame;
        buttons=joypad();
        pressed=buttons&~previous_buttons;
        if (state==PLAYING) {
            update_play(buttons,pressed,elapsed);
        } else if (pressed&J_START) {
            if (state==CLEARED) kills=0;
            if (state==FALLEN) kills=checkpoint_kills;
            health=MAX_HEALTH;
            cooldown=0;
            if (state==CLEARED) room=0;
            state=PLAYING;
            enter_room(room);
        }
        previous_buttons=buttons;
        draw_actors();
        draw_hud();
    }
}
