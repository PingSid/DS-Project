#include "queue.h"

#include <stdint.h>
#include <stdlib.h>

/*
 * Grow the circular buffer and linearize the live items into the new block.
 * Copying with the modulo expression preserves FIFO order even when the old
 * queue wraps around the end of its array.
 * Time: O(n) to copy n queued points. Space: O(n).
 */
static bool queue_grow(Queue *queue)
{
    size_t new_capacity;
    size_t i;
    Point *grown;

    if (queue->capacity == 0U) {
        new_capacity = 1U;
    } else {
        if (queue->capacity > SIZE_MAX / 2U) {
            return false;
        }
        new_capacity = queue->capacity * 2U;
    }

    if (new_capacity > SIZE_MAX / sizeof(Point)) {
        return false;
    }

    grown = (Point *)malloc(new_capacity * sizeof(Point));
    if (grown == NULL) {
        return false;
    }

    for (i = 0U; i < queue->count; i++) {
        grown[i] = queue->items[(queue->head + i) % queue->capacity];
    }

    free(queue->items);
    queue->items = grown;
    queue->capacity = new_capacity;
    queue->head = 0U;
    return true;
}

bool queue_init(Queue *queue, size_t initial_capacity)
{
    if (queue == NULL) {
        return false;
    }

    if (initial_capacity == 0U) {
        initial_capacity = 1U;
    }

    if (initial_capacity > SIZE_MAX / sizeof(Point)) {
        return false;
    }

    queue->items = (Point *)malloc(initial_capacity * sizeof(Point));
    if (queue->items == NULL) {
        queue->capacity = 0U;
        queue->head = 0U;
        queue->count = 0U;
        return false;
    }

    queue->capacity = initial_capacity;
    queue->head = 0U;
    queue->count = 0U;
    return true;
}

void queue_destroy(Queue *queue)
{
    if (queue == NULL) {
        return;
    }

    free(queue->items);
    queue->items = NULL;
    queue->capacity = 0U;
    queue->head = 0U;
    queue->count = 0U;
}

bool queue_enqueue(Queue *queue, Point value)
{
    size_t tail;

    if (queue == NULL) {
        return false;
    }

    if (queue->count == queue->capacity && !queue_grow(queue)) {
        return false;
    }

    tail = (queue->head + queue->count) % queue->capacity;
    queue->items[tail] = value;
    queue->count++;
    return true;
}

bool queue_dequeue(Queue *queue, Point *out)
{
    if (queue == NULL || out == NULL || queue->count == 0U) {
        return false;
    }

    *out = queue->items[queue->head];

    /* Advance the front index circularly; wrap back to slot zero at the end. */
    queue->head = (queue->head + 1U) % queue->capacity;
    queue->count--;

    if (queue->count == 0U) {
        queue->head = 0U;
    }

    return true;
}

bool queue_is_empty(const Queue *queue)
{
    return queue == NULL || queue->count == 0U;
}

size_t queue_size(const Queue *queue)
{
    return queue == NULL ? 0U : queue->count;
}
