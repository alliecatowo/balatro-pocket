#pragma bank 2

#include "game.h"
#include "ui.h"
#include "profile.h"

static uint8_t shop_cursor, shop_notice, guide_page, started, replace_prompt;
static uint8_t deck_cursor, deck_return;
static uint8_t stamp_card, stamp_choice, stamp_notice;
enum { BENCH = SHOP_SIZE, GUIDE_PAGES = 6, DECKS_PER_PAGE = 4,
       SHOP_STAMPED = BUY_NO_OFFERS + 2, SHOP_REROLLED };

/* Three-by-five display type. Each byte is a vertical five-pixel column. */
static const uint8_t display_chars[][3] = {
    {31,17,31}, {18,31,16}, {29,21,23}, {21,21,31}, {7,4,31},
    {23,21,29}, {31,21,29}, {1,1,31}, {31,21,31}, {23,21,31},
    {30,5,30}, {31,21,10}, {14,17,17}, {31,17,14}, {31,21,17},
    {31,5,1}, {14,17,29}, {31,4,31}, {17,31,17}, {8,16,15},
    {31,4,27}, {31,16,16}, {31,2,31}, {31,1,30}, {14,17,14},
    {31,5,2}, {14,25,30}, {31,5,26}, {18,21,9}, {1,31,1},
    {15,16,15}, {7,24,7}, {31,8,31}, {27,4,27}, {3,28,3},
    {25,21,19}
};

static void big(uint8_t x, uint8_t y, const char *s, uint8_t scale, uint8_t ink) {
    uint8_t col, row, bits, index, offset;
    char c;
    while ((c = *s++) != 0) {
        if (c != ' ') {
            index = (c >= 'A') ? (uint8_t)(c - 'A' + 10) : (uint8_t)(c - '0');
            if (index < 36u) {
                for (col = 0; col < 3; ++col) {
                    bits = display_chars[index][col];
                    offset = 0;
                    for (row = 0; row < 5; ++row) {
                        if (bits & 1u) rect(x + col * scale, y + offset, scale, scale, ink);
                        bits >>= 1;
                        offset += scale;
                    }
                }
            }
        }
        x += scale * 4u;
    }
}

static void big_center(uint8_t y, const char *s, uint8_t ink) {
    uint8_t width = 0;
    const char *p = s;
    while (*p++) width += 8u;
    big((162u - width) >> 1, y, s, 2, ink);
}

/* Convert bounded game totals without a formatted-print runtime. */
static void decimal(char *out, uint16_t value) {
    static const uint16_t places[] = {10000u, 1000u, 100u, 10u, 1u};
    uint8_t i, digit, writing = 0;
    for (i = 0; i < 5; ++i) {
        digit = 0;
        while (value >= places[i]) {
            value -= places[i];
            ++digit;
        }
        if (digit || writing || i == 4u) {
            *out++ = '0' + digit;
            writing = 1;
        }
    }
    *out = 0;
}

static void total(uint8_t x, uint8_t y, uint16_t value, uint8_t scale, uint8_t ink) {
    char digits[6];
    decimal(digits, value);
    big(x, y, digits, scale, ink);
}

static void diamond(uint8_t x, uint8_t y, uint8_t r, uint8_t ink) {
    uint8_t i;
    for (i = 0; i <= r; ++i) {
        rect(x - i, y - r + i, i + i + 1u, 1, ink);
        if (i < r) rect(x - i, y + r - i, i + i + 1u, 1, ink);
    }
}

static void button(const char *label) {
    pal(16,120,128,16,GOLD);
    rect(18,121,124,14,1);
    frame(16,119,128,16,2);
    rect(17,120,126,14,0);
    center(124,label,3);
}

static void corner_marks(void) {
    uint8_t i;
    for (i = 0; i < 5u; ++i) {
        rect(2u+i*3u,2u,1,1,2);
        rect(157u-i*3u,2u,1,1,2);
        rect(2u+i*3u,140u,1,1,2);
        rect(157u-i*3u,140u,1,1,2);
    }
}

