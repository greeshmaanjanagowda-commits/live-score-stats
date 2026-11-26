#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "max_heap.h"
#include "min_heap.h"
#include "median_engine.h"
#include "validate.h"
#include "input_manager.h"
#include "output.h"
#include "baseline.h"
#include "benchmark.h"

static int g_tests_run = 0;
static int g_tests_passed = 0;

static void reportTest(const char *name, bool passed) {
    g_tests_run++;
    if (passed) {
        g_tests_passed++;
        printf("[PASS] %s\n", name);
    } else {
        printf("[FAIL] %s\n", name);
    }
}

/* ---------- Phase 2: Heap Unit Tests ---------- */

static bool testMaxHeapSample(void) {
    MaxHeap h;
    int32_t root = 0;
    int32_t removed = 0;
    const int32_t inputs[4] = {5, 1, 9, 3};
    const int32_t expectedDrain[3] = {5, 3, 1};

    if (maxHeapInit(&h, 16) != STATUS_OK) {
        return false;
    }
    for (int i = 0; i < 4; i++) {
        if (maxHeapInsert(&h, inputs[i]) != STATUS_OK || !maxHeapValidate(&h)) {
            maxHeapFree(&h);
            return false;
        }
    }
    if (maxHeapPeek(&h, &root) != STATUS_OK || root != 9) {
        maxHeapFree(&h);
        return false;
    }
    if (maxHeapRemoveRoot(&h, &removed) != STATUS_OK || removed != 9 || !maxHeapValidate(&h)) {
        maxHeapFree(&h);
        return false;
    }
    for (int i = 0; i < 3; i++) {
        if (maxHeapRemoveRoot(&h, &removed) != STATUS_OK ||
            removed != expectedDrain[i] ||
            !maxHeapValidate(&h)) {
            maxHeapFree(&h);
            return false;
        }
    }
    bool ok = (maxHeapSize(&h) == 0);
    maxHeapFree(&h);
    return ok;
}

static bool testMinHeapSample(void) {
    MinHeap h;
    int32_t root = 0;
    int32_t removed = 0;
    const int32_t inputs[4] = {5, 1, 9, 3};
    const int32_t expectedDrain[3] = {3, 5, 9};

    if (minHeapInit(&h, 16) != STATUS_OK) {
        return false;
    }
    for (int i = 0; i < 4; i++) {
        if (minHeapInsert(&h, inputs[i]) != STATUS_OK || !minHeapValidate(&h)) {
            minHeapFree(&h);
            return false;
        }
    }
    if (minHeapPeek(&h, &root) != STATUS_OK || root != 1) {
        minHeapFree(&h);
        return false;
    }
    if (minHeapRemoveRoot(&h, &removed) != STATUS_OK || removed != 1 || !minHeapValidate(&h)) {
        minHeapFree(&h);
        return false;
    }
    for (int i = 0; i < 3; i++) {
        if (minHeapRemoveRoot(&h, &removed) != STATUS_OK ||
            removed != expectedDrain[i] ||
            !minHeapValidate(&h)) {
            minHeapFree(&h);
            return false;
        }
    }
    bool ok = (minHeapSize(&h) == 0);
    minHeapFree(&h);
    return ok;
}

static bool testEmptyAndSingleHeap(bool isMax) {
    Heap h;
    int32_t val = 0;

    if (initializeHeap(&h, 4, isMax) != STATUS_OK) {
        return false;
    }
    if (getHeapSize(&h) != 0 || !validateHeap(&h)) {
        freeHeap(&h);
        return false;
    }
    if (heapPeek(&h, &val) != STATUS_ERR_EMPTY ||
        heapRemoveRoot(&h, &val) != STATUS_ERR_EMPTY) {
        freeHeap(&h);
        return false;
    }
    if (heapInsert(&h, 42) != STATUS_OK || getHeapSize(&h) != 1 || !validateHeap(&h)) {
        freeHeap(&h);
        return false;
    }
    if (heapPeek(&h, &val) != STATUS_OK || val != 42) {
        freeHeap(&h);
        return false;
    }
    if (heapRemoveRoot(&h, &val) != STATUS_OK || val != 42 ||
        getHeapSize(&h) != 0 || !validateHeap(&h)) {
        freeHeap(&h);
        return false;
    }
    freeHeap(&h);
    return true;
}

static bool testDuplicatesAndNegatives(bool isMax) {
    Heap h;
    const int32_t vals[8] = {-8, 4, -2, 4, INT32_MIN, 4, -10, INT32_MAX};
    const int32_t asc[8]  = {INT32_MIN, -10, -8, -2, 4, 4, 4, INT32_MAX};

    if (initializeHeap(&h, 16, isMax) != STATUS_OK) {
        return false;
    }
    for (int i = 0; i < 8; i++) {
        if (heapInsert(&h, vals[i]) != STATUS_OK || !validateHeap(&h)) {
            freeHeap(&h);
            return false;
        }
    }
    for (int i = 0; i < 8; i++) {
        int32_t out = 0;
        int32_t expected = isMax ? asc[7 - i] : asc[i];
        if (heapRemoveRoot(&h, &out) != STATUS_OK || out != expected || !validateHeap(&h)) {
            freeHeap(&h);
            return false;
        }
    }
    freeHeap(&h);
    return true;
}

static bool testMonotonicSequence(bool isMax, bool increasing) {
    Heap h;
    const int count = 50;

    if (initializeHeap(&h, count, isMax) != STATUS_OK) {
        return false;
    }
    for (int i = 0; i < count; i++) {
        int32_t val = increasing ? (i + 1) : (count - i);
        if (heapInsert(&h, val) != STATUS_OK || !validateHeap(&h)) {
            freeHeap(&h);
            return false;
        }
    }
    for (int i = 0; i < count; i++) {
        int32_t out = 0;
        int32_t expected = isMax ? (count - i) : (i + 1);
        if (heapRemoveRoot(&h, &out) != STATUS_OK || out != expected || !validateHeap(&h)) {
            freeHeap(&h);
            return false;
        }
    }
    freeHeap(&h);
    return true;
}

static bool testCapacityHandling(bool isMax) {
    Heap h;
    int32_t val = 0;

    if (initializeHeap(&h, 3, isMax) != STATUS_OK) {
        return false;
    }
    if (heapInsert(&h, 10) != STATUS_OK ||
        heapInsert(&h, 20) != STATUS_OK ||
        heapInsert(&h, 30) != STATUS_OK) {
        freeHeap(&h);
        return false;
    }
    if (heapInsert(&h, 40) != STATUS_ERR_FULL ||
        getHeapSize(&h) != 3 ||
        !validateHeap(&h)) {
        freeHeap(&h);
        return false;
    }
    if (heapRemoveRoot(&h, &val) != STATUS_OK || !validateHeap(&h)) {
        freeHeap(&h);
        return false;
    }
    if (heapInsert(&h, 40) != STATUS_OK ||
        getHeapSize(&h) != 3 ||
        !validateHeap(&h)) {
        freeHeap(&h);
        return false;
    }
    freeHeap(&h);
    return true;
}

/* ---------- Phase 3: Two-Heap Median Engine Tests ---------- */

static bool runMedianSequenceTest(const char *label,
                                  const int32_t *scores,
                                  const int64_t *expectedMedian2,
                                  const char *const *expectedStrings,
                                  int len) {
    MedianEngine engine;
    if (initMedianEngine(&engine, 64, true) != STATUS_OK) {
        return false;
    }

    printf("\n--- %s ---\n", label);
    printf("%-6s %-13s %-7s %-10s %-10s %-14s %-10s\n",
           "Step", "Score", "Count", "LowerSize", "UpperSize", "Median", "Valid");

    bool ok = true;
    for (int i = 0; i < len; i++) {
        StatusCode rc = insertScore(&engine, scores[i]);
        int64_t actualMedian2 = 0;
        StatusCode medRc = getMedian(&engine, &actualMedian2);
        bool valid = validateEngine(&engine, i + 1, true);

        char medStr[64];
        formatMedian(actualMedian2, medRc == STATUS_OK, medStr, sizeof(medStr));

        printf("%-6d %-13d %-7d %-10d %-10d %-14s %-10s\n",
               i + 1,
               scores[i],
               getScoreCount(&engine),
               maxHeapSize(&engine.lowerHeap),
               minHeapSize(&engine.upperHeap),
               medStr,
               valid ? "OK" : "FAIL");

        if (rc != STATUS_OK ||
            medRc != STATUS_OK ||
            !valid ||
            actualMedian2 != expectedMedian2[i] ||
            strcmp(medStr, expectedStrings[i]) != 0 ||
            engine.medianHistory[i] != expectedMedian2[i]) {
            ok = false;
        }
    }

    freeMedianEngine(&engine);
    return ok;
}

static bool testEmptyMedianEngine(void) {
    MedianEngine engine;
    int64_t med2 = 0;
    char medStr[32];

    if (initMedianEngine(&engine, 16, true) != STATUS_OK) {
        return false;
    }

    StatusCode rc = getMedian(&engine, &med2);
    formatMedian(med2, rc == STATUS_OK, medStr, sizeof(medStr));

    bool ok = (getScoreCount(&engine) == 0 &&
               rc == STATUS_ERR_EMPTY &&
               strcmp(medStr, "NO MEDIAN") == 0 &&
               validateEngine(&engine, 0, true));

    freeMedianEngine(&engine);
    return ok;
}

