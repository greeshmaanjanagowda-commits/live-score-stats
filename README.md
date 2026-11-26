# The Scoreboard That Couldn't Keep Up
## Live Score Statistics System — Incremental Median Tracker

An academic and hackathon Data Structures & Algorithms (DSA) project written in **C11** (core engine, manual Merge Sort baseline, unit/integration tests, high-resolution benchmarks, and CSV exporters) paired with **Python 3 + Matplotlib** reserved strictly for plotting exported CSV files.

---

## 1. Problem Statement & Motivation

### Problem Statement
In a live competition or telemetry stream, scores arrive one at a time. A scoreboard must report the **exact running median** immediately after every incoming score, even as tens of thousands of scores arrive.

### Why Repeated Sorting Is Inefficient
If a naive system stores all scores in an array and re-sorts the entire accumulated array after each new score using an $O(n \log n)$ sort:
- Insertion $k$ costs $O(k \log k)$ work.
- Over $N$ insertions, total work is $\sum_{k=1}^{N} O(k \log k) = O(N^2 \log N)$.
- At $N = 100{,}000$, $N^2 \log_2 N \approx 1.66 \times 10^{11}$ operations—far too slow for a real-time scoreboard.

### Why the Median Is Useful
Unlike the arithmetic mean, the **median** is resistant to extreme outliers (such as a single corrupted sensor reading or `INT32_MAX` spike) and directly represents the 50th percentile of all observed scores.

---

## 2. Project Objectives

1. Maintain an exact running median in **$O(\log n)$ per insertion** and **$O(1)$ per median query** using **manually implemented binary heaps** (no library heaps, `qsort()`, or built-in sorting).
2. Preserve **exact `.5` fractional medians** and full **signed 32-bit integer** range (`[-2147483648, 2147483647]`) without floating-point rounding or signed overflow.
3. Implement an **independent manual Merge Sort baseline** to verify per-insertion correctness parity and demonstrate the $O(N \log N)$ vs $O(N^2 \log N)$ performance gap.
4. Support interactive manual entry, sequential replay files, live scoreboard views, full history tables, CSV exports, and Matplotlib visualization.

---

## 3. Technology Stack

- **Core Engine, Baseline, Tests & Benchmarks:** C11 (`gcc -std=c11 -O2 -Wall -Wextra -Wpedantic`)
- **Build System:** GNU Make (`mingw32-make` on Windows MinGW-w64 GCC 16.2.0)
- **Visualization:** Python 3 + Matplotlib (`Agg` backend, strictly CSV-driven)

---

## 4. System Architecture

```text
live-score-stats/
├── Makefile                        # Build, run, test, bench, asan, and clean targets
├── README.md                       # Complete project documentation
├── VIVA_GUIDE.md                   # Beginner-friendly hackathon presentation & walkthrough
├── FINAL_PROJECT_AUDIT.md          # Complete compliance audit (Phases 1–11)
├── PHASE3..11_VERIFICATION_REPORT.md
├── include/
│   ├── common.h                    # MAX_SCORE_CAPACITY (100,000) and StatusCode enum
│   ├── heap.h                      # Generic zero-based binary Heap API
│   ├── max_heap.h / min_heap.h     # MaxHeap and MinHeap interfaces
│   ├── median_engine.h             # Two-Heap MedianEngine API
│   ├── validate.h                  # Structural invariant & dual-algorithm self-tests
│   ├── input_manager.h             # Manual & replay input validation API
│   ├── output.h                    # Console tables & CSV export API
│   ├── baseline.h                  # Manual Merge Sort baseline API
│   └── benchmark.h                 # High-resolution benchmark suite API
├── src/
│   ├── main.c                      # Integrated console menu (0–10) and --bench CLI
│   ├── heap.c                      # Manual array-backed binary heap (siftUp/siftDown)
│   ├── max_heap.c / min_heap.c     # Max-Heap and Min-Heap wrappers
│   ├── median_engine.c             # Incremental Two-Heap median engine
│   ├── validate.c                  # Heap/partition invariant checker & self-test runner
│   ├── input_manager.c             # Strict 32-bit parser, Mode 1 manual & Mode 2 replay
│   ├── output.c                    # Live scoreboard, history tables & CSV exporters
│   ├── baseline.c                  # Manual Merge Sort & per-insertion baseline runner
│   └── benchmark.c                 # Deterministic datasets, QPC/monotonic timer & CSV
├── tests/
│   └── tests.c                     # 50 unit, invariant, boundary, scale & integration tests
├── data/                           # Sample & edge-case replay files
├── output/                         # Exported CSV files (generated at runtime)
└── visualization/
    ├── graphs.py                   # Matplotlib script reading output/*.csv
    └── generated_graphs/           # Generated PNG charts (generated at runtime)
```
*(Note: `plots/` and compatibility headers `include/input.h`, `include/median.h` remain from Phase 1 setup; active plotting lives in `visualization/graphs.py`.)*

