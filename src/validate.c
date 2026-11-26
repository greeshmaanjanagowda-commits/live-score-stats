#include "validate.h"
#include "baseline.h"
#include <stdio.h>
#include <stdlib.h>

bool validateEngine(const MedianEngine *engine, int insertionNumber, bool reportError) {
    if (engine == NULL) {
        if (reportError) {
            fprintf(stderr, "[INVARIANT ERROR] Insertion %d: engine pointer is NULL.\n",
                    insertionNumber);
        }
        return false;
    }

    if (!maxHeapValidate(&engine->lowerHeap)) {
        if (reportError) {
            fprintf(stderr,
                    "[INVARIANT ERROR] Insertion %d: lowerHeap Max-Heap property violated (size=%d).\n",
                    insertionNumber, maxHeapSize(&engine->lowerHeap));
        }
        return false;
    }

    if (!minHeapValidate(&engine->upperHeap)) {
        if (reportError) {
            fprintf(stderr,
                    "[INVARIANT ERROR] Insertion %d: upperHeap Min-Heap property violated (size=%d).\n",
                    insertionNumber, minHeapSize(&engine->upperHeap));
        }
        return false;
    }

    int lowerSize = maxHeapSize(&engine->lowerHeap);
    int upperSize = minHeapSize(&engine->upperHeap);

    if (!(lowerSize == upperSize || lowerSize == upperSize + 1)) {
        if (reportError) {
            fprintf(stderr,
                    "[INVARIANT ERROR] Insertion %d: size invariant violated (lower=%d, upper=%d).\n",
                    insertionNumber, lowerSize, upperSize);
        }
        return false;
    }

    if (lowerSize + upperSize != engine->count) {
        if (reportError) {
            fprintf(stderr,
                    "[INVARIANT ERROR] Insertion %d: total heap size (%d) != count (%d).\n",
                    insertionNumber, lowerSize + upperSize, engine->count);
        }
        return false;
    }

    if (engine->historyCount != engine->count) {
        if (reportError) {
            fprintf(stderr,
                    "[INVARIANT ERROR] Insertion %d: historyCount (%d) != count (%d).\n",
                    insertionNumber, engine->historyCount, engine->count);
        }
        return false;
    }

    if (lowerSize > 0 && upperSize > 0) {
        int32_t lowerRoot = 0;
        int32_t upperRoot = 0;
        if (maxHeapPeek(&engine->lowerHeap, &lowerRoot) != STATUS_OK ||
            minHeapPeek(&engine->upperHeap, &upperRoot) != STATUS_OK) {
            if (reportError) {
                fprintf(stderr,
                        "[INVARIANT ERROR] Insertion %d: failed to peek non-empty heap roots.\n",
                        insertionNumber);
            }
            return false;
        }

        if (lowerRoot > upperRoot) {
            if (reportError) {
                fprintf(stderr,
                        "[INVARIANT ERROR] Insertion %d: partition ordering violated (lowerRoot=%d > upperRoot=%d).\n",
                        insertionNumber, lowerRoot, upperRoot);
            }
            return false;
        }

        /*
         * Full element-wise partition verification: ensure every element in
         * lowerHeap is <= every element in upperHeap (not just the roots).
         */
        int32_t maxLower = engine->lowerHeap.data[0];
        for (int i = 1; i < lowerSize; i++) {
            if (engine->lowerHeap.data[i] > maxLower) {
                maxLower = engine->lowerHeap.data[i];
            }
        }
        int32_t minUpper = engine->upperHeap.data[0];
        for (int j = 1; j < upperSize; j++) {
            if (engine->upperHeap.data[j] < minUpper) {
                minUpper = engine->upperHeap.data[j];
            }
        }
        if (maxLower > minUpper) {
            if (reportError) {
                fprintf(stderr,
                        "[INVARIANT ERROR] Insertion %d: full partition ordering violated (maxLower=%d > minUpper=%d).\n",
                        insertionNumber, maxLower, minUpper);
            }
            return false;
        }
    }

    return true;
}

