#ifndef POINT_H
#define POINT_H

/*
 * Point is the shared coordinate type used by the maze, stack, and queue.
 * It stores a zero-based (row, column) pair in the grid.
 */
typedef struct Point {
    int row;
    int col;
} Point;

#endif /* POINT_H */
