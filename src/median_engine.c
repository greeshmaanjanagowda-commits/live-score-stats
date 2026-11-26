#include "median_engine.h"
#include "validate.h"
#include <stdio.h>
#include <stdlib.h>

StatusCode initMedianEngine(MedianEngine *engine, int capacity, bool enableValidation) {
    if (engine == NULL) {
        return STATUS_ERR_NULL;
    }

    engine->lowerHeap.data = NULL;
    engine->lowerHeap.size = 0;
    engine->lowerHeap.capacity = 0;
    engine->lowerHeap.isMax = true;
    engine->upperHeap.data = NULL;
    engine->upperHeap.size = 0;
    engine->upperHeap.capacity = 0;
    engine->upperHeap.isMax = false;
    engine->scores = NULL;
    engine->medianHistory = NULL;
    engine->count = 0;
    engine->historyCount = 0;
    engine->capacity = 0;
    engine->validationEnabled = enableValidation;
    engine->latestScore = 0;
    engine->hasLatestScore = false;

    if (capacity <= 0 || capacity > MAX_SCORE_CAPACITY) {
        return STATUS_ERR_INVALID;
    }

    if (maxHeapInit(&engine->lowerHeap, capacity) != STATUS_OK) {
        return STATUS_ERR_ALLOC;
    }
    if (minHeapInit(&engine->upperHeap, capacity) != STATUS_OK) {
        maxHeapFree(&engine->lowerHeap);
        return STATUS_ERR_ALLOC;
    }

    engine->scores = (int32_t *)malloc((size_t)capacity * sizeof(int32_t));
    engine->medianHistory = (int64_t *)malloc((size_t)capacity * sizeof(int64_t));
    if (engine->scores == NULL || engine->medianHistory == NULL) {
        freeMedianEngine(engine);
        return STATUS_ERR_ALLOC;
    }

    engine->capacity = capacity;
    return STATUS_OK;
}

StatusCode rebalanceHeaps(MedianEngine *engine) {
    if (engine == NULL) {
        return STATUS_ERR_NULL;
    }

    int lowerSize = maxHeapSize(&engine->lowerHeap);
    int upperSize = minHeapSize(&engine->upperHeap);

    if (lowerSize > upperSize + 1) {
        int32_t moved = 0;
        StatusCode rc = maxHeapRemoveRoot(&engine->lowerHeap, &moved);
        if (rc != STATUS_OK) {
            return rc;
        }
        rc = minHeapInsert(&engine->upperHeap, moved);
        if (rc != STATUS_OK) {
            return rc;
        }
    } else if (upperSize > lowerSize) {
        int32_t moved = 0;
        StatusCode rc = minHeapRemoveRoot(&engine->upperHeap, &moved);
        if (rc != STATUS_OK) {
            return rc;
        }
        rc = maxHeapInsert(&engine->lowerHeap, moved);
        if (rc != STATUS_OK) {
            return rc;
        }
    }

    return STATUS_OK;
}

StatusCode recordMedian(MedianEngine *engine, int64_t median2) {
    if (engine == NULL || engine->medianHistory == NULL) {
        return STATUS_ERR_NULL;
    }
    if (engine->historyCount >= engine->capacity) {
        return STATUS_ERR_FULL;
    }

    engine->medianHistory[engine->historyCount] = median2;
    engine->historyCount++;
    return STATUS_OK;
}

StatusCode getMedian(const MedianEngine *engine, int64_t *outMedian2) {
    if (engine == NULL || outMedian2 == NULL) {
        return STATUS_ERR_NULL;
    }
    if (engine->count <= 0) {
        return STATUS_ERR_EMPTY;
    }

    int lowerSize = maxHeapSize(&engine->lowerHeap);
    int upperSize = minHeapSize(&engine->upperHeap);
    int32_t lowerRoot = 0;
    StatusCode rc = maxHeapPeek(&engine->lowerHeap, &lowerRoot);
    if (rc != STATUS_OK) {
        return rc;
    }

    if (lowerSize > upperSize) {
        /* Odd total count: lowerHeap holds the exact middle element. */
        *outMedian2 = 2 * (int64_t)lowerRoot;
    } else {
        /* Even total count: cast to int64_t before adding to avoid 32-bit overflow. */
        int32_t upperRoot = 0;
        rc = minHeapPeek(&engine->upperHeap, &upperRoot);
        if (rc != STATUS_OK) {
            return rc;
        }
        *outMedian2 = (int64_t)lowerRoot + (int64_t)upperRoot;
    }

    return STATUS_OK;
}

