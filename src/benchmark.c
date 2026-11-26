#include "benchmark.h"
#include "baseline.h"
#include "median_engine.h"
#include "validate.h"
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <time.h>
#endif

static const int g_defaultInputSizes[BENCHMARK_NUM_SIZES] = {
    1000, 5000, 10000, 50000, 100000
};

static volatile sig_atomic_t g_benchInterrupted = 0;

static void handleBenchSigint(int sig) {
    (void)sig;
    g_benchInterrupted = 1;
}

const char *benchmarkDatasetName(BenchmarkDatasetType type) {
    switch (type) {
        case DATASET_RANDOM_SIGNED:   return "random_signed";
        case DATASET_DUPLICATE_HEAVY: return "duplicate_heavy";
        case DATASET_INCREASING:      return "increasing";
        case DATASET_DECREASING:      return "decreasing";
        case DATASET_NEGATIVE_HEAVY:  return "negative_heavy";
        case DATASET_MIXED_EXTREMES:  return "mixed_extremes";
        default:                      return "unknown";
    }
}

const char *benchmarkCompletionName(BenchmarkCompletionStatus status) {
    switch (status) {
        case BENCH_COMPLETE:               return "COMPLETE";
        case BENCH_INCOMPLETE_TIMEOUT:     return "INCOMPLETE";
        case BENCH_INCOMPLETE_INTERRUPTED: return "INCOMPLETE";
        case BENCH_FAILED_ERROR:           return "INCOMPLETE";
        default:                           return "INCOMPLETE";
    }
}

const char *benchmarkCorrectnessName(BenchmarkCorrectnessStatus status) {
    switch (status) {
        case BENCH_CORRECT_VERIFIED:     return "PASS";
        case BENCH_CORRECT_FAILED:       return "FAIL";
        case BENCH_CORRECT_NOT_VERIFIED: return "NOT_VERIFIED";
        default:                         return "FAIL";
    }
}

BenchmarkConfig getDefaultBenchmarkConfig(void) {
    BenchmarkConfig cfg;
    cfg.inputSizes = g_defaultInputSizes;
    cfg.numInputSizes = BENCHMARK_NUM_SIZES;
    cfg.trials = BENCHMARK_DEFAULT_TRIALS;
    cfg.seed = BENCHMARK_DEFAULT_SEED;
    cfg.baselineTimeoutSec = 0.0;
    cfg.verbose = true;
    return cfg;
}

double getHighResTimeSeconds(void) {
#ifdef _WIN32
    static LARGE_INTEGER freq = {{0, 0}};
    if (freq.QuadPart == 0) {
        QueryPerformanceFrequency(&freq);
    }
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    if (freq.QuadPart <= 0) {
        return 0.0;
    }
    return (double)counter.QuadPart / (double)freq.QuadPart;
#else
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0) {
        return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
    }
    if (timespec_get(&ts, TIME_UTC) == TIME_UTC) {
        return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
    }
    return 0.0;
#endif
}

static uint32_t nextLcg(uint32_t *state) {
    *state = (*state) * 1664525U + 1013904223U;
    return *state;
}