/* The face is 24 x 26 pixels. x is an inked outline, + the hat, # the paper. */
static const char jester[26][25] = {
    ".............xxxx.......",
    "............xx###x......",
    "...........x#####xx.....",
    "....xxxx...x########....",
    "..xx+++xxx.####xx###....",
    "..+++++++xx###xx.###xxx.",
    ".x+++++++x####xx..x+++x.",
    ".xxxx+++++####xx.x+++++x",
    "###xx+++++x###xx++++x###",
    "###xxx+++++###x++++xx###",
    "###.xx+#######+++++x.###",
    "....xx#xxxx+#x##++xx....",
    "....xxx#xxx###xx##xx....",
    "....x##x#####x###xx.....",
    "....x###xx#+##x##x......",
    "....x####x#+###+#x......",
    ".....##+##++###x#x......",
    "......x#x####xx#xx......",
    "......xx#xxxx+##xx......",
    "......xx##+++##xxx......",
    ".......xx######xx.......",
    "....x...xx###xxxx..x....",
    ".....+x.xx+xxx+..x+x....",
    ".....x++xx+++++x++x.....",
    "......xx+++#++++#+x.....",
    ".......xx+++++++x......."
};

static void face(uint8_t x, uint8_t y) {
    uint8_t row, col, from, ink;
    char c;
    for (row = 0; row < 26; ++row) {
        for (col = 0; col < 24;) {
            from = col;
            c = jester[row][col++];
            while (col < 24u && jester[row][col] == c) ++col;
            if (c != '.') {
                ink = c == '#' ? 3u : (c == '+' ? 2u : 0u);
                rect(x+from*2u,y+row*2u,(col-from)*2u,2,ink);
            }
        }
    }
}

/* Seven hand-lettered wood-type glyphs in BALATRO order. */
static const uint8_t logo[][7] = {
    {30,27,27,30,27,27,30}, {14,27,27,31,27,27,27},
    {24,24,24,24,24,27,31}, {14,27,27,31,27,27,27},
    {31,31,14,4,4,4,14}, {30,27,27,30,30,27,27},
    {14,27,27,27,27,27,14}
};
static const uint8_t logo_wave[] = {4,2,1,0,1,2,4};

static void wordmark(uint8_t shadow) {
    uint8_t i,y,c,r,mask,x,ink,from;
    for (i = 0; i < 7; ++i) {
        x = 12u + i * 20u + shadow;
        y = 61u + logo_wave[i] + shadow;
        for (r = 0; r < 7; ++r) {
            mask = logo[i][r];
            ink = shadow ? 1u : (r == 6u ? 2u : 3u);
            for (c = 0; c < 5;) {
                if ((mask & (16u >> c)) == 0u) { ++c; continue; }
                from = c++;
                while (c < 5u && (mask & (16u >> c))) ++c;
                rect(x+from*3u,y+r*3u,(c-from)*3u,3,ink);
            }
        }
    }
}