static bool testMedianCapacityAndReset(void) {
    MedianEngine engine;
    int64_t med2 = 0;

    if (initMedianEngine(&engine, 4, true) != STATUS_OK) {
        return false;
    }

    const int32_t initial[4] = {10, 30, 20, 40};
    for (int i = 0; i < 4; i++) {
        if (insertScore(&engine, initial[i]) != STATUS_OK) {
            freeMedianEngine(&engine);
            return false;
        }
    }

    /* 5th insertion must be rejected cleanly when capacity is 4. */
    if (insertScore(&engine, 50) != STATUS_ERR_FULL ||
        getScoreCount(&engine) != 4 ||
        getMedian(&engine, &med2) != STATUS_OK ||
        med2 != 50 ||
        !validateEngine(&engine, 4, true)) {
        freeMedianEngine(&engine);
        return false;
    }

    /* Reset and verify repeated insertions reuse capacity cleanly. */
    if (resetEngine(&engine) != STATUS_OK ||
        getScoreCount(&engine) != 0 ||
        getMedian(&engine, &med2) != STATUS_ERR_EMPTY) {
        freeMedianEngine(&engine);
        return false;
    }

    if (insertScore(&engine, -5) != STATUS_OK ||
        insertScore(&engine, 5) != STATUS_OK ||
        getScoreCount(&engine) != 2 ||
        getMedian(&engine, &med2) != STATUS_OK ||
        med2 != 0 ||
        !validateEngine(&engine, 2, true)) {
        freeMedianEngine(&engine);
        return false;
    }

    freeMedianEngine(&engine);
    return true;
}

static bool testMedianMaxCapacity100k(void) {
    MedianEngine engine;
    int64_t med2 = 0;

    if (initMedianEngine(&engine, MAX_SCORE_CAPACITY, false) != STATUS_OK) {
        return false;
    }

    /* Insert 100,000 deterministic scores (1..100000) with checkpoint invariant validation. */
    for (int i = 1; i <= MAX_SCORE_CAPACITY; i++) {
        if (insertScore(&engine, (int32_t)i) != STATUS_OK) {
            freeMedianEngine(&engine);
            return false;
        }
        if (i % 5000 == 0 && !validateEngine(&engine, i, true)) {
            freeMedianEngine(&engine);
            return false;
        }
    }

    /* Median of [1..100000] is (50000 + 50001) / 2 = 50000.5 -> median2 = 100001. */
    if (getScoreCount(&engine) != MAX_SCORE_CAPACITY ||
        getMedian(&engine, &med2) != STATUS_OK ||
        med2 != 100001LL ||
        !validateEngine(&engine, MAX_SCORE_CAPACITY, true)) {
        freeMedianEngine(&engine);
        return false;
    }

    /* 100,001st valid score must be rejected cleanly. */
    if (insertScore(&engine, 999) != STATUS_ERR_FULL ||
        getScoreCount(&engine) != MAX_SCORE_CAPACITY) {
        freeMedianEngine(&engine);
        return false;
    }

    freeMedianEngine(&engine);
    return true;
}

static bool testMedianInvalidOperations(void) {
    MedianEngine engine;
    int64_t med2 = 0;

    if (initMedianEngine(NULL, 10, true) != STATUS_ERR_NULL) {
        return false;
    }
    if (initMedianEngine(&engine, 0, true) != STATUS_ERR_INVALID) {
        return false;
    }
    if (initMedianEngine(&engine, -1, true) != STATUS_ERR_INVALID) {
        return false;
    }
    if (initMedianEngine(&engine, MAX_SCORE_CAPACITY + 1, true) != STATUS_ERR_INVALID) {
        return false;
    }
    if (insertScore(NULL, 10) != STATUS_ERR_NULL ||
        rebalanceHeaps(NULL) != STATUS_ERR_NULL ||
        recordMedian(NULL, 0) != STATUS_ERR_NULL ||
        getMedian(NULL, &med2) != STATUS_ERR_NULL ||
        getScoreCount(NULL) != 0 ||
        resetEngine(NULL) != STATUS_ERR_NULL) {
        return false;
    }

    if (initMedianEngine(&engine, 2, true) != STATUS_OK) {
        return false;
    }
    if (getMedian(&engine, NULL) != STATUS_ERR_NULL ||
        getMedian(&engine, &med2) != STATUS_ERR_EMPTY) {
        freeMedianEngine(&engine);
        return false;
    }

    freeMedianEngine(&engine);
    return true;
}

/* ---------- Phase 4: Input Manager Tests ---------- */

static bool testInputValidationCases(void) {
    int32_t score = 0;
    char reason[128];

    if (!validateScore("0", &score, reason, sizeof(reason)) || score != 0) {
        return false;
    }
    if (!validateScore("  -42 \r\n", &score, reason, sizeof(reason)) || score != -42) {
        return false;
    }
    if (!validateScore("-2147483648", &score, reason, sizeof(reason)) || score != INT32_MIN) {
        return false;
    }
    if (!validateScore("2147483647", &score, reason, sizeof(reason)) || score != INT32_MAX) {
        return false;
    }

    const char *invalidCases[] = {
        "",
        "   \t\n",
        "abc",
        "12.5",
        "12abc",
        "12 34",
        "+",
        "-",
        "2147483648",
        "-2147483649",
        "99999999999999999999999"
    };
    int numInvalid = (int)(sizeof(invalidCases) / sizeof(invalidCases[0]));
    for (int i = 0; i < numInvalid; i++) {
        if (validateScore(invalidCases[i], &score, reason, sizeof(reason))) {
            return false;
        }
    }

    return true;
}

static bool testManualStreamMode(void) {
    const char *tmpPath = "output/test_manual_stream_tmp.txt";
    FILE *wf = fopen(tmpPath, "w");
    if (wf == NULL) {
        return false;
    }
    fprintf(wf, "12\n-5\n12\nbad_entry\n12.5\n\n0\n-100\n999999\n12\n-5\nq\n999\n");
    fclose(wf);

    FILE *rf = fopen(tmpPath, "r");
    if (rf == NULL) {
        remove(tmpPath);
        return false;
    }

    MedianEngine engine;
    if (initMedianEngine(&engine, 64, true) != STATUS_OK) {
        fclose(rf);
        remove(tmpPath);
        return false;
    }

    StatusCode rc = readManualInputFromStream(&engine, rf, false);
    fclose(rf);
    remove(tmpPath);

    const int64_t expectedM2[8] = {24, 7, 24, 12, 0, 12, 24, 12};
    bool ok = (rc == STATUS_OK && getScoreCount(&engine) == 8 && validateEngine(&engine, 8, true));
    for (int i = 0; ok && i < 8; i++) {
        if (engine.medianHistory[i] != expectedM2[i]) {
            ok = false;
        }
    }

    freeMedianEngine(&engine);
    return ok;
}

static bool testReplayValidFile(void) {
    MedianEngine engine;
    ReplaySummary summary;
    if (initMedianEngine(&engine, 64, true) != STATUS_OK) {
        return false;
    }

    StatusCode rc = readReplayFile(&engine, "data/valid_replay.txt", &summary, true);
    const int64_t expectedM2[8] = {24, 7, 24, 12, 0, 12, 24, 12};

    bool ok = (rc == STATUS_OK &&
               summary.totalLines == 8 &&
               summary.insertedCount == 8 &&
               summary.totalSkipped == 0 &&
               getScoreCount(&engine) == 8 &&
               validateEngine(&engine, 8, true));
    for (int i = 0; ok && i < 8; i++) {
        if (engine.medianHistory[i] != expectedM2[i]) {
            ok = false;
        }
    }

    freeMedianEngine(&engine);
    return ok;
}

static bool testReplayEdgeFiles(void) {
    MedianEngine engine;
    ReplaySummary summary;
    if (initMedianEngine(&engine, 64, true) != STATUS_OK) {
        return false;
    }

    /* Missing file */
    if (readReplayFile(&engine, "data/does_not_exist.txt", &summary, false) != STATUS_ERR_IO ||
        getScoreCount(&engine) != 0) {
        freeMedianEngine(&engine);
        return false;
    }

    /* Empty file */
    if (readReplayFile(&engine, "data/empty_replay.txt", &summary, false) != STATUS_OK ||
        summary.totalLines != 0 || summary.insertedCount != 0 || getScoreCount(&engine) != 0) {
        freeMedianEngine(&engine);
        return false;
    }

    /* Single score file */
    int64_t med2 = 0;
    if (readReplayFile(&engine, "data/single_score.txt", &summary, false) != STATUS_OK ||
        summary.insertedCount != 1 || getScoreCount(&engine) != 1 ||
        getMedian(&engine, &med2) != STATUS_OK || med2 != 84) {
        freeMedianEngine(&engine);
        return false;
    }

    /* Invalid replay file: valid lines in data/invalid_replay.txt are 12, -5, 0 (3 valid, 9 skipped) */
    resetEngine(&engine);
    if (readReplayFile(&engine, "data/invalid_replay.txt", &summary, false) != STATUS_OK ||
        summary.totalLines != 12 ||
        summary.insertedCount != 3 ||
        summary.totalSkipped != 9 ||
        getScoreCount(&engine) != 3 ||
        getMedian(&engine, &med2) != STATUS_OK ||
        med2 != 0 ||
        !validateEngine(&engine, 3, true)) {
        freeMedianEngine(&engine);
        return false;
    }

    /* Extreme values file: [-2147483648, 2147483647, 0, -2147483648, 2147483647] -> final median 0 */
    resetEngine(&engine);
    if (readReplayFile(&engine, "data/extreme_values.txt", &summary, false) != STATUS_OK ||
        summary.insertedCount != 5 ||
        getScoreCount(&engine) != 5 ||
        getMedian(&engine, &med2) != STATUS_OK ||
        med2 != 0 ||
        !validateEngine(&engine, 5, true)) {
        freeMedianEngine(&engine);
        return false;
    }

    freeMedianEngine(&engine);
    return true;
}

