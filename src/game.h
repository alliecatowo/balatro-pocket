#ifndef POCKET_GAME_H
#define POCKET_GAME_H

#include <stdint.h>
#ifdef __SDCC
#define GAME_BANKED __banked
#else
#define GAME_BANKED
#endif

#define HAND_SIZE 8
#define JOKER_SLOTS 3
#define SHOP_SIZE 2
#define EMPTY_CARD 255
#define EMPTY_JOKER 255
#define MAX_JOKER_LEVEL 3
#define NUM_BLINDS 9
#define DECK_CAPACITY 52
#define STAMP_PRICE 3
#define REROLL_PRICE 2

/* Card bytes hold suit 0..3 (spades, hearts, clubs, diamonds) in the
   high nibble and rank 2..14 (ace high) in the low nibble. */
#define CARD_RANK(c) ((c) & 15u)
#define CARD_SUIT(c) ((c) >> 4)

enum { PH_TABLE, PH_CLEAR, PH_SHOP, PH_LOST, PH_WON };
enum { H_HIGH, H_PAIR, H_TWO_PAIR, H_THREE, H_STRAIGHT, H_FLUSH,
       H_FULL_HOUSE, H_FOUR, H_STRAIGHT_FLUSH, H_COUNT };
enum { J_GRIN, J_STACK, J_TWIN, J_EVEN, J_CROWN, J_ENCORE,
       J_THREAD, J_INK, J_SOLO, J_TILL, J_SPARE, J_GROOVE,
       J_CLOVE, J_EMBER, J_STAKE, J_VAULT, J_SHARP, J_BREEZE,
       J_PULSE, J_MAP, J_MINT, J_POCKET, J_LINEN, J_RALLY, J_COUNT };
enum { BUY_OK, BUY_SOLD, BUY_CASH, BUY_FULL, BUY_MAX, BUY_SAME, BUY_NO_OFFERS };
enum { DECK_CLASSIC, DECK_FOUNDRY, DECK_COURT, DECK_ECLIPSE,
       DECK_HARBOR, DECK_CINDER, DECK_CORSAIR, DECK_ODDFOLK,
       DECK_EVENHALL, DECK_CLOVER, DECK_LANTERN, DECK_MIRAGE, DECK_COUNT };
enum { RANK_ALL, RANK_ODD, RANK_EVEN, RANK_SPLIT };
enum { STAMP_NONE, STAMP_RIVET, STAMP_PRISM, STAMP_PENNY,
       STAMP_SPLICE, STAMP_FLARE, STAMP_LUSTER, STAMP_HEART, STAMP_TRACK, STAMP_COUNT };
enum { B_SHEAR, B_CLOCK, B_MASK, B_TOLL, B_FOG, B_ANVIL, B_CUT, B_GATE, B_COUNT, B_NONE };

typedef struct {
    uint8_t type, mult, scoring; /* scoring is a mask of hand slots */
    uint16_t chips, points;
} GameScore;

typedef struct {
    uint8_t phase, blind; /* blind is zero-based 0..8 */
    uint8_t hand[HAND_SIZE], selected, selected_count;
    uint8_t hands, discards, remaining, money, payout;
    uint8_t jokers[JOKER_SLOTS], levels[JOKER_SLOTS];
    uint8_t offers[SHOP_SIZE]; /* EMPTY_JOKER once sold */
    uint16_t score, target, best_hand;
    GameScore preview, last;
} GameState;

typedef struct {
    uint16_t rng;
    uint8_t deck[DECK_CAPACITY];
} GameDeck;

typedef struct {
    const char *name, *description, *perk;
    uint8_t low, high, suits, cash, rank_pattern;
    int8_t extra_hands, extra_discards;
} DeckStyle;

typedef struct {
    uint8_t rerolled, bosses[3];
    uint16_t attempt;
    uint32_t points;
} RunStats;

/* Appended to the save record so the original run layout can still be read. */
typedef struct {
    uint8_t style, bench_used, stamps[DECK_CAPACITY];
    RunStats run;
} GameKit;

extern GameState game;
extern GameDeck game_deck;
extern GameKit game_kit;
extern const DeckStyle deck_styles[DECK_COUNT];
extern const char * const stamp_names[STAMP_COUNT];
extern const char * const stamp_effects[STAMP_COUNT];
extern const char * const stamp_marks[STAMP_COUNT];
extern const char * const hand_names[H_COUNT];
extern const char * const blind_names[3]; /* Small Blind, Big Blind, Boss Blind */
extern const char * const boss_names[B_COUNT];
extern const char * const boss_rules[B_COUNT];
extern const char * const joker_names[J_COUNT];
extern const char * const joker_effects[J_COUNT]; /* base effect per level */
extern const uint8_t joker_prices[J_COUNT];

uint8_t deck_rank_allowed(const DeckStyle *style, uint8_t rank);
uint8_t game_boss(void);
void game_new(uint16_t seed, uint8_t style) GAME_BANKED; /* deals first blind */
uint8_t game_toggle(uint8_t slot) GAME_BANKED;
uint8_t game_discard(void) GAME_BANKED;
uint8_t game_play(void) GAME_BANKED; /* updates last; may enter PH_CLEAR/PH_LOST */
void game_cash_out(void) GAME_BANKED; /* PH_CLEAR -> PH_SHOP or final PH_WON */
uint8_t game_buy(uint8_t offer) GAME_BANKED; /* BUY_*; duplicate joker gains a level */
uint8_t game_stamp(uint8_t card) GAME_BANKED;
uint8_t game_buy_stamp(uint8_t card, uint8_t stamp) GAME_BANKED;
uint8_t game_reroll(void) GAME_BANKED;
void game_next_blind(void) GAME_BANKED; /* PH_SHOP -> PH_TABLE */
void game_evaluate(uint8_t mask, GameScore *out) GAME_BANKED;

#endif
