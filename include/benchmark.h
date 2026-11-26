#ifndef BENCHMARK_H
#define BENCHMARK_H

#include "common.h"

#define BENCHMARK_DEFAULT_TRIALS 3
#define BENCHMARK_DEFAULT_SEED 0x5A17C0DEU
#define BENCHMARK_NUM_SIZES 5
#define DEFAULT_BENCHMARK_CSV "output/benchmark_results.csv"

/* Deterministic dataset categories required for Phase 8 benchmarking. */
typedef enum {
    DATASET_RANDOM_SIGNED = 0,
    DATASET_DUPLICATE_HEAVY = 1,
    DATASET_INCREASING = 2,
    DATASET_DECREASING = 3,
    DATASET_NEGATIVE_HEAVY = 4,
    DATASET_MIXED_EXTREMES = 5,
    DATASET_COUNT = 6
} BenchmarkDatasetType;

/* Honest completion state for each benchmark trial. */
typedef enum {
    BENCH_COMPLETE = 0,
    BENCH_INCOMPLETE_TIMEOUT = 1,
    BENCH_INCOMPLETE_INTERRUPTED = 2,
    BENCH_FAILED_ERROR = 3
} BenchmarkCompletionStatus;

/* Correctness verification state before accepting any benchmark timing. */
typedef enum {
    BENCH_CORRECT_VERIFIED = 0,
    BENCH_CORRECT_FAILED = 1,
    BENCH_CORRECT_NOT_VERIFIED = 2
} BenchmarkCorrectnessStatus;

/* Configuration for running the Phase 8 benchmark suite. */
typedef struct {
    const int *inputSizes;
    int numInputSizes;
    int trials;
    uint32_t seed;
    double baselineTimeoutSec; /* 0.0 means no cutoff (run to completion unless interrupted) */
    bool verbose;
} BenchmarkConfig;

/* Per-trial measurement and verification record. */
typedef struct {
    int inputSize;
    BenchmarkDatasetType datasetType;
    int trialNumber;
    double optimizedTimeSec;
    bool hasOptimizedTime;
    double baselineTimeSec;
    bool hasBaselineTime;
    double baselineElapsedPartialSec;
    int baselineCompletedCount;
    double avgOptimizedTimeSec;
    bool hasAvgOptimizedTime;
    double avgBaselineTimeSec;
    bool hasAvgBaselineTime;
    double speedup;
    bool hasSpeedup;
    BenchmarkCorrectnessStatus correctness;
    BenchmarkCompletionStatus completion;
    int mismatchStep;
    char note[128];
} BenchmarkTrialResult;

/* Human-readable enum labels for console reports and CSV export. */
const char *benchmarkDatasetName(BenchmarkDatasetType type);
const char *benchmarkCompletionName(BenchmarkCompletionStatus status);
const char *benchmarkCorrectnessName(BenchmarkCorrectnessStatus status);

/* Returns default configuration: sizes {1000, 5000, 10000, 50000, 100000}, 3 trials. */
BenchmarkConfig getDefaultBenchmarkConfig(void);

/* High-resolution monotonic wall-clock timer in seconds. */
double getHighResTimeSeconds(void);

/*
 * Deterministically generates 'count' signed 32-bit integers into outScores
 * using a fixed seed before any timed section begins.
 */
StatusCode generateBenchmarkDataset(BenchmarkDatasetType type,
                                    int count,
                                    uint32_t seed,
                                    int32_t *outScores);

/*
 * Verifies signed 32-bit extremes (INT32_MIN, INT32_MAX -> -0.5), fractional
 * precision (.5), heap invariants, and baseline parity before benchmarking.
 */
StatusCode verifyBenchmarkPrerequisites(void);

/*
 * Runs all trials for a single (inputSize, datasetType) pair on identical input data.
 * outResults must have capacity for at least 'trials' entries.
 */
StatusCode runSingleBenchmarkCase(int inputSize,
                                  BenchmarkDatasetType datasetType,
                                  int trials,
                                  uint32_t seed,
                                  double baselineTimeoutSec,
                                  BenchmarkTrialResult *outResults,
                                  bool verbose);

/* Exports all recorded benchmark trial results to CSV (empty fields when unavailable). */
StatusCode exportBenchmarkResultsCSV(const BenchmarkTrialResult *results,
                                     int resultCount,
                                     const char *csvPath);

/* Runs the full Phase 8 benchmark suite and exports results to csvPath. */
StatusCode runBenchmarkSuite(const BenchmarkConfig *config, const char *csvPath);

/* Prints the analytical time & space complexity comparison for both algorithms. */
void printBenchmarkComplexitySummary(void);

#endif /* BENCHMARK_H */
