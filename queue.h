#ifndef QUEUE_H
#define QUEUE_H

#include <stdbool.h>
#include <stddef.h>
#include "point.h"

/*
 * Queue - a dynamic circular buffer (FIFO) of maze coordinates.
 *
 * head is the index of the front item and count is the number of live items.
 * The next free tail slot is (head + count) % capacity. This avoids shifting
 * elements on every dequeue and keeps both queue ends at O(1).
 */
typedef struct Queue {
    Point *items;
    size_t capacity;
    size_t head;
    size_t count;
} Queue;

/*
 * Allocate a queue with room for at least initial_capacity points.
 * Time: O(1). Space: O(initial_capacity).
 */
bool queue_init(Queue *queue, size_t initial_capacity);

/*
 * Release the circular buffer and reset all indices.
 * Time: O(1). Space: O(1).
 */
void queue_destroy(Queue *queue);

/*
 * Add a coordinate at the back, growing the circular buffer if necessary.
 * Time: O(1) amortized. Space: O(n) for n queued points.
 */
bool queue_enqueue(Queue *queue, Point value);

/*
 * Remove the front coordinate into *out when the queue is non-empty.
 * Time: O(1). Space: O(1).
 */
bool queue_dequeue(Queue *queue, Point *out);

/*
 * Return true when there are no queued coordinates.
 * Time: O(1). Space: O(1).
 */
bool queue_is_empty(const Queue *queue);

/*
 * Return the number of coordinates currently in the queue.
 * Time: O(1). Space: O(1).
 */
size_t queue_size(const Queue *queue);

#endif /* QUEUE_H */