static bool testReplayOver100kLimit(void) {
    const char *tmpPath = "output/test_100k_replay_tmp.txt";
    FILE *wf = fopen(tmpPath, "w");
    if (wf == NULL) {
        return false;
    }
    for (int i = 1; i <= MAX_SCORE_CAPACITY + 5; i++) {
        fprintf(wf, "%d\n", i);
    }
    fclose(wf);

    MedianEngine engine;
    if (initMedianEngine(&engine, MAX_SCORE_CAPACITY, false) != STATUS_OK) {
        remove(tmpPath);
        return false;
    }

    ReplaySummary summary;
    StatusCode rc = readReplayFile(&engine, tmpPath, &summary, false);
    remove(tmpPath);

    int64_t med2 = 0;
    bool ok = (rc == STATUS_OK &&
               summary.totalLines == MAX_SCORE_CAPACITY + 5 &&
               summary.insertedCount == MAX_SCORE_CAPACITY &&
               summary.skippedCapacity == 5 &&
               summary.totalSkipped == 5 &&
               getScoreCount(&engine) == MAX_SCORE_CAPACITY &&
               getMedian(&engine, &med2) == STATUS_OK &&
               med2 == 100001LL &&
               validateEngine(&engine, MAX_SCORE_CAPACITY, true));

    freeMedianEngine(&engine);
    return ok;
}

/* ---------- Phase 5: Scoreboard Output & Median History Tests ---------- */

static bool readWholeFileIntoBuffer(const char *path, char *buf, size_t bufSize) {
    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        return false;
    }
    size_t n = fread(buf, 1, bufSize - 1, fp);
    buf[n] = '\0';
    fclose(fp);
    return true;
}

static bool testHistoryAndDisplayEmptyAndSingle(void) {
    MedianEngine engine;
    if (initMedianEngine(&engine, 16, true) != STATUS_OK) {
        return false;
    }

    /* Empty history display & export must work safely without crash. */
    displayLiveScoreboard(&engine);
    displayMedianHistory(&engine);

    const char *emptyInputCsv = "output/test_empty_in_tmp.csv";
    const char *emptyMedCsv = "output/test_empty_med_tmp.csv";
    if (exportScoreboardCSVs(&engine, emptyInputCsv, emptyMedCsv) != STATUS_OK) {
        remove(emptyInputCsv);
        remove(emptyMedCsv);
        freeMedianEngine(&engine);
        return false;
    }

    char buf[256];
    bool ok = readWholeFileIntoBuffer(emptyMedCsv, buf, sizeof(buf)) &&
              strcmp(buf, "Insertion,Score,Count,Median\n") == 0;
    remove(emptyInputCsv);
    remove(emptyMedCsv);

    if (!ok) {
        freeMedianEngine(&engine);
        return false;
    }

    /* Single score [7] -> history [14] ("7"). */
    if (insertScore(&engine, 7) != STATUS_OK ||
        engine.historyCount != 1 ||
        engine.scores[0] != 7 ||
        engine.medianHistory[0] != 14) {
        freeMedianEngine(&engine);
        return false;
    }
    displayLiveScoreboard(&engine);
    displayScoreTable(&engine);

    freeMedianEngine(&engine);
    return true;
}

static bool testHistorySequencesAndExportCorrectness(void) {
    MedianEngine engine;
    if (initMedianEngine(&engine, 32, true) != STATUS_OK) {
        return false;
    }

    /* Sequence 1: [5, 1, 9, 3] -> [5, 3, 5, 4] */
    const int32_t seqA[4] = {5, 1, 9, 3};
    const int64_t expA[4] = {10, 6, 10, 8};
    for (int i = 0; i < 4; i++) {
        if (insertScore(&engine, seqA[i]) != STATUS_OK ||
            engine.medianHistory[i] != expA[i]) {
            freeMedianEngine(&engine);
            return false;
        }
    }
    displayScoreTable(&engine);

    /* Sequence 2: [4, 4, 4, 4] (duplicates) -> [4, 4, 4, 4] */
    resetEngine(&engine);
    for (int i = 0; i < 4; i++) {
        if (insertScore(&engine, 4) != STATUS_OK || engine.medianHistory[i] != 8) {
            freeMedianEngine(&engine);
            return false;
        }
    }

    /* Sequence 3: [-8, -2, -10] (negatives) -> [-8, -5, -8] */
    resetEngine(&engine);
    const int32_t seqNeg[3] = {-8, -2, -10};
    const int64_t expNeg[3] = {-16, -10, -16};
    for (int i = 0; i < 3; i++) {
        if (insertScore(&engine, seqNeg[i]) != STATUS_OK ||
            engine.medianHistory[i] != expNeg[i]) {
            freeMedianEngine(&engine);
            return false;
        }
    }

    /* Sequence 4: [12, -5, 12, 0, -100, 999999, 12, -5] -> [12, 3.5, 12, 6, 0, 6, 12, 6] */
    resetEngine(&engine);
    const int32_t seqDemo[8] = {12, -5, 12, 0, -100, 999999, 12, -5};
    const int64_t expDemo[8] = {24, 7, 24, 12, 0, 12, 24, 12};
    for (int i = 0; i < 8; i++) {
        if (insertScore(&engine, seqDemo[i]) != STATUS_OK ||
            engine.medianHistory[i] != expDemo[i]) {
            freeMedianEngine(&engine);
            return false;
        }
    }

    const char *inCsv = "output/test_demo_in_tmp.csv";
    const char *medCsv = "output/test_demo_med_tmp.csv";
    if (exportScoreboardCSVs(&engine, inCsv, medCsv) != STATUS_OK) {
        remove(inCsv);
        remove(medCsv);
        freeMedianEngine(&engine);
        return false;
    }

    char buf[1024];
    const char *expectedMedCsv =
        "Insertion,Score,Count,Median\n"
        "1,12,1,12\n"
        "2,-5,2,3.5\n"
        "3,12,3,12\n"
        "4,0,4,6\n"
        "5,-100,5,0\n"
        "6,999999,6,6\n"
        "7,12,7,12\n"
        "8,-5,8,6\n";
    const char *expectedInCsv =
        "insertion_number,score\n"
        "1,12\n"
        "2,-5\n"
        "3,12\n"
        "4,0\n"
        "5,-100\n"
        "6,999999\n"
        "7,12\n"
        "8,-5\n";

    bool ok = readWholeFileIntoBuffer(medCsv, buf, sizeof(buf)) &&
              strcmp(buf, expectedMedCsv) == 0 &&
              readWholeFileIntoBuffer(inCsv, buf, sizeof(buf)) &&
              strcmp(buf, expectedInCsv) == 0;
    remove(inCsv);
    remove(medCsv);
    if (!ok) {
        freeMedianEngine(&engine);
        return false;
    }

    /* Sequence 5: [-2147483648, 2147483647] -> [-2147483648, -0.5] */
    resetEngine(&engine);
    if (insertScore(&engine, INT32_MIN) != STATUS_OK ||
        insertScore(&engine, INT32_MAX) != STATUS_OK ||
        exportRunningMediansCSV(&engine, medCsv) != STATUS_OK) {
        remove(medCsv);
        freeMedianEngine(&engine);
        return false;
    }

    const char *expectedExtCsv =
        "Insertion,Score,Count,Median\n"
        "1,-2147483648,1,-2147483648\n"
        "2,2147483647,2,-0.5\n";
    ok = readWholeFileIntoBuffer(medCsv, buf, sizeof(buf)) &&
         strcmp(buf, expectedExtCsv) == 0;
    remove(medCsv);

    freeMedianEngine(&engine);
    return ok;
}

static bool testHistoryMaxCapacity100kAndExport(void) {
    MedianEngine engine;
    if (initMedianEngine(&engine, MAX_SCORE_CAPACITY, false) != STATUS_OK) {
        return false;
    }

    for (int i = 1; i <= MAX_SCORE_CAPACITY; i++) {
        if (insertScore(&engine, (int32_t)i) != STATUS_OK) {
            freeMedianEngine(&engine);
            return false;
        }
    }

    const char *inCsv = "output/test_100k_in_tmp.csv";
    const char *medCsv = "output/test_100k_med_tmp.csv";
    bool ok = (engine.historyCount == MAX_SCORE_CAPACITY &&
               engine.medianHistory[0] == 2LL &&
               engine.medianHistory[MAX_SCORE_CAPACITY - 1] == 100001LL &&
               exportScoreboardCSVs(&engine, inCsv, medCsv) == STATUS_OK);

    remove(inCsv);
    remove(medCsv);
    freeMedianEngine(&engine);
    return ok;
}

static bool testExportFileErrors(void) {
    MedianEngine engine;
    if (initMedianEngine(&engine, 8, true) != STATUS_OK) {
        return false;
    }
    insertScore(&engine, 10);

    bool ok = (exportInputScoresCSV(NULL, "output/x.csv") == STATUS_ERR_NULL &&
               exportRunningMediansCSV(NULL, "output/x.csv") == STATUS_ERR_NULL &&
               exportInputScoresCSV(&engine, NULL) == STATUS_ERR_NULL &&
               exportRunningMediansCSV(&engine, "") == STATUS_ERR_NULL &&
               exportInputScoresCSV(&engine, "nonexistent_dir_xyz/bad.csv") == STATUS_ERR_IO &&
               exportRunningMediansCSV(&engine, "nonexistent_dir_xyz/bad.csv") == STATUS_ERR_IO);

    freeMedianEngine(&engine);
    return ok;
}

/* ---------- Phase 6: Manual Merge Sort Baseline Tests ---------- */

static bool testManualMergeSortStandalone(void) {
    int32_t arr[7] = {INT32_MAX, -5, 4, INT32_MIN, 4, 0, -100};
    const int32_t expected[7] = {INT32_MIN, -100, -5, 0, 4, 4, INT32_MAX};

    manualMergeSort(arr, 0, 6);
    for (int i = 0; i < 7; i++) {
        if (arr[i] != expected[i]) {
            return false;
        }
    }

    int32_t single[1] = {42};
    manualMergeSort(single, 0, 0);
    if (single[0] != 42) {
        return false;
    }

    int64_t med2 = 0;
    if (calculateBaselineMedian(NULL, 0, &med2) != STATUS_ERR_EMPTY ||
        calculateBaselineMedian(arr, 7, &med2) != STATUS_OK ||
        med2 != 0) {
        return false;
    }

    return true;
}

