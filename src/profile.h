#ifndef POCKET_PROFILE_H
#define POCKET_PROFILE_H

#include <stdint.h>

#define LEADERS 5

typedef struct {
    uint32_t points;
    uint16_t attempt;
    uint8_t deck, cleared;
} Leader;

extern Leader leaders[LEADERS];
extern uint8_t leader_count;
extern uint16_t attempts_finished;
void points_text(char out[11], uint32_t points);

#endif
