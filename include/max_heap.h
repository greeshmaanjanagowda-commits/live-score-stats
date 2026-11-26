#ifndef MAX_HEAP_H
#define MAX_HEAP_H

#include "heap.h"

/* Specialized type alias representing a Max-Heap (largest element at root). */
typedef Heap MaxHeap;

StatusCode maxHeapInit(MaxHeap *heap, int capacity);
StatusCode maxHeapInsert(MaxHeap *heap, int32_t value);
StatusCode maxHeapPeek(const MaxHeap *heap, int32_t *outValue);
StatusCode maxHeapRemoveRoot(MaxHeap *heap, int32_t *outValue);
int maxHeapSize(const MaxHeap *heap);
bool maxHeapValidate(const MaxHeap *heap);
void maxHeapFree(MaxHeap *heap);

#endif /* MAX_HEAP_H */