static bool verifySequenceHeapVsBaseline(const int32_t *scores, int len) {
    MedianEngine engine;
    if (initMedianEngine(&engine, len > 0 ? len : 8, true) != STATUS_OK) {
        return false;
    }

    int64_t *baselineMed2 = NULL;
    if (len > 0) {
        baselineMed2 = (int64_t *)malloc((size_t)len * sizeof(int64_t));
        if (baselineMed2 == NULL) {
            freeMedianEngine(&engine);
            return false;
        }
    }

    for (int i = 0; i < len; i++) {
        if (insertScore(&engine, scores[i]) != STATUS_OK) {
            free(baselineMed2);
            freeMedianEngine(&engine);
            return false;
        }
    }

    StatusCode baseRc = runBaseline(scores, len, baselineMed2);
    int mismatchStep = 0;
    bool match = (baseRc == STATUS_OK) &&
                 compareMedianHistories(scores,
                                        engine.medianHistory,
                                        baselineMed2,
                                        len,
                                        &mismatchStep,
                                        true);

    free(baselineMed2);
    freeMedianEngine(&engine);
    return match;
}

static bool testBaselineVsHeapMandatorySequences(void) {
    const int32_t s1[] = {7};
    const int32_t s2[] = {5, 1, 9, 3};
    const int32_t s3[] = {4, 4, 4, 4};
    const int32_t s4[] = {-8, -2, -10};
    const int32_t s5[] = {1, 2, 3, 4, 5, 6};
    const int32_t s6[] = {6, 5, 4, 3, 2, 1};
    const int32_t s7[] = {INT32_MIN, INT32_MAX};
    const int32_t s8[] = {12, -5, 12, 0, -100, 999999, 12, -5};

    return verifySequenceHeapVsBaseline(NULL, 0) &&
           verifySequenceHeapVsBaseline(s1, 1) &&
           verifySequenceHeapVsBaseline(s2, 4) &&
           verifySequenceHeapVsBaseline(s3, 4) &&
           verifySequenceHeapVsBaseline(s4, 3) &&
           verifySequenceHeapVsBaseline(s5, 6) &&
           verifySequenceHeapVsBaseline(s6, 6) &&
           verifySequenceHeapVsBaseline(s7, 2) &&
           verifySequenceHeapVsBaseline(s8, 8);
}

static bool testBaselineVsHeapDeterministic1000(void) {
    const int count = 1000;
    int32_t *scores = (int32_t *)malloc((size_t)count * sizeof(int32_t));
    if (scores == NULL) {
        return false;
    }

    /* Deterministic manual LCG sequence mixing positive, negative, and duplicate scores. */
    uint32_t state = 2463534242U;
    for (int i = 0; i < count; i++) {
        state = state * 1664525U + 1013904223U;
        scores[i] = (int32_t)(state >> 1) - 1073741824;
    }

    bool ok = verifySequenceHeapVsBaseline(scores, count);
    free(scores);
    return ok;
}

static bool testBaselineInvalidInputs(void) {
    int64_t out[4] = {0};
    int32_t in[4] = {1, 2, 3, 4};

    return runBaseline(in, -1, out) == STATUS_ERR_INVALID &&
           runBaseline(in, MAX_SCORE_CAPACITY + 1, out) == STATUS_ERR_INVALID &&
           runBaseline(NULL, 4, out) == STATUS_ERR_NULL &&
           runBaseline(in, 4, NULL) == STATUS_ERR_NULL &&
           runBaseline(NULL, 0, NULL) == STATUS_OK &&
           calculateBaselineMedian(in, 4, NULL) == STATUS_ERR_NULL &&
           calculateBaselineMedian(NULL, 4, out) == STATUS_ERR_NULL;
}

/* ---------- Phase 7: Comprehensive Independent + Dual-Algorithm Tests ---------- */

static bool verifyBothAgainstIndependentExpected(const int32_t *scores,
                                                 const int64_t *expectedMedian2,
                                                 int len) {
    MedianEngine engine;
    if (initMedianEngine(&engine, len > 0 ? len : 8, true) != STATUS_OK) {
        return false;
    }

    int64_t *baselineMed2 = NULL;
    if (len > 0) {
        baselineMed2 = (int64_t *)malloc((size_t)len * sizeof(int64_t));
        if (baselineMed2 == NULL) {
            freeMedianEngine(&engine);
            return false;
        }
    }

    if (runBaseline(scores, len, baselineMed2) != STATUS_OK) {
        free(baselineMed2);
        freeMedianEngine(&engine);
        return false;
    }

    bool ok = true;
    for (int i = 0; i < len; i++) {
        StatusCode rc = insertScore(&engine, scores[i]);
        int64_t heapMed2 = 0;
        StatusCode medRc = getMedian(&engine, &heapMed2);
        bool invOk = validateEngine(&engine, i + 1, true);

        if (rc != STATUS_OK ||
            medRc != STATUS_OK ||
            !invOk ||
            getScoreCount(&engine) != i + 1 ||
            heapMed2 != expectedMedian2[i] ||
            engine.medianHistory[i] != expectedMedian2[i] ||
            baselineMed2[i] != expectedMedian2[i] ||
            heapMed2 != baselineMed2[i]) {
            ok = false;
            break;
        }
    }

    free(baselineMed2);
    freeMedianEngine(&engine);
    return ok;
}

static bool testPhase7EdgeSequences(void) {
    /* Two scores */
    const int32_t sTwo[] = {5, 2};
    const int64_t eTwo[] = {10, 7};
    if (!verifyBothAgainstIndependentExpected(sTwo, eTwo, 2)) return false;

    /* Odd count */
    const int32_t sOdd[] = {3, 9, 1};
    const int64_t eOdd[] = {6, 12, 6};
    if (!verifyBothAgainstIndependentExpected(sOdd, eOdd, 3)) return false;

    /* Even count */
    const int32_t sEven[] = {10, 4, 8, 2};
    const int64_t eEven[] = {20, 14, 16, 12};
    if (!verifyBothAgainstIndependentExpected(sEven, eEven, 4)) return false;

    /* Duplicate scores */
    const int32_t sDup[] = {4, 2, 4, 9, 4};
    const int64_t eDup[] = {8, 6, 8, 8, 8};
    if (!verifyBothAgainstIndependentExpected(sDup, eDup, 5)) return false;

    /* All-negative values */
    const int32_t sAllNeg[] = {-100, -50, -75, -25, -1};
    const int64_t eAllNeg[] = {-200, -150, -150, -125, -100};
    if (!verifyBothAgainstIndependentExpected(sAllNeg, eAllNeg, 5)) return false;

    /* Zero values & zero crossings */
    const int32_t sZero1[] = {0, 0, 0};
    const int64_t eZero1[] = {0, 0, 0};
    const int32_t sZero2[] = {-5, 0, 5};
    const int64_t eZero2[] = {-10, -5, 0};
    if (!verifyBothAgainstIndependentExpected(sZero1, eZero1, 3)) return false;
    if (!verifyBothAgainstIndependentExpected(sZero2, eZero2, 3)) return false;

    /* Alternating high and low values */
    const int32_t sAlt[] = {1000000, -1000000, 999999, -999999, 500, -500};
    const int64_t eAlt[] = {2000000, 0, 1999998, 0, 1000, 0};
    if (!verifyBothAgainstIndependentExpected(sAlt, eAlt, 6)) return false;

    /* INT32_MIN cluster & INT32_MAX cluster */
    const int32_t sMin[] = {INT32_MIN, INT32_MIN, INT32_MIN + 1};
    const int64_t eMin[] = {-4294967296LL, -4294967296LL, -4294967296LL};
    const int32_t sMax[] = {INT32_MAX, INT32_MAX, INT32_MAX - 1};
    const int64_t eMax[] = {4294967294LL, 4294967294LL, 4294967294LL};
    if (!verifyBothAgainstIndependentExpected(sMin, eMin, 3)) return false;
    if (!verifyBothAgainstIndependentExpected(sMax, eMax, 3)) return false;

    /* Fractional negative -0.5 */
    const int32_t sNegHalf[] = {-1, 0};
    const int64_t eNegHalf[] = {-2, -1};
    if (!verifyBothAgainstIndependentExpected(sNegHalf, eNegHalf, 2)) return false;

    return true;
}

static bool testPhase7InvalidReplayParity(void) {
    MedianEngine engine;
    ReplaySummary summary;
    if (initMedianEngine(&engine, 32, true) != STATUS_OK) {
        return false;
    }

    if (readReplayFile(&engine, "data/invalid_replay.txt", &summary, false) != STATUS_OK) {
        freeMedianEngine(&engine);
        return false;
    }

    /* Valid entries in data/invalid_replay.txt are [12, -5, 0] -> medians [12, 3.5, 0]. */
    const int32_t validOnly[3] = {12, -5, 0};
    const int64_t expectedM2[3] = {24, 7, 0};
    int64_t baseM2[3] = {0};

    bool ok = (summary.totalLines == 12 &&
               summary.insertedCount == 3 &&
               summary.totalSkipped == 9 &&
               getScoreCount(&engine) == 3 &&
               runBaseline(validOnly, 3, baseM2) == STATUS_OK &&
               validateEngine(&engine, 3, true));

    for (int i = 0; ok && i < 3; i++) {
        if (engine.medianHistory[i] != expectedM2[i] ||
            baseM2[i] != expectedM2[i]) {
            ok = false;
        }
    }

    freeMedianEngine(&engine);
    return ok;
}

