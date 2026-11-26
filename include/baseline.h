#ifndef BASELINE_H
#define BASELINE_H

#include "common.h"

/*
 * Merges two sorted subarrays array[left..middle] and array[middle+1..right]
 * using caller-provided temporary buffer 'temp' (allocated once outside loops).
 */
void mergeWithBuffer(int32_t *array, int32_t *temp, int left, int middle, int right);

/*
 * Recursively sorts array[left..right] using manually implemented Merge Sort
 * and a pre-allocated temporary scratch buffer 'temp'.
 */
void manualMergeSortWithBuffer(int32_t *array, int32_t *temp, int left, int right);

/* Standalone merge wrapper allocating a temporary buffer for [left..right]. */
void merge(int32_t *array, int left, int middle, int right);

/* Standalone manual Merge Sort entry point (no qsort or library sort). */
void manualMergeSort(int32_t *array, int left, int right);

/* Computes exact median2 (= 2 * median) from a sorted array of 'count' scores. */
StatusCode calculateBaselineMedian(const int32_t *sortedArray, int count, int64_t *outMedian2);

/*
 * Independent baseline runner:
 * Appends each score from scores[0..count-1] to a plain array, re-sorts the
 * entire accumulated array with manualMergeSortWithBuffer(), and stores each
 * resulting exact median2 in outMedians2[0..count-1].
 */
StatusCode runBaseline(const int32_t *scores, int count, int64_t *outMedians2);

/*
 * Compares optimized median2 history against baseline median2 history across
 * 'count' insertions. Returns true if every insertion matches identically.
 * On mismatch, writes the 1-based insertion index and both median2 values.
 */
bool compareMedianHistories(const int32_t *scores,
                            const int64_t *heapMedians2,
                            const int64_t *baselineMedians2,
                            int count,
                            int *outMismatchStep,
                            bool reportMismatch);

#endif /* BASELINE_H */