StatusCode generateBenchmarkDataset(BenchmarkDatasetType type,
                                    int count,
                                    uint32_t seed,
                                    int32_t *outScores) {
    if (outScores == NULL) {
        return STATUS_ERR_NULL;
    }
    if (count < 0 || count > MAX_SCORE_CAPACITY || (int)type < 0 || type >= DATASET_COUNT) {
        return STATUS_ERR_INVALID;
    }
    if (count == 0) {
        return STATUS_OK;
    }

    static const int32_t dupPool[16] = {
        -1000000, -500, -10, -1, 0, 1, 5, 10,
        42, 100, 100, 500, 999, 10000, INT32_MIN, INT32_MAX
    };

    uint32_t state = seed ^ ((uint32_t)type * 0x9E3779B9U) ^ (uint32_t)count;
    if (state == 0U) {
        state = 0x12345678U;
    }

    for (int i = 0; i < count; i++) {
        uint32_t r = nextLcg(&state);
        switch (type) {
            case DATASET_RANDOM_SIGNED: {
                uint32_t hi = nextLcg(&state);
                uint32_t combined = (r & 0xFFFF0000U) | (hi >> 16);
                outScores[i] = (int32_t)combined;
                break;
            }
            case DATASET_DUPLICATE_HEAVY: {
                outScores[i] = dupPool[(r >> 24) & 15U];
                break;
            }
            case DATASET_INCREASING: {
                int32_t base = -(count / 2);
                outScores[i] = base + i;
                break;
            }
            case DATASET_DECREASING: {
                int32_t base = count / 2;
                outScores[i] = base - i;
                break;
            }
            case DATASET_NEGATIVE_HEAVY: {
                if (i % 10 == 0) {
                    outScores[i] = (int32_t)((r >> 16) & 0x7FFFU);
                } else {
                    uint32_t mag = (r >> 1) & 0x7FFFFFFFU;
                    if (mag == 0U) {
                        mag = 1U;
                    }
                    outScores[i] = -(int32_t)mag;
                }
                break;
            }
            case DATASET_MIXED_EXTREMES: {
                switch (i % 8) {
                    case 0: outScores[i] = INT32_MIN; break;
                    case 1: outScores[i] = INT32_MAX; break;
                    case 2: outScores[i] = INT32_MIN + 1; break;
                    case 3: outScores[i] = INT32_MAX - 1; break;
                    case 4: outScores[i] = 0; break;
                    case 5: outScores[i] = -1; break;
                    case 6: outScores[i] = 1; break;
                    default: outScores[i] = (int32_t)r; break;
                }
                break;
            }
            default:
                return STATUS_ERR_INVALID;
        }
    }

    return STATUS_OK;
}

StatusCode verifyBenchmarkPrerequisites(void) {
    /* Verify signed 32-bit extremes, negative half (-0.5), and fractional .5 precision. */
    const int32_t checkScores[4] = {INT32_MIN, INT32_MAX, 12, -5};
    const int64_t expectedExtM2[2] = {-4294967296LL, -1LL};
    const int64_t expectedFracM2[2] = {24LL, 7LL};

    MedianEngine engine;
    if (initMedianEngine(&engine, 8, true) != STATUS_OK) {
        return STATUS_ERR_ALLOC;
    }

    int64_t baseM2[2] = {0};
    for (int i = 0; i < 2; i++) {
        if (insertScore(&engine, checkScores[i]) != STATUS_OK ||
            engine.medianHistory[i] != expectedExtM2[i]) {
            freeMedianEngine(&engine);
            return STATUS_ERR_INVARIANT;
        }
    }
    if (runBaseline(checkScores, 2, baseM2) != STATUS_OK ||
        !compareMedianHistories(checkScores, engine.medianHistory, baseM2, 2, NULL, true)) {
        freeMedianEngine(&engine);
        return STATUS_ERR_INVARIANT;
    }

    char medStr[64];
    formatMedian(engine.medianHistory[1], true, medStr, sizeof(medStr));
    if (strcmp(medStr, "-0.5") != 0) {
        freeMedianEngine(&engine);
        return STATUS_ERR_INVARIANT;
    }

    if (resetEngine(&engine) != STATUS_OK) {
        freeMedianEngine(&engine);
        return STATUS_ERR_INVARIANT;
    }

    for (int i = 0; i < 2; i++) {
        if (insertScore(&engine, checkScores[2 + i]) != STATUS_OK ||
            engine.medianHistory[i] != expectedFracM2[i]) {
            freeMedianEngine(&engine);
            return STATUS_ERR_INVARIANT;
        }
    }
    if (runBaseline(&checkScores[2], 2, baseM2) != STATUS_OK ||
        !compareMedianHistories(&checkScores[2], engine.medianHistory, baseM2, 2, NULL, true)) {
        freeMedianEngine(&engine);
        return STATUS_ERR_INVARIANT;
    }

    formatMedian(engine.medianHistory[1], true, medStr, sizeof(medStr));
    if (strcmp(medStr, "3.5") != 0) {
        freeMedianEngine(&engine);
        return STATUS_ERR_INVARIANT;
    }

    freeMedianEngine(&engine);
    return STATUS_OK;
}

