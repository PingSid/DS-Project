# Maze Solver (C11)

A modular, menu-driven maze solver that compares an explicit **stack (DFS)** with an explicit **queue (BFS)**. It uses only the C standard library and compiles cleanly with strict GCC warnings.

## Build and run

```sh
make
./maze_solver
```

On Windows, the Makefile names the executable `maze_solver.exe`. If GNU make is installed as `mingw32-make`, run `mingw32-make` instead.

Manual build:

```sh
gcc -std=c11 -Wall -Wextra -Werror -pedantic main.c maze.c solver.c stack.c queue.c -o maze_solver
```

No third-party libraries are required.

## Features

- Three built-in mazes:
  - **Small Demo** (8 x 8): short route with a longer scenic branch.
  - **Medium Challenge** (15 x 15): multiple paths and dead ends.
  - **Unsolvable Edge Case** (9 x 9): the exit is sealed off.
- Custom rectangular mazes from the keyboard.
- Stack-based DFS with explicit push/pop backtracking.
- Queue-based BFS with FIFO shortest-path exploration.
- Side-by-side comparison table with path length and visited-cell counts.
- Optional `o` overlay showing explored cells. The source grid is never modified.
- ANSI colours and aligned ASCII tables.

## Symbols

| Symbol | Meaning |
|--------|---------|
| `#` | Wall |
| `.` | Open path |
| `S` | Start |
| `E` | Exit |
| `*` | Reconstructed solved path |
| `o` | Visited/explored cell (optional overlay) |

## File map

| File | Responsibility |
|------|----------------|
| `point.h` | Shared `(row, col)` coordinate type |
| `stack.h` / `stack.c` | Dynamic-array LIFO stack: init, push, pop, peek, isEmpty |
| `queue.h` / `queue.c` | Dynamic circular-buffer FIFO queue: init, enqueue, dequeue, isEmpty |
| `maze.h` / `maze.c` | Maze storage, validation, samples, and bounds-checked access |
| `solver.h` / `solver.c` | DFS and BFS searches, parent-matrix path reconstruction |
| `main.c` | CLI menu, custom input, colour rendering, comparison report |
| `Makefile` | Strict C11 build |

## Algorithm notes

Both searches keep their own `visited[][]` byte matrix and `parent[][]` coordinate matrix. Results are returned in a `SolveResult` that owns the path array and the visited matrix; `solve_result_free` releases both.

- **DFS (stack)**: LIFO order makes the search dive down one branch. Dead ends are handled by simply popping. The first route to `E` is valid but is not guaranteed to be shortest.
- **BFS (queue)**: FIFO order processes cells by nondecreasing distance from `S`. The first time `E` is discovered, its parent chain is a shortest route.

For an `R x C` maze:

- Time: `O(R * C)` for each solver because each cell is discovered at most once.
- Extra space: `O(R * C)` for the stack/queue, visited matrix, parent matrix, and path.

### Demo talking points

With the neighbour order in `solver.c`, the built-in samples show the trade-off clearly:

| Sample | DFS path | DFS visited | BFS path | BFS visited |
|--------|---------:|------------:|---------:|------------:|
| Small Demo | 15 steps | 21 | 5 steps | 12 |
| Medium Challenge | 44 steps | 49 | 28 steps | 81 |
| Unsolvable Edge Case | no path | 25 | no path | 25 |

DFS explores a smaller area in these examples but takes a long detour. BFS explores more cells, yet its first completed route is guaranteed shortest. The unsolvable case demonstrates full exhaustion and no-path handling.

## Custom maze input

Choose menu option `4`, enter the number of rows and columns, then type each row exactly as wide as the requested column count. Use only `#`, `.`, `S`, and `E`, with exactly one `S` and one distinct `E`. Leading/trailing whitespace is trimmed; spaces inside a row are not allowed. The current maze is kept if the new one fails validation.

## Menu outline

```text
1-3  Load a built-in sample
4    Enter a custom maze
5    Solve with Stack (DFS)
6    Solve with Queue (BFS)
7    Compare Stack (DFS) vs. Queue (BFS)
8    Toggle explored-cell overlay
0    Exit
```
