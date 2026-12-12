#ifndef MAZE_H
#define MAZE_H

#include <stdbool.h>
#include "point.h"

#define MAZE_MAX_ROWS 40
#define MAZE_MAX_COLS 80

/*
 * Maze owns a rectangular heap-allocated char grid.
 *
 * Symbols in an unsolved maze:
 *   '#' wall, '.' open path, 'S' start, 'E' exit.
 * The original grid is never modified by a solver; solved symbols are drawn
 * only while printing.
 */
typedef struct Maze {
    int rows;
    int cols;
    char **grid;
    Point start;
    Point exit;
} Maze;

/*
 * Human-readable metadata for one built-in sample.
 * The strings point to static storage and must not be freed by the caller.
 */
typedef struct MazeSampleInfo {
    const char *name;
    const char *description;
} MazeSampleInfo;

/*
 * Put a maze into a safe empty state. Does not allocate.
 * Time: O(1). Space: O(1).
 */
void maze_init(Maze *maze);

/*
 * Free every row, then the row-pointer array, and reset the struct.
 * Time: O(R). Space: O(1).
 */
void maze_free(Maze *maze);

/*
 * Validate rectangular ASCII rows and copy them into a new maze.
 *
 * *maze must first be initialised with maze_init(). Validation rules:
 * 2..MAZE_MAX_ROWS rows, 2..MAZE_MAX_COLS columns, only '#', '.', 'S', 'E',
 * and exactly one distinct start and exit. On success the old contents of
 * *maze are released and replaced. On failure *maze is left untouched.
 *
 * Time: O(R * C). Space: O(R * C) for the copied grid.
 */
bool maze_create_from_rows(Maze *maze, const char *const *rows, int row_count);

/*
 * Return the number of built-in samples.
 * Time: O(1). Space: O(1).
 */
int maze_sample_count(void);

/*
 * Return metadata for a zero-based sample index, or NULL for an invalid index.
 * Time: O(1). Space: O(1).
 */
const MazeSampleInfo *maze_sample_info(int index);

/*
 * Build a fresh maze from a zero-based built-in sample index.
 * Any previous maze is replaced only if the sample is valid and allocation
 * succeeds. Time: O(R * C). Space: O(R * C).
 */
bool maze_load_sample(Maze *maze, int index);

/*
 * Bounds-check a coordinate and report whether it is a non-wall grid cell.
 * Time: O(1). Space: O(1).
 */
bool maze_is_walkable(const Maze *maze, int row, int col);

#endif /* MAZE_H */
