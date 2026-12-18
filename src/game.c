#ifdef __SDCC
#pragma bank 1
#endif

#include "game.h"
#include <string.h>

GameState game;
GameDeck game_deck;
GameKit game_kit;

static const uint16_t targets[NUM_BLINDS] = {
    100, 200, 320, 500, 800, 1100, 1500, 2100, 3000
};
static const uint8_t base_chips[H_COUNT] = { 5, 10, 20, 30, 30, 35, 40, 60, 100 };
static const uint8_t base_mult[H_COUNT] = { 1, 2, 2, 3, 4, 4, 4, 7, 8 };

static uint8_t card_index(uint8_t card)
{
    return CARD_SUIT(card) * 13u + CARD_RANK(card) - 2u;
}

uint8_t game_stamp(uint8_t card) GAME_BANKED
{
    if (CARD_SUIT(card) >= 4 || CARD_RANK(card) < 2 || CARD_RANK(card) > 14)
        return STAMP_NONE;
    return game_kit.stamps[card_index(card)];
}

static uint16_t random_word(void)
{
    game_deck.rng ^= (uint16_t)(game_deck.rng << 7);
    game_deck.rng ^= game_deck.rng >> 9;
    game_deck.rng ^= (uint16_t)(game_deck.rng << 8);
    return game_deck.rng;
}

/* Keep strongest ranks together, with a consistent suit tiebreaker. */
static void sort_hand(void)
{
    uint8_t i, j, card, previous;
    for (i = 1; i < HAND_SIZE; ++i) {
        card = game.hand[i];
        j = i;
        while (j && card != EMPTY_CARD) {
            previous = game.hand[j - 1];
            if (previous != EMPTY_CARD &&
                (CARD_RANK(previous) > CARD_RANK(card) ||
                 (CARD_RANK(previous) == CARD_RANK(card) && previous <= card))) break;
            game.hand[j] = previous;
            --j;
        }
        game.hand[j] = card;
    }
}

static void replace_cards(uint8_t mask)
{
    uint8_t i, bit = 1;
    for (i = 0; i < HAND_SIZE; ++i, bit <<= 1) {
        if (mask & bit)
            game.hand[i] = game.remaining ? game_deck.deck[--game.remaining] : EMPTY_CARD;
    }
    sort_hand();
    game.selected = game.selected_count = 0;
    game_evaluate(0, &game.preview);
}

static uint8_t starting_hands(void)
{
    uint8_t i, hands = 4 + deck_styles[game_kit.style].extra_hands - (game_boss() == B_CLOCK);
    for (i = 0; i < JOKER_SLOTS; ++i)
        if (game.jokers[i] == J_POCKET) hands += game.levels[i];
    return hands;
}

static void begin_blind(void)
{
    const DeckStyle *style = &deck_styles[game_kit.style];
    uint8_t i, j, temp, suit, rank, count = 0, boss = game_boss();
    game.hands = starting_hands();
    game.discards = boss == B_CUT ? 0 : 3 + style->extra_discards - (boss == B_SHEAR);
    game.phase = PH_TABLE;
    game.target = targets[game.blind];
    if (boss == B_GATE) game.target += game.target / 5u;
    game.score = game.payout = 0;
    game_evaluate(0, &game.last);
    for (suit = 0; suit < 4; ++suit) {
        if (!(style->suits & (1u << suit))) continue;
        for (rank = style->low; rank <= style->high; ++rank)
            if (deck_rank_allowed(style, rank)) game_deck.deck[count++] = (uint8_t)((suit << 4) | rank);
    }
    for (i = count - 1; i > 0; --i) {
        j = (uint8_t)(random_word() % (i + 1u));
        temp = game_deck.deck[i];
        game_deck.deck[i] = game_deck.deck[j];
        game_deck.deck[j] = temp;
    }
    game.remaining = count;
    replace_cards(255);
}

void game_new(uint16_t seed, uint8_t style) GAME_BANKED
{
    uint8_t i, choice, pool[B_COUNT] = { B_SHEAR, B_CLOCK, B_MASK, B_TOLL, B_FOG, B_ANVIL, B_CUT, B_GATE };
    game_deck.rng = seed ? seed : 0x5ad7u;
    game.blind = 0;
    memset(&game_kit, 0, sizeof(game_kit));
    game_kit.style = style;
    for (i = 0; i < 3; ++i) {
        choice = random_word() % (B_COUNT - i);
        game_kit.run.bosses[i] = pool[choice];
        pool[choice] = pool[B_COUNT - 1u - i];
    }
    game.money = deck_styles[style].cash;
    game.best_hand = 0;
    for (i = 0; i < JOKER_SLOTS; ++i) {
        game.jokers[i] = EMPTY_JOKER;
        game.levels[i] = 0;
    }
    for (i = 0; i < SHOP_SIZE; ++i) game.offers[i] = EMPTY_JOKER;
    begin_blind();
}

