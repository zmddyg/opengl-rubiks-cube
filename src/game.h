#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "cube.h"

#define HISTORY_LIMIT 512
#define SCRAMBLE_STEPS 18
#define TURN_MS 180
#define SCRAMBLE_MS 90

enum MoveKind { MOVE_NONE, MOVE_PLAYER, MOVE_UNDO, MOVE_SCRAMBLE };

typedef struct
{
    Cube cube;
    Move history[HISTORY_LIMIT];
    int history_count;
    unsigned int steps;

    int scramble_left;
    int previous_scramble_face;

    Move move;
    int kind;
    uint32_t start_time;
    float angle;
} Game;

void game_reset(Game *game);
int game_turn(Game *game, int face, int direction, uint32_t now);
int game_undo(Game *game, uint32_t now);
int game_scramble(Game *game, uint32_t now);
int game_update(Game *game, uint32_t now);

#endif
