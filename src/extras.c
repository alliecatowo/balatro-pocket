#pragma bank 3

#include "game.h"
#include "profile.h"
#include "ui.h"

enum { MARK_PAIR, SHOW_SCORE, TOSS_CARD, SHOW_DRAW, SHOW_SHOP, FINISH_TUTORIAL, LESSONS };
static uint8_t first_choice, menu_choice;
static uint8_t lesson, cursor, marks, retry, tutorial_return;
static const uint8_t practice_cards[] = { 0x0E, 0x1E, 0x2D, 0x34 };
static const char * const title_options[] = { "START TUTORIAL", "HIGH SCORES", "FIELD GUIDE" };

static void page_heading(const char *label) {
    gfx_clear(0,FELT);
    pal(0,0,160,24,GOLD);
    rect(0,0,160,21,1);
    rect(0,21,160,1,2);
    txt(9,8,label,3);
}

static void footer(const char *label) {
    pal(0,128,160,16,GOLD);
    rect(0,128,160,1,2);
    center(133,label,3);
}

static void choice(uint8_t x, uint8_t y, uint8_t w, const char *label, uint8_t active) {
    pal(x,y,w,16,active ? GOLD : FELT);
    if (active) rect(x,y,w,15,1);
    frame(x,y,w,15,active ? 2 : 1);
    txt(x+((w-textw(label))>>1),y+5,label,active ? 3 : 2);
}

static void first_run(void) {
    page_heading("BALATRO POCKET");
    center(36,"SHOW TUTORIAL?",3);
    center(50,"PLAY A SHORT PRACTICE HAND",2);
    choice(24,72,48,"YES",first_choice==0);
    choice(88,72,48,"NO",first_choice!=0);
    center(104,"REPLAY IT FROM THE TITLE MENU",2);
    footer("D PAD MOVE    A CONFIRM");
}

static void title_menu(void) {
    uint8_t i;
    page_heading("BALATRO POCKET MENU");
    for (i=0;i<3;++i) choice(16,32+i*24u,128,title_options[i],i==menu_choice);
    footer("D PAD MOVE    A OPEN    B BACK");
}

static void sample_hand(void) {
    uint8_t i, x, y, card;
    for (i=0;i<4;++i) {
        x=20+i*34u;
        y=marks&(1u<<i) ? 54 : 59;
        card=lesson==SHOW_DRAW && i==3 ? 0x2E : practice_cards[i];
        pal(x,48,18,48,CARD_SUIT(card)&1u ? ROSE : PAPER);
        card_face(x,y,card,STAMP_NONE,marks&(1u<<i));
        if (cursor==i && lesson!=SHOW_DRAW) rect(x+5,97,8,2,3);
    }
}

static void tutorial(void) {
    page_heading("TUTORIAL");
    num(130,8,lesson+1u,3);
    txt(137,8,"/6",2);
    switch (lesson) {
    case MARK_PAIR:
        center(29,"MARK THE TWO ACES",3);
        center(40,"YOU CAN MARK UP TO FIVE CARDS",2);
        sample_hand();
        center(109,retry ? "MARK JUST THE TWO ACES" : "THE ACES MAKE A PAIR",3);
        center(120,"SELECT LEAVE",2);
        footer("L/R MOVE   A MARK   START PLAY");
        break;
    case SHOW_SCORE:
        center(32,"PAIR OF ACES",3);
        choice(24,48,112,"32 CHIPS X 2 = 64",1);
        center(74,"PAIR BASE 10 + 11 PER ACE",3);
        center(87,"ONLY SCORING CARDS ADD CHIPS",2);
        center(104,"BEAT THE BLIND'S TARGET SCORE",3);
        footer("A NEXT    SELECT LEAVE");
        break;
    case TOSS_CARD:
        center(29,"DISCARD THE FOUR",3);
        center(40,"MARK IT AND PRESS B TO TOSS",2);
        sample_hand();
        center(109,retry ? "MARK ONLY THE FOUR" : "A DISCARD SAVES YOUR HANDS",3);
        center(120,"SELECT LEAVE",2);
        footer("L/R MOVE   A MARK   B DISCARD");
        break;
    case SHOW_DRAW:
        center(29,"YOU DREW AN ACE",3);
        center(40,"NOW YOU HAVE THREE OF A KIND",2);
        sample_hand();
        center(109,"HANDS AND DISCARDS ARE LIMITED",3);
        footer("A NEXT    SELECT LEAVE");
        break;
    case SHOW_SHOP:
        center(32,"SPEND YOUR PAYOUT",3);
        center(49,"BUY JOKERS TO CHANGE SCORING",2);
        center(61,"BUY DUPLICATES TO LEVEL THEM",2);
        center(78,"STAMP A CARD FOR A RUN BONUS",3);
        center(90,"REROLL THE JOKERS ONCE PER SHOP",2);
        center(108,"START DEALS THE NEXT BLIND",3);
        footer("A NEXT    SELECT LEAVE");
        break;
    default:
        center(33,"YOU'RE READY TO DEAL",3);
        center(52,"CHOOSE A DECK FOR EACH RUN",2);
        center(68,"SELECT AT THE TABLE FOR HELP",2);
        center(87,"FINISHED RUNS CAN MAKE THE",3);
        center(99,"HIGH SCORES IN THE TITLE MENU",3);
        footer("A FINISH");
        break;
    }
}

