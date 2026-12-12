#ifndef STACK_H
#define STACK_H

#include <stdbool.h>
#include <stddef.h>
#include "point.h"

/*
 * Stack - a dynamic-array backed LIFO data structure.
 *
 * The solver uses this explicit stack instead of recursion so every push and
 * pop is visible in the code. items points to a heap block of Point values;
 * size is the number of live elements and capacity is the allocated slot count.
 */
typedef struct Stack {
    Point *items;
    size_t size;
    size_t capacity;
} Stack;

/*
 * Allocate a stack with room for at least initial_capacity points.
 * Time: O(1). Space: O(initial_capacity).
 */
bool stack_init(Stack *stack, size_t initial_capacity);

/*
 * Release the heap block and restore the stack to a safe empty state.
 * Time: O(1). Space: O(1).
 */
void stack_destroy(Stack *stack);

/*
 * Push one (row, col) coordinate. The array grows geometrically when full.
 * Time: O(1) amortized. Space: O(n) for n stacked points.
 */
bool stack_push(Stack *stack, Point value);

/*
 * Pop the most recently pushed coordinate into *out when non-empty.
 * Time: O(1). Space: O(1).
 */
bool stack_pop(Stack *stack, Point *out);

/*
 * Read the top coordinate without removing it.
 * Time: O(1). Space: O(1).
 */
bool stack_peek(const Stack *stack, Point *out);

/*
 * Return true when the stack contains no points.
 * Time: O(1). Space: O(1).
 */
bool stack_is_empty(const Stack *stack);

/*
 * Return the current number of points on the stack.
 * Time: O(1). Space: O(1).
 */
size_t stack_size(const Stack *stack);

#endif /* STACK_H */
