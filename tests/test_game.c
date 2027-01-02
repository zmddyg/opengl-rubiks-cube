#include "game.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void assert_same_cube(const Cube *actual, const Cube *expected)
{
    for (int f = 0; f < FACE_COUNT; ++f) {
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                assert(actual->color[f][r][c] == expected->color[f][r][c]);
            }
        }
    }
}

static void test_turn_and_undo(void)
{
    Game game;
    Cube solved, expected;
    game_reset(&game);
    solved = game.cube;
    expected = solved;
    cube_turn(&expected, (Move){F, CLOCKWISE});

    assert(!game_update(&game, 999));
    assert(!game_undo(&game, 999));
    assert(!game_turn(&game, -1, CLOCKWISE, 999));
    assert(!game_turn(&game, FACE_COUNT, CLOCKWISE, 999));
    assert(!game_turn(&game, F, 0, 999));
    assert(game_turn(&game, F, CLOCKWISE, 1000));
    assert(!game_turn(&game, U, CLOCKWISE, 1001));
    assert(!game_undo(&game, 1001));
    assert(!game_scramble(&game, 1001));
    assert(game_update(&game, 1090) && game.angle == 45.0f);
    assert(game_update(&game, 1179));
    assert_same_cube(&game.cube, &solved);
    assert(game.history_count == 0 && game.steps == 0);
    assert(game_update(&game, 1180));
    assert(game.kind == MOVE_NONE && game.angle == 0.0f);
    assert_same_cube(&game.cube, &expected);
    assert(game.history_count == 1 && game.steps == 1);
    assert(!game_update(&game, 1180));
    assert_same_cube(&game.cube, &expected);

    assert(game_undo(&game, 2000));
    assert(game.move.face == F && game.move.direction == COUNTERCLOCKWISE);
    assert(game_update(&game, 2090) && game.angle == -45.0f);
    assert(game_update(&game, 2179));
    assert_same_cube(&game.cube, &expected);
    assert(game.history_count == 1 && game.steps == 1);
    assert(game_update(&game, 2180));
    assert_same_cube(&game.cube, &solved);
    assert(game.history_count == 0 && game.steps == 0);
    assert(!game_undo(&game, 2180));
}

static void test_scramble(void)
{
    for (unsigned int seed = 0; seed < 40; ++seed) {
        Game game;
        Cube expected;
        uint32_t now = 0;
        int previous = -1;
        srand(seed);
        game_reset(&game);
        assert(game_turn(&game, B, CLOCKWISE, now));
        now += TURN_MS;
        assert(game_update(&game, now));
        expected = game.cube;

        assert(game_scramble(&game, now));
        assert(game.steps == 0 && game.history_count == 0);
        for (int i = 0; i < SCRAMBLE_STEPS; ++i) {
            Move move = game.move;
            assert(game.kind == MOVE_SCRAMBLE);
            assert(game.scramble_left == SCRAMBLE_STEPS - i);
            assert(move.face >= 0 && move.face < FACE_COUNT);
            assert(move.face != previous);
            assert(move.direction == CLOCKWISE || move.direction == COUNTERCLOCKWISE);
            assert(!game_scramble(&game, now));
            assert(!game_turn(&game, U, CLOCKWISE, now));
            assert(!game_undo(&game, now));
            assert(game_update(&game, now + SCRAMBLE_MS - 1));
            assert_same_cube(&game.cube, &expected);
            now += SCRAMBLE_MS;
            cube_turn(&expected, move);
            assert(game_update(&game, now));
            assert_same_cube(&game.cube, &expected);
            previous = move.face;
        }
        assert(game.kind == MOVE_NONE && game.scramble_left == 0);
        assert(game.steps == 0 && game.history_count == 0);
        assert(!game_update(&game, now));
        assert(!game_undo(&game, now));

        /* 撤销只退回打乱后的局面，不能继续退回打乱前。 */
        assert(game_turn(&game, U, COUNTERCLOCKWISE, now));
        now += TURN_MS;
        assert(game_update(&game, now));
        assert(game.steps == 1 && game.history_count == 1);
        assert(game_undo(&game, now));
        now += TURN_MS;
        assert(game_update(&game, now));
        assert_same_cube(&game.cube, &expected);
        assert(game.steps == 0 && game.history_count == 0);
        assert(!game_undo(&game, now));
    }
}