static void title_screen(void) {
    uint8_t i;
    gfx_clear(0,FELT);
    corner_marks();
    pal(24,8,112,48,GOLD);
    for (i = 0; i < 4; ++i) {
        rect(6+i*3,27+i*3,17-i*3,1,2);
        rect(137+i*3,27+i*3,17-i*3,1,2);
    }
    /* Two Aces behind the central illustrated Joker. */
    frame(26,16,37,37,2);
    frame(97,16,37,37,2);
    rect(28,18,33,33,1);
    rect(99,18,33,33,1);
    txt(30,20,"A",3);
    txt(125,20,"A",3);
    diamond(39,35,6,3);
    diamond(120,33,5,3);
    rect(119,37,3,5,3);
    rect(117,41,7,1,3);
    pal(48,0,64,64,RED);
    rect(50,3,60,55,1);
    frame(50,3,60,55,2);
    frame(52,5,56,51,0);
    face(56,5);
    pal(0,56,160,40,GOLD);
    wordmark(2);
    wordmark(0);
    rect(22,97,replace_prompt ? 10u : 19u,1,2);
    rect(replace_prompt ? 128u : 119u,97,replace_prompt ? 10u : 19u,1,2);
    center(94,replace_prompt ? "REPLACE SAVED RUN?" : "POCKET EDITION",3);
    pal(32,104,96,24,RED);
    rect(32,108,96,18,1);
    rect(34,107,92,18,2);
    rect(35,108,90,1,3);
    center(114,replace_prompt ? "A  CHOOSE DECK" : (has_save ? "START  CONTINUE" : "START  NEW RUN"),0);
    if (replace_prompt) center(133,"B  KEEP SAVED RUN",3);
    else center(133,has_save ? "B NEW RUN    SELECT MENU" : "SELECT  MENU",3);
}

static void heading(const char *title) {
    gfx_clear(0,FELT);
    pal(0,0,160,24,GOLD);
    big(6,6,title,2,3);
    rect(0,20,160,1,2);
}

static void header(const char *title) {
    heading(title);
    txt(121,8,"$",2);
    num(128,8,game.money,3);
}

static void deck_screen(void) {
    uint8_t i, y, page = deck_cursor >> 2, first = page << 2;
    const DeckStyle *style = &deck_styles[deck_cursor];
    heading("CHOOSE DECK");
    num(130,8,page+1u,3);
    txt(137,8,"/",2);
    num(143,8,DECK_COUNT / DECKS_PER_PAGE,2);
    for (i = 0; i < DECKS_PER_PAGE; ++i) {
        y = 24u + i * 16u;
        if (first+i == deck_cursor) {
            pal(8,y,144,16,GOLD);
            rect(8,y,144,15,1);
            frame(8,y,144,15,2);
            rect(10,y+4,3,7,3);
        }
        txt(18,y+5,deck_styles[first+i].name,first+i == deck_cursor ? 3 : 2);
    }
    rect(8,94,144,1,1);
    center(100,style->description,3);
    center(111,style->perk,2);
    pal(0,128,160,16,GOLD);
    center(132,"D PAD  A DEAL  B BACK",3);
}

static void chip(uint8_t x, uint8_t y, uint8_t style) {
    uint8_t p = style == 0u ? BLUE : (style == 1u ? GOLD : RED);
    pal(x,y,32,32,p);
    rect(x+8,y+2,16,28,2);
    rect(x+4,y+5,24,22,2);
    rect(x+2,y+9,28,14,2);
    rect(x+8,y+6,16,20,0);
    rect(x+6,y+9,20,14,0);
    rect(x+11,y+2,3,4,3);
    rect(x+20,y+3,3,4,3);
    rect(x+2,y+12,4,3,3);
    rect(x+26,y+15,4,3,3);
    rect(x+9,y+25,3,4,3);
    rect(x+19,y+25,3,4,3);
    if (style < 2u) {
        diamond(x+16,y+15,6,2);
        if (style == 1u) diamond(x+16,y+15,2,3);
    } else {
        rect(x+11,y+13,11,7,2);
        rect(x+10,y+10,2,5,2);
        rect(x+15,y+9,2,5,3);
        rect(x+21,y+10,2,5,2);
        rect(x+11,y+21,11,1,3);
    }
}

