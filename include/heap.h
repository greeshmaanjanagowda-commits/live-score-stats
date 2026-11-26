#ifndef HEAP_H
#define HEAP_H

#include "common.h"

/*
 * Array-backed Binary Heap supporting both Max-Heap (isMax = true)
 * and Min-Heap (isMax = false) using zero-based indexing:
 *   - Parent of index i (i > 0): (i - 1) / 2
 *   - Left child of index i:     2 * i + 1
 *   - Right child of index i:    2 * i + 2
 */
typedef struct {
    int32_t *data;
    int size;
    int capacity;
    bool isMax;
} Heap;

/* Allocates backing storage and initializes an empty heap. */
StatusCode initializeHeap(Heap *heap, int capacity, bool isMax);

/* Returns true if element 'a' has strictly higher priority than 'b'. */
bool higherPriority(int32_t a, int32_t b, bool isMax);

/* Swaps two 32-bit integers manually using a temporary variable. */
void swapElements(int32_t *a, int32_t *b);

/* Restores heap property upward starting from 'index'. */
void siftUp(Heap *heap, int index);

/* Restores heap property downward starting from 'index'. */
void siftDown(Heap *heap, int index);

/* Inserts a score into the heap and restores the heap property. */
StatusCode heapInsert(Heap *heap, int32_t value);

/* Reads the root element without removing it. */
StatusCode heapPeek(const Heap *heap, int32_t *outValue);

/* Removes the root element, restores the heap property, and writes it to outValue. */
StatusCode heapRemoveRoot(Heap *heap, int32_t *outValue);

/* Returns the current number of elements stored in the heap. */
int getHeapSize(const Heap *heap);

/* Checks every parent-child relationship and size bounds in the heap. */
bool validateHeap(const Heap *heap);

/* Releases dynamically allocated storage and resets heap fields. */
void freeHeap(Heap *heap);

#endif /* HEAP_H */
