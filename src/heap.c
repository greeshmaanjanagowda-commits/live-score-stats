#include "heap.h"
#include <stdlib.h>

StatusCode initializeHeap(Heap *heap, int capacity, bool isMax) {
    if (heap == NULL) {
        return STATUS_ERR_NULL;
    }
    if (capacity <= 0 || capacity > MAX_SCORE_CAPACITY) {
        heap->data = NULL;
        heap->size = 0;
        heap->capacity = 0;
        heap->isMax = isMax;
        return STATUS_ERR_INVALID;
    }

    heap->data = (int32_t *)malloc((size_t)capacity * sizeof(int32_t));
    if (heap->data == NULL) {
        heap->size = 0;
        heap->capacity = 0;
        heap->isMax = isMax;
        return STATUS_ERR_ALLOC;
    }

    heap->size = 0;
    heap->capacity = capacity;
    heap->isMax = isMax;
    return STATUS_OK;
}

bool higherPriority(int32_t a, int32_t b, bool isMax) {
    /*
     * Use direct relational comparisons rather than (a - b) so extreme values
     * such as INT32_MIN and INT32_MAX can never cause signed integer overflow.
     */
    if (isMax) {
        return a > b;
    }
    return a < b;
}

void swapElements(int32_t *a, int32_t *b) {
    int32_t temp = *a;
    *a = *b;
    *b = temp;
}

void siftUp(Heap *heap, int index) {
    if (heap == NULL || heap->data == NULL) {
        return;
    }

    /* Stop before index == 0 so we never compute parent of index zero. */
    while (index > 0) {
        /* Parent index formula for zero-based binary heap: (i - 1) / 2 */
        int parent = (index - 1) / 2;

        if (higherPriority(heap->data[index], heap->data[parent], heap->isMax)) {
            swapElements(&heap->data[index], &heap->data[parent]);
            index = parent;
        } else {
            break;
        }
    }
}

void siftDown(Heap *heap, int index) {
    if (heap == NULL || heap->data == NULL) {
        return;
    }

    while (1) {
        /* Left child formula for zero-based binary heap: 2 * i + 1 */
        int left = 2 * index + 1;
        /* Right child formula for zero-based binary heap: 2 * i + 2 */
        int right = 2 * index + 2;
        int best = index;

        if (left >= heap->size) {
            /* Node at 'index' is a leaf (no left or right child). */
            break;
        }

        if (higherPriority(heap->data[left], heap->data[best], heap->isMax)) {
            best = left;
        }

        /* Only inspect right child if it exists inside [0, size - 1]. */
        if (right < heap->size &&
            higherPriority(heap->data[right], heap->data[best], heap->isMax)) {
            best = right;
        }

        if (best == index) {
            break;
        }

        swapElements(&heap->data[index], &heap->data[best]);
        index = best;
    }
}

StatusCode heapInsert(Heap *heap, int32_t value) {
    if (heap == NULL || heap->data == NULL) {
        return STATUS_ERR_NULL;
    }
    if (heap->size >= heap->capacity) {
        return STATUS_ERR_FULL;
    }

    heap->data[heap->size] = value;
    heap->size++;
    siftUp(heap, heap->size - 1);
    return STATUS_OK;
}

StatusCode heapPeek(const Heap *heap, int32_t *outValue) {
    if (heap == NULL || heap->data == NULL || outValue == NULL) {
        return STATUS_ERR_NULL;
    }
    if (heap->size <= 0) {
        return STATUS_ERR_EMPTY;
    }

    *outValue = heap->data[0];
    return STATUS_OK;
}

StatusCode heapRemoveRoot(Heap *heap, int32_t *outValue) {
    if (heap == NULL || heap->data == NULL) {
        return STATUS_ERR_NULL;
    }
    if (heap->size <= 0) {
        return STATUS_ERR_EMPTY;
    }

    if (outValue != NULL) {
        *outValue = heap->data[0];
    }

    heap->size--;
    if (heap->size > 0) {
        heap->data[0] = heap->data[heap->size];
        siftDown(heap, 0);
    }

    return STATUS_OK;
}

int getHeapSize(const Heap *heap) {
    if (heap == NULL) {
        return 0;
    }
    return heap->size;
}

bool validateHeap(const Heap *heap) {
    if (heap == NULL) {
        return false;
    }
    if (heap->capacity <= 0 || heap->size < 0 || heap->size > heap->capacity) {
        return false;
    }
    if (heap->data == NULL) {
        return false;
    }

    for (int i = 0; i < heap->size; i++) {
        int left = 2 * i + 1;
        int right = 2 * i + 2;

        if (left < heap->size &&
            higherPriority(heap->data[left], heap->data[i], heap->isMax)) {
            return false;
        }
        if (right < heap->size &&
            higherPriority(heap->data[right], heap->data[i], heap->isMax)) {
            return false;
        }
    }

    return true;
}

void freeHeap(Heap *heap) {
    if (heap == NULL) {
        return;
    }
    free(heap->data);
    heap->data = NULL;
    heap->size = 0;
    heap->capacity = 0;
}