static void apply_jokers(GameScore *out, uint8_t has_pair, uint8_t evens,
                         uint8_t faces, uint8_t blacks, uint8_t suits, uint8_t scored, uint8_t lows)
{
    uint8_t j, lv, cash_steps, final_factor = 1, distinct, seen;
    uint16_t mult;
    for (j = 0; j < JOKER_SLOTS; ++j) {
        lv = game.levels[j];
        switch (game.jokers[j]) {
        case J_GRIN: out->mult += 3u * lv; break;
        case J_STACK: out->chips += 20u * lv; break;
        case J_TWIN: if (has_pair) out->mult += 5u * lv; break;
        case J_EVEN: out->chips += 8u * lv * evens; break;
        case J_CROWN: out->mult += 2u * lv * faces; break;
        case J_ENCORE: if (game.hands == 1) final_factor += lv; break;
        case J_THREAD:
            if (out->type == H_STRAIGHT || out->type == H_STRAIGHT_FLUSH) out->mult += 4u * lv;
            break;
        case J_INK: out->chips += 6u * lv * blacks; break;
        case J_SOLO:
            if (out->type == H_HIGH) { out->chips += 12u * lv; out->mult += 2u * lv; }
            break;
        case J_SPARE: out->chips += 6u * lv * game.discards; break;
        case J_GROOVE:
            if (out->type == H_THREE || out->type == H_FOUR) out->mult += 6u * lv;
            break;
        case J_CLOVE: if ((suits & 5u) && (suits & 10u)) out->mult += 4u * lv; break;
        case J_EMBER: out->chips += 9u * lv * lows; break;
        case J_STAKE:
            cash_steps = game.money / 5u;
            out->mult += (cash_steps > 4u ? 4u : cash_steps) * lv;
            break;
        case J_VAULT: if (scored == 5) out->chips += 28u * lv; break;
        case J_SHARP:
            if (out->type == H_PAIR || out->type == H_TWO_PAIR) out->chips += 22u * lv;
            break;
        case J_BREEZE:
            if (game.hands == starting_hands()) out->mult += 4u * lv;
            break;
        case J_PULSE: if (game.hands > 1) out->mult += 2u * lv * (game.hands - 1u); break;
        case J_MAP:
            for (seen = suits, distinct = 0; seen; seen >>= 1) distinct += seen & 1u;
            out->chips += 8u * lv * distinct;
            break;
        case J_LINEN: if (scored <= 2) out->chips += 18u * lv; break;
        case J_RALLY: if (game.score >= (game.target >> 1)) out->mult += 5u * lv; break;
        }
    }
    mult = (uint16_t)out->mult * final_factor;
    out->mult = mult > 255u ? 255u : (uint8_t)mult;
}

