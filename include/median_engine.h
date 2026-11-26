#ifndef MEDIAN_ENGINE_H
#define MEDIAN_ENGINE_H

#include "max_heap.h"
#include "min_heap.h"

/*
 * Two-Heap Incremental Median Engine:
 *   - lowerHeap (Max-Heap): stores the smaller half of scores.
 *   - upperHeap (Min-Heap): stores the larger half of scores.
 *   - medianHistory: stores exact median2 (= 2 * median) values in insertion order.
 */
typedef struct {
    MaxHeap lowerHeap;
    MinHeap upperHeap;
    int32_t *scores;
    int64_t *medianHistory;
    int count;
    int historyCount;
    int capacity;
    bool validationEnabled;
    int32_t latestScore;
    bool hasLatestScore;
} MedianEngine;

/* Initializes both heaps and history storage for up to 'capacity' scores. */
StatusCode initMedianEngine(MedianEngine *engine, int capacity, bool enableValidation);

/* Inserts a score into the two heaps, rebalances, updates median history, and validates if enabled. */
StatusCode insertScore(MedianEngine *engine, int32_t score);

/* Restores the size invariant: lowerSize == upperSize OR lowerSize == upperSize + 1. */
StatusCode rebalanceHeaps(MedianEngine *engine);

/* Computes exact median2 (= 2 * median) in O(1) without floating-point arithmetic. */
StatusCode getMedian(const MedianEngine *engine, int64_t *outMedian2);

/* Returns the number of successfully inserted scores. */
int getScoreCount(const MedianEngine *engine);

/* Appends an exact median2 value to the median history array. */
StatusCode recordMedian(MedianEngine *engine, int64_t median2);

/* Formats median2 into a human-readable string (e.g. 7 -> "3.5", -1 -> "-0.5", empty -> "NO MEDIAN"). */
void formatMedian(int64_t median2, bool hasMedian, char *buffer, size_t bufferSize);

/* Clears all scores and history while retaining allocated capacity for reuse. */
StatusCode resetEngine(MedianEngine *engine);

/* Frees all dynamically allocated memory owned by the engine. */
void freeMedianEngine(MedianEngine *engine);

#endif /* MEDIAN_ENGINE_H */
