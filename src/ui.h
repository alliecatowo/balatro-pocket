#ifndef BALATRO_UI_H
#define BALATRO_UI_H
#include <stdint.h>
#include <gb/gb.h>

enum { TITLE, BRIEF, TABLE, CLEAR, SHOP, HELP, LOST, WON, SCORE, DECK_PICK,
       STAMP_BENCH, FIRST_RUN, TITLE_MENU, TUTORIAL, LEADERBOARD };
/* All graphics coordinates/sizes are pixels. Inks: 0 darkest, 1 shadow,
   2 midtone/accent, 3 paper white. Each 8x8 tile has one palette. */
enum { FELT, GOLD, RED, BLUE, PAPER, ROSE, VIOLET, MINT };
void gfx_clear(uint8_t ink, uint8_t palette);
void pal(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t palette);
void rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t ink);
void frame(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t ink);
void dot(uint8_t x, uint8_t y, uint8_t ink);
/* 4x6 glyphs, 5-pixel fixed advance. Both lowercase and uppercase map to caps. */
void txt(uint8_t x, uint8_t y, const char *s, uint8_t ink);
void num(uint8_t x, uint8_t y, uint16_t n, uint8_t ink);
uint8_t textw(const char *s);
void center(uint8_t y, const char *s, uint8_t ink);
enum { FX_MOVE, FX_MARK, FX_TOSS, FX_PLAY, FX_WIN, FX_BUY, FX_FAIL };
void sound(uint8_t fx);
extern uint8_t screen;
extern uint16_t entropy;
extern uint8_t has_save, music_on;
extern uint8_t tutorial_seen;
void remember_tutorial_choice(void);
uint16_t next_attempt(void);
void resume_run(void);
void toggle_music(void);
void change_screen(uint8_t next);
void open_guide(void);
void close_guide(void);
void video_patch(uint8_t tx,uint8_t ty,uint8_t tw,uint8_t th);
void table_update(void) BANKED;
void table_draw(void) BANKED;
void table_input(uint8_t pressed) BANKED;
void table_reset(void) BANKED;
void card_face(uint8_t x, uint8_t y, uint8_t card, uint8_t stamp, uint8_t marked) BANKED;
void menu_draw(void) BANKED;
void menu_input(uint8_t pressed) BANKED;
void extras_draw(uint8_t page) BANKED;
uint8_t extras_input(uint8_t page, uint8_t pressed) BANKED;
#endif
