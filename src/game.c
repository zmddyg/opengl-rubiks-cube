#include "game.h"

#include <stdlib.h>
#include <string.h>

static void start_move(Game *game, Move move, enum MoveKind kind, uint32_t now)
{
    game->move = move;
    game->kind = kind;
    game->start_time = now;
    game->angle = 0.0f;
    game->hint_steps = HINT_HIDDEN;
}

static void start_scramble_move(Game *game, uint32_t now)
{
    Move move;
    if (game->previous_scramble_face < 0) {
        move.face = rand() % FACE_COUNT;
    } else {
        move.face = rand() % (FACE_COUNT - 1);
        if (move.face >= game->previous_scramble_face) {
            ++move.face;
        }
    }
    move.direction = rand() % 2 == 0 ? CLOCKWISE : COUNTERCLOCKWISE;
    game->previous_scramble_face = move.face;
    start_move(game, move, MOVE_SCRAMBLE, now);
}

static void remember_move(Game *game)
{
    if (game->history_count == HISTORY_LIMIT) {
        memmove(game->history, game->history + 1,
                (HISTORY_LIMIT - 1) * sizeof game->history[0]);
        --game->history_count;
    }
    game->history[game->history_count++] = game->move;
    ++game->steps;
}

void game_reset(Game *game)
{
    *game = (Game){0};
    cube_reset(&game->cube);
    game->previous_scramble_face = -1;
    game->hint_steps = HINT_HIDDEN;
}

int game_turn(Game *game, int face, int direction, uint32_t now)
{
    if (game->kind != MOVE_NONE || face < 0 || face >= FACE_COUNT ||
        (direction != CLOCKWISE && direction != COUNTERCLOCKWISE)) {
        return 0;
    }
    start_move(game, (Move){face, direction}, MOVE_PLAYER, now);
    return 1;
}

int game_undo(Game *game, uint32_t now)
{
    Move inverse;
    if (game->kind != MOVE_NONE || game->history_count == 0) {
        return 0;
    }
    inverse = game->history[game->history_count - 1];
    inverse.direction = -inverse.direction;
    start_move(game, inverse, MOVE_UNDO, now);
    return 1;
}

static void start_scramble(Game *game, int steps, uint32_t now)
{
    game->history_count = 0;
    game->steps = 0;
    game->scramble_left = steps;
    game->previous_scramble_face = -1;
    start_scramble_move(game, now);
}

int game_scramble(Game *game, uint32_t now)
{
    if (game->kind != MOVE_NONE) {
        return 0;
    }
    start_scramble(game, SCRAMBLE_STEPS, now);
    return 1;
}

int game_practice(Game *game, uint32_t now)
{
    if (game->kind != MOVE_NONE) {
        return 0;
    }
    /* 空格沿用当前局面，训练必须从复原态开始，才能保证六步内有解。 */
    game_reset(game);
    start_scramble(game, SOLVER_MAX_TURNS, now);
    return 1;
}

int game_hint(Game *game)
{
    Move solution[SOLVER_MAX_TURNS];
    if (game->kind != MOVE_NONE) {
        return 0;
    }
    game->hint_steps = cube_solve_short(&game->cube, solution);
    if (game->hint_steps > 0) {
        game->hint_move = solution[0];
    }
    return 1;
}

static void start_solution_move(Game *game, uint32_t now)
{
    start_move(game, game->solution[game->solution_next], MOVE_SOLUTION, now);
    ++game->solution_next;
}

int game_play_solution(Game *game, uint32_t now)
{
    int count;
    if (game->kind != MOVE_NONE) {
        return 0;
    }
    count = cube_solve_short(&game->cube, game->solution);
    if (count <= 0) {
        game->hint_steps = count;
        return 1;
    }
    game->solution_count = count;
    game->solution_next = 0;
    start_solution_move(game, now);
    return 1;
}

int game_update(Game *game, uint32_t now)
{
    uint32_t duration, elapsed;
    if (game->kind == MOVE_NONE) {
        return 0;
    }

    duration = game->kind == MOVE_SCRAMBLE ? SCRAMBLE_MS : TURN_MS;
    /* Subtraction in uint32_t also handles a wrap of the tick counter. */
    elapsed = now - game->start_time;
    if (elapsed < duration) {
        game->angle = 90.0f * game->move.direction * (float)elapsed / (float)duration;
        return 1;
    }

    cube_turn(&game->cube, game->move);
    if (game->kind == MOVE_PLAYER || game->kind == MOVE_SOLUTION) {
        remember_move(game);
    }
    if (game->kind == MOVE_SOLUTION) {
        if (game->solution_next < game->solution_count) {
            start_solution_move(game, now);
            return 1;
        }
        game->solution_count = 0;
        game->solution_next = 0;
    } else if (game->kind == MOVE_UNDO) {
        --game->history_count;
        --game->steps;
    } else if (game->kind == MOVE_SCRAMBLE && --game->scramble_left > 0) {
        start_scramble_move(game, now);
        return 1;
    }

    game->kind = MOVE_NONE;
    game->angle = 0.0f;
    return 1;
}
