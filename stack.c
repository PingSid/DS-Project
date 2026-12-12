#include "stack.h"

#include <stdint.h>
#include <stdlib.h>

/*
 * Grow the backing array geometrically and update the pointer only after
 * realloc succeeds. The temporary pointer prevents losing the old block if
 * allocation fails.
 * Time: O(n) to copy n points. Space: O(n) for the new array.
 */
static bool stack_grow(Stack *stack)
{
    size_t new_capacity;
    Point *grown;

    if (stack->capacity == 0U) {
        new_capacity = 1U;
    } else {
        if (stack->capacity > SIZE_MAX / 2U) {
            return false;
        }
        new_capacity = stack->capacity * 2U;
    }

    if (new_capacity > SIZE_MAX / sizeof(Point)) {
        return false;
    }

    grown = (Point *)realloc(stack->items, new_capacity * sizeof(Point));
    if (grown == NULL) {
        return false;
    }

    stack->items = grown;
    stack->capacity = new_capacity;
    return true;
}

bool stack_init(Stack *stack, size_t initial_capacity)
{
    if (stack == NULL) {
        return false;
    }

    if (initial_capacity == 0U) {
        initial_capacity = 1U;
    }

    if (initial_capacity > SIZE_MAX / sizeof(Point)) {
        return false;
    }

    stack->items = (Point *)malloc(initial_capacity * sizeof(Point));
    if (stack->items == NULL) {
        stack->size = 0U;
        stack->capacity = 0U;
        return false;
    }

    stack->size = 0U;
    stack->capacity = initial_capacity;
    return true;
}

void stack_destroy(Stack *stack)
{
    if (stack == NULL) {
        return;
    }

    free(stack->items);
    stack->items = NULL;
    stack->size = 0U;
    stack->capacity = 0U;
}

bool stack_push(Stack *stack, Point value)
{
    if (stack == NULL) {
        return false;
    }

    if (stack->size == stack->capacity && !stack_grow(stack)) {
        return false;
    }

    /* Write at index size, then advance size - the classic array-stack idiom. */
    stack->items[stack->size] = value;
    stack->size++;
    return true;
}

bool stack_pop(Stack *stack, Point *out)
{
    if (stack == NULL || out == NULL || stack->size == 0U) {
        return false;
    }

    stack->size--;
    *out = stack->items[stack->size];
    return true;
}

bool stack_peek(const Stack *stack, Point *out)
{
    if (stack == NULL || out == NULL || stack->size == 0U) {
        return false;
    }

    *out = stack->items[stack->size - 1U];
    return true;
}

bool stack_is_empty(const Stack *stack)
{
    return stack == NULL || stack->size == 0U;
}

size_t stack_size(const Stack *stack)
{
    return stack == NULL ? 0U : stack->size;
}
