#include <stdlib.h>
#include <string.h>
#include "solver.h"

#define SEARCH_DEPTH 3
#define CHOICES (2 * FACE_COUNT)
#define NEXT_CHOICES (CHOICES - 1)
#define TREE_NODES (1 + CHOICES + CHOICES * NEXT_CHOICES + CHOICES * NEXT_CHOICES * NEXT_CHOICES)

_Static_assert(SEARCH_DEPTH == 3 && SOLVER_MAX_TURNS == 2 * SEARCH_DEPTH,
               "Tree capacity and solution length assume two three-level searches");

typedef struct
{
    Cube cube;
    Move move;
    int parent;
    int depth;
} SearchNode;

static int build_tree(const Cube *start, SearchNode tree[])
{
    int count = 1;
    int read, face, direction;
    Move move;
    SearchNode *node, *child;

    tree[0].cube = *start;
    tree[0].parent = -1;
    tree[0].depth = 0;

    for (read = 0; read < count; read++)
    {
        node = &tree[read];
        if (node->depth == SEARCH_DEPTH)
            break;

        for (face = 0; face < FACE_COUNT; face++)
            for (direction = COUNTERCLOCKWISE; direction <= CLOCKWISE; direction += 2)
            {
                /* 立即转回上一步只会白走两步，最短路径无需这条分支。 */
                if (node->parent >= 0 && face == node->move.face &&
                    direction == -node->move.direction)
                    continue;

                move.face = face;
                move.direction = direction;
                child = &tree[count];
                child->cube = node->cube;
                child->move = move;
                child->parent = read;
                child->depth = node->depth + 1;
                cube_turn(&child->cube, move);
                count++;
            }
    }

    return count;
}

static int copy_path(const SearchNode from_cube[], int i,
                     const SearchNode from_goal[], int j, Move solution[])
{
    int count = from_cube[i].depth;
    int position = count;

    while (i != 0)
    {
        solution[--position] = from_cube[i].move;
        i = from_cube[i].parent;
    }

    /* 复原端记录的是从终点走来的动作，沿父节点回去时要取反向。 */
    while (j != 0)
    {
        solution[count] = from_goal[j].move;
        solution[count].direction = -solution[count].direction;
        count++;
        j = from_goal[j].parent;
    }

    return count;
}

int cube_solve_short(const Cube *cube, Move solution[SOLVER_MAX_TURNS])
{
    Cube goal;
    SearchNode *from_cube, *from_goal;
    int n_cube, n_goal, i, j, length;
    int best_length = SOLVER_MAX_TURNS + 1;
    int meet_cube = -1, meet_goal = -1;
    int result = SOLVER_NO_PATH;

    if (cube == NULL || solution == NULL)
        return SOLVER_NO_PATH;

    cube_reset(&goal);
    if (memcmp(cube->color, goal.color, sizeof goal.color) == 0)
        return 0;

    from_cube = malloc(2 * TREE_NODES * sizeof *from_cube);
    if (from_cube == NULL)
        return SOLVER_NO_MEMORY;
    from_goal = from_cube + TREE_NODES;

    n_cube = build_tree(cube, from_cube);
    n_goal = build_tree(&goal, from_goal);
    /* 两棵树都按深度递增排列。同长度时保留首次相遇的路径。 */
    for (i = 0; i < n_cube && from_cube[i].depth < best_length; i++)
        for (j = 0; j < n_goal; j++)
        {
            length = from_cube[i].depth + from_goal[j].depth;
            if (length >= best_length)
                break;

            if (memcmp(from_cube[i].cube.color, from_goal[j].cube.color, sizeof goal.color) == 0)
            {
                best_length = length;
                meet_cube = i;
                meet_goal = j;
                break;
            }
        }

    if (meet_cube >= 0)
        result = copy_path(from_cube, meet_cube, from_goal, meet_goal, solution);

    free(from_cube);
    return result;
}
