#include "cube.h"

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
        rotate_face_clockwise(cube->color[move.face]);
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
