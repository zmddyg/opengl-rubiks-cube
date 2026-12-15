#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "cube.h"

static void label_stickers(Cube *cube)
{
    int face, row, col;

    for (face = 0; face < FACE_COUNT; face++)
        for (row = 0; row < 3; row++)
            for (col = 0; col < 3; col++)
                cube->color[face][row][col] = face * 9 + row * 3 + col;
}

static void test_turns(void)
{
    /* 各面顺时针时，取一块跨面转移的角贴纸作检查。 */
    static const int from[FACE_COUNT][3] = {
        { B, 0, 2 }, { F, 2, 0 }, { U, 2, 0 },
        { U, 0, 2 }, { U, 0, 0 }, { U, 2, 2 }
    };
    static const int to[FACE_COUNT][3] = {
        { R, 0, 2 }, { R, 2, 0 }, { R, 0, 0 },
        { L, 0, 0 }, { F, 0, 0 }, { B, 0, 0 }
    };
    Cube start, cube;
    Move move;
    int face, other, row, col, changed, i;

    label_stickers(&start);
    for (face = 0; face < FACE_COUNT; face++)
    {
        cube = start;
        move.face = face;
        move.direction = CLOCKWISE;
        cube_turn(&cube, move);
        assert(cube.color[face][0][2] == start.color[face][0][0]);
        assert(cube.color[to[face][0]][to[face][1]][to[face][2]] ==
               start.color[from[face][0]][from[face][1]][from[face][2]]);

        changed = 0;
        for (other = 0; other < FACE_COUNT; other++)
        {
            assert(cube.color[other][1][1] == start.color[other][1][1]);
            for (row = 0; row < 3; row++)
                for (col = 0; col < 3; col++)
                    if (cube.color[other][row][col] != start.color[other][row][col])
                        changed++;
        }
        assert(changed == 20);

        move.direction = COUNTERCLOCKWISE;
        cube_turn(&cube, move);
        assert(memcmp(cube.color, start.color, sizeof cube.color) == 0);

        move.direction = CLOCKWISE;
        for (i = 0; i < 4; i++)
            cube_turn(&cube, move);
        assert(memcmp(cube.color, start.color, sizeof cube.color) == 0);
    }
}

static void test_color_counts(void)
{
    Cube cube;
    Move moves[] = {
        { F, CLOCKWISE }, { B, COUNTERCLOCKWISE }, { U, CLOCKWISE },
        { D, COUNTERCLOCKWISE }, { L, CLOCKWISE }, { R, COUNTERCLOCKWISE }
    };
    int counts[COLOR_COUNT] = { 0 };
    int count = (int)(sizeof moves / sizeof moves[0]);
    int i, face, row, col, color;

    cube_reset(&cube);
    assert(cube_is_solved(&cube));
    for (i = 0; i < count; i++)
        cube_turn(&cube, moves[i]);
    assert(!cube_is_solved(&cube));

    for (face = 0; face < FACE_COUNT; face++)
        for (row = 0; row < 3; row++)
            for (col = 0; col < 3; col++)
            {
                color = cube.color[face][row][col];
                assert(color >= 0 && color < COLOR_COUNT);
                counts[color]++;
            }

    for (color = 0; color < COLOR_COUNT; color++)
        assert(counts[color] == 9);

    for (i = count - 1; i >= 0; i--)
    {
        moves[i].direction = -moves[i].direction;
        cube_turn(&cube, moves[i]);
    }
    assert(cube_is_solved(&cube));
}

int main(void)
{
    test_turns();
    test_color_counts();
    puts("Cube tests passed: six faces, inverses, four turns and color counts.");
    return 0;
}