static void brief_screen(void) {
    uint8_t kind = game.blind % 3u;
    uint8_t ante = game.blind / 3u;
    uint8_t boss = game_boss();
    header("BLIND");
    chip(8,24,kind);
    txt(49,28,"ANTE",2);
    num(75,28,ante+1u,3);
    txt(82,28,"/ 3",2);
    if (kind == 2u) txt(102,28,"BOSS BLIND",2);
    big(49,41,kind == 2u ? boss_names[boss] : blind_names[kind],2,3);
    rect(8,61,144,1,1);
    txt(10,70,"TARGET SCORE",2);
    total(10,82,game.target,3,3);
    txt(91,70,"HANDS",2);
    num(142,70,game.hands,3);
    txt(91,84,"DISCARDS",2);
    num(142,84,game.discards,3);
    if (kind == 2u) center(106,boss_rules[boss],3);
    else center(106,deck_styles[game_kit.style].name,2);
    button("A  DEAL CARDS");
}

static void score_screen(void) {
    uint8_t w;
    char digits[6];
    header("HAND SCORE");
    center(31,hand_names[game.last.type],3);
    decimal(digits,game.last.points);
    w = 0;
    while (digits[w]) ++w;
    pal(0,48,160,32,GOLD);
    big((164u-w*16u)>>1,49,digits,4,3);
    center(77,"POINTS",2);
    txt(19,94,"CHIPS",2);
    num(48,94,game.last.chips,3);
    txt(83,94,"X MULT",2);
    num(120,94,game.last.mult,3);
    button("A  BACK TO TABLE");
}

static void clear_screen(void) {
    header("BLIND CLEAR");
    pal(8,32,144,64,GOLD);
    frame(8,31,144,65,2);
    txt(17,39,"BLIND SCORE",2);
    total(17,51,game.score,3,3);
    txt(93,44,"TARGET",2);
    num(93,57,game.target,3);
    rect(14,73,132,1,1);
    txt(17,82,"LAST HAND",2);
    num(73,82,game.last.points,3);
    txt(102,82,"POINTS",2);
    txt(21,105,"PAYOUT",2);
    txt(97,105,"+$",3);
    num(109,105,game.payout,3);
    button("A  CASH OUT");
}

static void offer_icon(uint8_t x, uint8_t y, uint8_t joker) {
    /* Distinct silhouettes remain visible on monochrome hardware. */
    frame(x,y,14,16,2);
    switch (joker) {
    case J_GRIN:
        rect(x+3,y+4,2,2,3); rect(x+9,y+4,2,2,3);
        rect(x+3,y+9,1,2,2); rect(x+10,y+9,1,2,2);
        rect(x+4,y+11,6,1,3); break;
    case J_STACK:
        rect(x+3,y+4,7,2,2); rect(x+5,y+7,6,2,3);
        rect(x+3,y+10,7,2,2); break;
    case J_TWIN:
        diamond(x+5,y+6,2,2); diamond(x+9,y+10,2,3); break;
    case J_EVEN:
        rect(x+3,y+4,3,3,3); rect(x+8,y+4,3,3,2);
        rect(x+3,y+9,3,3,2); rect(x+8,y+9,3,3,3); break;
    case J_CROWN:
        rect(x+3,y+5,1,5,3); rect(x+6,y+4,2,5,3);
        rect(x+10,y+5,1,5,3); rect(x+4,y+8,6,3,2);
        rect(x+3,y+12,8,1,3); break;
    case J_THREAD:
        rect(x+3,y+9,3,3,2); rect(x+5,y+6,3,4,3);
        rect(x+7,y+4,3,3,2); break;
    case J_INK: diamond(x+7,y+8,4,3); break;
    case J_SOLO: rect(x+6,y+3,2,10,3); break;
    case J_TILL: txt(x+5,y+5,"$",3); break;
    default:
        rect(x+4,y+4,2,8,2); rect(x+6,y+6,2,4,3);
        rect(x+8,y+7,2,2,3); break;
    }
}

static const char * const buy_messages[] = {
    "JOKER ACQUIRED", "ALREADY SOLD", "NEED MORE CASH",
    "ALL JOKER SLOTS FULL", "JOKER AT MAX LEVEL", "ALREADY HAS THIS STAMP",
    "NO NEW JOKERS AVAILABLE", "STAMP APPLIED TO CARD", "NEW JOKERS ON OFFER"
};

