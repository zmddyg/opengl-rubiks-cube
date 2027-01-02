#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "solver.h"

static void check_path(Cube start, const Move solution[], int count)
{
    int i;

    for (i = 0; i < count; i++)
    {
        assert(solution[i].face >= U && solution[i].face < FACE_COUNT);
        assert(solution[i].direction == CLOCKWISE || solution[i].direction == COUNTERCLOCKWISE);
        cube_turn(&start, solution[i]);
    }
    assert(cube_is_solved(&start));
}

static void test_shortest_paths(void)
{
    Cube cube, saved;
    Move solution[SOLVER_MAX_TURNS];
    Move move;
    int face, direction, count;

    cube_reset(&cube);
    assert(cube_solve_short(&cube, solution) == 0);

    for (face = U; face < FACE_COUNT; face++)
        for (direction = COUNTERCLOCKWISE; direction <= CLOCKWISE; direction += 2)
        {
            cube_reset(&cube);
            move.face = face;
            move.direction = direction;
            cube_turn(&cube, move);
            saved = cube;
            count = cube_solve_short(&cube, solution);
            assert(count == 1);
            assert(solution[0].face == face && solution[0].direction == -direction);
            assert(memcmp(cube.color, saved.color, sizeof saved.color) == 0);
            check_path(cube, solution, count);

            cube_turn(&cube, move);
            count = cube_solve_short(&cube, solution);
            assert(count == 2);
            check_path(cube, solution, count);
        }
}

static void test_commuting_turns(void)
{
    Cube cube;
    Move first[SOLVER_MAX_TURNS], again[SOLVER_MAX_TURNS];
    int i;

    cube_reset(&cube);
    cube_turn(&cube, (Move){ U, CLOCKWISE });
    cube_turn(&cube, (Move){ D, CLOCKWISE });
    /* U、D 互不影响，两个逆转的顺序都能复原，重复求解应选同一条。 */
    assert(cube_solve_short(&cube, first) == 2);
    assert(cube_solve_short(&cube, again) == 2);
    for (i = 0; i < 2; i++)
    {
        assert(first[i].face == again[i].face);
        assert(first[i].direction == again[i].direction);
    }
    check_path(cube, first, 2);

    cube_turn(&cube, (Move){ U, COUNTERCLOCKWISE });
    assert(cube_solve_short(&cube, first) == 1);
    assert(first[0].face == D && first[0].direction == COUNTERCLOCKWISE);
    check_path(cube, first, 1);
}

static void test_invalid_input(void)
{
    Cube cube;
    Move solution[SOLVER_MAX_TURNS] = { { R, CLOCKWISE } };

    cube_reset(&cube);
    assert(cube_solve_short(NULL, solution) == SOLVER_NO_PATH);
    cube_turn(&cube, (Move){ R, CLOCKWISE });
    assert(cube_solve_short(&cube, NULL) == SOLVER_NO_PATH);
    cube.color[U][0][0] = COLOR_COUNT;
    assert(cube_solve_short(&cube, solution) == SOLVER_NO_PATH);
    assert(solution[0].face == R && solution[0].direction == CLOCKWISE);
}

static void test_depth_limit(void)
{
    static const Move scramble[] = {
        { F, CLOCKWISE }, { R, CLOCKWISE }, { U, COUNTERCLOCKWISE },
        { L, CLOCKWISE }, { B, COUNTERCLOCKWISE }, { D, CLOCKWISE },
        { F, COUNTERCLOCKWISE }
    };
    static const int faces[] = { R, U, F, L, D, B, R };
    Cube cube, saved;
    Move solution[SOLVER_MAX_TURNS];
    int i;

    cube_reset(&cube);
    assert(SOLVER_MAX_TURNS == 6);
    for (i = 0; i < SOLVER_MAX_TURNS; i++)
    {
        cube_turn(&cube, scramble[i]);
        assert(cube_solve_short(&cube, solution) == i + 1);
        check_path(cube, solution, i + 1);
    }

    cube_turn(&cube, scramble[SOLVER_MAX_TURNS]);
    saved = cube;
    assert(cube_solve_short(&cube, solution) == SOLVER_NO_PATH);
    assert(memcmp(cube.color, saved.color, sizeof saved.color) == 0);

    cube_reset(&cube);
    for (i = 0; i < 7; i++)
        cube_turn(&cube, (Move){ faces[i], CLOCKWISE });
    assert(cube_solve_short(&cube, solution) == SOLVER_NO_PATH);
}

static void test_generated_states(void)
{
    Cube cube;
    Move solution[SOLVER_MAX_TURNS];
    Move move;
    int length, example, i, count;

    srand(2026);
    for (length = 1; length <= SOLVER_MAX_TURNS; length++)
        for (example = 0; example < 12; example++)
        {
            cube_reset(&cube);
            for (i = 0; i < length; i++)
            {
                move.face = rand() % FACE_COUNT;
                move.direction = CLOCKWISE;
                if (rand() % 2)
                    move.direction = COUNTERCLOCKWISE;
                cube_turn(&cube, move);
            }

            count = cube_solve_short(&cube, solution);
            assert(count >= 0 && count <= length);
            check_path(cube, solution, count);
        }
}

int main(void)
{
    test_shortest_paths();
    test_commuting_turns();
    test_invalid_input();
    test_depth_limit();
    test_generated_states();
    puts("Solver tests passed: shortest paths, ties, invalid inputs, six-turn limit and 72 generated states.");
    return 0;
}
