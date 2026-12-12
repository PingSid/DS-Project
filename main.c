#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "maze.h"
#include "solver.h"

/* ANSI SGR codes. Text width calculations never include these bytes. */
#define ANSI_RESET       "\x1b[0m"
#define ANSI_BOLD        "\x1b[1m"
#define ANSI_DIM         "\x1b[2;37m"
#define ANSI_RED         "\x1b[91m"
#define ANSI_GREEN       "\x1b[92m"
#define ANSI_YELLOW      "\x1b[93m"
#define ANSI_CYAN        "\x1b[96m"

#define UI_WIDTH 68
#define NAME_SIZE 64

enum MenuOption {
    OPTION_EXIT = 0,
    OPTION_SAMPLE_SMALL = 1,
    OPTION_SAMPLE_MEDIUM = 2,
    OPTION_SAMPLE_UNSOLVABLE = 3,
    OPTION_CUSTOM = 4,
    OPTION_DFS = 5,
    OPTION_BFS = 6,
    OPTION_COMPARE = 7,
    OPTION_TOGGLE = 8
};

/*
 * Read one line with fgets, remove CR/LF, and drain any excess characters.
 * This keeps a long menu input from leaking into the next prompt.
 * Time: O(L) for L input characters. Space: O(1).
 */
static bool read_line(char *buffer, size_t size)
{
    size_t length;

    if (buffer == NULL || size < 2U) {
        return false;
    }

    if (fgets(buffer, (int)size, stdin) == NULL) {
        return false;
    }

    if (strchr(buffer, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* Discard the rest of an overlong line. */
        }
    }

    length = strcspn(buffer, "\r\n");
    buffer[length] = '\0';
    return true;
}

/*
 * Trim leading and trailing whitespace in place. memmove is used because the
 * trimmed text overlaps the original buffer.
 * Time: O(L). Space: O(1).
 */
static void trim_whitespace(char *text)
{
    char *start;
    size_t length;

    if (text == NULL) {
        return;
    }

    start = text;
    while (*start != '\0' && isspace((unsigned char)*start)) {
        start++;
    }

    if (start != text) {
        memmove(text, start, strlen(start) + 1U);
    }

    length = strlen(text);
    while (length > 0U && isspace((unsigned char)text[length - 1U])) {
        text[--length] = '\0';
    }
}

/*
 * Parse a complete decimal string and reject overflow or trailing garbage.
 * Time: O(L). Space: O(1).
 */
static bool parse_int(const char *text, int *value)
{
    char *end = NULL;
    long parsed;

    if (text == NULL || value == NULL || *text == '\0') {
        return false;
    }

    errno = 0;
    parsed = strtol(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0') {
        return false;
    }
    if (parsed < INT_MIN || parsed > INT_MAX) {
        return false;
    }

    *value = (int)parsed;
    return true;
}

/*
 * Ask repeatedly until the response is an integer in [minimum, maximum].
 * Returns false only on EOF or input failure.
 * Time: O(1) per attempt. Space: O(1).
 */
static bool prompt_int_range(const char *label, int minimum, int maximum,
                             int *value)
{
    char line[64];
    char prompt[96];

    for (;;) {
        snprintf(prompt, sizeof(prompt), "  %s (%d-%d): ",
                 label, minimum, maximum);
        fputs(prompt, stdout);
        fflush(stdout);

        if (!read_line(line, sizeof(line))) {
            return false;
        }
        trim_whitespace(line);

        if (parse_int(line, value) && *value >= minimum && *value <= maximum) {
            return true;
        }

        printf("  Please enter a whole number from %d to %d.\n",
               minimum, maximum);
    }
}

/* Draw a full outer box border. Time: O(UI_WIDTH). Space: O(1). */
static void print_border(char fill)
{
    int column;

    putchar('+');
    for (column = 0; column < UI_WIDTH; column++) {
        putchar(fill);
    }
    puts("+");
}

