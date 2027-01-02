#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "solver.h"

#define HISTORY_LIMIT 512
#define SCRAMBLE_STEPS 18
#define TURN_MS 180
#define SCRAMBLE_MS 90
#define HINT_HIDDEN (-3)

enum MoveKind { MOVE_NONE, MOVE_PLAYER, MOVE_UNDO, MOVE_SCRAMBLE, MOVE_SOLUTION };

typedef struct
{
    Cube cube;
    Move history[HISTORY_LIMIT];
    int history_count;
    unsigned int steps;

    int scramble_left;
    int previous_scramble_face;

    Move hint_move;
    int hint_steps;  /* HINT_HIDDEN、求解错误码或最短剩余步数 */
    Move solution[SOLVER_MAX_TURNS];
    int solution_count;
    int solution_next;  /* 下一步的数组下标，也是当前播放的步号（从 1 开始） */

    Move move;
    int kind;
    uint32_t start_time;
    float angle;
} Game;

void game_reset(Game *game);
int game_turn(Game *game, int face, int direction, uint32_t now);
int game_undo(Game *game, uint32_t now);
int game_scramble(Game *game, uint32_t now);
int game_practice(Game *game, uint32_t now);
int game_hint(Game *game);
int game_play_solution(Game *game, uint32_t now);
int game_update(Game *game, uint32_t now);

#endif
