# Phase 8 Verification Report – Performance Benchmarking

**Project:** The Scoreboard That Couldn't Keep Up (Live Score Statistics System)  
**Phase:** Phase 8 – Performance Benchmarking (Two-Heap Engine vs Repeated Manual Merge Sort Baseline)  
**Status Summary:**
- **Implementation:** COMPLETE
- **Compilation:** PASSED (`0` warnings, `0` errors under `-std=c11 -O2 -Wall -Wextra -Wpedantic`)
- **Static audit:** PASSED (existing Phase 2–6 algorithms reused unchanged; correctness checks enforced before accepting timings)
- **Runtime benchmarks & tests:** NOT RUN / NOT VERIFIED (execution of compiled Windows `.exe` binaries blocked by Windows Application Control Policy Error `4551`)
- **Phase 8:** VERIFICATION PENDING

---

## 1. Files Created or Modified

| File | Action | Purpose |
| :--- | :--- | :--- |
| `include/benchmark.h` | Created | Declarations for benchmark datasets, high-resolution timer, prerequisite checks, trial execution, `benchmark_results.csv` export, and suite runner |
| `src/benchmark.c` | Created | Deterministic dataset generator, QPC/monotonic timer, isolated Two-Heap vs repeated Merge Sort benchmark loop, SIGINT/timeout protection, correctness parity checks, and CSV writer |
| `src/main.c` | Updated | Added CLI `--bench` (with optional `--trials`, `--timeout`, `--csv`) and interactive menu option `7` |
| `tests/tests.c` | Updated | Added 3 Phase 8 unit/integration tests (`testPhase8DatasetGeneration`, `testPhase8PrerequisitesAndTimer`, `testPhase8BenchmarkCaseAndCsv`; 47 registered tests total) |
| `PHASE8_VERIFICATION_REPORT.md` | Created | Phase 8 design, audit, compilation log, and honest runtime status |
| Phase 2–6 modules | Unchanged | `heap.*`, `max_heap.*`, `min_heap.*`, `median_engine.*`, `validate.*`, `input_manager.*`, `output.*`, `baseline.*` untouched; `Makefile` already discovers `src/*.c` and provides `bench` target |

---

## 2. Benchmark Design & Fairness Measures

- **Algorithms compared (reused directly, not recreated):**
  - **Optimized Two-Heap Engine:** `MedianEngine` (`initMedianEngine`, `resetEngine`, `insertScore`, `validateEngine`, `freeMedianEngine`). `validationEnabled` is `false` during the timed loop so $O(n)$ invariant scanning does not distort $O(N \log N)$ timing; full `validateEngine(&engine, inputSize, true)` runs immediately after stopping the timer.
  - **Baseline Repeated Manual Merge Sort:** `manualMergeSortWithBuffer()` + `calculateBaselineMedian()` with pre-allocated `workArray` and `tempBuffer` outside the timed loop, re-sorting `workArray[0..k]` from scratch on every insertion `k`.
- **Input sizes:** `1,000`, `5,000`, `10,000`, `50,000`, `100,000`.
- **Trials & averages:** `BENCHMARK_DEFAULT_TRIALS = 3` per `(inputSize, datasetType)` pair; computes `AvgOptimizedRuntimeSec` and `AvgBaselineRuntimeSec` across valid completed trials.
- **Strict timing isolation:** Dataset generation, buffer allocation, engine resets, invariant checks, parity comparisons, and CSV writes all happen **outside** the timed blocks. Both algorithms are compiled in the same build with identical flags (`-std=c11 -O2 -Wall -Wextra -Wpedantic`).
- **Identical inputs & independent state:** Both algorithms receive the exact same `int32_t *scores` array, reset cleanly between trials, and maintain completely independent buffers (`engine` vs `workArray`/`tempBuffer`/`baselineMed2`).
- **Speedup & unavailable values:** `Speedup = BaselineRuntimeSec / OptimizedRuntimeSec` is computed **only** when both runtimes are valid, completed, `OptimizedRuntimeSec > 0.0`, and `CorrectnessStatus == PASS`. Unavailable values are written as empty CSV fields—never fabricated or estimated.
- **Large dataset protection:** All 5 sizes (including `50,000` and `100,000`) are attempted without silent skipping or arbitrary default cutoffs (`baselineTimeoutSec = 0.0` by default). A `SIGINT` handler (and optional `--timeout <sec>`) stops a long baseline run cleanly at the current insertion step `completed / inputSize`, records the actual elapsed time in `Notes`, leaves `BaselineRuntimeSec` and `Speedup` empty, marks `CompletionStatus = INCOMPLETE`, and flushes partial progress to `output/benchmark_results.csv` after every `(size, dataset)` group.

---

## 3. Dataset Generation Method