/* Draw a horizontal divider with vertical box edges. Time: O(UI_WIDTH). */
static void print_divider(void)
{
    int column;

    putchar('|');
    for (column = 0; column < UI_WIDTH; column++) {
        putchar('-');
    }
    puts("|");
}

/* Print one padded menu row, clipping text that is too long. Time: O(W). */
static void print_row(const char *text)
{
    char clipped[128];

    snprintf(clipped, sizeof(clipped), "%.*s", UI_WIDTH - 2, text);
    printf("| %-*s |\n", UI_WIDTH - 2, clipped);
}

/* Center a line inside the menu box. Time: O(W). Space: O(1). */
static void print_centered(const char *text)
{
    int length = (int)strlen(text);
    int left;
    int right;

    if (length > UI_WIDTH) {
        length = UI_WIDTH;
    }
    left = (UI_WIDTH - length) / 2;
    right = UI_WIDTH - length - left;

    printf("|%*s%.*s%*s|\n", left, "", length, text, right, "");
}

/*
 * Read a menu number from 0 through maximum. Returns -1 at EOF.
 * Time: O(1) per attempt. Space: O(1).
 */
static int read_menu_choice(int maximum)
{
    char line[64];
    int choice;

    for (;;) {
        printf("\n" ANSI_BOLD "Choose an option (0-%d): " ANSI_RESET, maximum);
        fflush(stdout);

        if (!read_line(line, sizeof(line))) {
            return -1;
        }
        trim_whitespace(line);

        if (parse_int(line, &choice) && choice >= 0 && choice <= maximum) {
            return choice;
        }

        printf("  Invalid choice. Enter a number from 0 to %d.\n", maximum);
    }
}

/*
 * Render the menu with current maze state. The sample labels use static
 * metadata, so this is O(1) apart from terminal writes.
 */
static void print_menu(const Maze *maze, const char *maze_name,
                       bool show_visited)
{
    char line[128];
    int index;
    int sample_count = maze_sample_count();

    printf("\n" ANSI_BOLD ANSI_CYAN);
    print_border('-');
    print_centered("MAZE SOLVER  |  STACK (DFS)  vs  QUEUE (BFS)");
    print_border('=');
    printf(ANSI_RESET);

    snprintf(line, sizeof(line), "Maze    : %s", maze_name);
    print_row(line);
    snprintf(line, sizeof(line), "Size    : %d rows x %d columns",
             maze->rows, maze->cols);
    print_row(line);
    snprintf(line, sizeof(line),
             "Start   : row %d, col %d      Exit: row %d, col %d",
             maze->start.row, maze->start.col,
             maze->exit.row, maze->exit.col);
    print_row(line);
    snprintf(line, sizeof(line), "Overlay : explored cells %s",
             show_visited ? "shown as 'o'" : "hidden");
    print_row(line);

    print_divider();
    print_row("  LOAD A MAZE");
    for (index = 0; index < sample_count; index++) {
        const MazeSampleInfo *info = maze_sample_info(index);
        if (info != NULL) {
            snprintf(line, sizeof(line), "  %d. Load %-22s %s",
                     index + 1, info->name, info->description);
            print_row(line);
        }
    }
    print_row("  4. Enter a custom maze");

    print_divider();
    print_row("  SOLVE / COMPARE");
    print_row("  5. Solve with Stack (DFS) - explicit LIFO backtracking");
    print_row("  6. Solve with Queue (BFS) - shortest-path FIFO search");
    print_row("  7. Compare Stack (DFS) vs. Queue (BFS)");
    snprintf(line, sizeof(line),
             "  8. Toggle explored-cell overlay                  [%s]",
             show_visited ? "ON" : "OFF");
    print_row(line);

    print_divider();
    print_row("  0. Exit");
    print_border('-');
}