static void initTrialResult(BenchmarkTrialResult *res, int inputSize, BenchmarkDatasetType type, int trial) {
    memset(res, 0, sizeof(*res));
    res->inputSize = inputSize;
    res->datasetType = type;
    res->trialNumber = trial;
    res->correctness = BENCH_CORRECT_NOT_VERIFIED;
    res->completion = BENCH_FAILED_ERROR;
}

StatusCode runSingleBenchmarkCase(int inputSize,
                                  BenchmarkDatasetType datasetType,
                                  int trials,
                                  uint32_t seed,
                                  double baselineTimeoutSec,
                                  BenchmarkTrialResult *outResults,
                                  bool verbose) {
    if (outResults == NULL) {
        return STATUS_ERR_NULL;
    }
    if (inputSize <= 0 || inputSize > MAX_SCORE_CAPACITY || trials <= 0 ||
        (int)datasetType < 0 || datasetType >= DATASET_COUNT) {
        return STATUS_ERR_INVALID;
    }

    int32_t *scores = (int32_t *)malloc((size_t)inputSize * sizeof(int32_t));
    int64_t *baselineMed2 = (int64_t *)malloc((size_t)inputSize * sizeof(int64_t));
    int32_t *workArray = (int32_t *)malloc((size_t)inputSize * sizeof(int32_t));
    int32_t *tempBuffer = (int32_t *)malloc((size_t)inputSize * sizeof(int32_t));
    if (scores == NULL || baselineMed2 == NULL || workArray == NULL || tempBuffer == NULL) {
        free(scores);
        free(baselineMed2);
        free(workArray);
        free(tempBuffer);
        return STATUS_ERR_ALLOC;
    }

    StatusCode genRc = generateBenchmarkDataset(datasetType, inputSize, seed, scores);
    if (genRc != STATUS_OK) {
        free(scores);
        free(baselineMed2);
        free(workArray);
        free(tempBuffer);
        return genRc;
    }

    MedianEngine engine;
    if (initMedianEngine(&engine, inputSize, false) != STATUS_OK) {
        free(scores);
        free(baselineMed2);
        free(workArray);
        free(tempBuffer);
        return STATUS_ERR_ALLOC;
    }

    void (*prevHandler)(int) = signal(SIGINT, handleBenchSigint);

    double optSum = 0.0;
    int optCount = 0;
    double baseSum = 0.0;
    int baseCount = 0;

    for (int t = 0; t < trials; t++) {
        BenchmarkTrialResult *res = &outResults[t];
        initTrialResult(res, inputSize, datasetType, t + 1);

        /* 1. Reset and verify initial Two-Heap engine state before timing. */
        if (resetEngine(&engine) != STATUS_OK ||
            getScoreCount(&engine) != 0 ||
            maxHeapSize(&engine.lowerHeap) != 0 ||
            minHeapSize(&engine.upperHeap) != 0 ||
            !validateEngine(&engine, 0, true)) {
            snprintf(res->note, sizeof(res->note), "Engine reset/initial validation failed");
            res->correctness = BENCH_CORRECT_FAILED;
            res->completion = BENCH_FAILED_ERROR;
            continue;
        }

        /* 2. Timed Two-Heap incremental processing (only algorithm work inside timer). */
        StatusCode heapRc = STATUS_OK;
        double heapStart = getHighResTimeSeconds();
        for (int k = 0; k < inputSize; k++) {
            heapRc = insertScore(&engine, scores[k]);
            if (heapRc != STATUS_OK) {
                break;
            }
        }
        double heapEnd = getHighResTimeSeconds();

        if (heapRc != STATUS_OK) {
            snprintf(res->note, sizeof(res->note), "Two-Heap insertion failed (status=%d)", (int)heapRc);
            res->correctness = BENCH_CORRECT_FAILED;
            res->completion = BENCH_FAILED_ERROR;
            continue;
        }

        res->optimizedTimeSec = (heapEnd >= heapStart) ? (heapEnd - heapStart) : 0.0;
        res->hasOptimizedTime = true;

        /* Verify post-insertion score count and full heap/partition invariants. */
        bool heapValid = (getScoreCount(&engine) == inputSize) &&
                         (engine.historyCount == inputSize) &&
                         validateEngine(&engine, inputSize, true);

        /* 3. Reset baseline buffers and run timed repeated manual Merge Sort. */
        memset(workArray, 0, (size_t)inputSize * sizeof(int32_t));
        memset(tempBuffer, 0, (size_t)inputSize * sizeof(int32_t));

        bool timedOut = false;
        bool interrupted = (g_benchInterrupted != 0);
        StatusCode baseRc = STATUS_OK;
        int completed = 0;

        double baseStart = getHighResTimeSeconds();
        for (int k = 0; k < inputSize && !interrupted; k++) {
            workArray[k] = scores[k];
            manualMergeSortWithBuffer(workArray, tempBuffer, 0, k);
            baseRc = calculateBaselineMedian(workArray, k + 1, &baselineMed2[k]);
            if (baseRc != STATUS_OK) {
                break;
            }
            completed = k + 1;

            if (g_benchInterrupted != 0) {
                interrupted = true;
                break;
            }
            if (baselineTimeoutSec > 0.0 && ((k + 1) % 64 == 0)) {
                double now = getHighResTimeSeconds();
                if ((now - baseStart) >= baselineTimeoutSec) {
                    timedOut = true;
                    break;
                }
            }
        }
        double baseEnd = getHighResTimeSeconds();
        double baseElapsed = (baseEnd >= baseStart) ? (baseEnd - baseStart) : 0.0;

        res->baselineElapsedPartialSec = baseElapsed;
        res->baselineCompletedCount = completed;

        if (baseRc != STATUS_OK) {
            res->completion = BENCH_FAILED_ERROR;
            res->correctness = BENCH_CORRECT_FAILED;
            snprintf(res->note, sizeof(res->note), "Baseline error at step %d", completed + 1);
        } else if (interrupted) {
            res->completion = BENCH_INCOMPLETE_INTERRUPTED;
            snprintf(res->note, sizeof(res->note),
                     "Interrupted at %d/%d after %.4fs", completed, inputSize, baseElapsed);
        } else if (timedOut) {
            res->completion = BENCH_INCOMPLETE_TIMEOUT;
            snprintf(res->note, sizeof(res->note),
                     "Timed out at %d/%d after %.4fs", completed, inputSize, baseElapsed);
        } else {
            res->completion = BENCH_COMPLETE;
            res->baselineTimeSec = baseElapsed;
            res->hasBaselineTime = true;
        }

        /* 4. Correctness before performance: compare every completed insertion step. */
        int mismatchStep = 0;
        bool parityOk = true;
        if (completed > 0) {
            parityOk = compareMedianHistories(scores,
                                              engine.medianHistory,
                                              baselineMed2,
                                              completed,
                                              &mismatchStep,
                                              true);
        }

        if (!heapValid || !parityOk) {
            res->correctness = BENCH_CORRECT_FAILED;
            res->mismatchStep = mismatchStep;
            if (res->note[0] == '\0') {
                snprintf(res->note, sizeof(res->note),
                         !heapValid ? "Heap invariant failed" : "Parity mismatch at step %d",
                         mismatchStep);
            }
        } else if (res->completion == BENCH_COMPLETE) {
            res->correctness = BENCH_CORRECT_VERIFIED;
        } else {
            res->correctness = BENCH_CORRECT_NOT_VERIFIED;
        }

        if (res->hasOptimizedTime && res->correctness != BENCH_CORRECT_FAILED) {
            optSum += res->optimizedTimeSec;
            optCount++;
        }
        if (res->hasBaselineTime && res->correctness == BENCH_CORRECT_VERIFIED) {
            baseSum += res->baselineTimeSec;
            baseCount++;
        }

        if (res->hasBaselineTime &&
            res->hasOptimizedTime &&
            res->optimizedTimeSec > 0.0 &&
            res->correctness == BENCH_CORRECT_VERIFIED) {
            res->speedup = res->baselineTimeSec / res->optimizedTimeSec;
            res->hasSpeedup = true;
        }

        if (verbose) {
            printf("[BENCH] n=%-6d dataset=%-15s trial=%d/%d | opt=%.6fs | ",
                   inputSize, benchmarkDatasetName(datasetType), t + 1, trials,
                   res->optimizedTimeSec);
            if (res->hasBaselineTime) {
                printf("base=%.6fs | ", res->baselineTimeSec);
            } else {
                printf("base=INCOMPLETE(%.4fs @ %d/%d) | ",
                       res->baselineElapsedPartialSec, res->baselineCompletedCount, inputSize);
            }
            if (res->hasSpeedup) {
                printf("speedup=%.2fx | ", res->speedup);
            } else {
                printf("speedup=N/A | ");
            }
            printf("correct=%s | status=%s\n",
                   benchmarkCorrectnessName(res->correctness),
                   benchmarkCompletionName(res->completion));
            fflush(stdout);
        }
    }

    double avgOpt = (optCount > 0) ? (optSum / (double)optCount) : 0.0;
    bool hasAvgOpt = (optCount > 0);
    double avgBase = (baseCount > 0) ? (baseSum / (double)baseCount) : 0.0;
    bool hasAvgBase = (baseCount > 0);

    for (int t = 0; t < trials; t++) {
        outResults[t].avgOptimizedTimeSec = avgOpt;
        outResults[t].hasAvgOptimizedTime = hasAvgOpt;
        outResults[t].avgBaselineTimeSec = avgBase;
        outResults[t].hasAvgBaselineTime = hasAvgBase;
    }

    signal(SIGINT, prevHandler);
    freeMedianEngine(&engine);
    free(scores);
    free(baselineMed2);
    free(workArray);
    free(tempBuffer);
    return STATUS_OK;
}

