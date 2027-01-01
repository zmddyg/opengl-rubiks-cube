#ifndef SOLVER_H
#define SOLVER_H

#include "cube.h"

#define SOLVER_MAX_TURNS 6

enum SolverError { SOLVER_NO_PATH = -1, SOLVER_NO_MEMORY = -2 };

/* 以 90 度为一步，返回到 cube_reset 状态的最短步数，已复原返回 0。
   空指针或六步内无法复原返回 SOLVER_NO_PATH，分配失败返回 SOLVER_NO_MEMORY。
   不修改 cube，仅在返回正数时写入对应步数的动作。 */
int cube_solve_short(const Cube *cube, Move solution[SOLVER_MAX_TURNS]);

#endif
