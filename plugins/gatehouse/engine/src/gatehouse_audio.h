/* The sweep and noise channels remain available for effects. */
static uint8_t music_enabled=1, music_step, music_tick;
static const uint16_t melody[32]={
    1546,0,1672,1698,1797,0,1767,1698,
    1672,0,1546,0,1475,1590,1672,0,
    1546,1672,1698,0,1797,1860,1767,0,
    1698,0,1672,1590,1546,0,1475,0
};
static const uint16_t bass[8]={1045,1045,1155,1155,1045,1045,903,1155};

static void silence_music(void) {
    NR22_REG=0;
    NR30_REG=0;
}

static void play_music(void) {
    if (!music_enabled) return;
    if (music_tick) { --music_tick; return; }
    music_tick=11;
    uint16_t note=melody[music_step];
    if (note) {
        NR21_REG=0x40;
        NR22_REG=0x42;
        NR23_REG=(uint8_t)note;
        NR24_REG=0x80|(note>>8);
    }
    if (!(music_step&3)) {
        note=bass[music_step>>2];
        NR30_REG=0;
        NR30_REG=0x80;
        NR31_REG=0;
        NR32_REG=0x60;
        NR33_REG=(uint8_t)note;
        NR34_REG=0x80|(note>>8);
    }
    music_step=(music_step+1)&31;
}

static void initialize_music(void) {
    static const uint8_t wave[16]={
        0x89,0xab,0xbc,0xcd,0xdd,0xdc,0xcb,0xa9,
        0x87,0x65,0x54,0x43,0x33,0x34,0x45,0x67
    };
    volatile uint8_t *wave_ram=(volatile uint8_t *)0xff30;
    NR30_REG=0;
    for (uint8_t i=0;i<16;++i) wave_ram[i]=wave[i];
}