/*
 * Prompt for a rectangular custom maze and install it only after validation.
 * Rows are copied into the Maze module's own storage; temporary input rows are
 * always freed. Time: O(R * C + input). Space: O(R * C).
 */
static bool create_custom_maze(Maze *maze)
{
    int rows;
    int cols;
    int row;
    bool complete = true;
    char **lines;

    printf("\n" ANSI_BOLD "Custom maze entry" ANSI_RESET "\n");
    printf("  Use # wall, . open, S start, E exit. No spaces inside a row.\n");

    if (!prompt_int_range("Rows", 2, MAZE_MAX_ROWS, &rows)) {
        return false;
    }
    if (!prompt_int_range("Columns", 2, MAZE_MAX_COLS, &cols)) {
        return false;
    }

    lines = (char **)calloc((size_t)rows, sizeof(*lines));
    if (lines == NULL) {
        printf(ANSI_RED "  Could not allocate input buffers.\n" ANSI_RESET);
        return false;
    }

    for (row = 0; row < rows && complete; row++) {
        char input[MAZE_MAX_COLS + 4];

        for (;;) {
            printf("  Row %2d/%2d (%d chars): ", row + 1, rows, cols);
            fflush(stdout);

            if (!read_line(input, sizeof(input))) {
                complete = false;
                break;
            }
            trim_whitespace(input);

            if ((int)strlen(input) != cols) {
                printf("  Expected exactly %d characters. Try again.\n", cols);
                continue;
            }

            lines[row] = (char *)malloc((size_t)cols + 1U);
            if (lines[row] == NULL) {
                printf(ANSI_RED "  Could not allocate a row.\n" ANSI_RESET);
                complete = false;
                break;
            }
            memcpy(lines[row], input, (size_t)cols);
            lines[row][cols] = '\0';
            break;
        }
    }

    if (complete) {
        /*
         * Create into a separate Maze first. maze_create_from_rows commits only
         * on success, so a rejected custom maze leaves the current one intact.
         */
        Maze candidate;
        maze_init(&candidate);

        if (maze_create_from_rows(&candidate,
                                  (const char *const *)lines, rows)) {
            maze_free(maze);
            *maze = candidate;
            printf(ANSI_GREEN "  Custom maze loaded successfully.\n" ANSI_RESET);
        } else {
            complete = false;
            printf(ANSI_RED "  Maze rejected. Check dimensions, symbols, and that\n"
                            "  there is exactly one S and one distinct E.\n"
                            ANSI_RESET);
        }
    }

    for (row = 0; row < rows; row++) {
        free(lines[row]);
    }
    free(lines);
    return complete;
}

/* Load a built-in sample and update the display name. Time: O(R * C). */
static void load_sample(Maze *maze, char *maze_name, int index)
{
    const MazeSampleInfo *info = maze_sample_info(index);

    if (info == NULL) {
        printf(ANSI_RED "  Invalid sample index.\n" ANSI_RESET);
        return;
    }

    if (maze_load_sample(maze, index)) {
        snprintf(maze_name, NAME_SIZE, "%s", info->name);
        printf(ANSI_GREEN "  Loaded %s (%d x %d).\n" ANSI_RESET,
               info->name, maze->rows, maze->cols);
    } else {
        printf(ANSI_RED "  Could not load that sample.\n" ANSI_RESET);
    }
}

/*
 * Print one solved/explored grid. A small local bitmap records path cells;
 * that lets path colouring override visited colouring without changing the
 * source grid. Time: O(R * C). Space: O(R * C) for the local bitmap.
 */