static void test_full_history(void)
{
    Game game;
    Cube after_oldest;
    uint32_t now = 0;
    game_reset(&game);
    after_oldest = game.cube;
    cube_turn(&after_oldest, (Move){F, CLOCKWISE});
    assert(game_turn(&game, F, CLOCKWISE, now));
    now += TURN_MS;
    assert(game_update(&game, now));

    for (int i = 0; i < HISTORY_LIMIT; ++i) {
        assert(game_turn(&game, i % FACE_COUNT, COUNTERCLOCKWISE, now));
        now += TURN_MS;
        assert(game_update(&game, now));
    }
    assert(game.history_count == HISTORY_LIMIT);
    assert(game.steps == HISTORY_LIMIT + 1);
    for (int i = HISTORY_LIMIT - 1; i >= 0; --i) {
        assert(game_undo(&game, now));
        assert(game.move.face == i % FACE_COUNT && game.move.direction == CLOCKWISE);
        now += TURN_MS;
        assert(game_update(&game, now));
    }
    assert(game.history_count == 0 && game.steps == 1);
    assert_same_cube(&game.cube, &after_oldest);
    assert(!game_undo(&game, now));
}

static void test_reset_and_tick_wrap(void)
{
    Game game;
    Cube expected;
    uint32_t start = UINT32_MAX - 10;
    game_reset(&game);
    expected = game.cube;
    assert(game_turn(&game, L, CLOCKWISE, start));
    assert(game_update(&game, start + TURN_MS - 1));
    assert_same_cube(&game.cube, &expected);
    cube_turn(&expected, (Move){L, CLOCKWISE});
    assert(game_update(&game, start + TURN_MS));
    assert_same_cube(&game.cube, &expected);
    assert(game_scramble(&game, 200));
    assert(game_update(&game, 200 + 4 * SCRAMBLE_MS));
    assert(game.scramble_left == SCRAMBLE_STEPS - 1);
    assert(game.start_time == 200 + 4 * SCRAMBLE_MS);
    game_reset(&game);
    assert(game.kind == MOVE_NONE && game.angle == 0.0f);
    assert(game.scramble_left == 0 && game.previous_scramble_face == -1);
    assert(game.history_count == 0 && game.steps == 0);
    assert(cube_is_solved(&game.cube));
    assert(!game_update(&game, 10000));
}