static void high_scores(void) {
    uint8_t i, y;
    char points[11];
    page_heading("HIGH SCORES");
    txt(11,27,"DECK",2);
    txt(87,27,"POINTS",2);
    txt(124,27,"BLINDS",2);
    if (!leader_count) {
        center(64,"NO FINISHED RUNS YET",3);
        center(79,"PLAY A RUN TO SET A SCORE",2);
    }
    for (i=0;i<leader_count;++i) {
        y=37u+i*15u;
        pal(0,y,160,14,i==0 ? GOLD : FELT);
        if (!i) rect(0,y,160,14,1);
        num(6,y+4,i+1u,2);
        txt(19,y+4,deck_styles[leaders[i].deck].name,3);
        points_text(points,leaders[i].points);
        txt(117-textw(points),y+4,points,3);
        num(132,y+4,leaders[i].cleared,3);
        txt(138,y+4,"/9",2);
    }
    if (attempts_finished) {
        txt(12,117,"RUNS FINISHED",2);
        num(82,117,attempts_finished,3);
    }
    footer("B BACK");
}

void extras_draw(uint8_t page) BANKED {
    switch (page) {
    case FIRST_RUN: first_run(); break;
    case TITLE_MENU: title_menu(); break;
    case TUTORIAL: tutorial(); break;
    case LEADERBOARD: high_scores(); break;
    }
}

static uint8_t start_tutorial(uint8_t return_to) {
    lesson=MARK_PAIR;
    cursor=marks=retry=0;
    tutorial_return=return_to;
    sound(FX_MARK);
    return TUTORIAL;
}

static uint8_t practice_input(uint8_t pressed) {
    if (pressed&J_SELECT) return tutorial_return;
    if (lesson==MARK_PAIR || lesson==TOSS_CARD) {
        if (pressed&(J_LEFT|J_RIGHT)) {
            cursor=(cursor+(pressed&J_LEFT ? 3u : 1u))&3u;
            retry=0;
            sound(FX_MOVE);
        } else if (pressed&J_A) {
            marks^=1u<<cursor;
            retry=0;
            sound(FX_MARK);
        } else if (lesson==MARK_PAIR && (pressed&J_START)) {
            if (marks==3u) { ++lesson; sound(FX_PLAY); }
            else { retry=1; sound(FX_FAIL); }
        } else if (lesson==TOSS_CARD && (pressed&J_B)) {
            if (marks==8u) { ++lesson; marks=0; sound(FX_TOSS); }
            else { retry=1; sound(FX_FAIL); }
        }
    } else if (pressed&(J_A|J_START)) {
        if (lesson==FINISH_TUTORIAL) return tutorial_return;
        if (lesson==SHOW_SCORE) { cursor=3; marks=retry=0; }
        ++lesson;
        sound(FX_MOVE);
    }
    return TUTORIAL;
}

uint8_t extras_input(uint8_t page, uint8_t pressed) BANKED {
    switch (page) {
    case FIRST_RUN:
        if (pressed&(J_LEFT|J_RIGHT|J_UP|J_DOWN)) { first_choice^=1u; sound(FX_MOVE); }
        else if (pressed&J_B) return TITLE;
        else if (pressed&(J_A|J_START)) return first_choice ? TITLE : start_tutorial(TITLE);
        break;
    case TITLE_MENU:
        if (pressed&(J_B|J_SELECT)) return TITLE;
        if (pressed&(J_LEFT|J_UP)) { menu_choice=menu_choice ? menu_choice-1u : 2u; sound(FX_MOVE); }
        else if (pressed&(J_RIGHT|J_DOWN)) { menu_choice=menu_choice==2u ? 0 : menu_choice+1u; sound(FX_MOVE); }
        else if (pressed&(J_A|J_START)) {
            if (!menu_choice) return start_tutorial(TITLE_MENU);
            return menu_choice==1u ? LEADERBOARD : HELP;
        }
        break;
    case TUTORIAL: return practice_input(pressed);
    case LEADERBOARD:
        if (pressed&(J_B|J_SELECT)) return TITLE_MENU;
        break;
    }
    return page;
}
