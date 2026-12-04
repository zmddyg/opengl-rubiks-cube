#ifndef CUBE_H
#define CUBE_H

enum Face { U, D, F, B, L, R, FACE_COUNT };
enum Color { WHITE, YELLOW, GREEN, BLUE, ORANGE, RED, COLOR_COUNT };
enum Direction { CLOCKWISE = 1, COUNTERCLOCKWISE = -1 };

typedef struct
{
    int color[FACE_COUNT][3][3];
} Cube;

typedef struct
{
    int face;
    int direction;
} Move;

void cube_reset(Cube *cube);
void cube_turn(Cube *cube, Move move);
int cube_is_solved(const Cube *cube);

#endif