---

## 5. Data Structures & Algorithms

### Data Structures Used
- **`Heap` (`include/heap.h`):** Dynamic `int32_t *data` array, `size`, `capacity`, and `bool isMax`.
- **`MedianEngine` (`include/median_engine.h`):**
  - `lowerHeap` (`MaxHeap`, `isMax = true`): stores the smaller half of scores; its root is the **largest** value in the smaller half.
  - `upperHeap` (`MinHeap`, `isMax = false`): stores the larger half of scores; its root is the **smallest** value in the larger half.
  - `scores[]` (`int32_t *`) and `medianHistory[]` (`int64_t *`): insertion-ordered history up to `MAX_SCORE_CAPACITY = 100000`.

### Heap Index Calculations (Zero-Based)
For any node at index `i`:
- **Parent:** `(i - 1) / 2` (for `i > 0`)
- **Left child:** `2 * i + 1`
- **Right child:** `2 * i + 2`

> **Important:** A binary heap array is **not sorted**. It only guarantees the heap property between each parent and its two children (`data[parent] >= data[child]` in a Max-Heap; `data[parent] <= data[child]` in a Min-Heap).

### Sift-Up & Sift-Down (`src/heap.c`)
- **`siftUp(heap, index)`:** After appending a new value at `data[size - 1]`, repeatedly compares `data[index]` with `data[(index - 1) / 2]` using `higherPriority()` and swaps via `swapElements()` until the heap property holds or `index == 0`.
- **`siftDown(heap, index)`:** After removing the root (`data[0]`), moves `data[size - 1]` to `data[0]` and repeatedly swaps it with its higher-priority child (`2*i+1` or `2*i+2`) until no child has higher priority.

### Two-Heap Insertion, Rebalancing & Median Calculation (`src/median_engine.c`)
1. **Route score (`insertScore`):**
   - If `lowerHeap` is empty or `score <= lowerRoot`, insert into `lowerHeap` (Max-Heap).
   - Otherwise, insert into `upperHeap` (Min-Heap).
2. **Rebalance (`rebalanceHeaps`):**
   - Maintain the size invariant: `lowerSize == upperSize` OR `lowerSize == upperSize + 1`.
   - If `lowerSize > upperSize + 1`, remove `lowerHeap` root and insert it into `upperHeap`.
   - If `upperSize > lowerSize`, remove `upperHeap` root and insert it into `lowerHeap`.
3. **Why the two roots give the exact median:**
   - Every element in `lowerHeap` is $\le$ every element in `upperHeap`, and their sizes differ by at most 1.
   - **Odd total count (`lowerSize == upperSize + 1`):** `lowerRoot` is the exact middle element (`median2 = 2 * (int64_t)lowerRoot`).
   - **Even total count (`lowerSize == upperSize`):** `lowerRoot` and `upperRoot` are the two middle elements (`median2 = (int64_t)lowerRoot + (int64_t)upperRoot`).
