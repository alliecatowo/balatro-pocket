#pragma bank 1

#include "game.h"
#include "ui.h"

enum { NOTE_NONE, NOTE_MARK, NOTE_LIMIT, NOTE_SPENT, NOTE_DRAWN };
static uint8_t cursor, note;
static uint8_t shown_cursor, shown_note, shown_selected, shown_discards, shown_remaining;
static uint8_t shown_cards[HAND_SIZE];

static const char * const notes[] = {
    "", "MARK CARDS FIRST", "5 CARDS MAX", "NO DISCARDS LEFT", "CARDS REDRAWN"
};
static const char * const ranks[] = {
    "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K", "A"
};

/* Seven-pixel pips have individual silhouettes on a monochrome display too. */
static const uint8_t pips[4][8] = {
    { 8, 28, 62, 127, 127, 107, 8, 28 },
    { 54, 127, 127, 127, 62, 28, 8, 0 },
    { 28, 28, 8, 119, 127, 107, 8, 28 },
    { 8, 28, 62, 127, 127, 62, 28, 8 }
};
static const uint8_t digits[10][5] = {
    {7,5,5,5,7}, {2,6,2,2,7}, {7,1,7,4,7}, {7,1,7,1,7},
    {5,5,7,1,1}, {7,4,7,1,7}, {7,4,7,5,7}, {7,1,1,1,1},
    {7,5,7,5,7}, {7,5,7,1,7}
};

static uint8_t numeral_width(uint16_t value) {
    uint8_t width = 4;
    while (value >= 10) {
        value /= 10;
        width += 5;
    }
    return width;
}

static void large_score(uint8_t x, uint8_t y, uint16_t value) {
    uint8_t stack[5];
    uint8_t count = 0, row, bits, column;
    do {
        stack[count++] = (uint8_t)(value % 10);
        value /= 10;
    } while (value);

    while (count) {
        --count;
        for (row = 0; row != 5; ++row) {
            bits = digits[stack[count]][row];
            for (column = 0; column != 3; ++column) {
                if (bits & (4u >> column))
                    rect(x + 2 * column, y + 2 * row, 2, 2, 3);
            }
        }
        x += 8;
    }
}

static void pip(uint8_t x, uint8_t y, uint8_t suit, uint8_t ink) {
    uint8_t row, bit, column;
    for (row = 0; row != 8; ++row) {
        bit = 64;
        for (column = 0; column != 7; ++column) {
            if (pips[suit][row] & bit) dot(x + column, y + row, ink);
            bit >>= 1;
        }
    }
}

/* The tip overlaps the bottommost shadow pixel of a lowered card. */
static void caret(uint8_t slot, uint8_t visible) {
    uint8_t x = 1 + 20 * slot;
    uint8_t ink = visible ? 3u : 0u;
    uint8_t tip = ink;
    if (game.hand[slot] == EMPTY_CARD) return;
    if (!visible && !(game.selected & (1u << slot))) tip = 1;
    rect(x + 6, 117, 6, 2, ink);
    rect(x + 7, 116, 4, 1, ink);
    rect(x + 8, 115, 2, 1, tip);
}

void card_face(uint8_t x, uint8_t y, uint8_t card, uint8_t stamp, uint8_t marked) BANKED {
    uint8_t suit = CARD_SUIT(card), ink = suit & 1u;
    const char *rank = ranks[CARD_RANK(card) - 2];
    rect(x + 2, y + 2, 14, 34, 1);
    rect(x + 2, y, 14, 34, 3);
    rect(x, y + 2, 18, 30, 3);
    rect(x + 1, y + 1, 16, 32, 3);
    txt(x + 3, y + 3, rank, ink);
    pip(x + 5, y + 12, suit, ink);
    txt(x + (stamp ? 18 : 15) - textw(rank), y + 25, rank, ink);
    if (stamp) {
        rect(x + 2, y + 24, 6, 8, 0);
        txt(x + 3, y + 25, stamp_marks[stamp], 3);
    }
    if (marked) {
        rect(x + 12, y + 3, 4, 2, ink);
        rect(x + 13, y + 5, 2, 1, ink);
    }
}