static void test_practice_solution(void)
{
    Game game;
    Cube practice, expected;
    Move hint, solution[SOLVER_MAX_TURNS];
    uint32_t now = 0;
    int previous = -1, steps;

    game_reset(&game);
    assert(game.hint_steps == HINT_HIDDEN);
    assert(game_hint(&game) && game.hint_steps == 0);
    assert(game_play_solution(&game, now) && game.kind == MOVE_NONE);

    /* 先手动转一层，确认 T 从复原态开始，且不带入旧记录。 */
    assert(game_turn(&game, F, CLOCKWISE, now));
    assert(!game_practice(&game, now));
    now += TURN_MS;
    assert(game_update(&game, now));
    assert(game_hint(&game) && game.hint_steps == 1);
    srand(42);
    assert(game_practice(&game, now));
    assert(game.hint_steps == HINT_HIDDEN);
    assert(!game_hint(&game) && !game_play_solution(&game, now));
    cube_reset(&expected);
    for (int i = 0; i < SOLVER_MAX_TURNS; ++i) {
        assert(game.kind == MOVE_SCRAMBLE && game.move.face != previous);
        assert(game.scramble_left == SOLVER_MAX_TURNS - i);
        assert_same_cube(&game.cube, &expected);
        previous = game.move.face;
        cube_turn(&expected, game.move);
        now += SCRAMBLE_MS;
        assert(game_update(&game, now));
    }
    assert_same_cube(&game.cube, &expected);
    assert(game.kind == MOVE_NONE && game.scramble_left == 0);
    practice = game.cube;
    assert(game_hint(&game));
    steps = game.hint_steps;
    assert(steps > 0 && steps <= SOLVER_MAX_TURNS);
    assert_same_cube(&game.cube, &practice);
    assert(game.steps == 0 && game.history_count == 0);
    hint = game.hint_move;
    cube_turn(&expected, hint);
    assert(cube_solve_short(&expected, solution) == steps - 1);

    assert(game_play_solution(&game, now));
    assert(game.hint_steps == HINT_HIDDEN);
    assert(game.move.face == hint.face && game.move.direction == hint.direction);
    expected = practice;
    for (int i = 0; i < steps; ++i) {
        assert(game.kind == MOVE_SOLUTION);
        assert(game.solution_count == steps && game.solution_next == i + 1);
        assert(!game_hint(&game) && !game_play_solution(&game, now));
        assert(!game_practice(&game, now) && !game_scramble(&game, now));
        assert(!game_turn(&game, R, CLOCKWISE, now) && !game_undo(&game, now));
        assert(game_update(&game, now + TURN_MS - 1));
        assert_same_cube(&game.cube, &expected);
        assert(game.history_count == i && game.steps == (unsigned int)i);
        cube_turn(&expected, game.move);
        now += TURN_MS;
        assert(game_update(&game, now));
        assert_same_cube(&game.cube, &expected);
    }
    assert(game.kind == MOVE_NONE && game.solution_count == 0 && game.solution_next == 0);
    assert(cube_is_solved(&game.cube));
    assert(game.history_count == steps && game.steps == (unsigned int)steps);
    for (int i = 0; i < steps; ++i) {
        assert(game_undo(&game, now));
        now += TURN_MS;
        assert(game_update(&game, now));
    }
    assert_same_cube(&game.cube, &practice);
    assert(game.steps == 0 && !game_undo(&game, now));
}

static void test_solution_limit_and_reset(void)
{
    static const int faces[] = {R, U, F, L, D, B, R};
    Game game;
    Cube saved;
    uint32_t now = 0;
    game_reset(&game);
    for (int i = 0; i < 7; ++i) {
        assert(game_turn(&game, faces[i], CLOCKWISE, now));
        now += TURN_MS;
        assert(game_update(&game, now));
    }
    saved = game.cube;
    assert(game_hint(&game) && game.hint_steps == SOLVER_NO_PATH);
    assert(game_play_solution(&game, now) && game.hint_steps == SOLVER_NO_PATH);
    assert(game.kind == MOVE_NONE && game.solution_count == 0);
    assert(game.steps == 7 && game.history_count == 7);
    assert_same_cube(&game.cube, &saved);

    /* 撤回第七步后正好有六步解。播完第一步，在第二步中途复位。 */
    assert(game_undo(&game, now) && game.hint_steps == HINT_HIDDEN);
    now += TURN_MS;
    assert(game_update(&game, now));
    assert(game_play_solution(&game, now) && game.solution_count == 6);
    now += TURN_MS;
    assert(game_update(&game, now) && game.solution_next == 2);
    assert(game.steps == 7 && game.history_count == 7);
    assert(game_update(&game, now + TURN_MS / 2));
    game_reset(&game);
    assert(game.solution_count == 0 && game.solution_next == 0);
    assert(game.hint_steps == HINT_HIDDEN && game.kind == MOVE_NONE);
    assert(game.steps == 0 && game.history_count == 0 && game.angle == 0.0f);
    assert(!game_update(&game, now + TURN_MS));
    assert(cube_is_solved(&game.cube));
}

int main(void)
{
    test_turn_and_undo();
    test_scramble();
    test_full_history();
    test_reset_and_tick_wrap();
    puts("Game tests passed: timing, undo, scramble, history, reset and tick wrap.");
    test_practice_solution();
    test_solution_limit_and_reset();
    puts("Training tests passed: practice, hint, playback, undo, six-turn limit and reset.");
    return 0;
}