StatusCode exportBenchmarkResultsCSV(const BenchmarkTrialResult *results,
                                     int resultCount,
                                     const char *csvPath) {
    if (csvPath == NULL || csvPath[0] == '\0') {
        return STATUS_ERR_NULL;
    }
    if (resultCount > 0 && results == NULL) {
        return STATUS_ERR_NULL;
    }
    if (resultCount < 0) {
        return STATUS_ERR_INVALID;
    }

    FILE *fp = fopen(csvPath, "w");
    if (fp == NULL) {
        return STATUS_ERR_IO;
    }

    if (fprintf(fp, "input_size,dataset_type,baseline_time,optimized_time,speedup\n") < 0) {
        fclose(fp);
        return STATUS_ERR_IO;
    }

    for (int i = 0; i < resultCount; i++) {
        const BenchmarkTrialResult *first = &results[i];
        bool seen = false;
        for (int p = 0; p < i; p++) {
            if (results[p].inputSize == first->inputSize &&
                results[p].datasetType == first->datasetType) {
                seen = true;
                break;
            }
        }
        if (seen) {
            continue;
        }

        double baseSum = 0.0;
        int baseCount = 0;
        double optSum = 0.0;
        int optCount = 0;
        bool anyFailed = false;
        bool allBaselineComplete = true;

        for (int j = i; j < resultCount; j++) {
            const BenchmarkTrialResult *r = &results[j];
            if (r->inputSize != first->inputSize || r->datasetType != first->datasetType) {
                continue;
            }
            if (r->correctness == BENCH_CORRECT_FAILED) {
                anyFailed = true;
            }
            if (r->hasOptimizedTime && r->correctness != BENCH_CORRECT_FAILED) {
                optSum += r->optimizedTimeSec;
                optCount++;
            }
            if (r->hasBaselineTime && r->correctness == BENCH_CORRECT_VERIFIED) {
                baseSum += r->baselineTimeSec;
                baseCount++;
            } else {
                allBaselineComplete = false;
            }
        }

        char baseBuf[32] = "";
        char optBuf[32] = "";
        char speedupBuf[32] = "";

        double avgBase = 0.0;
        double avgOpt = 0.0;
        if (!anyFailed && optCount > 0) {
            avgOpt = optSum / (double)optCount;
            snprintf(optBuf, sizeof(optBuf), "%.9f", avgOpt);
        }
        if (!anyFailed && allBaselineComplete && baseCount > 0) {
            avgBase = baseSum / (double)baseCount;
            snprintf(baseBuf, sizeof(baseBuf), "%.9f", avgBase);
        }
        if (!anyFailed && allBaselineComplete && baseCount > 0 && optCount > 0 && avgOpt > 0.0) {
            snprintf(speedupBuf, sizeof(speedupBuf), "%.4f", avgBase / avgOpt);
        }

        if (fprintf(fp, "%d,%s,%s,%s,%s\n",
                    first->inputSize,
                    benchmarkDatasetName(first->datasetType),
                    baseBuf,
                    optBuf,
                    speedupBuf) < 0) {
            fclose(fp);
            return STATUS_ERR_IO;
        }
    }

    if (ferror(fp) != 0) {
        fclose(fp);
        return STATUS_ERR_IO;
    }
    if (fclose(fp) != 0) {
        return STATUS_ERR_IO;
    }

    return STATUS_OK;
}

