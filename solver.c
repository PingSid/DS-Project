#include "solver.h"

#include <stdlib.h>
#include <string.h>

#include "queue.h"
#include "stack.h"

/*
 * Neighbour generation order. DFS pushes these four directions in this order;
 * because a stack is LIFO, the right neighbour is removed first. BFS processes
 * them FIFO, but its path remains shortest regardless of neighbour order.
 */
static const int ROW_STEP[4] = { -1, 1, 0, 0 };
static const int COL_STEP[4] = { 0, 0, -1, 1 };

/*
 * Allocate an R x C byte matrix, initialised to zero.
 * The returned pointer owns one allocation for the row array and one block per
 * row. Time: O(R * C). Space: O(R * C).
 */
static bool allocate_visited(int rows, int cols, unsigned char ***out)
{
    unsigned char **visited;
    int row;

    if (rows <= 0 || cols <= 0 || out == NULL) {
        return false;
    }

    visited = (unsigned char **)calloc((size_t)rows, sizeof(*visited));
    if (visited == NULL) {
        return false;
    }

    for (row = 0; row < rows; row++) {
        visited[row] = (unsigned char *)calloc((size_t)cols,
                                               sizeof(*visited[row]));
        if (visited[row] == NULL) {
            int allocated;
            for (allocated = 0; allocated < row; allocated++) {
                free(visited[allocated]);
            }
            free(visited);
            return false;
        }
    }

    *out = visited;
    return true;
}

/*
 * Free every row of a visited matrix, then the row-pointer array.
 * Time: O(R). Space: O(1).
 */
static void free_visited(unsigned char **visited, int rows)
{
    int row;

    if (visited == NULL) {
        return;
    }

    for (row = 0; row < rows; row++) {
        free(visited[row]);
    }
    free(visited);
}

/*
 * Allocate an R x C coordinate matrix and initialise every entry to (-1, -1).
 * parent[r][c] stores the cell from which (r, c) was discovered.
 * Time: O(R * C). Space: O(R * C).
 */
static bool allocate_parent(int rows, int cols, Point ***out)
{
    Point **parent;
    int row;
    int col;

    if (rows <= 0 || cols <= 0 || out == NULL) {
        return false;
    }

    parent = (Point **)calloc((size_t)rows, sizeof(*parent));
    if (parent == NULL) {
        return false;
    }

    for (row = 0; row < rows; row++) {
        parent[row] = (Point *)malloc((size_t)cols * sizeof(*parent[row]));
        if (parent[row] == NULL) {
            int allocated;
            for (allocated = 0; allocated < row; allocated++) {
                free(parent[allocated]);
            }
            free(parent);
            return false;
        }

        for (col = 0; col < cols; col++) {
            parent[row][col].row = -1;
            parent[row][col].col = -1;
        }
    }

    *out = parent;
    return true;
}

/*
 * Free every row of a parent matrix, then the row-pointer array.
 * Time: O(R). Space: O(1).
 */
static void free_parent(Point **parent, int rows)
{
    int row;

    if (parent == NULL) {
        return;
    }

    for (row = 0; row < rows; row++) {
        free(parent[row]);
    }
    free(parent);
}

/*
 * Reset a result to a zeroed, safe state before a solver run.
 * Time: O(1). Space: O(1).
 */
static void reset_result(SolveResult *result, int rows, int cols)
{
    memset(result, 0, sizeof(*result));
    result->status = SOLVE_STATUS_ERROR;
    result->path_steps = -1;
    result->rows = rows;
    result->cols = cols;
}

/*
 * Walk the parent matrix backward from E to S, allocate the path, and fill it
 * forward. The step limit guards against a malformed/cyclic parent chain.
 * Time: O(R * C) worst case. Space: O(R * C) for the path.
 */