void game_evaluate(uint8_t mask, GameScore *out) GAME_BANKED
{
    uint8_t counts[15];
    uint8_t i, bit, rank, card, first_suit = 255, flush = 1;
    uint8_t n = 0, high = 0, low = 15, pairs = 0, trips = 0, quads = 0;
    uint8_t straight, all_score, contributes, evens = 0, faces = 0, blacks = 0, suits = 0;
    uint8_t high_used = 0, boss, scored = 0, lows = 0, chips;
    uint32_t points;

    out->type = H_HIGH;
    out->scoring = out->mult = 0;
    out->chips = out->points = 0;
    if (!mask) return;
    for (i = 0; i < 15; ++i) counts[i] = 0;
    for (i = 0, bit = 1; i < HAND_SIZE; ++i, bit <<= 1) {
        card = game.hand[i];
        if (!(mask & bit) || card == EMPTY_CARD) continue;
        rank = CARD_RANK(card);
        ++counts[rank];
        if (rank > high) high = rank;
        if (rank < low) low = rank;
        if (!n) first_suit = CARD_SUIT(card);
        if (CARD_SUIT(card) != first_suit) flush = 0;
        ++n;
    }
    if (!n) return;
    boss = game_boss();
    for (i = 2; i <= 14; ++i) {
        if (counts[i] == 2) ++pairs;
        else if (counts[i] == 3) trips = 1;
        else if (counts[i] == 4) quads = 1;
    }
    flush = flush && n == 5;
    straight = n == 5 && !pairs && !trips && !quads &&
        (high - low == 4 || (counts[14] && counts[2] && counts[3] && counts[4] && counts[5]));
    if (straight && flush) out->type = H_STRAIGHT_FLUSH;
    else if (quads) out->type = H_FOUR;
    else if (trips && pairs) out->type = H_FULL_HOUSE;
    else if (flush) out->type = H_FLUSH;
    else if (straight) out->type = H_STRAIGHT;
    else if (trips) out->type = H_THREE;
    else if (pairs == 2) out->type = H_TWO_PAIR;
    else if (pairs) out->type = H_PAIR;
    out->chips = base_chips[out->type];
    out->mult = base_mult[out->type];
    if (straight && boss == B_FOG) out->mult -= 2;
    all_score = straight || flush || out->type == H_FULL_HOUSE;
    for (i = 0, bit = 1; i < HAND_SIZE; ++i, bit <<= 1) {
        card = game.hand[i];
        if (!(mask & bit) || card == EMPTY_CARD) continue;
        rank = CARD_RANK(card);
        contributes = all_score || counts[rank] >= 2;
        if (out->type == H_HIGH && rank == high && !high_used) {
            contributes = high_used = 1;
        }
        if (!contributes) continue;
        out->scoring |= bit;
        ++scored;
        suits |= 1u << CARD_SUIT(card);
        if (!(CARD_SUIT(card) & 1u)) ++blacks;
        if (rank <= 6) ++lows;
        switch (game_stamp(card)) {
        case STAMP_RIVET: out->chips += 12; break;
        case STAMP_PRISM: out->mult += 2; break;
        case STAMP_SPLICE: out->chips += 6; ++out->mult; break;
        case STAMP_FLARE: if (game.hands == 1) out->chips += 24; break;
        case STAMP_LUSTER: if (flush) out->mult += 3; break;
        case STAMP_HEART: if (out->type == H_PAIR || out->type == H_TWO_PAIR) out->mult += 3; break;
        case STAMP_TRACK: if (straight) out->chips += 18; break;
        }
        if (rank >= 11 && rank <= 13) {
            ++faces;
            if (boss != B_MASK) out->chips += 10;
        } else {
            chips = rank == 14 ? 11 : rank;
            if (rank <= 10 && !(rank & 1u)) {
                ++evens;
                if (boss == B_ANVIL) chips = chips > 3 ? chips - 3 : 0;
            }
            out->chips += chips;
        }
    }
    apply_jokers(out, pairs || trips || quads, evens, faces, blacks, suits, scored, lows);
    points = (uint32_t)out->chips * out->mult;
    out->points = points > 65535u ? 65535u : (uint16_t)points;
}

uint8_t game_toggle(uint8_t slot) GAME_BANKED
{
    uint8_t bit;
    if (game.phase != PH_TABLE || slot >= HAND_SIZE || game.hand[slot] == EMPTY_CARD) return 0;
    bit = (uint8_t)(1u << slot);
    if (game.selected & bit) --game.selected_count;
    else if (game.selected_count < 5) ++game.selected_count;
    else return 0;
    game.selected ^= bit;
    game_evaluate(game.selected, &game.preview);
    return 1;
}

uint8_t game_discard(void) GAME_BANKED
{
    if (game.phase != PH_TABLE || !game.discards || !game.selected_count) return 0;
    --game.discards;
    replace_cards(game.selected);
    return 1;
}

uint8_t game_play(void) GAME_BANKED
{
    uint8_t i, bit = 1, stamp, stamped = 0;
    uint16_t cash;
    if (game.phase != PH_TABLE || !game.hands || !game.selected_count) return 0;
    game.last = game.preview;
    cash = game.money;
    for (i = 0; i < HAND_SIZE; ++i, bit <<= 1) {
        if (!(game.last.scoring & bit)) continue;
        stamp = game_stamp(game.hand[i]);
        if (stamp != STAMP_NONE) stamped = 1;
        if (stamp == STAMP_PENNY) ++cash;
    }
    if (stamped) for (i = 0; i < JOKER_SLOTS; ++i)
        if (game.jokers[i] == J_MINT) cash += game.levels[i];
    game.money = cash > 255u ? 255u : (uint8_t)cash;
    --game.hands;
    game.score = game.last.points > 65535u - game.score ? 65535u : game.score + game.last.points;
    game_kit.run.points += game.last.points;
    if (game.last.points > game.best_hand) game.best_hand = game.last.points;
    if (game.score >= game.target) {
        game.phase = PH_CLEAR;
        game.payout = 3u + game.blind % 3u + game.hands;
        if (game_boss() == B_TOLL) game.payout -= 2;
        for (i = 0; i < JOKER_SLOTS; ++i)
            if (game.jokers[i] == J_TILL) game.payout += game.levels[i];
    } else if (!game.hands) {
        game.phase = PH_LOST;
    } else {
        replace_cards(game.selected);
    }
    return 1;
}

