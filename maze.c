#include "maze.h"

#include <stdlib.h>
#include <string.h>

/* 8 x 8: a short start area plus a longer scenic branch for DFS. */
static const char *const SAMPLE_SMALL_ROWS[] = {
    "########",
    "#S.....#",
    "#.####.#",
    "#.#....#",
    "#.#.##.#",
    "#...##.#",
    "#E.....#",
    "########"
};

/*
 * 15 x 15: several corridors, loops, and dead ends. The lower route is short;
 * the upper/right route is a long detour, which makes DFS vs. BFS visible.
 */
static const char *const SAMPLE_MEDIUM_ROWS[] = {
    "###############",
    "#S....#.......#",
    "#.###.#.#####.#",
    "#...#.#.#...#.#",
    "###.#.#.#.#.#.#",
    "#...#...#.#...#",
    "#.#####.#.#####",
    "#.#.....#.....#",
    "#.#.#####.###.#",
    "#.#.....#.#...#",
    "#.#####.#.#.###",
    "#.......#.#...#",
    "#.#######.###.#",
    "#............E#",
    "###############"
};

/* 9 x 9: E is completely sealed behind walls, so no route can exist. */
static const char *const SAMPLE_UNSOLVABLE_ROWS[] = {
    "#########",
    "#S....#E#",
    "#.#####.#",
    "#.#...#.#",
    "#.#.#.#.#",
    "#.#.#.#.#",
    "#.#...#.#",
    "#.....#.#",
    "#########"
};

typedef struct SampleDefinition {
    MazeSampleInfo info;
    const char *const *rows;
    int row_count;
} SampleDefinition;

static const SampleDefinition SAMPLES[] = {
    { { "Small Demo", "8 x 8 - short with branches" },
      SAMPLE_SMALL_ROWS, 8 },
    { { "Medium Challenge", "15 x 15 - paths and dead ends" },
      SAMPLE_MEDIUM_ROWS, 15 },
    { { "Unsolvable Edge Case", "9 x 9 - exit sealed off" },
      SAMPLE_UNSOLVABLE_ROWS, 9 }
};

void maze_init(Maze *maze)
{
    if (maze == NULL) {
        return;
    }

    maze->rows = 0;
    maze->cols = 0;
    maze->grid = NULL;
    maze->start.row = -1;
    maze->start.col = -1;
    maze->exit.row = -1;
    maze->exit.col = -1;
}

void maze_free(Maze *maze)
{
    int row;

    if (maze == NULL) {
        return;
    }

    /* Each row owns a separate heap block, so free them before the pointer array. */
    if (maze->grid != NULL) {
        for (row = 0; row < maze->rows; row++) {
            free(maze->grid[row]);
        }
        free(maze->grid);
    }

    maze_init(maze);
}

bool maze_create_from_rows(Maze *maze, const char *const *rows, int row_count)
{
    int expected_cols;
    int start_count = 0;
    int exit_count = 0;
    int row;
    int col;
    Point found_start = { -1, -1 };
    Point found_exit = { -1, -1 };
    char **grid;

    if (maze == NULL || rows == NULL || row_count < 2 ||
        row_count > MAZE_MAX_ROWS) {
        return false;
    }

    /* First pass: validate dimensions, symbols, and the two endpoints. */
    expected_cols = (int)strlen(rows[0]);
    if (expected_cols < 2 || expected_cols > MAZE_MAX_COLS) {
        return false;
    }

    for (row = 0; row < row_count; row++) {
        size_t width = strlen(rows[row]);
        if (width != (size_t)expected_cols) {
            return false;
        }

        for (col = 0; col < expected_cols; col++) {
            char cell = rows[row][col];

            if (cell == 'S') {
                start_count++;
                found_start.row = row;
                found_start.col = col;
            } else if (cell == 'E') {
                exit_count++;
                found_exit.row = row;
                found_exit.col = col;
            } else if (cell != '#' && cell != '.') {
                return false;
            }
        }
    }

    if (start_count != 1 || exit_count != 1) {
        return false;
    }
    if (found_start.row == found_exit.row &&
        found_start.col == found_exit.col) {
        return false;
    }

    /* Second pass: allocate and copy so callers keep ownership of their rows. */
    grid = (char **)calloc((size_t)row_count, sizeof(*grid));
    if (grid == NULL) {
        return false;
    }

    for (row = 0; row < row_count; row++) {
        grid[row] = (char *)malloc((size_t)expected_cols + 1U);
        if (grid[row] == NULL) {
            int allocated;
            for (allocated = 0; allocated < row; allocated++) {
                free(grid[allocated]);
            }
            free(grid);
            return false;
        }
        memcpy(grid[row], rows[row], (size_t)expected_cols);
        grid[row][expected_cols] = '\0';
    }

    /* Commit only after every allocation succeeds, preserving the old maze on error. */
    maze_free(maze);
    maze->rows = row_count;
    maze->cols = expected_cols;
    maze->grid = grid;
    maze->start = found_start;
    maze->exit = found_exit;
    return true;
}

int maze_sample_count(void)
{
    return (int)(sizeof(SAMPLES) / sizeof(SAMPLES[0]));
}

const MazeSampleInfo *maze_sample_info(int index)
{
    if (index < 0 || index >= maze_sample_count()) {
        return NULL;
    }
    return &SAMPLES[index].info;
}

bool maze_load_sample(Maze *maze, int index)
{
    const SampleDefinition *sample;

    if (maze == NULL || index < 0 || index >= maze_sample_count()) {
        return false;
    }

    sample = &SAMPLES[index];
    return maze_create_from_rows(maze, sample->rows, sample->row_count);
}

bool maze_is_walkable(const Maze *maze, int row, int col)
{
    if (maze == NULL || maze->grid == NULL) {
        return false;
    }
    if (row < 0 || row >= maze->rows || col < 0 || col >= maze->cols) {
        return false;
    }
    return maze->grid[row][col] != '#';
}
