#ifndef MIN_HEAP_H
#define MIN_HEAP_H

#include "heap.h"

/* Specialized type alias representing a Min-Heap (smallest element at root). */
typedef Heap MinHeap;

StatusCode minHeapInit(MinHeap *heap, int capacity);
StatusCode minHeapInsert(MinHeap *heap, int32_t value);
StatusCode minHeapPeek(const MinHeap *heap, int32_t *outValue);
StatusCode minHeapRemoveRoot(MinHeap *heap, int32_t *outValue);
int minHeapSize(const MinHeap *heap);
bool minHeapValidate(const MinHeap *heap);
void minHeapFree(MinHeap *heap);

#endif /* MIN_HEAP_H */