static void draw_card(uint8_t slot, uint8_t marked) {
    uint8_t x = 1 + 20 * slot;
    uint8_t card = game.hand[slot];
    if (card == EMPTY_CARD) return;
    /* Keep each card's palette on the tiles that contain its rank and suit. */
    pal(x + 3, 72, 12, 48, CARD_SUIT(card) & 1u ? ROSE : PAPER);
    card_face(x, marked ? 74 : 80, card, game_stamp(card), marked);
    if (slot == cursor) caret(slot, 1);
}

static void header(void) {
    uint8_t x, ante = game.blind / 3 + 1;
    pal(0, 0, 160, 16, GOLD);
    rect(0, 0, 160, 15, 1);
    rect(0, 14, 160, 1, 2);
    /* Inlaid diamond on the header rail. */
    rect(4, 6, 7, 3, 2);
    rect(5, 5, 5, 5, 2);
    rect(6, 4, 3, 7, 2);
    dot(7, 7, 0);
    txt(15, 5, blind_names[game.blind % 3], 3);
    txt(79, 5, "ANTE", 2);
    num(104, 5, ante, 3);
    txt(110, 5, "/3", 3);
    x = 155 - numeral_width(game.money);
    txt(x - 5, 5, "$", 2);
    num(x, 5, game.money, 3);
}

static void score_panel(void) {
    uint8_t segments, i;
    pal(0, 16, 104, 32, BLUE);
    pal(104, 16, 56, 32, GOLD);
    rect(0, 16, 104, 32, 0);
    rect(104, 16, 56, 32, 0);
    rect(103, 18, 1, 26, 1);
    txt(5, 18, "ROUND SCORE", 2);
    txt(109, 18, "TARGET", 2);
    large_score(5, 28, game.score);
    large_score(109, 28, game.target);

    /* Below the largest possible target (3600), the product fits in 16 bits. */
    segments = game.score >= game.target ? 16 : (uint8_t)((game.score << 4) / game.target);
    for (i = 0; i != 16; ++i)
        rect(5 + 6 * i, 42, 5, 2, i < segments ? 2 : 1);
    rect(109, 42, 45, 2, 1);
}

static void preview_background(void) {
    pal(0, 48, 88, 24, FELT);
    pal(88, 48, 40, 24, BLUE);
    pal(128, 48, 32, 24, RED);
    rect(0, 48, 88, 24, 1);
    rect(88, 48, 40, 24, 1);
    rect(128, 48, 32, 24, 1);
    rect(0, 48, 88, 1, 2);
    rect(88, 48, 40, 1, 2);
    rect(128, 48, 32, 1, 2);
    txt(94, 52, "CHIPS", 3);
    txt(134, 52, "MULT", 3);
}

static void preview_hand(void) {
    if (game.selected_count) {
        txt(4, 52, hand_names[game.preview.type], 3);
        if (note) txt(4, 63, notes[note], 3);
        else {
            txt(4, 63, "SCORE +", 2);
            num(39, 63, game.preview.points, 3);
        }
        num(94, 63, game.preview.chips, 3);
        txt(128, 63, "X", 2);
        num(136, 63, game.preview.mult, 3);
    } else {
        txt(4, 52, "YOUR HAND", 3);
        txt(4, 63, note ? notes[note] : "MARK 1-5 CARDS", 2);
        txt(94, 63, "-", 2);
        txt(136, 63, "-", 2);
    }
}

static void footer(void) {
    pal(0, 120, 40, 16, BLUE);
    pal(40, 120, 64, 16, RED);
    pal(104, 120, 56, 16, FELT);
    rect(0, 121, 160, 13, 1);
    txt(3, 125, "HANDS", 3);
    num(30, 125, game.hands, 3);
    txt(44, 125, "DISCARDS", 3);
    num(90, 125, game.discards, 3);
    txt(108, 125, "DECK", 3);
    num(137, 125, game.remaining, 3);

    pal(0, 136, 160, 8, GOLD);
    txt(2, 137, "A MARK", 3);
    txt(39, 137, "B TOSS", 3);
    txt(76, 137, "START PLAY", 3);
    txt(133, 137, "SEL ?", 2);
}

