#include "ui.h"
#include "game.h"
#include "profile.h"
#include <stddef.h>
#include <string.h>

/* Each journal alternates two independently checksummed records. The magic
   byte is written last, leaving the previous record usable after power loss. */
typedef struct {
    uint8_t magic, version, generation, screen_id;
    GameState state;
    GameDeck deck;
    GameKit kit;
    uint8_t check_a, check_b;
} Save;

typedef struct {
    uint8_t magic, generation, count;
    uint16_t completed;
    Leader entries[LEADERS];
    uint8_t check_a, check_b;
} Board;

typedef char SaveFitsSlot[sizeof(Save) < 256 ? 1 : -1];
typedef char BoardFitsSlot[sizeof(Board) < 256 ? 1 : -1];
static Save record;
static Board board_record;
static uint8_t active, generation, board_active, board_generation;
uint8_t has_save, tutorial_seen, leader_count;
uint16_t attempts_finished;
Leader leaders[LEADERS];

#define MAGIC 0xB7
#define VERSION 3
#define BOARD_MAGIC 0xD3
#define TUTORIAL_FLAG (*(volatile uint8_t *)0xA201)
#define MUSIC_FLAG (*(volatile uint8_t *)0xA200)
#define SRAM_ON() (*(volatile uint8_t *)0x0000 = 0x0A)
#define SRAM_OFF() (*(volatile uint8_t *)0x0000 = 0x00)

static volatile uint8_t *location(uint8_t slot) {
    return (volatile uint8_t *)(slot ? 0xA100 : 0xA000);
}

static volatile uint8_t *board_location(uint8_t slot) {
    return (volatile uint8_t *)(slot ? 0xA400 : 0xA300);
}

static void checksum(uint8_t *bytes, uint8_t end) {
    uint8_t i, a=0x39, b=0xAB;
    for (i=1; i<end; ++i) { a+=bytes[i]; b+=a; }
    bytes[end]=a;
    bytes[end+1u]=b;
}

static uint8_t checks_out(uint8_t *bytes, uint8_t end) {
    uint8_t a=bytes[end], b=bytes[end+1u];
    checksum(bytes,end);
    return bytes[end]==a && bytes[end+1u]==b;
}

static uint8_t read_record(volatile uint8_t *src, uint8_t *dst, uint8_t n, uint8_t magic) {
    if (*src!=magic) return 0;
    while (n--) *dst++=*src++;
    return 1;
}

static void write_record(volatile uint8_t *dst, uint8_t *src, uint8_t n, uint8_t magic) {
    volatile uint8_t *start=dst;
    *dst++=0;
    ++src;
    while (--n) *dst++=*src++;
    *start=magic;
}

void points_text(char out[11], uint32_t points) {
    char digits[10];
    uint8_t n=0;
    do {
        digits[n++]='0'+points%10u;
        points/=10u;
    } while (points);
    while (n) *out++=digits[--n];
    *out=0;
}

uint16_t next_attempt(void) {
    return attempts_finished+1u;
}

static uint8_t fetch(uint8_t slot) {
    uint8_t *bytes=(uint8_t *)&record;
    uint8_t end, i;
    if (!read_record(location(slot),bytes,sizeof(record),MAGIC)) return 0;
    if (!record.version || record.version>VERSION || record.screen_id<BRIEF ||
        record.screen_id>SCORE || record.screen_id==HELP ||
        record.state.blind>=NUM_BLINDS || record.state.remaining>DECK_CAPACITY) return 0;
    if (record.version==1) end=offsetof(Save,kit);
    else if (record.version==2) end=offsetof(Save,kit)+offsetof(GameKit,run);
    else end=offsetof(Save,check_a);

    if (!checks_out(bytes,end)) return 0;
    if (record.version==1) memset(&record.kit,0,sizeof(record.kit));
    if (record.version<VERSION) {
        memset(&record.kit.run,0,sizeof(record.kit.run));
        for (i=0;i<3;++i) record.kit.run.bosses[i]=i;
        record.kit.run.attempt=next_attempt();
        record.kit.run.points=record.state.score;
    }
    if (record.kit.style>=DECK_COUNT || record.kit.bench_used>1 || record.kit.run.rerolled>1) return 0;
    for (i=0;i<3;++i) if (record.kit.run.bosses[i]>=B_COUNT) return 0;
    for (i=0;i<DECK_CAPACITY;++i) if (record.kit.stamps[i]>=STAMP_COUNT) return 0;
    return 1;
}

