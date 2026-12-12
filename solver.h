#ifndef SOLVER_H
#define SOLVER_H

#include "maze.h"

/*
 * Outcome of a solver run.
 * ERROR is zero so a zero-initialized result is never mistaken for success.
 */
typedef enum SolveStatus {
    SOLVE_STATUS_ERROR = 0,
    SOLVE_STATUS_FOUND,
    SOLVE_STATUS_NO_PATH
} SolveStatus;

/*
 * Solver output owns all of its heap memory.
 *
 * path:          heap array of path_steps + 1 Points, ordered S -> E.
 * path_steps:    number of moves from S to E (-1 when absent).
 * visited:       heap R x C byte matrix; 1 means discovered/explored.
 * visited_count: number of cells with visited == 1, including S.
 * rows/cols:     dimensions needed to release the visited matrix.
 *
 * The original Maze grid is never modified.
 */
typedef struct SolveResult {
    SolveStatus status;
    Point *path;
    int path_steps;
    int visited_count;
    int rows;
    int cols;
    unsigned char **visited;
} SolveResult;

/*
 * Stack-based depth-first search with backtracking.
 *
 * Time: O(R * C) - every cell is discovered at most once.
 * Space: O(R * C) - stack, visited matrix, parent matrix, and result path.
 */
SolveStatus solve_with_dfs(const Maze *maze, SolveResult *result);

/*
 * Queue-based breadth-first search.
 *
 * Time: O(R * C) - every cell is discovered at most once.
 * Space: O(R * C) - queue, visited matrix, parent matrix, and result path.
 */
SolveStatus solve_with_bfs(const Maze *maze, SolveResult *result);

/*
 * Free path and visited memory, then clear the result.
 * Time: O(R). Space: O(1).
 */
void solve_result_free(SolveResult *result);

#endif /* SOLVER_H */