static void remember_table(void) {
    uint8_t i;
    for (i = 0; i != HAND_SIZE; ++i) shown_cards[i] = game.hand[i];
    shown_cursor = cursor;
    shown_note = note;
    shown_selected = game.selected;
    shown_discards = game.discards;
    shown_remaining = game.remaining;
}

void table_draw(void) BANKED {
    uint8_t i, bit = 1;
    gfx_clear(0, FELT);
    header();
    score_panel();
    preview_background();
    preview_hand();
    for (i = 0; i != HAND_SIZE; ++i) {
        draw_card(i, game.selected & bit);
        bit <<= 1;
    }
    footer();
    remember_table();
}

static void patch_caret(uint8_t slot, uint8_t visible) {
    uint8_t left = 7 + 20 * slot;
    caret(slot, visible);
    video_patch(left >> 3, 14, ((left + 5u) >> 3) - (left >> 3) + 1u, 1);
}

static void patch_card(uint8_t slot, uint8_t marked) {
    uint8_t left = slot * 20u;
    rect(left, 72, 20, 48, 0);
    if (game.hand[slot] == EMPTY_CARD) pal(left + 4, 72, 12, 48, FELT);
    else draw_card(slot, marked);
    video_patch(left >> 3, 9, ((left + 19u) >> 3) - (left >> 3) + 1u, 6);
}

void table_update(void) BANKED {
    uint8_t i, bit = 1, changed = game.selected ^ shown_selected;
    for (i = 0; i != HAND_SIZE; ++i, bit <<= 1) {
        if (game.hand[i] != shown_cards[i]) changed |= bit;
        if (changed & bit) patch_card(i, game.selected & bit);
    }

    if (cursor != shown_cursor) {
        if (!(changed & (1u << shown_cursor))) patch_caret(shown_cursor, 0);
        if (!(changed & (1u << cursor))) patch_caret(cursor, 1);
    }
    if (changed || note != shown_note) {
        rect(4, 52, 83, 6, 1);
        rect(4, 63, 83, 6, 1);
        rect(94, 63, 32, 6, 1);
        rect(128, 63, 32, 6, 1);
        preview_hand();
        video_patch(0, 6, 11, 3);
        video_patch(11, 7, 9, 2);
    }
    if (game.discards != shown_discards) {
        rect(90, 125, 8, 6, 1);
        num(90, 125, game.discards, 3);
        video_patch(11, 15, 2, 2);
    }
    if (game.remaining != shown_remaining) {
        rect(137, 125, 13, 6, 1);
        num(137, 125, game.remaining, 3);
        video_patch(17, 15, 2, 2);
    }
    remember_table();
}

void table_reset(void) BANKED {
    cursor = 0;
    note = NOTE_NONE;
}

void table_input(uint8_t pressed) BANKED {
    if (pressed & J_SELECT) {
        open_guide();
    } else if (pressed & (J_LEFT | J_RIGHT)) {
        if (pressed & J_LEFT) cursor = (cursor + HAND_SIZE - 1) % HAND_SIZE;
        else cursor = (cursor + 1) % HAND_SIZE;
        note = NOTE_NONE;
        sound(FX_MOVE);
    } else if (pressed & J_A) {
        if (game_toggle(cursor)) {
            note = NOTE_NONE;
            sound(FX_MARK);
        } else {
            note = NOTE_LIMIT;
            sound(FX_FAIL);
        }
    } else if (pressed & J_B) {
        if (game_discard()) {
            note = NOTE_DRAWN;
            sound(FX_TOSS);
        } else {
            note = game.discards ? NOTE_MARK : NOTE_SPENT;
            sound(FX_FAIL);
        }
    } else if (pressed & J_START) {
        if (game_play()) {
            note = NOTE_NONE;
            if (game.phase == PH_CLEAR) {
                sound(FX_WIN);
                change_screen(CLEAR);
            } else if (game.phase == PH_LOST) {
                sound(FX_FAIL);
                change_screen(LOST);
            } else {
                sound(FX_PLAY);
                change_screen(SCORE);
            }
        } else {
            note = NOTE_MARK;
            sound(FX_FAIL);
        }
    }
}