static void shop_screen(void) {
    uint8_t i, y, j, x;
    header("THE SHOP");
    for (i = 0; i <= BENCH; ++i) {
        y = 24u + i * 20u;
        if (i == shop_cursor) {
            pal(8,y,144,19,GOLD);
            rect(8,y,144,19,1);
            frame(8,y,144,19,2);
            rect(8,y+3,2,13,3);
        } else frame(8,y,144,19,1);
        if (i == BENCH) {
            frame(17,y+3,10,12,2);
            diamond(22,y+9,2,3);
            txt(37,y+6,"STAMP BENCH",3);
            if (game_kit.bench_used) txt(124,y+6,"USED",2);
            else {
                txt(124,y+6,"$",2);
                num(132,y+6,STAMP_PRICE,3);
            }
        } else {
            j = game.offers[i];
            if (j == EMPTY_JOKER) txt(37,y+6,"SOLD",2);
            else {
                offer_icon(15,y+1,j);
                txt(37,y+6,joker_names[j],3);
                txt(124,y+6,"$",2);
                num(132,y+6,joker_prices[j],3);
            }
        }
    }
    if (shop_notice) center(85,buy_messages[shop_notice-1u],3);
    else if (shop_cursor == BENCH) center(85,"CUSTOMIZE A CARD IN YOUR DECK",3);
    else if (game.offers[shop_cursor] != EMPTY_JOKER) center(85,joker_effects[game.offers[shop_cursor]],3);
    txt(9,95,"YOUR JOKERS",2);
    for (i = 0; i < JOKER_SLOTS; ++i) {
        x = 8u+i*49u;
        j = game.jokers[i];
        frame(x,104,47,19,1);
        if (j == EMPTY_JOKER) txt(x+9,111,"EMPTY",1);
        else {
            txt(x+3,106,joker_names[j],3);
            txt(x+3,115,"LV",2);
            num(x+16,115,game.levels[i],3);
        }
    }
    pal(0,128,160,16,GOLD);
    center(125,"A BUY   START NEXT BLIND",3);
    center(136,game_kit.run.rerolled ? "REROLL USED   SEL GUIDE" : "B REROLL $2   SEL GUIDE",2);
}

static void stamp_screen(void) {
    static const char * const suits[] = { "SPADES", "HEARTS", "CLUBS", "DIAMONDS" };
    uint8_t suit = CARD_SUIT(stamp_card);
    header("STAMP BENCH");
    pal(16,28,24,40,suit & 1u ? ROSE : PAPER);
    card_face(18,30,stamp_card,game_stamp(stamp_card),0);
    txt(48,35,suits[suit],3);
    txt(48,48,"CURRENT",2);
    txt(48,58,stamp_names[game_stamp(stamp_card)],3);
    pal(8,72,144,32,VIOLET);
    rect(8,72,144,31,1);
    frame(8,72,144,31,2);
    txt(15,79,stamp_names[stamp_choice],3);
    txt(124,79,"$",2);
    num(132,79,STAMP_PRICE,3);
    txt(15,91,stamp_effects[stamp_choice],3);
    if (stamp_notice) center(107,buy_messages[stamp_notice-1u],3);
    else center(107,"ONE STAMP PER CARD",2);
    pal(0,120,160,24,GOLD);
    center(123,"L/R RANK    UP/DOWN SUIT",3);
    center(134,"SEL STAMP   A APPLY   B BACK",3);
}

static const char * const hand_bases[H_COUNT] = {
    "5 X 1","10 X 2","20 X 2","30 X 3","30 X 4",
    "35 X 4","40 X 4","60 X 7","100 X 8"
};

static void guide_row(uint8_t y, const char *key, const char *action) {
    txt(9,y,key,3);
    txt(57,y,action,2);
}

