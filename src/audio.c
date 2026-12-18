#include "ui.h"

uint8_t music_on=1;
static uint8_t sixteenth, tick, echo_note, echo_timer;
void write_music_preference(void);

/* Eight bars of bass and syncopated upper voicings. Channel 1 is reserved
   for card sounds, so a purchase or score can play over the music. */
static const uint16_t pitch[] = {
    0,795,996,1111,1205,1321,1398,1458,1528,1560,1614,1669,
    1698,1723,1759,1784,1799,1839,1860,1879,1890,1907
};
static const uint8_t bass[][4] = {
    {2,6,8,6}, {1,5,7,5}, {3,7,9,7}, {1,5,6,8}
};
static const uint8_t upper[][4] = {
    {15,18,14,12}, {14,17,12,10}, {16,19,15,13}, {14,17,12,11}
};
static const uint8_t wave[] = {
    0x89,0xAB,0xCD,0xDD,0xCC,0xBA,0x98,0x76,
    0x54,0x43,0x33,0x34,0x45,0x56,0x67,0x77
};
static void chirp(uint8_t note, uint8_t envelope) {
    uint16_t f=pitch[note];
    NR10_REG=0; NR11_REG=0x80; NR12_REG=envelope;
    NR13_REG=(uint8_t)f; NR14_REG=0x80|(f>>8);
}
void audio_init(void) {
    uint8_t i;
    volatile uint8_t *ram=(volatile uint8_t *)0xff30;
    NR52_REG=0x80; NR50_REG=0x55; NR51_REG=0xff;
    NR30_REG=0;
    for(i=0;i<16;++i) ram[i]=wave[i];
    NR30_REG=0x80;
}
void toggle_music(void) {
    music_on^=1;
    if(!music_on) {NR22_REG=0; NR32_REG=0;}
    write_music_preference();
}
void audio_tick(void) {
    uint8_t chord, pos;
    uint16_t f;
    if(echo_timer && !--echo_timer) chirp(echo_note,0x63);
    if(!music_on) return;
    if(++tick<10) return;
    tick=0; chord=(sixteenth>>4)&3; pos=sixteenth&15;
    if((pos&3)==0) {
        f=pitch[bass[chord][pos>>2]];
        NR32_REG=0x60; NR33_REG=(uint8_t)f; NR34_REG=0x80|(f>>8);
    } else if((pos&3)==3) NR32_REG=0;
    if(pos==2 || pos==7 || pos==10 || pos==14) {
        f=pitch[upper[chord][pos>>2]];
        NR21_REG=0x80; NR22_REG=0x32; NR23_REG=(uint8_t)f; NR24_REG=0x80|(f>>8);
    }
    ++sixteenth;
}
void sound(uint8_t fx) {
    echo_timer=0;
    switch(fx) {
        case FX_MOVE: chirp(13,0x21); break;
        case FX_MARK: chirp(16,0x51); break;
        case FX_TOSS:
            NR41_REG=0x28; NR42_REG=0x63; NR43_REG=0x25; NR44_REG=0xC0; break;
        case FX_PLAY: chirp(14,0x64); echo_note=18; echo_timer=6; break;
        case FX_WIN: chirp(16,0x74); echo_note=21; echo_timer=8; break;
        case FX_BUY: chirp(17,0x73); echo_note=20; echo_timer=4; break;
        case FX_FAIL: chirp(4,0x51); break;
    }
}