static bool build_path(const Maze *maze, Point **parent, SolveResult *result)
{
    int steps = 0;
    int limit = maze->rows * maze->cols;
    Point current = maze->exit;
    Point *path;
    int i;

    while (current.row != maze->start.row || current.col != maze->start.col) {
        Point previous = parent[current.row][current.col];

        if (previous.row < 0 || previous.row >= maze->rows ||
            previous.col < 0 || previous.col >= maze->cols) {
            return false;
        }

        current = previous;
        steps++;
        if (steps > limit) {
            return false;
        }
    }

    path = (Point *)malloc(((size_t)steps + 1U) * sizeof(*path));
    if (path == NULL) {
        return false;
    }

    /* Fill from the back so the returned array reads S -> E. */
    current = maze->exit;
    for (i = steps; i >= 0; i--) {
        path[i] = current;
        if (i > 0) {
            current = parent[current.row][current.col];
        }
    }

    result->path = path;
    result->path_steps = steps;
    return true;
}

SolveStatus solve_with_dfs(const Maze *maze, SolveResult *result)
{
    unsigned char **visited = NULL;
    Point **parent = NULL;
    Stack stack;
    bool stack_ready = false;
    bool found = false;
    bool failed = false;
    int visited_count = 0;
    size_t cell_count;
    SolveStatus status;

    if (result == NULL) {
        return SOLVE_STATUS_ERROR;
    }

    if (maze == NULL || maze->grid == NULL || maze->rows <= 0 ||
        maze->cols <= 0 ||
        !maze_is_walkable(maze, maze->start.row, maze->start.col) ||
        !maze_is_walkable(maze, maze->exit.row, maze->exit.col)) {
        reset_result(result, 0, 0);
        return SOLVE_STATUS_ERROR;
    }

    reset_result(result, maze->rows, maze->cols);

    if (!allocate_visited(maze->rows, maze->cols, &visited)) {
        return SOLVE_STATUS_ERROR;
    }
    if (!allocate_parent(maze->rows, maze->cols, &parent)) {
        free_visited(visited, maze->rows);
        return SOLVE_STATUS_ERROR;
    }

    cell_count = (size_t)maze->rows * (size_t)maze->cols;
    if (!stack_init(&stack, cell_count)) {
        free_parent(parent, maze->rows);
        free_visited(visited, maze->rows);
        return SOLVE_STATUS_ERROR;
    }
    stack_ready = true;

    /* Discover the start and place it on the explicit LIFO stack. */
    visited[maze->start.row][maze->start.col] = 1U;
    parent[maze->start.row][maze->start.col] = maze->start;
    visited_count = 1;

    if (!stack_push(&stack, maze->start)) {
        failed = true;
    }

    while (!failed && !stack_is_empty(&stack)) {
        Point current;
        int direction;

        if (!stack_pop(&stack, &current)) {
            failed = true;
            break;
        }

        if (current.row == maze->exit.row && current.col == maze->exit.col) {
            found = true;
            break;
        }

        /* A dead end simply pops; already-visited neighbours are ignored. */
        for (direction = 0; direction < 4; direction++) {
            int next_row = current.row + ROW_STEP[direction];
            int next_col = current.col + COL_STEP[direction];

            if (maze_is_walkable(maze, next_row, next_col) &&
                visited[next_row][next_col] == 0U) {
                visited[next_row][next_col] = 1U;
                parent[next_row][next_col] = current;
                visited_count++;

                if (!stack_push(&stack,
                                (Point){ next_row, next_col })) {
                    failed = true;
                    break;
                }
            }
        }
    }

    if (stack_ready) {
        stack_destroy(&stack);
    }

    if (failed) {
        free_parent(parent, maze->rows);
        free_visited(visited, maze->rows);
        result->status = SOLVE_STATUS_ERROR;
        return SOLVE_STATUS_ERROR;
    }

    if (found && !build_path(maze, parent, result)) {
        free_parent(parent, maze->rows);
        free_visited(visited, maze->rows);
        result->status = SOLVE_STATUS_ERROR;
        return SOLVE_STATUS_ERROR;
    }

    /* Transfer visited ownership to the result for optional 'o' rendering. */
    result->visited = visited;
    result->visited_count = visited_count;
    result->status = found ? SOLVE_STATUS_FOUND : SOLVE_STATUS_NO_PATH;
    status = result->status;

    free_parent(parent, maze->rows);
    return status;
}