static uint8_t read_board(uint8_t slot) {
    uint8_t i, *bytes=(uint8_t *)&board_record;
    if (!read_record(board_location(slot),bytes,sizeof(board_record),BOARD_MAGIC) ||
        board_record.count>LEADERS || !checks_out(bytes,offsetof(Board,check_a))) return 0;
    for (i=0;i<board_record.count;++i)
        if (board_record.entries[i].deck>=DECK_COUNT || board_record.entries[i].cleared>NUM_BLINDS)
            return 0;
    return 1;
}

static void load_board(void) {
    uint8_t slot, loaded=0;
    for (slot=0;slot<2;++slot) {
        if (read_board(slot) && (!loaded || (uint8_t)(board_record.generation-board_generation)<128)) {
            loaded=1;
            board_active=slot;
            board_generation=board_record.generation;
            leader_count=board_record.count;
            attempts_finished=board_record.completed;
            memcpy(leaders,board_record.entries,sizeof(leaders));
        }
    }
}

static void finish_run(void) {
    uint8_t i, at, cleared=record.state.blind+(record.screen_id==WON);
    uint32_t points=record.kit.run.points;
    /* A reset between these two commits sees the same terminal attempt. */
    if (record.kit.run.attempt==next_attempt()) {
        attempts_finished=record.kit.run.attempt;
        for (at=0;at<leader_count;++at) {
            if (points>leaders[at].points ||
                (points==leaders[at].points && cleared>leaders[at].cleared)) break;
        }
        if (at<LEADERS) {
            if (leader_count<LEADERS) ++leader_count;
            for (i=leader_count-1u;i>at;--i) leaders[i]=leaders[i-1u];
            leaders[at].points=points;
            leaders[at].deck=record.kit.style;
            leaders[at].cleared=cleared;
            leaders[at].attempt=record.kit.run.attempt;
        }
        board_record.generation=++board_generation;
        board_record.count=leader_count;
        board_record.completed=attempts_finished;
        memcpy(board_record.entries,leaders,sizeof(leaders));
        checksum((uint8_t *)&board_record,offsetof(Board,check_a));
        board_active^=1u;
        write_record(board_location(board_active),(uint8_t *)&board_record,sizeof(board_record),BOARD_MAGIC);
    }
    /* Keep the terminal record available until the preceding slot is invalid. */
    *location(active^1u)=0;
    *location(active)=0;
    has_save=0;
}

void saves_init(void) {
    uint8_t ok;
    SRAM_ON();
    load_board();
    has_save=fetch(0);
    if (has_save) { active=0; generation=record.generation; }
    ok=fetch(1);
    if (ok && (!has_save || (uint8_t)(record.generation-generation)<128)) {
        active=1; generation=record.generation; has_save=1;
    }
    if (has_save && fetch(active) && (record.screen_id==LOST || record.screen_id==WON)) finish_run();
    music_on=(MUSIC_FLAG!=0x4D);
    tutorial_seen=(TUTORIAL_FLAG==0xC1);
    SRAM_OFF();
}

void write_music_preference(void) {
    SRAM_ON();
    MUSIC_FLAG=music_on ? 0x00 : 0x4D;
    SRAM_OFF();
}

void remember_tutorial_choice(void) {
    tutorial_seen=1;
    SRAM_ON();
    TUTORIAL_FLAG=0xC1;
    SRAM_OFF();
}

void store_run(void) {
    uint8_t next, terminal=(screen==LOST || screen==WON);
    if (screen<BRIEF) return;
    if (screen>SCORE || screen==HELP || (terminal && !has_save)) return;
    next=active^1u;
    record.version=VERSION; record.generation=++generation;
    record.screen_id=screen; record.state=game; record.deck=game_deck; record.kit=game_kit;
    checksum((uint8_t *)&record,offsetof(Save,check_a));
    SRAM_ON();
    write_record(location(next),(uint8_t *)&record,sizeof(record),MAGIC);
    active=next; has_save=1;
    if (terminal) finish_run();
    SRAM_OFF();
}

void resume_run(void) {
    if (!has_save) return;
    SRAM_ON();
    if (fetch(active)) {
        game=record.state; game_deck=record.deck; game_kit=record.kit;
        table_reset(); change_screen(record.screen_id);
    } else has_save=0;
    SRAM_OFF();
}