static void print_solved_grid(const Maze *maze, const SolveResult *result,
                              bool show_visited)
{
    unsigned char on_path[MAZE_MAX_ROWS * MAZE_MAX_COLS];
    int row;
    int col;

    if (maze == NULL || maze->grid == NULL ||
        maze->rows > MAZE_MAX_ROWS || maze->cols > MAZE_MAX_COLS) {
        return;
    }

    memset(on_path, 0, sizeof(on_path));
    if (result != NULL && result->status == SOLVE_STATUS_FOUND &&
        result->path != NULL) {
        int step;
        for (step = 0; step <= result->path_steps; step++) {
            int path_row = result->path[step].row;
            int path_col = result->path[step].col;
            if (path_row >= 0 && path_row < maze->rows &&
                path_col >= 0 && path_col < maze->cols) {
                on_path[path_row * maze->cols + path_col] = 1U;
            }
        }
    }

    printf("    +");
    for (col = 0; col < maze->cols; col++) {
        putchar('-');
    }
    puts("+");

    for (row = 0; row < maze->rows; row++) {
        printf("%3d |", row);

        for (col = 0; col < maze->cols; col++) {
            char cell = maze->grid[row][col];

            if (cell == '#') {
                printf(ANSI_DIM "#" ANSI_RESET);
            } else if (cell == 'S') {
                printf(ANSI_YELLOW "S" ANSI_RESET);
            } else if (cell == 'E') {
                printf(ANSI_RED "E" ANSI_RESET);
            } else if (on_path[row * maze->cols + col] != 0U) {
                printf(ANSI_GREEN "*" ANSI_RESET);
            } else if (show_visited && result != NULL &&
                       result->visited != NULL &&
                       result->visited[row][col] != 0U) {
                printf(ANSI_CYAN "o" ANSI_RESET);
            } else {
                putchar(cell);
            }
        }
        puts("|");
    }

    printf("    +");
    for (col = 0; col < maze->cols; col++) {
        putchar('-');
    }
    puts("+");

    printf("  Legend: " ANSI_YELLOW "S" ANSI_RESET " start  "
           ANSI_RED "E" ANSI_RESET " exit  "
           ANSI_GREEN "*" ANSI_RESET " path  ");
    if (show_visited) {
        printf(ANSI_CYAN "o" ANSI_RESET " explored  ");
    }
    printf(ANSI_DIM "#" ANSI_RESET " wall\n");
}

/*
 * Print a single solver report with metrics and its solved grid.
 * Time: O(R * C) for the grid. Space: O(R * C) from print_solved_grid.
 */
static void print_solve_report(const char *title, const char *maze_name,
                               const Maze *maze, const SolveResult *result,
                               bool show_visited)
{
    printf("\n" ANSI_BOLD ANSI_CYAN "%s" ANSI_RESET "\n", title);
    printf("  Maze          : %s (%d x %d)\n",
           maze_name, maze->rows, maze->cols);

    if (result->status == SOLVE_STATUS_ERROR) {
        printf("  Status        : " ANSI_RED "ERROR" ANSI_RESET "\n");
        printf("  The solver could not allocate the required structures.\n");
        return;
    }

    printf("  Status        : ");
    if (result->status == SOLVE_STATUS_FOUND) {
        printf(ANSI_GREEN "PATH FOUND" ANSI_RESET "\n");
        printf("  Final path    : %d steps (%d cells)\n",
               result->path_steps, result->path_steps + 1);
    } else {
        printf(ANSI_YELLOW "NO PATH" ANSI_RESET "\n");
        printf("  Final path    : n/a\n");
    }

    printf("  Cells visited : %d\n", result->visited_count);
    printf("  Complexity    : O(R * C) time | O(R * C) extra space\n");

    if (result->status == SOLVE_STATUS_NO_PATH && !show_visited) {
        printf("  Tip           : option 8 renders explored cells as 'o'.\n");
    }

    printf("\n");
    print_solved_grid(maze, result, show_visited);
}

/* Format a step count as text, or "n/a" when no path exists. Time: O(1). */
static void format_steps(char *buffer, size_t size,
                         const SolveResult *result)
{
    if (result->status == SOLVE_STATUS_FOUND) {
        snprintf(buffer, size, "%d", result->path_steps);
    } else {
        snprintf(buffer, size, "n/a");
    }
}