static bool testPhase7Scale100kSummary(bool fullVerify) {
    MedianEngine engine;
    if (initMedianEngine(&engine, MAX_SCORE_CAPACITY, false) != STATUS_OK) {
        return false;
    }

    int32_t *scores = (int32_t *)malloc((size_t)MAX_SCORE_CAPACITY * sizeof(int32_t));
    if (scores == NULL) {
        freeMedianEngine(&engine);
        return false;
    }

    int mismatchCount = 0;
    int invariantFailures = 0;

    for (int i = 0; i < MAX_SCORE_CAPACITY; i++) {
        scores[i] = i + 1;
        if (insertScore(&engine, scores[i]) != STATUS_OK) {
            invariantFailures++;
            break;
        }

        /* Independent analytical expected median2 for [1..i+1] is (i + 2). */
        int64_t analyticalExpectedM2 = (int64_t)(i + 2);
        if (engine.medianHistory[i] != analyticalExpectedM2) {
            mismatchCount++;
        }

        /* Checkpoint invariant validation every 1,000 insertions + final element. */
        if (((i + 1) % 1000 == 0 || i == MAX_SCORE_CAPACITY - 1) &&
            !validateEngine(&engine, i + 1, true)) {
            invariantFailures++;
        }
    }

    int baselineMismatches = 0;
    if (fullVerify) {
        int64_t *baseM2 = (int64_t *)malloc((size_t)MAX_SCORE_CAPACITY * sizeof(int64_t));
        if (baseM2 == NULL) {
            free(scores);
            freeMedianEngine(&engine);
            return false;
        }
        if (runBaseline(scores, MAX_SCORE_CAPACITY, baseM2) == STATUS_OK) {
            for (int i = 0; i < MAX_SCORE_CAPACITY; i++) {
                if (engine.medianHistory[i] != baseM2[i]) {
                    baselineMismatches++;
                }
            }
        } else {
            baselineMismatches = -1;
        }
        free(baseM2);
    }

    char finalMedStr[64];
    int64_t finalMed2 = 0;
    StatusCode finalRc = getMedian(&engine, &finalMed2);
    formatMedian(finalMed2, finalRc == STATUS_OK, finalMedStr, sizeof(finalMedStr));

    printf("\n--- 100,000-Score Scale Summary ---\n");
    printf("  Insertions checked     : %d\n", getScoreCount(&engine));
    printf("  Analytical mismatches  : %d\n", mismatchCount);
    printf("  Invariant failures     : %d\n", invariantFailures);
    if (fullVerify) {
        printf("  Baseline 100k compare  : exhaustive (%d mismatches)\n", baselineMismatches);
    } else {
        printf("  Baseline 100k compare  : NOT RUN (pass --full-verify for exhaustive 100k baseline)\n");
    }
    printf("  Final median           : %s\n", finalMedStr);

    bool ok = (getScoreCount(&engine) == MAX_SCORE_CAPACITY &&
               mismatchCount == 0 &&
               invariantFailures == 0 &&
               baselineMismatches == 0 &&
               finalMed2 == 100001LL);

    free(scores);
    freeMedianEngine(&engine);
    return ok;
}

static bool testPhase7InternalValidationFaultInjection(void) {
    /* 1. Heap-level validation must reject NULL, type mismatch, bounds, and broken parent-child order. */
    if (validateHeap(NULL) || maxHeapValidate(NULL) || minHeapValidate(NULL)) {
        return false;
    }

    MaxHeap maxH;
    MinHeap minH;
    if (maxHeapInit(&maxH, 8) != STATUS_OK || minHeapInit(&minH, 8) != STATUS_OK) {
        maxHeapFree(&maxH);
        minHeapFree(&minH);
        return false;
    }

    maxHeapInsert(&maxH, 10);
    maxHeapInsert(&maxH, 20);
    maxHeapInsert(&maxH, 5);
    minHeapInsert(&minH, 30);
    minHeapInsert(&minH, 40);
    minHeapInsert(&minH, 50);

    if (maxHeapValidate(&minH) || minHeapValidate(&maxH)) {
        maxHeapFree(&maxH);
        minHeapFree(&minH);
        return false;
    }

    /* Break left-child and right-child order in Max-Heap. */
    maxH.data[0] = 1;
    if (maxHeapValidate(&maxH)) {
        maxHeapFree(&maxH);
        minHeapFree(&minH);
        return false;
    }
    maxH.data[0] = 20;
    maxH.data[2] = 99;
    if (maxHeapValidate(&maxH)) {
        maxHeapFree(&maxH);
        minHeapFree(&minH);
        return false;
    }

    /* Break Min-Heap order and size bounds. */
    minH.data[2] = 10;
    if (minHeapValidate(&minH)) {
        maxHeapFree(&maxH);
        minHeapFree(&minH);
        return false;
    }
    minH.data[2] = 50;
    minH.size = minH.capacity + 1;
    if (validateHeap(&minH)) {
        maxHeapFree(&maxH);
        minHeapFree(&minH);
        return false;
    }
    minH.size = -1;
    if (validateHeap(&minH)) {
        maxHeapFree(&maxH);
        minHeapFree(&minH);
        return false;
    }
    maxHeapFree(&maxH);
    minHeapFree(&minH);

    /* 2. Engine-level invariant checks must catch every corrupted invariant. */
    if (validateEngine(NULL, 0, false)) {
        return false;
    }

    MedianEngine engine;
    if (initMedianEngine(&engine, 16, false) != STATUS_OK) {
        return false;
    }
    const int32_t seed[4] = {10, 20, 30, 40};
    for (int i = 0; i < 4; i++) {
        if (insertScore(&engine, seed[i]) != STATUS_OK) {
            freeMedianEngine(&engine);
            return false;
        }
    }
    if (!validateEngine(&engine, 4, false)) {
        freeMedianEngine(&engine);
        return false;
    }

    /* Count mismatch */
    engine.count = 3;
    if (validateEngine(&engine, 4, false)) {
        freeMedianEngine(&engine);
        return false;
    }
    engine.count = 4;

    /* History count mismatch */
    engine.historyCount = 2;
    if (validateEngine(&engine, 4, false)) {
        freeMedianEngine(&engine);
        return false;
    }
    engine.historyCount = 4;

    /* Partition violation: lowerRoot > upperRoot while both heaps remain individually valid */
    engine.lowerHeap.data[0] = 35;
    engine.lowerHeap.data[1] = 10;
    engine.upperHeap.data[0] = 25;
    engine.upperHeap.data[1] = 40;
    if (validateEngine(&engine, 4, false)) {
        freeMedianEngine(&engine);
        return false;
    }

    /* Restore valid partition, then break lowerHeap Max-Heap invariant */
    engine.lowerHeap.data[0] = 20;
    engine.lowerHeap.data[1] = 25;
    engine.upperHeap.data[0] = 30;
    engine.upperHeap.data[1] = 40;
    if (validateEngine(&engine, 4, false)) {
        freeMedianEngine(&engine);
        return false;
    }
    engine.lowerHeap.data[1] = 10;

    /* Break upperHeap Min-Heap invariant */
    engine.upperHeap.data[1] = 25;
    if (validateEngine(&engine, 4, false)) {
        freeMedianEngine(&engine);
        return false;
    }
    engine.upperHeap.data[1] = 40;

    /* Break size invariant: upperSize > lowerSize */
    minHeapInsert(&engine.upperHeap, 50);
    engine.count = 5;
    engine.historyCount = 5;
    if (validateEngine(&engine, 5, false)) {
        freeMedianEngine(&engine);
        return false;
    }

    /* Break size invariant: lowerSize > upperSize + 1 */
    resetEngine(&engine);
    maxHeapInsert(&engine.lowerHeap, 30);
    maxHeapInsert(&engine.lowerHeap, 20);
    maxHeapInsert(&engine.lowerHeap, 10);
    minHeapInsert(&engine.upperHeap, 40);
    engine.count = 4;
    engine.historyCount = 4;
    if (validateEngine(&engine, 4, false)) {
        freeMedianEngine(&engine);
        return false;
    }

    freeMedianEngine(&engine);

    /* 3. Baseline comparison must detect and pinpoint any single-step mismatch. */
    const int32_t scores[4] = {5, 1, 9, 3};
    const int64_t heapM2[4] = {10, 6, 10, 8};
    const int64_t baseM2[4] = {10, 6, 99, 8};
    int mismatchStep = 0;
    if (compareMedianHistories(scores, heapM2, baseM2, 4, &mismatchStep, false) ||
        mismatchStep != 3) {
        return false;
    }

    return true;
}

static bool testPhase7DualAlgorithmAdversarialAndRandom(void) {
    /* Sawtooth extreme oscillation and repeated pivot crossings. */
    const int32_t sawtooth[10] = {0, INT32_MAX, INT32_MIN, 0, INT32_MAX, INT32_MIN, -1, 1, 0, 0};
    const int32_t pivotCross[12] = {50, 10, 90, 50, 50, 20, 80, 50, 50, 50, 1, 99};

    if (!verifySequenceHeapVsBaseline(sawtooth, 10) ||
        !verifySequenceHeapVsBaseline(pivotCross, 12)) {
        return false;
    }

    /* 2,500 deterministic pseudo-random scores across full 32-bit range with duplicates. */
    const int count = 2500;
    int32_t *scores = (int32_t *)malloc((size_t)count * sizeof(int32_t));
    if (scores == NULL) {
        return false;
    }

    uint32_t state = 0x9E3779B9U;
    for (int i = 0; i < count; i++) {
        state = state * 1664525U + 1013904223U;
        if (i % 17 == 0) {
            scores[i] = 0;
        } else if (i % 31 == 0) {
            scores[i] = INT32_MIN;
        } else if (i % 37 == 0) {
            scores[i] = INT32_MAX;
        } else {
            scores[i] = (int32_t)state;
        }
    }

    bool ok = verifySequenceHeapVsBaseline(scores, count);
    free(scores);
    return ok;
}

