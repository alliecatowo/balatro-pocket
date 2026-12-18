#include "ui.h"
#include "game.h"

uint8_t screen=TITLE;
uint16_t entropy=0x4973;
static uint8_t guide_return=TITLE;
static volatile uint8_t head, tail, last_keys, input[8];

void video_init(void);
void video_present(void);
void saves_init(void);
void store_run(void);
void audio_init(void);
void audio_tick(void);

/* Sample on every vblank, including while the software framebuffer renders. */
static void on_vblank(void) {
    uint8_t held=joypad();
    uint8_t press=held & ~last_keys;
    uint8_t next=(head+1u)&7u;
    last_keys=held;
    if(press && next!=tail) { input[head]=press; head=next; }
    audio_tick();
}
void change_screen(uint8_t next) { screen=next; }
void open_guide(void) { guide_return=screen; screen=HELP; }
void close_guide(void) { screen=guide_return; }

static void redraw(void) {
    if(screen==TABLE) table_draw();
    else menu_draw();
    video_present();
}
void main(void) {
    uint8_t pressed, previous;
    video_init();
    saves_init();
    if(!tutorial_seen) screen=FIRST_RUN;
    audio_init();
    last_keys=joypad();
    CRITICAL { add_VBL(on_vblank); }
    redraw();
    while(1) {
        if(tail==head) vsync();
        entropy+=(uint16_t)DIV_REG+sys_time+1u;
        if(tail!=head) {
            pressed=input[tail]; tail=(tail+1u)&7u;
            previous=screen;
            if(screen==TABLE) table_input(pressed);
            else menu_input(pressed);
            store_run();
            if(previous==TABLE && screen==TABLE) table_update();
            else redraw();
        }
    }
}
