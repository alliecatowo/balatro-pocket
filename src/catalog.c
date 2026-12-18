#include "game.h"

const DeckStyle deck_styles[DECK_COUNT] = {
    { "CLASSIC", "2 TO ACE / ALL SUITS", "STANDARD RULES", 2, 14, 15, 2, 0, 0, 0 },
    { "FOUNDRY", "2 TO 10 / ALL SUITS", "+1 DISCARD EACH BLIND", 2, 10, 15, 2, 0, 0, 1 },
    { "COURT", "7 TO ACE / ALL SUITS", "START WITH $5", 7, 14, 15, 5, 0, 0, 0 },
    { "ECLIPSE", "SPADES AND DIAMONDS", "2 TO ACE / TWO SUITS", 2, 14, 9, 2, 0, 0, 0 },
    { "HARBOR", "HEARTS AND CLUBS", "+1 HAND, -1 DISCARD", 2, 14, 6, 2, 0, 1, -1 },
    { "CINDER", "9 TO ACE / ALL SUITS", "+1 HAND, -1 DISCARD", 9, 14, 15, 2, 0, 1, -1 },
    { "CORSAIR", "2 TO ACE / ALL SUITS", "START WITH $8, -1 HAND", 2, 14, 15, 8, 0, -1, 0 },
    { "ODDFOLK", "ODD RANKS AND ACES", "+1 DISCARD EACH BLIND", 3, 14, 15, 2, RANK_ODD, 0, 1 },
    { "EVENHALL", "EVEN RANKS AND ACES", "START WITH $4, +1 DISCARD", 2, 14, 15, 4, RANK_EVEN, 0, 1 },
    { "CLOVER", "CLUBS ONLY", "-2 HANDS, -2 DISCARDS", 2, 14, 4, 2, RANK_ALL, -2, -2 },
    { "LANTERN", "2 TO 7 / ALL SUITS", "START WITH $6, +1 HAND", 2, 7, 15, 6, RANK_ALL, 1, 0 },
    { "MIRAGE", "2 TO 5 AND 10 TO ACE", "+1 HAND, -1 DISCARD", 2, 14, 15, 2, RANK_SPLIT, 1, -1 }
};

uint8_t deck_rank_allowed(const DeckStyle *style, uint8_t rank) {
    if (rank < style->low || rank > style->high) return 0;
    switch (style->rank_pattern) {
    case RANK_ODD: return (rank & 1u) || rank == 14;
    case RANK_EVEN: return !(rank & 1u);
    case RANK_SPLIT: return rank <= 5 || rank >= 10;
    default: return 1;
    }
}

uint8_t game_boss(void) {
    return game.blind % 3u == 2u ? game_kit.run.bosses[game.blind / 3u] : B_NONE;
}

const char * const stamp_names[STAMP_COUNT] = {
    "PLAIN", "RIVET", "PRISM", "PENNY", "SPLICE", "FLARE", "LUSTER", "HEART", "TRACK"
};
const char * const stamp_effects[STAMP_COUNT] = {
    "NO STAMP", "+12 CHIPS WHEN SCORED", "+2 MULT WHEN SCORED", "+$1 WHEN SCORED",
    "+6 CHIPS AND +1 MULT", "LAST HAND: +24 CHIPS", "FLUSH: +3 MULT",
    "PAIR OR TWO PAIR: +3 MULT", "STRAIGHT: +18 CHIPS"
};
const char * const stamp_marks[STAMP_COUNT] = { "", "R", "P", "$", "S", "F", "L", "H", "T" };

const char * const hand_names[H_COUNT] = {
    "HIGH CARD", "PAIR", "TWO PAIR", "THREE OF A KIND", "STRAIGHT",
    "FLUSH", "FULL HOUSE", "FOUR OF A KIND", "STRAIGHT FLUSH"
};
const char * const blind_names[3] = { "SMALL BLIND", "BIG BLIND", "BOSS BLIND" };
const char * const boss_names[B_COUNT] = {
    "THE SHEAR", "THE CLOCK", "THE MASK", "THE TOLL", "THE FOG", "THE ANVIL", "THE CUT", "THE GATE"
};
const char * const boss_rules[B_COUNT] = {
    "LOSE 1 DISCARD", "LOSE 1 HAND", "FACES SCORE 0 CHIPS", "CASH OUT PAYS $2 LESS",
    "STRAIGHTS LOSE 2 BASE MULT", "EVENS LOSE UP TO 3 CHIPS", "NO DISCARDS", "TARGET SCORE +20 PERCENT"
};

const char * const joker_names[J_COUNT] = {
    "GRIN", "STACK", "TWIN", "EVEN", "CROWN", "ENCORE", "THREAD", "INK", "SOLO", "TILL",
    "SPARE", "GROOVE", "CLOVE", "EMBER", "STAKE", "VAULT", "SHARP", "BREEZE",
    "PULSE", "MAP", "MINT", "POCKET", "LINEN", "RALLY"
};
const char * const joker_effects[J_COUNT] = {
    "+3 MULT", "+20 CHIPS", "PAIR: +5 MULT", "EVEN: +8 CHIPS",
    "FACE: +2 MULT", "LAST HAND: X2 MULT", "STRAIGHT: +4 MULT",
    "BLACK CARD: +6 CHIPS", "HIGH CARD: +12 CHIPS / +2 MULT", "CASH OUT: +$1",
    "+6 CHIPS PER UNUSED DISCARD", "3 OR 4 OF A KIND: +6 MULT", "BOTH COLORS: +4 MULT",
    "SCORED RANK 2 TO 6: +9 CHIPS", "+1 MULT PER $5, MAX +4",
    "5 SCORING CARDS: +28 CHIPS", "PAIR OR TWO PAIR: +22 CHIPS", "FIRST HAND: +4 MULT",
    "UNUSED HAND: +2 MULT", "SUIT SCORED: +8 CHIPS", "STAMPED HAND: +$1", "+1 HAND EACH BLIND",
    "1-2 SCORERS: +18 CHIPS", "HALF TARGET: +5 MULT"
};
const uint8_t joker_prices[J_COUNT] = { 5,4,4,3,3,4,4,4,3,3, 3,5,4,4,4,5,4,4, 5,4,4,6,4,4 };