int getScoreCount(const MedianEngine *engine) {
    if (engine == NULL) {
        return 0;
    }
    return engine->count;
}

StatusCode insertScore(MedianEngine *engine, int32_t score) {
    if (engine == NULL || engine->scores == NULL || engine->medianHistory == NULL) {
        return STATUS_ERR_NULL;
    }
    if (engine->count >= engine->capacity) {
        return STATUS_ERR_FULL;
    }

    StatusCode rc = STATUS_OK;
    if (maxHeapSize(&engine->lowerHeap) == 0) {
        rc = maxHeapInsert(&engine->lowerHeap, score);
    } else {
        int32_t lowerRoot = 0;
        rc = maxHeapPeek(&engine->lowerHeap, &lowerRoot);
        if (rc != STATUS_OK) {
            return rc;
        }
        if (score <= lowerRoot) {
            rc = maxHeapInsert(&engine->lowerHeap, score);
        } else {
            rc = minHeapInsert(&engine->upperHeap, score);
        }
    }

    if (rc != STATUS_OK) {
        return rc;
    }

    rc = rebalanceHeaps(engine);
    if (rc != STATUS_OK) {
        return rc;
    }

    engine->scores[engine->count] = score;
    engine->count++;
    engine->latestScore = score;
    engine->hasLatestScore = true;

    int64_t median2 = 0;
    rc = getMedian(engine, &median2);
    if (rc != STATUS_OK) {
        return rc;
    }

    rc = recordMedian(engine, median2);
    if (rc != STATUS_OK) {
        return rc;
    }

    if (engine->validationEnabled) {
        if (!validateEngine(engine, engine->count, true)) {
            return STATUS_ERR_INVARIANT;
        }
    }

    return STATUS_OK;
}

void formatMedian(int64_t median2, bool hasMedian, char *buffer, size_t bufferSize) {
    if (buffer == NULL || bufferSize == 0) {
        return;
    }
    if (!hasMedian) {
        snprintf(buffer, bufferSize, "NO MEDIAN");
        return;
    }

    if (median2 % 2 == 0) {
        long long whole = (long long)(median2 / 2);
        snprintf(buffer, bufferSize, "%lld", whole);
    } else {
        bool isNegative = (median2 < 0);
        /* Safe unsigned magnitude conversion avoids UB even for extreme negative values. */
        uint64_t magnitude = isNegative
            ? (uint64_t)(-(median2 + 1)) + 1ULL
            : (uint64_t)median2;
        unsigned long long wholePart = (unsigned long long)(magnitude / 2ULL);
        snprintf(buffer, bufferSize, "%s%llu.5", isNegative ? "-" : "", wholePart);
    }
}

StatusCode resetEngine(MedianEngine *engine) {
    if (engine == NULL || engine->scores == NULL || engine->medianHistory == NULL ||
        engine->capacity <= 0) {
        return STATUS_ERR_NULL;
    }

    engine->lowerHeap.size = 0;
    engine->upperHeap.size = 0;
    engine->count = 0;
    engine->historyCount = 0;
    engine->latestScore = 0;
    engine->hasLatestScore = false;
    return STATUS_OK;
}

void freeMedianEngine(MedianEngine *engine) {
    if (engine == NULL) {
        return;
    }

    maxHeapFree(&engine->lowerHeap);
    minHeapFree(&engine->upperHeap);
    free(engine->scores);
    free(engine->medianHistory);
    engine->scores = NULL;
    engine->medianHistory = NULL;
    engine->count = 0;
    engine->historyCount = 0;
    engine->capacity = 0;
    engine->latestScore = 0;
    engine->hasLatestScore = false;
}