/* Pick from all buyable inventory types so that a full rack continues to
   receive upgrades. The second offer, when available, is always different. */
static uint8_t draw_offer(uint8_t exclude, uint8_t other)
{
    uint8_t i, kind, slot, level, space = 0, n = 0, pool[J_COUNT];
    for (i = 0; i < JOKER_SLOTS; ++i) if (game.jokers[i] == EMPTY_JOKER) space = 1;
    for (kind = 0; kind < J_COUNT; ++kind) {
        if (kind == exclude || kind == other) continue;
        level = 0;
        for (slot = 0; slot < JOKER_SLOTS; ++slot)
            if (game.jokers[slot] == kind) level = game.levels[slot];
        if ((level || space) && level < MAX_JOKER_LEVEL) pool[n++] = kind;
    }
    return n ? pool[random_word() % n] : EMPTY_JOKER;
}

void game_cash_out(void) GAME_BANKED
{
    uint16_t cash;
    if (game.phase != PH_CLEAR) return;
    cash = (uint16_t)game.money + game.payout;
    game.money = cash > 255u ? 255u : (uint8_t)cash;
    if (game.blind == NUM_BLINDS - 1) {
        game.phase = PH_WON;
        return;
    }
    game.offers[0] = draw_offer(EMPTY_JOKER, EMPTY_JOKER);
    game.offers[1] = draw_offer(game.offers[0], EMPTY_JOKER);
    game_kit.bench_used = 0;
    game_kit.run.rerolled = 0;
    game.phase = PH_SHOP;
}

uint8_t game_buy(uint8_t offer) GAME_BANKED
{
    uint8_t i, joker, slot = JOKER_SLOTS;
    if (game.phase != PH_SHOP || offer >= SHOP_SIZE) return BUY_SOLD;
    joker = game.offers[offer];
    if (joker == EMPTY_JOKER) return BUY_SOLD;
    for (i = 0; i < JOKER_SLOTS; ++i) {
        if (game.jokers[i] == joker) { slot = i; break; }
        if (game.jokers[i] == EMPTY_JOKER && slot == JOKER_SLOTS) slot = i;
    }
    if (slot == JOKER_SLOTS) return BUY_FULL;
    if (game.levels[slot] >= MAX_JOKER_LEVEL) return BUY_MAX;
    if (game.money < joker_prices[joker]) return BUY_CASH;
    game.money -= joker_prices[joker];
    game.jokers[slot] = joker;
    ++game.levels[slot];
    game.offers[offer] = EMPTY_JOKER;
    return BUY_OK;
}

uint8_t game_buy_stamp(uint8_t card, uint8_t stamp) GAME_BANKED
{
    const DeckStyle *style = &deck_styles[game_kit.style];
    uint8_t rank = CARD_RANK(card), suit = CARD_SUIT(card);
    if (game.phase != PH_SHOP || game_kit.bench_used || stamp == STAMP_NONE || stamp >= STAMP_COUNT ||
        !deck_rank_allowed(style, rank) || suit >= 4 || !(style->suits & (1u << suit)))
        return BUY_SOLD;
    if (game_stamp(card) == stamp) return BUY_SAME;
    if (game.money < STAMP_PRICE) return BUY_CASH;
    game.money -= STAMP_PRICE;
    game_kit.stamps[card_index(card)] = stamp;
    game_kit.bench_used = 1;
    return BUY_OK;
}

uint8_t game_reroll(void) GAME_BANKED
{
    uint8_t joker;
    if (game.phase != PH_SHOP || game_kit.run.rerolled) return BUY_SOLD;
    if (game.money < REROLL_PRICE) return BUY_CASH;
    joker = draw_offer(game.offers[0], game.offers[1]);
    if (joker == EMPTY_JOKER) return BUY_NO_OFFERS;
    game.money -= REROLL_PRICE;
    game.offers[0] = joker;
    game.offers[1] = draw_offer(joker, EMPTY_JOKER);
    game_kit.run.rerolled = 1;
    return BUY_OK;
}

void game_next_blind(void) GAME_BANKED
{
    if (game.phase != PH_SHOP) return;
    ++game.blind;
    begin_blind();
}