4. **Overflow & `.5` Precision:**
   - Medians are stored as exact `int64_t median2` ($2 \times \text{median}$).
   - `higherPriority()` uses direct relational comparisons (`a > b` / `a < b`), never `a - b`.
   - `formatMedian()` prints even `median2` as `median2 / 2` and odd `median2` using safe unsigned magnitude conversion as `"%s%llu.5"` (e.g., `-1LL -> "-0.5"`).

### Quick Walkthrough: `[5, 1, 9, 3]`

| Step | Score | Action & Rebalance | `lowerHeap` (Max) | `upperHeap` (Min) | Sizes `(L, U)` | Roots `(L, U)` | Median |
| :---: | :---: | :--- | :--- | :--- | :---: | :---: | :---: |
| 1 | `5` | Insert into `lowerHeap` | `[5]` | `[]` | `(1, 0)` | `(5, EMPTY)` | `5` |
| 2 | `1` | Insert into `lowerHeap` `[5, 1]`; move `5` to `upperHeap` | `[1]` | `[5]` | `(1, 1)` | `(1, 5)` | `3` |
| 3 | `9` | Insert into `upperHeap` `[5, 9]`; move `5` to `lowerHeap` | `[5, 1]` | `[9]` | `(2, 1)` | `(5, 9)` | `5` |
| 4 | `3` | Insert into `lowerHeap` `[5, 1, 3]`; move `5` to `upperHeap` | `[3, 1]` | `[5, 9]` | `(2, 2)` | `(3, 5)` | `4` |

*(See [VIVA_GUIDE.md](VIVA_GUIDE.md) for the complete beginner-friendly walkthrough and judge Q&A.)*

### Manual Merge Sort Baseline (`src/baseline.c`)
`runBaseline()` allocates `workArray` and `tempBuffer` once outside the loop. For each score `k`, it appends `scores[k]`, sorts `workArray[0..k]` from scratch using recursive `manualMergeSortWithBuffer()` (midpoint `left + (right - left) / 2`, stable `temp[i] <= temp[j]`), and computes `calculateBaselineMedian()`. No `qsort()` or library sorting is used anywhere.

---

## 6. Input Handling, History & CSV Exports

- **Manual & Replay Input (`src/input_manager.c`):** `parseScoreLine()` validates base-10 signed 32-bit integers via `strtoll()`, `errno == ERANGE`, and trailing-character checks. Decimals (`12.5`), text (`42xyz`), lone signs (`+`, `-`), blank lines, overlong lines (>255 chars), and out-of-range values are skipped with diagnostics. `readReplayFile()` processes files line-by-line sequentially without preloading or sorting, enforcing `MAX_SCORE_CAPACITY = 100000`.
- **Console Views (`src/output.c`):** `displayLiveScoreboard()`, `displayMedianHistory()`, and `displayScoreTable()` display recorded state directly without re-sorting.
- **CSV Exports (`output/`):**
  - `output/input_scores.csv`: `insertion_number,score`
  - `output/median_history.csv`: `insertion_number,incoming_score,running_median,total_count`
  - `output/running_medians.csv`: `Insertion,Score,Count,Median` (preserved from Phase 5)
  - `output/benchmark_results.csv`: `input_size,dataset_type,baseline_time,optimized_time,speedup` (one averaged row per `(input_size, dataset_type)` combination; empty fields when unavailable)

---

## 7. Testing, Edge Cases & Benchmarking

### Testing Methodology (`tests/tests.c` & `src/validate.c`)
- **50 registered tests** across Phases 2–11 (`bin/run_tests.exe`), plus in-app Menu Option `6` (`runIntegratedCorrectnessTests()`).
- **Edge cases covered:** empty stream, single element, 2-element, odd/even lengths, duplicates, all-negative sequences, zero crossings, `INT32_MIN`/`INT32_MAX` (`-0.5`), sawtooth extremes, overlong lines, invalid replay files, `capacity = 1` lifecycle/reset, `100,000`-score scale tests + `100,001`st rejection, invariant fault injection, and CSV error handling.