static void guide_screen(void) {
    uint8_t i, y, j, first;
    gfx_clear(0,FELT);
    pal(0,0,160,24,GOLD);
    big(6,6,"FIELD GUIDE",2,3);
    num(130,8,guide_page+1u,3);
    txt(138,8,"/",2);
    num(143,8,GUIDE_PAGES,2);
    rect(0,20,160,1,2);
    if (guide_page == 0u) {
        txt(9,27,"BEAT THE BLIND'S TARGET SCORE.",3);
        txt(9,39,"MARK 1-5 CARDS TO MAKE A HAND.",3);
        rect(8,50,144,1,1);
        guide_row(58,"L / R","MOVE ALONG THE HAND");
        guide_row(70,"A","MARK / UNMARK A CARD");
        guide_row(82,"B","DISCARD MARKED CARDS");
        guide_row(94,"START","PLAY MARKED CARDS");
        guide_row(106,"SELECT","OPEN THE FIELD GUIDE");
        guide_row(118,"UP",music_on ? "MUSIC ON" : "MUSIC OFF");
    } else if (guide_page == 1u) {
        txt(9,26,"HAND",2);
        txt(101,26,"CHIPS X MULT",2);
        for (i=0; i<H_COUNT; ++i) {
            y=39u+i*10u;
            txt(9,y,hand_names[i],3);
            txt(104,y,hand_bases[i],3);
        }
    } else if (guide_page == 2u) {
        txt(9,27,"YOUR JOKERS",2);
        for (i = 0; i < JOKER_SLOTS; ++i) {
            y=39u+i*23u;
            j=game.jokers[i];
            num(10,y,i+1u,2);
            if (!started || j == EMPTY_JOKER) txt(25,y,"EMPTY SLOT",2);
            else {
                txt(25,y,joker_names[j],3);
                txt(115,y,"LV",2);
                num(130,y,game.levels[i],3);
                txt(25,y+9,joker_effects[j],2);
            }
        }
        rect(8,107,144,1,1);
        txt(9,115,"BUY AGAIN TO LEVEL UP A JOKER.",3);
    } else if (guide_page == 3u) {
        txt(9,26,"SCORING CARDS",2);
        txt(9,38,"2-10 ADD THEIR RANK IN CHIPS.",3);
        txt(9,48,"J/Q/K ADD 10. ACES ADD 11.",3);
        txt(9,58,"ONLY CARDS IN THE COMBINATION",3);
        txt(9,68,"ADD CHIPS. KICKERS ADD ZERO.",3);
        txt(9,80,"ACES START OR END A STRAIGHT.",3);
        rect(8,91,144,1,1);
        txt(9,98,"CHIPS X MULT = HAND POINTS",2);
        txt(9,110,"HAND POINTS ADD UP. REACH THE",3);
        txt(9,120,"TARGET TO CLEAR THE BLIND.",3);
    } else {
        first = guide_page == 4u ? STAMP_RIVET : STAMP_FLARE;
        txt(9,27,guide_page == 4u ? "CARD STAMPS" : "SCORING STAMPS",2);
        txt(9,39,guide_page == 4u ? "VISIT THE STAMP BENCH IN SHOP." : "BONUSES WHEN THE CARD SCORES.",3);
        for (i = first; i < first+4u && i < STAMP_COUNT; ++i) {
            y=54u+(i-first)*12u;
            txt(9,y,stamp_marks[i],3);
            txt(23,y,stamp_effects[i],2);
        }
        txt(9,111,guide_page == 4u ? "STAMPS STAY FOR THE WHOLE RUN." : "A NEW STAMP REPLACES THE OLD.",3);
    }
    pal(0,128,160,16,GOLD);
    center(133,"L/R  PAGE       B  BACK",3);
}