static bool testPhase7Scale100kDecreasingAndPatterned(void) {
    MedianEngine engine;
    if (initMedianEngine(&engine, MAX_SCORE_CAPACITY, false) != STATUS_OK) {
        return false;
    }

    /* 1. Decreasing 100,000 -> 1: analytical median2 at 0-based index i is 200001 - (i + 1). */
    for (int i = 0; i < MAX_SCORE_CAPACITY; i++) {
        int32_t val = (int32_t)(MAX_SCORE_CAPACITY - i);
        if (insertScore(&engine, val) != STATUS_OK) {
            freeMedianEngine(&engine);
            return false;
        }
        int64_t expectedM2 = 200001LL - (int64_t)(i + 1);
        if (engine.medianHistory[i] != expectedM2) {
            freeMedianEngine(&engine);
            return false;
        }
        if (((i + 1) % 1000 == 0 || i == MAX_SCORE_CAPACITY - 1) &&
            !validateEngine(&engine, i + 1, true)) {
            freeMedianEngine(&engine);
            return false;
        }
    }
    if (insertScore(&engine, 0) != STATUS_ERR_FULL ||
        getScoreCount(&engine) != MAX_SCORE_CAPACITY) {
        freeMedianEngine(&engine);
        return false;
    }

    /* 2. Reset and run 100,000 patterned extreme/duplicate scores: [INT32_MIN, INT32_MAX, 0, 0]... */
    if (resetEngine(&engine) != STATUS_OK) {
        freeMedianEngine(&engine);
        return false;
    }
    const int32_t cycle[4] = {INT32_MIN, INT32_MAX, 0, 0};
    for (int i = 0; i < MAX_SCORE_CAPACITY; i++) {
        if (insertScore(&engine, cycle[i % 4]) != STATUS_OK) {
            freeMedianEngine(&engine);
            return false;
        }
        int64_t expectedM2 = 0LL;
        if (i == 0) {
            expectedM2 = 2LL * (int64_t)INT32_MIN;
        } else if (i == 1) {
            expectedM2 = -1LL;
        }
        if (engine.medianHistory[i] != expectedM2) {
            freeMedianEngine(&engine);
            return false;
        }
        if (((i + 1) % 1000 == 0 || i == MAX_SCORE_CAPACITY - 1) &&
            !validateEngine(&engine, i + 1, true)) {
            freeMedianEngine(&engine);
            return false;
        }
    }

    freeMedianEngine(&engine);
    return true;
}

static bool testPhase7EndToEndPipelineAndBoundaries(void) {
    /* 1. Capacity = 1 lifecycle + reset + overflow rejection. */
    MedianEngine cap1;
    int64_t med2 = 0;
    if (initMedianEngine(&cap1, 1, true) != STATUS_OK) {
        return false;
    }
    if (insertScore(&cap1, -99) != STATUS_OK ||
        insertScore(&cap1, 100) != STATUS_ERR_FULL ||
        getScoreCount(&cap1) != 1 ||
        getMedian(&cap1, &med2) != STATUS_OK ||
        med2 != -198 ||
        !validateEngine(&cap1, 1, true) ||
        resetEngine(&cap1) != STATUS_OK ||
        insertScore(&cap1, 77) != STATUS_OK ||
        getMedian(&cap1, &med2) != STATUS_OK ||
        med2 != 154) {
        freeMedianEngine(&cap1);
        return false;
    }
    freeMedianEngine(&cap1);

    /* 2. parseScoreLine allowQuit behavior & long-line recovery in replay/manual streams. */
    int32_t parsed = 0;
    char reason[128];
    if (parseScoreLine("quit", true, &parsed, reason, sizeof(reason)) != PARSE_QUIT ||
        parseScoreLine("QUIT", true, &parsed, reason, sizeof(reason)) != PARSE_QUIT ||
        parseScoreLine("quit", false, &parsed, reason, sizeof(reason)) != PARSE_INVALID_FORMAT ||
        parseScoreLine("quitting", true, &parsed, reason, sizeof(reason)) != PARSE_INVALID_FORMAT) {
        return false;
    }

    const char *longPath = "output/test_long_line_tmp.txt";
    FILE *wf = fopen(longPath, "w");
    if (wf == NULL) {
        return false;
    }
    fprintf(wf, "10\n");
    for (int i = 0; i < 300; i++) {
        fputc('9', wf);
    }
    fputc('\n', wf);
    fprintf(wf, "20\nq\n");
    fclose(wf);

    MedianEngine streamEng;
    if (initMedianEngine(&streamEng, 16, true) != STATUS_OK) {
        remove(longPath);
        return false;
    }
    ReplaySummary sum;
    StatusCode repRc = readReplayFile(&streamEng, longPath, &sum, false);
    if (repRc != STATUS_OK || sum.totalLines != 4 || sum.insertedCount != 2 ||
        sum.skippedInvalid != 2 || getScoreCount(&streamEng) != 2 ||
        streamEng.medianHistory[1] != 30) {
        remove(longPath);
        freeMedianEngine(&streamEng);
        return false;
    }

    resetEngine(&streamEng);
    FILE *rf = fopen(longPath, "r");
    if (rf == NULL) {
        remove(longPath);
        freeMedianEngine(&streamEng);
        return false;
    }
    StatusCode manRc = readManualInputFromStream(&streamEng, rf, false);
    fclose(rf);
    remove(longPath);
    if (manRc != STATUS_OK || getScoreCount(&streamEng) != 2 ||
        streamEng.medianHistory[1] != 30) {
        freeMedianEngine(&streamEng);
        return false;
    }
    freeMedianEngine(&streamEng);

    /* 3. End-to-end replay -> baseline parity -> CSV export -> content verification. */
    MedianEngine e2e;
    if (initMedianEngine(&e2e, 32, true) != STATUS_OK) {
        return false;
    }
    if (readReplayFile(&e2e, "data/extreme_values.txt", &sum, false) != STATUS_OK ||
        sum.insertedCount != 5 || !validateEngine(&e2e, 5, true)) {
        freeMedianEngine(&e2e);
        return false;
    }

    int64_t baseM2[5] = {0};
    int mismatchStep = 0;
    if (runBaseline(e2e.scores, e2e.count, baseM2) != STATUS_OK ||
        !compareMedianHistories(e2e.scores, e2e.medianHistory, baseM2, e2e.count, &mismatchStep, true)) {
        freeMedianEngine(&e2e);
        return false;
    }

    const char *inCsv = "output/test_p7_e2e_in_tmp.csv";
    const char *medCsv = "output/test_p7_e2e_med_tmp.csv";
    if (exportScoreboardCSVs(&e2e, inCsv, medCsv) != STATUS_OK) {
        remove(inCsv);
        remove(medCsv);
        freeMedianEngine(&e2e);
        return false;
    }

    char csvBuf[1024];
    const char *expectedMedCsv =
        "Insertion,Score,Count,Median\n"
        "1,-2147483648,1,-2147483648\n"
        "2,2147483647,2,-0.5\n"
        "3,0,3,0\n"
        "4,-2147483648,4,-1073741824\n"
        "5,2147483647,5,0\n";
    bool ok = readWholeFileIntoBuffer(medCsv, csvBuf, sizeof(csvBuf)) &&
              strcmp(csvBuf, expectedMedCsv) == 0;
    remove(inCsv);
    remove(medCsv);
    freeMedianEngine(&e2e);
    return ok;
}

/* ---------- Phase 8: Performance Benchmarking Tests ---------- */

static bool testPhase8DatasetGeneration(void) {
    const int count = 200;
    int32_t bufA[200];
    int32_t bufB[200];

    if (generateBenchmarkDataset(DATASET_RANDOM_SIGNED, count, BENCHMARK_DEFAULT_SEED, NULL) != STATUS_ERR_NULL ||
        generateBenchmarkDataset(DATASET_RANDOM_SIGNED, -1, BENCHMARK_DEFAULT_SEED, bufA) != STATUS_ERR_INVALID ||
        generateBenchmarkDataset(DATASET_COUNT, count, BENCHMARK_DEFAULT_SEED, bufA) != STATUS_ERR_INVALID) {
        return false;
    }

    for (int d = 0; d < DATASET_COUNT; d++) {
        BenchmarkDatasetType type = (BenchmarkDatasetType)d;
        if (generateBenchmarkDataset(type, count, BENCHMARK_DEFAULT_SEED, bufA) != STATUS_OK ||
            generateBenchmarkDataset(type, count, BENCHMARK_DEFAULT_SEED, bufB) != STATUS_OK) {
            return false;
        }
        for (int i = 0; i < count; i++) {
            if (bufA[i] != bufB[i]) {
                return false;
            }
        }
    }

    /* Check Increasing & Decreasing monotonicity */
    if (generateBenchmarkDataset(DATASET_INCREASING, count, BENCHMARK_DEFAULT_SEED, bufA) != STATUS_OK ||
        generateBenchmarkDataset(DATASET_DECREASING, count, BENCHMARK_DEFAULT_SEED, bufB) != STATUS_OK) {
        return false;
    }
    for (int i = 1; i < count; i++) {
        if (bufA[i] <= bufA[i - 1] || bufB[i] >= bufB[i - 1]) {
            return false;
        }
    }

    /* Check Negative-heavy dominance */
    if (generateBenchmarkDataset(DATASET_NEGATIVE_HEAVY, count, BENCHMARK_DEFAULT_SEED, bufA) != STATUS_OK) {
        return false;
    }
    int negCount = 0;
    for (int i = 0; i < count; i++) {
        if (bufA[i] < 0) {
            negCount++;
        }
    }
    if (negCount < (count * 8) / 10) {
        return false;
    }

    /* Check Mixed Extremes presence of INT32_MIN and INT32_MAX */
    if (generateBenchmarkDataset(DATASET_MIXED_EXTREMES, count, BENCHMARK_DEFAULT_SEED, bufA) != STATUS_OK) {
        return false;
    }
    bool sawMin = false;
    bool sawMax = false;
    for (int i = 0; i < count; i++) {
        if (bufA[i] == INT32_MIN) sawMin = true;
        if (bufA[i] == INT32_MAX) sawMax = true;
    }
    return sawMin && sawMax;
}