### Benchmark Methodology (`src/benchmark.c`)
- **Input sizes:** `1,000`, `5,000`, `10,000`, `50,000`, `100,000`.
- **Deterministic datasets (fixed seed `0x5A17C0DEU`):** `random_signed`, `duplicate_heavy`, `increasing`, `decreasing`, `negative_heavy`, `mixed_extremes`.
- **Fairness:** Datasets generated before timing; both algorithms process identical `scores[]` arrays with independent state and `-O2` optimization across 3 trials; `QueryPerformanceCounter` (Windows) / `clock_gettime` (POSIX) wraps only algorithm work; `validateEngine()` and per-insertion `compareMedianHistories()` verify correctness before accepting timings or computing `Speedup = Baseline / Optimized`.
- **Large-dataset protection:** All sizes are attempted without silent skipping; `SIGINT` (or optional `--timeout <sec>`) marks interrupted trials `INCOMPLETE`, records actual elapsed time, and leaves unavailable timings/speedups empty.

### Visualization (`visualization/graphs.py`)
- Reads `output/median_history.csv` -> saves `visualization/generated_graphs/running_median.png`.
- Reads `output/benchmark_results.csv` -> saves `visualization/generated_graphs/benchmark_comparison.png` (auto-switches to clearly labeled `log scale` when runtimes span $\ge 20\times$, and annotates missing/incomplete measurements without fabricating data).

---

## 8. Complexity Summary

| Operation / Metric | Two-Heap Engine | Repeated Manual Merge Sort Baseline |
| :--- | :---: | :---: |
| Per-insertion time | $O(\log n)$ | $O(n \log n)$ |
| Median query time | $O(1)$ | $O(1)$ after sorting |
| Total time for $N$ scores | **$O(N \log N)$** | **$O(N^2 \log N)$** |
| Auxiliary space | $O(N)$ | $O(N)$ |

---

## 9. How to Build & Run

From the project root (`live-score-stats/`):

```sh
# Build main application (bin/scoreboard.exe)
mingw32-make all

# Run interactive console application (Menu options 0–10)
mingw32-make run

# Build and run the 50-test suite (add --full-verify for exhaustive 100k Merge Sort check)
mingw32-make test

# Run Phase 8 benchmark suite (writes output/benchmark_results.csv)
mingw32-make bench

# Generate Matplotlib PNG graphs from exported CSVs
python visualization/graphs.py

# Clean build/ and bin/
mingw32-make clean
```

---

## 10. Current Verification Status & Known Limitations

- **Compilation:** **PASSED** (`0` warnings, `0` errors under `gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude`).
- **Python static & fallback check:** **PASSED** (`D:\Anaconda\python.exe -m py_compile visualization/graphs.py` and missing-CSV run exited `0`).
- **Runtime tests, benchmark results & generated PNGs:** **NOT RUN / NOT VERIFIED** on this machine because Windows Application Control Policy blocks execution of newly compiled `.exe` binaries (**Error 4551**). No runtime benchmark numbers, CSVs, or PNGs are fabricated here.
- **Known Limitations:**
  1. **Windows Application Control (Error 4551):** Requires running `mingw32-make test`, `mingw32-make run`, and `mingw32-make bench` on an authorized environment to collect runtime measurements.
  2. **Sanitizer target (`mingw32-make asan`):** WinLibs MinGW-w64 GCC 16.2.0 lacks `-lasan` / `-lubsan`; use Linux GCC/Clang or MSYS2 Clang64 for AddressSanitizer/UBSan runs.
  3. **Fixed capacity:** `MAX_SCORE_CAPACITY = 100000` (`include/common.h`) caps total stored scores per engine session.
  4. **Working directory:** Relative paths (`data/`, `output/`, `visualization/`) assume commands are run from the project root.