SolveStatus solve_with_bfs(const Maze *maze, SolveResult *result)
{
    unsigned char **visited = NULL;
    Point **parent = NULL;
    Queue queue;
    bool queue_ready = false;
    bool found = false;
    bool failed = false;
    int visited_count = 0;
    size_t cell_count;
    SolveStatus status;

    if (result == NULL) {
        return SOLVE_STATUS_ERROR;
    }

    if (maze == NULL || maze->grid == NULL || maze->rows <= 0 ||
        maze->cols <= 0 ||
        !maze_is_walkable(maze, maze->start.row, maze->start.col) ||
        !maze_is_walkable(maze, maze->exit.row, maze->exit.col)) {
        reset_result(result, 0, 0);
        return SOLVE_STATUS_ERROR;
    }

    reset_result(result, maze->rows, maze->cols);

    if (!allocate_visited(maze->rows, maze->cols, &visited)) {
        return SOLVE_STATUS_ERROR;
    }
    if (!allocate_parent(maze->rows, maze->cols, &parent)) {
        free_visited(visited, maze->rows);
        return SOLVE_STATUS_ERROR;
    }

    cell_count = (size_t)maze->rows * (size_t)maze->cols;
    if (!queue_init(&queue, cell_count)) {
        free_parent(parent, maze->rows);
        free_visited(visited, maze->rows);
        return SOLVE_STATUS_ERROR;
    }
    queue_ready = true;

    /* Discover the start and enqueue it at the back of the FIFO queue. */
    visited[maze->start.row][maze->start.col] = 1U;
    parent[maze->start.row][maze->start.col] = maze->start;
    visited_count = 1;

    if (!queue_enqueue(&queue, maze->start)) {
        failed = true;
    }

    while (!failed && !queue_is_empty(&queue)) {
        Point current;
        int direction;

        if (!queue_dequeue(&queue, &current)) {
            failed = true;
            break;
        }

        if (current.row == maze->exit.row && current.col == maze->exit.col) {
            found = true;
            break;
        }

        /*
         * A cell is discovered once, at the smallest possible distance because
         * the queue removes cells in nondecreasing distance from the start.
         */
        for (direction = 0; direction < 4; direction++) {
            int next_row = current.row + ROW_STEP[direction];
            int next_col = current.col + COL_STEP[direction];

            if (maze_is_walkable(maze, next_row, next_col) &&
                visited[next_row][next_col] == 0U) {
                visited[next_row][next_col] = 1U;
                parent[next_row][next_col] = current;
                visited_count++;

                if (!queue_enqueue(&queue,
                                   (Point){ next_row, next_col })) {
                    failed = true;
                    break;
                }
            }
        }
    }

    if (queue_ready) {
        queue_destroy(&queue);
    }

    if (failed) {
        free_parent(parent, maze->rows);
        free_visited(visited, maze->rows);
        result->status = SOLVE_STATUS_ERROR;
        return SOLVE_STATUS_ERROR;
    }

    if (found && !build_path(maze, parent, result)) {
        free_parent(parent, maze->rows);
        free_visited(visited, maze->rows);
        result->status = SOLVE_STATUS_ERROR;
        return SOLVE_STATUS_ERROR;
    }

    result->visited = visited;
    result->visited_count = visited_count;
    result->status = found ? SOLVE_STATUS_FOUND : SOLVE_STATUS_NO_PATH;
    status = result->status;

    free_parent(parent, maze->rows);
    return status;
}

void solve_result_free(SolveResult *result)
{
    if (result == NULL) {
        return;
    }

    free(result->path);
    free_visited(result->visited, result->rows);

    memset(result, 0, sizeof(*result));
    result->status = SOLVE_STATUS_ERROR;
    result->path_steps = -1;
}