static void end_screen(uint8_t won) {
    char points[11];
    gfx_clear(0,FELT);
    pal(0,8,160,24,won ? GOLD : RED);
    big_center(13,won ? "YOU WIN" : "OUT OF HANDS",3);
    center(37,won ? "ALL NINE BLINDS CLEARED" : "THE HOUSE TAKES THIS ONE",2);
    frame(12,54,136,50,1);
    txt(20,62,"RUN POINTS",2);
    points_text(points,game_kit.run.points);
    txt(140-textw(points),62,points,3);
    txt(20,75,"LAST HAND",2);
    num(109,75,game.last.points,3);
    txt(20,88,"BEST HAND",2);
    num(109,88,game.best_hand,3);
    button("A  NEW RUN");
    center(137,"B TITLE    SEL HIGH SCORES",2);
}

void menu_draw(void) BANKED {
    switch (screen) {
    case TITLE: title_screen(); break;
    case BRIEF: brief_screen(); break;
    case SCORE: score_screen(); break;
    case CLEAR: clear_screen(); break;
    case SHOP: shop_screen(); break;
    case DECK_PICK: deck_screen(); break;
    case STAMP_BENCH: stamp_screen(); break;
    case HELP: guide_screen(); break;
    case LOST: case WON: end_screen(screen==WON); break;
    case FIRST_RUN: case TITLE_MENU: case TUTORIAL: case LEADERBOARD:
        extras_draw(screen); break;
    }
}

static void choose_deck(void) {
    deck_cursor = DECK_CLASSIC;
    deck_return = screen;
    replace_prompt = 0;
    change_screen(DECK_PICK);
    sound(FX_MOVE);
}

static void new_run(void) {
    replace_prompt = 0;
    game_new(entropy,deck_cursor);
    game_kit.run.attempt = next_attempt();
    started = 1;
    guide_page = 0;
    shop_cursor = shop_notice = 0;
    table_reset();
    change_screen(BRIEF);
    sound(FX_MARK);
}

static void open_bench(void) {
    const DeckStyle *style = &deck_styles[game_kit.style];
    uint8_t suit = 0;
    while (!(style->suits & (1u << suit))) ++suit;
    stamp_card = (suit << 4) | style->low;
    stamp_choice = STAMP_RIVET;
    stamp_notice = 0;
    change_screen(STAMP_BENCH);
    sound(FX_MOVE);
}

static void bench_input(uint8_t pressed) {
    const DeckStyle *style = &deck_styles[game_kit.style];
    uint8_t rank = CARD_RANK(stamp_card), suit = CARD_SUIT(stamp_card), result;
    if (pressed & J_B) {
        change_screen(SHOP);
        sound(FX_MOVE);
    } else if (pressed & J_A) {
        result = game_buy_stamp(stamp_card,stamp_choice);
        if (result == BUY_OK) {
            shop_notice = SHOP_STAMPED;
            change_screen(SHOP);
            sound(FX_BUY);
        } else {
            stamp_notice = result+1u;
            sound(FX_FAIL);
        }
    } else if (pressed & (J_LEFT|J_RIGHT|J_UP|J_DOWN|J_SELECT)) {
        if (pressed & (J_LEFT|J_RIGHT)) {
            do {
                if (pressed & J_LEFT) rank = rank == style->low ? style->high : rank-1u;
                else rank = rank == style->high ? style->low : rank+1u;
            } while (!deck_rank_allowed(style,rank));
        }
        else if (pressed & (J_UP|J_DOWN)) {
            do {
                suit = (suit + (pressed & J_UP ? 3u : 1u)) & 3u;
            } while (!(style->suits & (1u << suit)));
        } else if (++stamp_choice == STAMP_COUNT) stamp_choice = STAMP_RIVET;
        stamp_card = (suit << 4) | rank;
        stamp_notice = 0;
        sound(FX_MOVE);
    }
}