static bool testPhase8PrerequisitesAndTimer(void) {
    if (verifyBenchmarkPrerequisites() != STATUS_OK) {
        return false;
    }
    double t1 = getHighResTimeSeconds();
    double t2 = getHighResTimeSeconds();
    return (t1 >= 0.0 && t2 >= t1);
}

static bool testPhase8BenchmarkCaseAndCsv(void) {
    BenchmarkTrialResult results[3];
    if (runSingleBenchmarkCase(200,
                               DATASET_MIXED_EXTREMES,
                               2,
                               BENCHMARK_DEFAULT_SEED,
                               0.0,
                               results,
                               false) != STATUS_OK) {
        return false;
    }

    for (int i = 0; i < 2; i++) {
        if (results[i].inputSize != 200 ||
            results[i].datasetType != DATASET_MIXED_EXTREMES ||
            results[i].trialNumber != i + 1 ||
            !results[i].hasOptimizedTime ||
            !results[i].hasBaselineTime ||
            !results[i].hasAvgOptimizedTime ||
            !results[i].hasAvgBaselineTime ||
            results[i].correctness != BENCH_CORRECT_VERIFIED ||
            results[i].completion != BENCH_COMPLETE) {
            return false;
        }
    }

    /* Verify incomplete rows export empty BaselineRuntimeSec and Speedup fields (no fabricated values). */
    memset(&results[2], 0, sizeof(results[2]));
    results[2].inputSize = 100000;
    results[2].datasetType = DATASET_RANDOM_SIGNED;
    results[2].trialNumber = 1;
    results[2].optimizedTimeSec = 0.025;
    results[2].hasOptimizedTime = true;
    results[2].avgOptimizedTimeSec = 0.025;
    results[2].hasAvgOptimizedTime = true;
    results[2].hasBaselineTime = false;
    results[2].hasAvgBaselineTime = false;
    results[2].hasSpeedup = false;
    results[2].correctness = BENCH_CORRECT_NOT_VERIFIED;
    results[2].completion = BENCH_INCOMPLETE_TIMEOUT;
    snprintf(results[2].note, sizeof(results[2].note), "Timed out at 1000/100000");

    const char *tmpCsv = "output/test_phase8_bench_tmp.csv";
    if (exportBenchmarkResultsCSV(results, 3, tmpCsv) != STATUS_OK) {
        remove(tmpCsv);
        return false;
    }

    char buf[2048];
    bool ok = readWholeFileIntoBuffer(tmpCsv, buf, sizeof(buf)) &&
              strstr(buf, "input_size,dataset_type,baseline_time,optimized_time,speedup\n") != NULL &&
              strstr(buf, "200,mixed_extremes,") != NULL &&
              strstr(buf, "100000,random_signed,,0.025000000,\n") != NULL;
    remove(tmpCsv);
    return ok;
}

/* ---------- Phase 9: Data Export & Integration Tests ---------- */

static int countCsvLines(const char *csvText) {
    int lines = 0;
    for (const char *p = csvText; *p != '\0'; p++) {
        if (*p == '\n') {
            lines++;
        }
    }
    return lines;
}

static bool testPhase9MedianHistoryAndInputScoresCsv(void) {
    MedianEngine engine;
    if (initMedianEngine(&engine, 32, true) != STATUS_OK) {
        return false;
    }

    const char *inPath = "output/test_p9_input_scores_tmp.csv";
    const char *histPath = "output/test_p9_median_history_tmp.csv";
    const char *runPath = "output/test_p9_running_medians_tmp.csv";
    char buf[2048];

    /* 1. Empty engine exports header-only CSVs (1 line, 0 data rows). */
    if (exportScoreboardCSVs(&engine, inPath, runPath) != STATUS_OK ||
        exportMedianHistoryCSV(&engine, histPath) != STATUS_OK) {
        remove(inPath);
        remove(histPath);
        remove(runPath);
        freeMedianEngine(&engine);
        return false;
    }
    bool emptyOk = readWholeFileIntoBuffer(inPath, buf, sizeof(buf)) &&
                   strcmp(buf, "insertion_number,score\n") == 0 &&
                   countCsvLines(buf) == 1 &&
                   readWholeFileIntoBuffer(histPath, buf, sizeof(buf)) &&
                   strcmp(buf, "insertion_number,incoming_score,running_median,total_count\n") == 0 &&
                   countCsvLines(buf) == 1 &&
                   readWholeFileIntoBuffer(runPath, buf, sizeof(buf)) &&
                   strcmp(buf, "Insertion,Score,Count,Median\n") == 0;
    remove(inPath);
    remove(histPath);
    remove(runPath);
    if (!emptyOk) {
        freeMedianEngine(&engine);
        return false;
    }

    /* 2. Replay -> export -> verify headers, exact fractional medians, ordering & row counts. */
    ReplaySummary sum;
    if (readReplayFile(&engine, "data/valid_replay.txt", &sum, false) != STATUS_OK ||
        exportScoreboardCSVs(&engine, inPath, runPath) != STATUS_OK ||
        exportMedianHistoryCSV(&engine, histPath) != STATUS_OK) {
        remove(inPath);
        remove(histPath);
        remove(runPath);
        freeMedianEngine(&engine);
        return false;
    }

    const char *expInput =
        "insertion_number,score\n"
        "1,12\n"
        "2,-5\n"
        "3,12\n"
        "4,0\n"
        "5,-100\n"
        "6,999999\n"
        "7,12\n"
        "8,-5\n";
    const char *expHistory =
        "insertion_number,incoming_score,running_median,total_count\n"
        "1,12,12,1\n"
        "2,-5,3.5,2\n"
        "3,12,12,3\n"
        "4,0,6,4\n"
        "5,-100,0,5\n"
        "6,999999,6,6\n"
        "7,12,12,7\n"
        "8,-5,6,8\n";

    bool validOk = readWholeFileIntoBuffer(inPath, buf, sizeof(buf)) &&
                   countCsvLines(buf) == 9 &&
                   strcmp(buf, expInput) == 0 &&
                   readWholeFileIntoBuffer(histPath, buf, sizeof(buf)) &&
                   countCsvLines(buf) == 9 &&
                   strcmp(buf, expHistory) == 0 &&
                   readWholeFileIntoBuffer(runPath, buf, sizeof(buf)) &&
                   countCsvLines(buf) == 9 &&
                   strncmp(buf, "Insertion,Score,Count,Median\n", 29) == 0;
    remove(inPath);
    remove(histPath);
    remove(runPath);
    if (!validOk) {
        freeMedianEngine(&engine);
        return false;
    }

    /* 3. Signed 32-bit extremes & -0.5 fractional precision + error checks. */
    resetEngine(&engine);
    insertScore(&engine, INT32_MIN);
    insertScore(&engine, INT32_MAX);
    bool extOk = (exportMedianHistoryCSV(&engine, histPath) == STATUS_OK) &&
                 readWholeFileIntoBuffer(histPath, buf, sizeof(buf)) &&
                 strcmp(buf,
                        "insertion_number,incoming_score,running_median,total_count\n"
                        "1,-2147483648,-2147483648,1\n"
                        "2,2147483647,-0.5,2\n") == 0;
    remove(histPath);

    bool errOk = (exportMedianHistoryCSV(NULL, histPath) == STATUS_ERR_NULL &&
                  exportMedianHistoryCSV(&engine, NULL) == STATUS_ERR_NULL &&
                  exportMedianHistoryCSV(&engine, "") == STATUS_ERR_NULL &&
                  exportMedianHistoryCSV(&engine, "nonexistent_dir_xyz/bad.csv") == STATUS_ERR_IO);

    freeMedianEngine(&engine);
    return extOk && errOk;
}

static bool testPhase9BenchmarkCsvIntegration(void) {
    BenchmarkTrialResult rows[5];
    if (runSingleBenchmarkCase(100, DATASET_INCREASING, 2, BENCHMARK_DEFAULT_SEED, 0.0, &rows[0], false) != STATUS_OK ||
        runSingleBenchmarkCase(200, DATASET_DECREASING, 2, BENCHMARK_DEFAULT_SEED, 0.0, &rows[2], false) != STATUS_OK) {
        return false;
    }

    /* Append an incomplete trial for a 3rd group to test empty baseline/speedup fields. */
    memset(&rows[4], 0, sizeof(rows[4]));
    rows[4].inputSize = 100000;
    rows[4].datasetType = DATASET_NEGATIVE_HEAVY;
    rows[4].trialNumber = 1;
    rows[4].optimizedTimeSec = 0.015;
    rows[4].hasOptimizedTime = true;
    rows[4].correctness = BENCH_CORRECT_NOT_VERIFIED;
    rows[4].completion = BENCH_INCOMPLETE_INTERRUPTED;

    const char *csvPath = "output/test_p9_bench_tmp.csv";
    if (exportBenchmarkResultsCSV(rows, 5, csvPath) != STATUS_OK) {
        remove(csvPath);
        return false;
    }

    char buf[2048];
    bool ok = readWholeFileIntoBuffer(csvPath, buf, sizeof(buf)) &&
              countCsvLines(buf) == 4 &&
              strncmp(buf, "input_size,dataset_type,baseline_time,optimized_time,speedup\n", 59) == 0 &&
              strstr(buf, "100,increasing,") != NULL &&
              strstr(buf, "200,decreasing,") != NULL &&
              strstr(buf, "100000,negative_heavy,,0.015000000,\n") != NULL;
    remove(csvPath);

    bool errOk = (exportBenchmarkResultsCSV(rows, 1, NULL) == STATUS_ERR_NULL &&
                  exportBenchmarkResultsCSV(rows, 1, "") == STATUS_ERR_NULL &&
                  exportBenchmarkResultsCSV(NULL, 1, csvPath) == STATUS_ERR_NULL &&
                  exportBenchmarkResultsCSV(rows, 1, "nonexistent_dir_xyz/bad.csv") == STATUS_ERR_IO);

    return ok && errOk;
}

