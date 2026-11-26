#include "baseline.h"
#include "median_engine.h"
#include <stdio.h>
#include <stdlib.h>

void mergeWithBuffer(int32_t *array, int32_t *temp, int left, int middle, int right) {
    if (array == NULL || temp == NULL || left > middle || middle >= right) {
        return;
    }

    for (int idx = left; idx <= right; idx++) {
        temp[idx] = array[idx];
    }

    int i = left;
    int j = middle + 1;
    int k = left;

    while (i <= middle && j <= right) {
        if (temp[i] <= temp[j]) {
            array[k++] = temp[i++];
        } else {
            array[k++] = temp[j++];
        }
    }

    while (i <= middle) {
        array[k++] = temp[i++];
    }

    while (j <= right) {
        array[k++] = temp[j++];
    }
}

void manualMergeSortWithBuffer(int32_t *array, int32_t *temp, int left, int right) {
    if (array == NULL || temp == NULL || left >= right) {
        return;
    }

    int middle = left + (right - left) / 2;
    manualMergeSortWithBuffer(array, temp, left, middle);
    manualMergeSortWithBuffer(array, temp, middle + 1, right);
    mergeWithBuffer(array, temp, left, middle, right);
}

void merge(int32_t *array, int left, int middle, int right) {
    if (array == NULL || left < 0 || left > middle || middle >= right) {
        return;
    }

    int32_t *temp = (int32_t *)malloc((size_t)(right + 1) * sizeof(int32_t));
    if (temp == NULL) {
        return;
    }

    mergeWithBuffer(array, temp, left, middle, right);
    free(temp);
}

void manualMergeSort(int32_t *array, int left, int right) {
    if (array == NULL || left < 0 || left >= right) {
        return;
    }

    int32_t *temp = (int32_t *)malloc((size_t)(right + 1) * sizeof(int32_t));
    if (temp == NULL) {
        return;
    }

    manualMergeSortWithBuffer(array, temp, left, right);
    free(temp);
}

StatusCode calculateBaselineMedian(const int32_t *sortedArray, int count, int64_t *outMedian2) {
    if (outMedian2 == NULL) {
        return STATUS_ERR_NULL;
    }
    if (count <= 0) {
        return STATUS_ERR_EMPTY;
    }
    if (sortedArray == NULL) {
        return STATUS_ERR_NULL;
    }

    if (count % 2 != 0) {
        *outMedian2 = 2 * (int64_t)sortedArray[count / 2];
    } else {
        *outMedian2 = (int64_t)sortedArray[(count / 2) - 1] + (int64_t)sortedArray[count / 2];
    }
    return STATUS_OK;
}

StatusCode runBaseline(const int32_t *scores, int count, int64_t *outMedians2) {
    if (count < 0 || count > MAX_SCORE_CAPACITY) {
        return STATUS_ERR_INVALID;
    }
    if (count == 0) {
        return STATUS_OK;
    }
    if (scores == NULL || outMedians2 == NULL) {
        return STATUS_ERR_NULL;
    }

    /* Allocate working array and Merge Sort scratch buffer once outside the loop. */
    int32_t *workArray = (int32_t *)malloc((size_t)count * sizeof(int32_t));
    int32_t *tempBuffer = (int32_t *)malloc((size_t)count * sizeof(int32_t));
    if (workArray == NULL || tempBuffer == NULL) {
        free(workArray);
        free(tempBuffer);
        return STATUS_ERR_ALLOC;
    }

    for (int k = 0; k < count; k++) {
        workArray[k] = scores[k];
        manualMergeSortWithBuffer(workArray, tempBuffer, 0, k);

        StatusCode rc = calculateBaselineMedian(workArray, k + 1, &outMedians2[k]);
        if (rc != STATUS_OK) {
            free(workArray);
            free(tempBuffer);
            return rc;
        }
    }

    free(workArray);
    free(tempBuffer);
    return STATUS_OK;
}

bool compareMedianHistories(const int32_t *scores,
                            const int64_t *heapMedians2,
                            const int64_t *baselineMedians2,
                            int count,
                            int *outMismatchStep,
                            bool reportMismatch) {
    if (count < 0) {
        return false;
    }
    if (count == 0) {
        return true;
    }
    if (scores == NULL || heapMedians2 == NULL || baselineMedians2 == NULL) {
        return false;
    }

    for (int i = 0; i < count; i++) {
        if (heapMedians2[i] != baselineMedians2[i]) {
            if (outMismatchStep != NULL) {
                *outMismatchStep = i + 1;
            }
            if (reportMismatch) {
                char heapStr[64];
                char baseStr[64];
                formatMedian(heapMedians2[i], true, heapStr, sizeof(heapStr));
                formatMedian(baselineMedians2[i], true, baseStr, sizeof(baseStr));
                fprintf(stderr,
                        "[BASELINE MISMATCH] Insertion: %d | Score: %lld | Optimized Median: %s | Baseline Median: %s\n",
                        i + 1,
                        (long long)scores[i],
                        heapStr,
                        baseStr);
            }
            return false;
        }
    }

    return true;
}