void menu_input(uint8_t pressed) BANKED {
    uint8_t result, next;
    switch (screen) {
    case FIRST_RUN: case TITLE_MENU: case TUTORIAL: case LEADERBOARD:
        next=extras_input(screen,pressed);
        if (screen==FIRST_RUN && next!=FIRST_RUN) remember_tutorial_choice();
        if (next==HELP) { guide_page=0; open_guide(); }
        else change_screen(next);
        break;
    case TITLE:
        if (replace_prompt) {
            if (pressed & J_B) { replace_prompt = 0; sound(FX_MOVE); }
            else if (pressed & J_A) choose_deck();
        } else if (pressed & J_SELECT) { change_screen(TITLE_MENU); sound(FX_MOVE); }
        else if (has_save && (pressed & J_B)) { replace_prompt=1; sound(FX_MOVE); }
        else if (pressed & (J_START|J_A)) {
            if (has_save) { started=1; resume_run(); sound(FX_MOVE); }
            else choose_deck();
        }
        break;
    case DECK_PICK:
        if (pressed & J_B) { change_screen(deck_return); sound(FX_MOVE); }
        else if (pressed & (J_START|J_A)) new_run();
        else if (pressed & (J_LEFT|J_UP|J_RIGHT|J_DOWN)) {
            if (pressed & (J_LEFT|J_UP)) deck_cursor = deck_cursor ? deck_cursor-1u : DECK_COUNT-1u;
            else deck_cursor = deck_cursor == DECK_COUNT-1u ? 0 : deck_cursor+1u;
            sound(FX_MOVE);
        }
        break;
    case HELP:
        if (pressed & (J_B|J_SELECT|J_START)) { close_guide(); sound(FX_MOVE); }
        else if (pressed & J_UP) { toggle_music(); }
        else if (pressed & (J_LEFT|J_RIGHT|J_A)) {
            if (pressed & J_LEFT) guide_page = guide_page ? guide_page-1u : GUIDE_PAGES-1u;
            else guide_page = guide_page == GUIDE_PAGES-1u ? 0u : guide_page+1u;
            sound(FX_MOVE);
        }
        break;
    case BRIEF: case SCORE:
        if (pressed & (J_START|J_A)) { change_screen(TABLE); sound(FX_MARK); }
        else if (pressed & J_SELECT) { guide_page=0; open_guide(); sound(FX_MOVE); }
        break;
    case CLEAR:
        if (pressed & (J_START|J_A)) {
            game_cash_out();
            shop_cursor = shop_notice = 0;
            change_screen(game.phase == PH_WON ? WON : SHOP);
            sound(FX_WIN);
        }
        break;
    case SHOP:
        if (pressed & J_START) {
            game_next_blind();
            table_reset();
            change_screen(BRIEF);
            sound(FX_MARK);
        } else if (pressed & J_SELECT) {
            guide_page=2;
            open_guide();
            sound(FX_MOVE);
        } else if (pressed & (J_DOWN|J_UP|J_RIGHT|J_LEFT)) {
            if (pressed & (J_DOWN|J_RIGHT)) shop_cursor = shop_cursor == BENCH ? 0 : shop_cursor+1u;
            else shop_cursor = shop_cursor ? shop_cursor-1u : BENCH;
            shop_notice=0;
            sound(FX_MOVE);
        } else if (pressed & J_A) {
            if (shop_cursor == BENCH && !game_kit.bench_used) open_bench();
            else {
                result = game_buy(shop_cursor);
                shop_notice = result+1u;
                sound(result == BUY_OK ? FX_BUY : FX_FAIL);
            }
        } else if (pressed & J_B) {
            result=game_reroll();
            shop_notice=result==BUY_OK ? SHOP_REROLLED : result+1u;
            sound(result==BUY_OK ? FX_BUY : FX_FAIL);
        }
        break;
    case STAMP_BENCH:
        bench_input(pressed);
        break;
    case LOST: case WON:
        if (pressed & J_SELECT) { change_screen(LEADERBOARD); sound(FX_MOVE); }
        else if (pressed & (J_START|J_A)) choose_deck();
        else if (pressed & J_B) { change_screen(TITLE); sound(FX_MOVE); }
        break;
    }
}
