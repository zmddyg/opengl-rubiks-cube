#include "cube.h"

typedef struct
{
    int face;
    int row, col;
    int dr, dc;
} Strip;

/* 从转动面的上边开始，按上、右、下、左列出邻面上的三格。
   从魔方外侧直接看这六个面。同一条边的三格要按同一圈的方向读。 */
static const Strip neighbors[FACE_COUNT][4] = {
    { { B, 0, 2, 0, -1 }, { R, 0, 2, 0, -1 }, { F, 0, 2, 0, -1 }, { L, 0, 2, 0, -1 } }, /* U */
    { { F, 2, 0, 0, 1 }, { R, 2, 0, 0, 1 }, { B, 2, 0, 0, 1 }, { L, 2, 0, 0, 1 } }, /* D */
    { { U, 2, 0, 0, 1 }, { R, 0, 0, 1, 0 }, { D, 0, 2, 0, -1 }, { L, 2, 2, -1, 0 } }, /* F */
    { { U, 0, 2, 0, -1 }, { L, 0, 0, 1, 0 }, { D, 2, 0, 0, 1 }, { R, 2, 2, -1, 0 } }, /* B */
    { { U, 0, 0, 1, 0 }, { F, 0, 0, 1, 0 }, { D, 0, 0, 1, 0 }, { B, 2, 2, -1, 0 } }, /* L */
    { { U, 2, 2, -1, 0 }, { B, 0, 0, 1, 0 }, { D, 2, 2, -1, 0 }, { F, 2, 2, -1, 0 } }  /* R */
};

void cube_reset(Cube *cube)
{
    static const int face_color[FACE_COUNT] = { WHITE, YELLOW, GREEN, BLUE, ORANGE, RED };
    int face, row, col;

    for (face = 0; face < FACE_COUNT; face++)
        for (row = 0; row < 3; row++)
            for (col = 0; col < 3; col++)
                cube->color[face][row][col] = face_color[face];
}

static void rotate_face_clockwise(int face[3][3])
{
    int temp[3][3];
    int row, col;

    for (row = 0; row < 3; row++)
        for (col = 0; col < 3; col++)
            temp[col][2 - row] = face[row][col];

    for (row = 0; row < 3; row++)
        for (col = 0; col < 3; col++)
            face[row][col] = temp[row][col];
}

static void rotate_neighbor_strips(Cube *cube, int face)
{
    int saved[4][3];
    int side, i;
    Strip strip;

    for (side = 0; side < 4; side++)
    {
        strip = neighbors[face][side];
        for (i = 0; i < 3; i++)
            saved[side][i] = cube->color[strip.face][strip.row + i * strip.dr][strip.col + i * strip.dc];
    }

    for (side = 0; side < 4; side++)
    {
        strip = neighbors[face][(side + 1) % 4];
        for (i = 0; i < 3; i++)
            cube->color[strip.face][strip.row + i * strip.dr][strip.col + i * strip.dc] = saved[side][i];
    }
}

void cube_turn(Cube *cube, Move move)
{
    int times = 1;
    int i;

    if (move.face < U || move.face >= FACE_COUNT)
        return;
    if (move.direction == COUNTERCLOCKWISE)
        times = 3;
    else if (move.direction != CLOCKWISE)
        return;

    for (i = 0; i < times; i++)
    {
        rotate_face_clockwise(cube->color[move.face]);
        rotate_neighbor_strips(cube, move.face);
    }
}

int cube_is_solved(const Cube *cube)
{
    int face, row, col;

    for (face = 0; face < FACE_COUNT; face++)
        for (row = 0; row < 3; row++)
            for (col = 0; col < 3; col++)
                if (cube->color[face][row][col] != cube->color[face][1][1])
                    return 0;
    return 1;
}