`generateBenchmarkDataset()` deterministically produces `count` signed 32-bit integers before timing starts using a fixed seed (`BENCHMARK_DEFAULT_SEED = 0x5A17C0DEU`) mixed with dataset type and size via an LCG (`state = state * 1664525U + 1013904223U`):
1. `random_signed` (`DATASET_RANDOM_SIGNED`): Full 32-bit signed integers combining high LCG bits across positive and negative values.
2. `duplicate_heavy` (`DATASET_DUPLICATE_HEAVY`): High-frequency duplicates drawn from a 16-value signed pool including negatives, `0`, positives, `INT32_MIN`, and `INT32_MAX`.
3. `increasing` (`DATASET_INCREASING`): Strictly increasing sequence `-(count / 2) + i`.
4. `decreasing` (`DATASET_DECREASING`): Strictly decreasing sequence `(count / 2) - i`.
5. `negative_heavy` (`DATASET_NEGATIVE_HEAVY`): 90% strictly negative 32-bit integers (`-(int32_t)mag`) and 10% non-negative integers.
6. `mixed_extremes` (`DATASET_MIXED_EXTREMES`): Cycles `INT32_MIN`, `INT32_MAX`, `INT32_MIN + 1`, `INT32_MAX - 1`, `0`, `-1`, `1`, and pseudo-random signed integers.

---

## 4. Timer Implementation

`getHighResTimeSeconds()` in `src/benchmark.c`:
- **Windows (`_WIN32`):** Uses `QueryPerformanceFrequency()` and `QueryPerformanceCounter()` from `<windows.h>` (`double(counter) / double(freq)`).
- **POSIX (`!_WIN32`):** Uses `clock_gettime(CLOCK_MONOTONIC, &ts)` with C11 `timespec_get(&ts, TIME_UTC)` fallback.

---

## 5. Complexity Analysis

| Metric | Two-Heap Incremental Engine | Repeated Manual Merge Sort Baseline |
| :--- | :--- | :--- |
| Per-insertion work | $O(\log n)$ | $O(n \log n)$ |
| Median retrieval | $O(1)$ | $O(1)$ after sort |
| $N$ insertions total | **$O(N \log N)$** | **$O(N^2 \log N)$** |
| Auxiliary storage | $O(N)$ | $O(N)$ |

---

## 6. Correctness Verification (Static Audit)

- **Pre-benchmark prerequisite check (`verifyBenchmarkPrerequisites`):** Explicitly verifies `INT32_MIN`, `INT32_MAX` -> `"-0.5"` (`median2 = -1LL`), `[12, -5]` -> `"3.5"` (`median2 = 7LL`), `validateEngine()`, and `runBaseline()` parity before any timed run begins.
- **Per-trial verification:** Before timing, confirms `getScoreCount(&engine) == 0`, empty heaps, and `validateEngine(&engine, 0, true)`. After timing, checks `getScoreCount(&engine) == inputSize`, `engine.historyCount == inputSize`, `validateEngine(&engine, inputSize, true)`, and `compareMedianHistories()` across every completed insertion step `0 .. completed - 1`. Any mismatch sets `CorrectnessStatus = FAIL`, records `mismatchStep`, and invalidates speedup.

---

## 7. Compilation Results (Executed)

Commands run from project root (`live-score-stats/`):
```powershell
mingw32-make clean
mingw32-make all
mingw32-make bin/run_tests.exe
```

Observed output (exit code `0`, `0` warnings, `0` errors):
```text
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/baseline.c -o build/baseline.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/benchmark.c -o build/benchmark.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/heap.c -o build/heap.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/input_manager.c -o build/input_manager.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/main.c -o build/main.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/max_heap.c -o build/max_heap.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/median_engine.c -o build/median_engine.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/min_heap.c -o build/min_heap.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/output.c -o build/output.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/validate.c -o build/validate.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude build/baseline.o build/benchmark.o build/heap.o build/input_manager.o build/main.o build/max_heap.o build/median_engine.o build/min_heap.o build/output.o build/validate.o -o bin/scoreboard.exe
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude  build/baseline.o  build/benchmark.o  build/heap.o  build/input_manager.o  build/max_heap.o  build/median_engine.o  build/min_heap.o  build/output.o  build/validate.o tests/tests.c -o bin/run_tests.exe
```

Generated binaries:
- `bin/scoreboard.exe` (`97,690` bytes)
- `bin/run_tests.exe` (`122,743` bytes)

---

## 8. Actual Benchmark Results, Blocked Tests & Runtime Verification Status

- **Actual benchmark results:** **NONE RECORDED YET** (no fabricated or estimated timings are included).
- **Incomplete or blocked tests:** Both `bin/run_tests.exe` (`mingw32-make test`) and `bin/scoreboard.exe --bench` (`mingw32-make bench`) could not be executed because Windows Application Control Policy blocks newly compiled `.exe` execution with Error `4551`.
- **Runtime verification status:** **NOT RUN / NOT VERIFIED**. When local execution is authorized on your machine, run:
  ```powershell
  mingw32-make test
  mingw32-make bench
  ```
  `mingw32-make bench` will write measured results to `output/benchmark_results.csv` (and supports optional `--timeout <seconds>` or `Ctrl+C` safe interruption if `100,000`-score baseline trials take too long).