/*
 * Explain the trade-off shown by the comparison table.
 * Time: O(1). Space: O(1).
 */
static void print_comparison_summary(const SolveResult *dfs,
                                     const SolveResult *bfs)
{
    printf("\n" ANSI_BOLD "Why the results differ" ANSI_RESET "\n");
    printf("  Queue (BFS) removes cells in nondecreasing distance from S. When\n");
    printf("  it first reaches E, every shorter route has already been checked,\n");
    printf("  so E's parent chain is guaranteed to be a shortest path.\n\n");
    printf("  Stack (DFS) always continues from the most recently pushed cell\n");
    printf("  (LIFO). It dives deep along one branch, explores dead ends, and\n");
    printf("  backtracks only when that branch is exhausted. Its first valid\n");
    printf("  route is not guaranteed to be short.\n");

    if (dfs->status == SOLVE_STATUS_FOUND &&
        bfs->status == SOLVE_STATUS_FOUND) {
        if (dfs->path_steps > bfs->path_steps) {
            printf("\n  In this maze: DFS = %d steps, BFS = %d steps (%d fewer).\n",
                   dfs->path_steps, bfs->path_steps,
                   dfs->path_steps - bfs->path_steps);
        } else if (dfs->path_steps == bfs->path_steps) {
            printf("\n  Here DFS happened to find a shortest %d-step route, but\n"
                   "  unlike BFS it carries no shortest-path guarantee.\n",
                   bfs->path_steps);
        }
    } else if (dfs->status == SOLVE_STATUS_NO_PATH &&
               bfs->status == SOLVE_STATUS_NO_PATH) {
        printf("\n  Neither solver found a route. BFS exhausted the entire\n"
               "  reachable region, proving E is unreachable; DFS exhausted\n");
        printf("  every reachable branch as well.\n");
    }

    printf("\n  Complexity: both algorithms run in O(R * C) time and use\n");
    printf("  O(R * C) extra space in the worst case.\n");
}

/*
 * Print the formatted comparison table, both output grids, and the summary.
 * Time: O(R * C) for two grids. Space: O(R * C) per grid rendering.
 */
static void print_comparison_report(const char *maze_name, const Maze *maze,
                                    const SolveResult *dfs,
                                    const SolveResult *bfs,
                                    bool show_visited)
{
    char dfs_steps[16];
    char bfs_steps[16];
    const char *dfs_found;
    const char *bfs_found;

    if (dfs->status == SOLVE_STATUS_ERROR ||
        bfs->status == SOLVE_STATUS_ERROR) {
        printf("\n" ANSI_RED "Comparison unavailable: a solver could not "
               "allocate memory.\n" ANSI_RESET);
        return;
    }

    format_steps(dfs_steps, sizeof(dfs_steps), dfs);
    format_steps(bfs_steps, sizeof(bfs_steps), bfs);
    dfs_found = dfs->status == SOLVE_STATUS_FOUND ? "Yes" : "No";
    bfs_found = bfs->status == SOLVE_STATUS_FOUND ? "Yes" : "No";

    printf("\n" ANSI_BOLD ANSI_CYAN
           "COMPARISON: %s (%d x %d)" ANSI_RESET "\n\n",
           maze_name, maze->rows, maze->cols);

    printf(ANSI_CYAN);
    puts("+----------------------------+----------------+----------------+");
    printf("| %-26s | %-14s | %-14s |\n",
           "Metric", "Stack (DFS)", "Queue (BFS)");
    puts("+----------------------------+----------------+----------------+");
    printf(ANSI_RESET);
    printf("| %-26s | %-14s | %-14s |\n",
           "Path Found", dfs_found, bfs_found);
    printf("| %-26s | %-14s | %-14s |\n",
           "Final Path Length (steps)", dfs_steps, bfs_steps);
    printf("| %-26s | %-14d | %-14d |\n",
           "Total Cells Visited", dfs->visited_count, bfs->visited_count);
    printf("| %-26s | %-14s | %-14s |\n",
           "Shortest Guarantee", "No", "Yes");
    puts("+----------------------------+----------------+----------------+");

    printf("\n" ANSI_BOLD "Stack (DFS) output grid" ANSI_RESET "\n");
    print_solved_grid(maze, dfs, show_visited);

    printf("\n" ANSI_BOLD "Queue (BFS) output grid" ANSI_RESET "\n");
    print_solved_grid(maze, bfs, show_visited);

    print_comparison_summary(dfs, bfs);
}