int main(int argc, char **argv) {
    bool fullVerify = false;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--full-verify") == 0) {
            fullVerify = true;
        }
    }
    printf("=== Phase 2: Manual Binary Heap Tests ===\n");
    reportTest("Max-Heap [5, 1, 9, 3] root=9, remove=9, valid drain", testMaxHeapSample());
    reportTest("Min-Heap [5, 1, 9, 3] root=1, remove=1, valid drain", testMinHeapSample());
    reportTest("Max-Heap empty & single-element safety", testEmptyAndSingleHeap(true));
    reportTest("Min-Heap empty & single-element safety", testEmptyAndSingleHeap(false));
    reportTest("Max-Heap duplicates, negatives & INT32 extremes", testDuplicatesAndNegatives(true));
    reportTest("Min-Heap duplicates, negatives & INT32 extremes", testDuplicatesAndNegatives(false));
    reportTest("Max-Heap increasing sequence (1..50)", testMonotonicSequence(true, true));
    reportTest("Max-Heap decreasing sequence (50..1)", testMonotonicSequence(true, false));
    reportTest("Min-Heap increasing sequence (1..50)", testMonotonicSequence(false, true));
    reportTest("Min-Heap decreasing sequence (50..1)", testMonotonicSequence(false, false));
    reportTest("Max-Heap capacity limit & reuse after removal", testCapacityHandling(true));
    reportTest("Min-Heap capacity limit & reuse after removal", testCapacityHandling(false));

    printf("\n=== Phase 3: Two-Heap Median Engine Tests ===\n");
    reportTest("Test 9: Empty stream [] -> NO MEDIAN", testEmptyMedianEngine());

    {
        const int32_t s[] = {7};
        const int64_t m2[] = {14};
        const char *ms[] = {"7"};
        reportTest("Test 1: [7] -> [7]",
                   runMedianSequenceTest("Test 1: [7]", s, m2, ms, 1));
    }
    {
        const int32_t s[] = {5, 1, 9, 3};
        const int64_t m2[] = {10, 6, 10, 8};
        const char *ms[] = {"5", "3", "5", "4"};
        reportTest("Test 2: [5, 1, 9, 3] -> [5, 3, 5, 4]",
                   runMedianSequenceTest("Test 2: [5, 1, 9, 3]", s, m2, ms, 4));
    }
    {
        const int32_t s[] = {4, 4, 4, 4};
        const int64_t m2[] = {8, 8, 8, 8};
        const char *ms[] = {"4", "4", "4", "4"};
        reportTest("Test 3: [4, 4, 4, 4] -> [4, 4, 4, 4]",
                   runMedianSequenceTest("Test 3: [4, 4, 4, 4]", s, m2, ms, 4));
    }
    {
        const int32_t s[] = {-8, -2, -10};
        const int64_t m2[] = {-16, -10, -16};
        const char *ms[] = {"-8", "-5", "-8"};
        reportTest("Test 4: [-8, -2, -10] -> [-8, -5, -8]",
                   runMedianSequenceTest("Test 4: [-8, -2, -10]", s, m2, ms, 3));
    }
    {
        const int32_t s[] = {1, 2, 3, 4, 5, 6};
        const int64_t m2[] = {2, 3, 4, 5, 6, 7};
        const char *ms[] = {"1", "1.5", "2", "2.5", "3", "3.5"};
        reportTest("Test 5: [1, 2, 3, 4, 5, 6] -> [1, 1.5, 2, 2.5, 3, 3.5]",
                   runMedianSequenceTest("Test 5: [1..6]", s, m2, ms, 6));
    }
    {
        const int32_t s[] = {6, 5, 4, 3, 2, 1};
        const int64_t m2[] = {12, 11, 10, 9, 8, 7};
        const char *ms[] = {"6", "5.5", "5", "4.5", "4", "3.5"};
        reportTest("Test 6: [6, 5, 4, 3, 2, 1] -> [6, 5.5, 5, 4.5, 4, 3.5]",
                   runMedianSequenceTest("Test 6: [6..1]", s, m2, ms, 6));
    }
    {
        const int32_t s[] = {INT32_MIN, INT32_MAX};
        const int64_t m2[] = {-4294967296LL, -1LL};
        const char *ms[] = {"-2147483648", "-0.5"};
        reportTest("Test 7: [-2147483648, 2147483647] -> [-2147483648, -0.5]",
                   runMedianSequenceTest("Test 7: [INT32_MIN, INT32_MAX]", s, m2, ms, 2));
    }
    {
        const int32_t s[] = {12, -5, 12, 0, -100, 999999, 12, -5};
        const int64_t m2[] = {24, 7, 24, 12, 0, 12, 24, 12};
        const char *ms[] = {"12", "3.5", "12", "6", "0", "6", "12", "6"};
        reportTest("Test 8: [12, -5, 12, 0, -100, 999999, 12, -5] -> [12, 3.5, 12, 6, 0, 6, 12, 6]",
                   runMedianSequenceTest("Test 8: Unseen demo sequence", s, m2, ms, 8));
    }

    reportTest("Phase 3 Edge: Capacity overflow & reset reuse", testMedianCapacityAndReset());
    reportTest("Phase 3 Edge: Max capacity 100,000 + 100,001st rejection", testMedianMaxCapacity100k());
    reportTest("Phase 3 Edge: Invalid pointers, bounds & empty operations", testMedianInvalidOperations());

    printf("\n=== Phase 4: Input Manager Tests ===\n");
    reportTest("Input validation (32-bit bounds, decimals, text, blanks)", testInputValidationCases());
    reportTest("Mode 1: Manual entry stream [12,-5,12,bad,0,-100,999999,12,-5,q]", testManualStreamMode());
    reportTest("Mode 2: Replay file data/valid_replay.txt -> [12,3.5,12,6,0,6,12,6]", testReplayValidFile());
    reportTest("Mode 2: Missing, empty, single, invalid, and extreme replay files", testReplayEdgeFiles());
    reportTest("Mode 2: >100,000 lines replay (100,000 inserted, 5 rejected)", testReplayOver100kLimit());

    printf("\n=== Phase 5: Scoreboard Output & Median History Tests ===\n");
    reportTest("Empty history & single score [7] display/export safety", testHistoryAndDisplayEmptyAndSingle());
    reportTest("History & CSV export ([5,1,9,3], [4,4,4,4], negatives, fractional, INT32 extremes)", testHistorySequencesAndExportCorrectness());
    reportTest("Maximum capacity 100,000 history & CSV export", testHistoryMaxCapacity100kAndExport());
    reportTest("CSV export NULL, empty-path & invalid-directory error handling", testExportFileErrors());

    printf("\n=== Phase 6: Manual Merge Sort Baseline Tests ===\n");
    reportTest("Manual Merge Sort standalone (negatives, duplicates, INT32 extremes)", testManualMergeSortStandalone());
    reportTest("Per-insertion parity: Two-Heap vs Merge Sort on empty & Tests 1-8", testBaselineVsHeapMandatorySequences());
    reportTest("Per-insertion parity: Two-Heap vs Merge Sort on 1,000 LCG scores", testBaselineVsHeapDeterministic1000());
    reportTest("Baseline invalid arguments & boundary checks", testBaselineInvalidInputs());

    printf("\n=== Phase 7: Comprehensive Independent & Dual-Algorithm Tests ===\n");
    reportTest("Phase 7 Edge sequences (2-elem, odd/even, duplicates, all-neg, zero, alternating, INT32_MIN/MAX, -0.5)",
               testPhase7EdgeSequences());
    reportTest("Phase 7 Invalid replay lines parity & skip count integrity",
               testPhase7InvalidReplayParity());
    reportTest("Phase 7 100,000-score analytical + checkpoint invariant validation",
               testPhase7Scale100kSummary(fullVerify));
    reportTest("Phase 7 Internal validation fault injection (heap, engine, partition, mismatch pinpointing)",
               testPhase7InternalValidationFaultInjection());
    reportTest("Phase 7 Dual-algorithm adversarial & 2,500-score LCG parity",
               testPhase7DualAlgorithmAdversarialAndRandom());
    reportTest("Phase 7 100,000-score decreasing & patterned extreme scale validation",
               testPhase7Scale100kDecreasingAndPatterned());
    reportTest("Phase 7 End-to-end replay -> baseline -> CSV export & boundary recovery",
               testPhase7EndToEndPipelineAndBoundaries());

    printf("\n=== Phase 8: Performance Benchmarking Tests ===\n");
    reportTest("Phase 8 Deterministic dataset generation (all 6 types, bounds, reproducibility)",
               testPhase8DatasetGeneration());
    reportTest("Phase 8 Prerequisite correctness & high-resolution monotonic timer",
               testPhase8PrerequisitesAndTimer());
    reportTest("Phase 8 Trial execution, parity verification & honest CSV export",
               testPhase8BenchmarkCaseAndCsv());

    printf("\n=== Phase 9: Data Export & Integration Tests ===\n");
    reportTest("Phase 9 input_scores.csv, median_history.csv & running_medians.csv headers, values, counts & errors",
               testPhase9MedianHistoryAndInputScoresCsv());
    reportTest("Phase 9 benchmark_results.csv averaged rows, unavailable fields & error handling",
               testPhase9BenchmarkCsvIntegration());

    printf("\n=== Phase 11: Full Integration Self-Test ===\n");
    reportTest("Phase 11 Integrated dual-algorithm correctness runner (used by Menu Option 6)",
               runIntegratedCorrectnessTests());

    printf("\nSummary: %d / %d tests passed.\n", g_tests_passed, g_tests_run);
    return (g_tests_passed == g_tests_run) ? 0 : 1;
}