void printBenchmarkComplexitySummary(void) {
    printf("\n==================== COMPLEXITY SUMMARY ====================\n");
    printf("Two-Heap Incremental Median Engine:\n");
    printf("  - Insertion       : O(log n)\n");
    printf("  - Median retrieval: O(1)\n");
    printf("  - N insertions    : O(N log N)\n");
    printf("  - Storage         : O(N)\n");
    printf("Repeated Manual Merge Sort Baseline:\n");
    printf("  - Sort per insert : O(n log n)\n");
    printf("  - N insertions    : O(N^2 log N)\n");
    printf("  - Storage         : O(N)\n");
    printf("============================================================\n");
}

StatusCode runBenchmarkSuite(const BenchmarkConfig *config, const char *csvPath) {
    BenchmarkConfig cfg = (config != NULL) ? *config : getDefaultBenchmarkConfig();
    if (cfg.inputSizes == NULL || cfg.numInputSizes <= 0 || cfg.trials <= 0) {
        return STATUS_ERR_INVALID;
    }
    if (csvPath == NULL || csvPath[0] == '\0') {
        csvPath = DEFAULT_BENCHMARK_CSV;
    }

    if (cfg.verbose) {
        printBenchmarkComplexitySummary();
        printf("Verifying benchmark prerequisites (32-bit extremes, .5 precision, invariants)...\n");
    }

    StatusCode prereqRc = verifyBenchmarkPrerequisites();
    if (prereqRc != STATUS_OK) {
        fprintf(stderr, "[ERROR] Benchmark prerequisite correctness check failed.\n");
        return prereqRc;
    }

    int totalRows = cfg.numInputSizes * DATASET_COUNT * cfg.trials;
    BenchmarkTrialResult *results = (BenchmarkTrialResult *)calloc(
        (size_t)totalRows, sizeof(BenchmarkTrialResult));
    if (results == NULL) {
        return STATUS_ERR_ALLOC;
    }

    g_benchInterrupted = 0;
    int offset = 0;
    StatusCode overallStatus = STATUS_OK;

    for (int s = 0; s < cfg.numInputSizes; s++) {
        int n = cfg.inputSizes[s];
        for (int d = 0; d < DATASET_COUNT; d++) {
            StatusCode caseRc = runSingleBenchmarkCase(
                n,
                (BenchmarkDatasetType)d,
                cfg.trials,
                cfg.seed,
                cfg.baselineTimeoutSec,
                &results[offset],
                cfg.verbose);

            if (caseRc != STATUS_OK) {
                overallStatus = caseRc;
                free(results);
                return overallStatus;
            }

            for (int t = 0; t < cfg.trials; t++) {
                if (results[offset + t].correctness == BENCH_CORRECT_FAILED) {
                    overallStatus = STATUS_ERR_INVARIANT;
                }
            }

            offset += cfg.trials;
            /* Flush partial progress to CSV after each (size, dataset) group. */
            StatusCode csvRc = exportBenchmarkResultsCSV(results, offset, csvPath);
            if (csvRc != STATUS_OK) {
                overallStatus = csvRc;
            }
            if (g_benchInterrupted != 0) {
                break;
            }
        }
        if (g_benchInterrupted != 0) {
            break;
        }
    }

    if (cfg.verbose) {
        if (g_benchInterrupted != 0) {
            printf("\n[BENCHMARK INTERRUPTED] Partial results saved to %s (%d rows).\n",
                   csvPath, offset);
        } else {
            printf("\n[BENCHMARK COMPLETE] Results written to %s (%d rows).\n",
                   csvPath, offset);
        }
    }

    free(results);
    return overallStatus;
}