/* Wait for one Enter key press; the return value is intentionally ignored. */
static void pause_for_enter(void)
{
    char line[8];

    printf("\n" ANSI_DIM "Press Enter to return to the menu..." ANSI_RESET);
    fflush(stdout);
    (void)read_line(line, sizeof(line));
}

/*
 * Application entry point and menu dispatcher.
 * Each menu iteration is O(1) apart from the selected operation. Solver runs
 * are O(R * C) time/space; loading and rendering are also O(R * C).
 */
int main(void)
{
    Maze maze;
    char maze_name[NAME_SIZE];
    const MazeSampleInfo *initial_info;
    bool show_visited = false;

    maze_init(&maze);
    initial_info = maze_sample_info(0);
    if (initial_info == NULL || !maze_load_sample(&maze, 0)) {
        fprintf(stderr, "Fatal: could not initialise the default maze.\n");
        return EXIT_FAILURE;
    }
    snprintf(maze_name, sizeof(maze_name), "%s", initial_info->name);

    for (;;) {
        int choice;

        print_menu(&maze, maze_name, show_visited);
        choice = read_menu_choice(OPTION_TOGGLE);

        if (choice == -1) {
            printf("\nInput closed. Goodbye.\n");
            break;
        }

        switch (choice) {
        case OPTION_EXIT:
            printf("\n" ANSI_CYAN "Goodbye.\n" ANSI_RESET);
            maze_free(&maze);
            return EXIT_SUCCESS;

        case OPTION_SAMPLE_SMALL:
            load_sample(&maze, maze_name, 0);
            break;

        case OPTION_SAMPLE_MEDIUM:
            load_sample(&maze, maze_name, 1);
            break;

        case OPTION_SAMPLE_UNSOLVABLE:
            load_sample(&maze, maze_name, 2);
            break;

        case OPTION_CUSTOM:
            if (create_custom_maze(&maze)) {
                snprintf(maze_name, sizeof(maze_name), "%s", "Custom Maze");
            }
            break;

        case OPTION_DFS:
        case OPTION_BFS: {
            SolveResult result;
            const char *title = choice == OPTION_DFS
                                    ? "STACK (DFS) SOLVER"
                                    : "QUEUE (BFS) SOLVER";

            if (choice == OPTION_DFS) {
                (void)solve_with_dfs(&maze, &result);
            } else {
                (void)solve_with_bfs(&maze, &result);
            }

            print_solve_report(title, maze_name, &maze, &result, show_visited);
            solve_result_free(&result);
            pause_for_enter();
            break;
        }

        case OPTION_COMPARE: {
            SolveResult dfs;
            SolveResult bfs;

            (void)solve_with_dfs(&maze, &dfs);
            (void)solve_with_bfs(&maze, &bfs);
            print_comparison_report(maze_name, &maze, &dfs, &bfs,
                                    show_visited);
            solve_result_free(&dfs);
            solve_result_free(&bfs);
            pause_for_enter();
            break;
        }

        case OPTION_TOGGLE:
            show_visited = !show_visited;
            printf("  Explored-cell overlay is now %s.\n",
                   show_visited ? "ON" : "OFF");
            break;

        default:
            printf("  Unknown option.\n");
            break;
        }
    }

    maze_free(&maze);
    return EXIT_SUCCESS;
}
