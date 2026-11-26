#include "max_heap.h"

StatusCode maxHeapInit(MaxHeap *heap, int capacity) {
    return initializeHeap(heap, capacity, true);
}

StatusCode maxHeapInsert(MaxHeap *heap, int32_t value) {
    return heapInsert(heap, value);
}

StatusCode maxHeapPeek(const MaxHeap *heap, int32_t *outValue) {
    return heapPeek(heap, outValue);
}

StatusCode maxHeapRemoveRoot(MaxHeap *heap, int32_t *outValue) {
    return heapRemoveRoot(heap, outValue);
}

int maxHeapSize(const MaxHeap *heap) {
    return getHeapSize(heap);
}

bool maxHeapValidate(const MaxHeap *heap) {
    if (heap == NULL || !heap->isMax) {
        return false;
    }
    return validateHeap(heap);
}

void maxHeapFree(MaxHeap *heap) {
    freeHeap(heap);
}