static bool verifyDualAlgorithmCase(const char *label, const int32_t *scores, int count) {
    MedianEngine engine;
    if (initMedianEngine(&engine, count > 0 ? count : 8, true) != STATUS_OK) {
        printf("[FAIL] %s (init failed)\n", label);
        return false;
    }

    int64_t *baselineMed2 = NULL;
    if (count > 0) {
        baselineMed2 = (int64_t *)malloc((size_t)count * sizeof(int64_t));
        if (baselineMed2 == NULL) {
            freeMedianEngine(&engine);
            printf("[FAIL] %s (alloc failed)\n", label);
            return false;
        }
        if (runBaseline(scores, count, baselineMed2) != STATUS_OK) {
            free(baselineMed2);
            freeMedianEngine(&engine);
            printf("[FAIL] %s (baseline failed)\n", label);
            return false;
        }
    }

    bool ok = true;
    for (int i = 0; i < count; i++) {
        if (insertScore(&engine, scores[i]) != STATUS_OK ||
            !validateEngine(&engine, i + 1, true)) {
            ok = false;
            break;
        }
        int64_t heapMed2 = 0;
        if (getMedian(&engine, &heapMed2) != STATUS_OK ||
            heapMed2 != baselineMed2[i]) {
            ok = false;
            break;
        }
    }

    if (ok && count > 0) {
        int mismatchStep = 0;
        ok = compareMedianHistories(scores,
                                    engine.medianHistory,
                                    baselineMed2,
                                    count,
                                    &mismatchStep,
                                    true);
    } else if (ok && count == 0) {
        int64_t dummy = 0;
        ok = (getScoreCount(&engine) == 0 &&
              getMedian(&engine, &dummy) == STATUS_ERR_EMPTY &&
              validateEngine(&engine, 0, true));
    }

    free(baselineMed2);
    freeMedianEngine(&engine);
    printf("[%s] %s\n", ok ? "PASS" : "FAIL", label);
    return ok;
}

bool runIntegratedCorrectnessTests(void) {
    printf("\n--- Integrated Dual-Algorithm Correctness Tests ---\n");
    int passed = 0;
    int total = 0;

    const int32_t s1[] = {7};
    const int32_t s2[] = {5, 1, 9, 3};
    const int32_t s3[] = {4, 4, 4, 4};
    const int32_t s4[] = {-8, -2, -10};
    const int32_t s5[] = {1, 2, 3, 4, 5, 6};
    const int32_t s6[] = {6, 5, 4, 3, 2, 1};
    const int32_t s7[] = {INT32_MIN, INT32_MAX};
    const int32_t s8[] = {12, -5, 12, 0, -100, 999999, 12, -5};

    total++; if (verifyDualAlgorithmCase("Empty stream []", NULL, 0)) passed++;
    total++; if (verifyDualAlgorithmCase("Single element [7]", s1, 1)) passed++;
    total++; if (verifyDualAlgorithmCase("Unsorted [5, 1, 9, 3]", s2, 4)) passed++;
    total++; if (verifyDualAlgorithmCase("Duplicates [4, 4, 4, 4]", s3, 4)) passed++;
    total++; if (verifyDualAlgorithmCase("All negatives [-8, -2, -10]", s4, 3)) passed++;
    total++; if (verifyDualAlgorithmCase("Increasing [1..6]", s5, 6)) passed++;
    total++; if (verifyDualAlgorithmCase("Decreasing [6..1]", s6, 6)) passed++;
    total++; if (verifyDualAlgorithmCase("INT32 extremes [INT32_MIN, INT32_MAX]", s7, 2)) passed++;
    total++; if (verifyDualAlgorithmCase("Demo sequence [12,-5,12,0,-100,999999,12,-5]", s8, 8)) passed++;

    /* Deterministic 1,000-score LCG stream parity after every insertion */
    const int lcgCount = 1000;
    int32_t *lcg = (int32_t *)malloc((size_t)lcgCount * sizeof(int32_t));
    if (lcg != NULL) {
        uint32_t state = 2463534242U;
        for (int i = 0; i < lcgCount; i++) {
            state = state * 1664525U + 1013904223U;
            lcg[i] = (int32_t)(state >> 1) - 1073741824;
        }
        total++;
        if (verifyDualAlgorithmCase("1,000-score deterministic LCG stream", lcg, lcgCount)) {
            passed++;
        }
        free(lcg);
    } else {
        total++;
        printf("[FAIL] 1,000-score deterministic LCG stream (alloc failed)\n");
    }

    printf("Integrated Correctness Summary: %d / %d passed.\n", passed, total);
    return passed == total;
}
