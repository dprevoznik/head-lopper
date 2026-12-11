#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include "title_forest_data.h"

static const uint8_t sky_sprites[]={
    0,0,0,0,0,0,3,0,15,0,63,0,127,0,0,0,
    7,0,31,0,127,0,255,0,255,0,255,0,255,0,0,0,
    0,0,0,0,128,0,192,0,240,0,252,0,254,0,0,0,
    0,0,0,0,0,129,0,66,0,60,0,16,0,0,0,0,
    0,0,0,0,0,0,0,195,0,60,0,16,0,0,0,0,
    0,0,0,0,0,0,0,0,7,0,63,0,0,0,0,0,
    0,0,0,0,0,0,0,0,252,0,224,0,0,0,0,0
};
static const palette_color_t sky_colors[]={0,RGB(31,26,19),RGB(7,12,14),0};
static const palette_color_t mist_colors[]={0,RGB(13,17,18),0,0};
static const palette_color_t pulse[]={
    RGB(21,20,15),RGB(22,21,16),RGB(24,22,17),RGB(25,23,17),
    RGB(27,24,18),RGB(28,25,19),RGB(29,26,19),RGB(30,27,20)
};
static uint16_t ticks;

void forest_title_open(void) BANKED {
    DISPLAY_OFF;
    HIDE_WIN;
    LCDC_REG&=~LCDCF_BG9C00;
    move_bkg(0,0);
    for (uint8_t i=0;i<40;++i) hide_sprite(i);
    VBK_REG=0;
    set_bkg_data(0,sizeof(forest_tiles)/16,forest_tiles);
    set_sprite_data(0,sizeof(sky_sprites)/16,sky_sprites);
    set_bkg_tiles(0,0,20,18,forest_map);
    VBK_REG=1;
    set_bkg_tiles(0,0,20,18,forest_attrs);
    VBK_REG=0;
    set_bkg_palette(0,8,forest_colors);
    set_sprite_palette(0,1,sky_colors);
    for (uint8_t i=0;i<9;++i) {
        set_sprite_prop(i,0);
        set_sprite_tile(i,i<6 ? i%3 : 3);
    }
    set_sprite_palette(1,1,mist_colors);
    for (uint8_t i=9;i<15;++i) {
        set_sprite_prop(i,1);
        set_sprite_tile(i,5+((i-9)&1));
    }
    ticks=0;
    DISPLAY_ON;
}

void forest_title_tick(uint8_t sound) BANKED {
    uint16_t t=ticks++;
    for (uint8_t i=0;i<2;++i) {
        uint8_t x=(uint8_t)((t>>(i+2))+(i ? 108 : 12));
        for (uint8_t j=0;j<3;++j) move_sprite(i*3+j,x+j*8,i ? 74 : 17);
    }
    for (uint8_t i=0;i<3;++i) {
        uint8_t x=174-(uint8_t)(t>>1)+i*10;
        set_sprite_tile(6+i,3+(((t+i*4)>>3)&1));
        move_sprite(6+i,x,82-i*3+((t>>5)&1));
    }
    for (uint8_t i=0;i<3;++i) {
        uint8_t x=(uint8_t)((t>>(i==1 ? 3 : 2))+i*78);
        move_sprite(9+i*2,x,132+i*7);
        move_sprite(10+i*2,x+8,132+i*7);
    }
    if (!(t&7)) {
        uint8_t n=(t>>3)&15;
        set_bkg_palette_entry(5,3,pulse[n<8 ? n : 15-n]);
        for (uint8_t i=0;i<sizeof(boughs);i+=4) {
            uint8_t bend=((t+(boughs[i]<<1))&63)<22;
            set_bkg_tile_xy(boughs[i],boughs[i+1],boughs[i+2+bend]);
        }
    }
    if (sound) {
        // Short, descending bird calls over a soft gust of filtered noise.
        uint8_t beat=t&255;
        if (beat==5 || beat==17 || beat==145) {
            NR10_REG=0x1a; NR11_REG=0x80; NR12_REG=0x32;
            NR13_REG=beat==17 ? 0xa8 : 0xc2; NR14_REG=0x87;
        }
        if (beat==74) {
            NR41_REG=0; NR42_REG=0x23; NR43_REG=0x54; NR44_REG=0x80;
        }
    }
}
