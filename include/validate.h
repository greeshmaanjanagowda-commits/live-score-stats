#ifndef VALIDATE_H
#define VALIDATE_H

#include "median_engine.h"

/*
 * Checks every structural and algorithmic invariant of the Two-Heap engine:
 *   1. lowerHeap satisfies Max-Heap parent >= child ordering.
 *   2. upperHeap satisfies Min-Heap parent <= child ordering.
 *   3. Size invariant: lowerSize == upperSize OR lowerSize == upperSize + 1.
 *   4. Partition ordering: lowerHeap.root <= upperHeap.root (when both non-empty).
 *   5. Total heap size == engine->count == engine->historyCount.
 */
bool validateEngine(const MedianEngine *engine, int insertionNumber, bool reportError);

/*
 * Runs an integrated in-process correctness suite comparing the Two-Heap engine
 * against the independent Manual Merge Sort baseline after every insertion.
 */
bool runIntegratedCorrectnessTests(void);

#endif /* VALIDATE_H */
