/* Pulse 1 and noise remain available for movement and combat. */
static uint8_t music_enabled=1, music_step, music_tick, music_region;
static uint8_t playing_region=255, summit_music;
static const uint16_t melody[][16]={
    {1546,0,0,1590,0,0,1672,0, 1546,0,0,1475,0,1590,0,0},
    {1698,0,1767,1797,0,1767,1698,0, 1672,0,1698,1767,0,1698,1672,0},
    {1860,0,0,1797,0,1767,0,0, 1741,0,1698,0,1672,0,0,0},
    {1672,0,1767,0,1860,0,0,0, 0,0,0,0,0,0,0,0}
};
static const uint16_t bass[][4]={
    {1045,1045,903,1155},
    {1155,1297,1045,1155},
    {1045,903,903,1045},
    {1155,1546,0,0}
};

static void silence_music(void) {
    NR22_REG=0;
    NR30_REG=0;
}

static void play_music(void) {
    if (!music_enabled) return;
    if (summit_music==1) {
        music_step=music_tick=0;
        summit_music=2;
    }
    if (music_tick) { --music_tick; return; }
    if (!(music_step&3) && summit_music!=2 && playing_region!=music_region) {
        music_step=0;
        playing_region=music_region;
    }
    uint8_t tune=summit_music==2 ? 3 : playing_region;
    if (tune>3) tune=music_region;
    music_tick=tune==1 ? 8 : 11;
    uint16_t note=melody[tune][music_step];
    NR22_REG=0;
    if (note) {
        NR21_REG=tune==2 ? 0x00 : 0x40;
        NR22_REG=tune==2 ? 0x54 : 0x42;
        NR23_REG=(uint8_t)note;
        NR24_REG=0x80|(note>>8);
    }
    if (!(music_step&3)) {
        note=bass[tune][music_step>>2];
        NR30_REG=0;
        if (note) {
            NR30_REG=0x80;
            NR31_REG=0;
            NR32_REG=0x60;
            NR33_REG=(uint8_t)note;
            NR34_REG=0x80|(note>>8);
        }
    }
    music_step=(music_step+1)&15;
    if (!music_step && summit_music==2) summit_music=0;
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
