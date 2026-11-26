#include "min_heap.h"

StatusCode minHeapInit(MinHeap *heap, int capacity) {
    return initializeHeap(heap, capacity, false);
}

StatusCode minHeapInsert(MinHeap *heap, int32_t value) {
    return heapInsert(heap, value);
}

StatusCode minHeapPeek(const MinHeap *heap, int32_t *outValue) {
    return heapPeek(heap, outValue);
}

StatusCode minHeapRemoveRoot(MinHeap *heap, int32_t *outValue) {
    return heapRemoveRoot(heap, outValue);
}

int minHeapSize(const MinHeap *heap) {
    return getHeapSize(heap);
}

bool minHeapValidate(const MinHeap *heap) {
    if (heap == NULL || heap->isMax) {
        return false;
    }
    return validateHeap(heap);
}

void minHeapFree(MinHeap *heap) {
    freeHeap(heap);
}
