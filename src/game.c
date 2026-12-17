#include "game.h"

#include <stdlib.h>
#include <string.h>

static void start_move(Game *game, Move move, enum MoveKind kind, uint32_t now)
{
    game->move = move;
    game->kind = kind;
    game->start_time = now;
    game->angle = 0.0f;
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

static void remember_player_move(Game *game)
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

int game_scramble(Game *game, uint32_t now)
{
    if (game->kind != MOVE_NONE) {
        return 0;
    }
    game->history_count = 0;
    game->steps = 0;
    game->scramble_left = SCRAMBLE_STEPS;
    game->previous_scramble_face = -1;
    start_scramble_move(game, now);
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
    if (game->kind == MOVE_PLAYER) {
        remember_player_move(game);
    } else if (game->kind == MOVE_UNDO) {
        --game->history_count;
        --game->steps;
    } else if (--game->scramble_left > 0) {
        start_scramble_move(game, now);
        return 1;
    }

    game->kind = MOVE_NONE;
    game->angle = 0.0f;
    return 1;
}
