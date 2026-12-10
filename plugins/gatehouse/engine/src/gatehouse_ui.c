#pragma bank 255
#include <gb/cgb.h>
#include <string.h>
#include "art_data.h"
#include "room_art.h"
#include "gatehouse_ui.h"

#define OVERLAY_MAP ((uint8_t *)0x9c00u)
#define OVERLAY_WIDTH 18
static const RunCard *card;

static void number(char *out,uint32_t n) {
    for (uint8_t i=6;i;--i) { out[i-1]='0'+n%10; n/=10; }
}

static void overlay_strip(uint8_t row,const uint8_t *tiles) {
    uint8_t attrs[OVERLAY_WIDTH];
    uint8_t left=card->left;
    uint8_t top=card->top;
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
    center_row(12,card->music_enabled ? "SELECT MUSIC ON" : "SELECT MUSIC OFF");
}

static void stat_row(uint8_t row,const char *label,uint32_t value) {
    uint8_t line[OVERLAY_WIDTH]={0};
    menu_word(line,1,label);
    menu_value(line,11,value);
    overlay_strip(row,line);
}

static const char *death_cause(void) {
    return card->fell==MISSED_LEDGE ? "MISSED A LEDGE" : card->fell==FELL_IN_PIT ? "FELL INTO PIT" : "OUT OF HEALTH";
}

static void run_card(void) {
    if (card->show_details) {
        center_row(2,"RUN STATS");
        center_row(3,"");
        stat_row(4,"DISTANCE",card->run_distance>>3);
        stat_row(5,"BEST DIST",card->best_distance>>3);
        stat_row(6,"HP /3",card->health);
        stat_row(7,"HUNT /3",card->hunt_kills);
        stat_row(8,"CHAIN",card->chain);
        center_row(9,"");
        center_row(10,card->state==DEAD ? death_cause() : "");
        center_row(11,card->state==DEAD ? "START NEW RUN" : "");
        center_row(12,card->state==PAUSED ? "B TITLE SCREEN" : "B REMATCH");
        center_row(13,"DOWN BACK");
        if (card->state==PAUSED) center_row(14,"");
        return;
    }
    uint8_t line[OVERLAY_WIDTH]={0};
    char digits[7]="000000";
    number(digits,card->score);
    uint8_t leading=0;
    while (leading<5 && digits[leading]=='0') ++leading;
    uint8_t left=(OVERLAY_WIDTH-(6-leading))/2;
    center_row(2,card->state==PAUSED ? "PAUSED" : "RUN OVER");
    center_row(3,"");
    center_row(4,card->state==DEAD && (card->run_records&1) ? "NEW BEST" : "SCORE");
    for (uint8_t row=0;row<2;++row) {
        memset(line,0,sizeof(line));
        for (uint8_t i=leading;i<6;++i) line[left+i-leading]=MENU_DIGITS+2*(digits[i]-'0')+row;
        overlay_strip(5+row,line);
    }
    center_row(7,card->state==DEAD ? death_cause() : "");
    if (card->state==PAUSED) {
        memset(line,0,sizeof(line));
        for (uint8_t i=0;i<MAX_HEALTH;++i) line[7+i]=i<card->health ? MENU_GEM : MENU_GEM_EMPTY;
        overlay_strip(8,line);
    } else {
        char record_line[12]="BEST 000000";
        number(record_line+5,card->best);
        uint8_t i=5;
        while (i<10 && record_line[i]=='0') ++i;
        memmove(record_line+5,record_line+i,12-i);
        center_row(8,record_line);
    }
    center_row(9,card->state==DEAD && (card->run_records&2) && !(card->run_records&1) ? "DISTANCE BEST" : "");
    memset(line,MENU_RULE,sizeof(line));
    overlay_strip(10,line);
    if (card->state==PAUSED) {
        center_row(11,"START RESUME");
        menu_music();
    } else {
        center_row(11,"START NEW RUN");
        center_row(12,"B REMATCH");
    }
    center_row(13,"DOWN STATS");
    if (card->state==PAUSED) center_row(14,"B TITLE SCREEN");
}

void ui_draw(const RunCard *current) BANKED {
    card=current;
    if (card->state==TITLE) {
        overlay_row(4,"   HEAD LOPPER");
        overlay_row(6,"   THE ENDLESS");
        overlay_row(7,"       PASS");
        overlay_row(10,"   START TO PLAY");
    } else {
        run_card();
    }
}

void ui_health(uint8_t health) BANKED {
    uint8_t tiles[MAX_HEALTH], attrs[MAX_HEALTH]={8|3,8|3,8|3};
    for (uint8_t i=0;i<MAX_HEALTH;++i) tiles[i]=i<health ? MENU_GEM : MENU_GEM_EMPTY;
    VBK_REG=1;
    set_tiles(0,0,MAX_HEALTH,1,OVERLAY_MAP,attrs);
    VBK_REG=0;
    set_tiles(0,0,MAX_HEALTH,1,OVERLAY_MAP,tiles);
    move_win(143,136);
    SHOW_WIN;
}
