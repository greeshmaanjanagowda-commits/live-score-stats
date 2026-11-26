# Final Project Audit – Live Score Statistics System

**Project:** The Scoreboard That Couldn't Keep Up (`C:\Users\CSE-NB-201\.gemini\antigravity\scratch\live-score-stats`)  
**Audit Scope:** Full compliance audit against the master specification and Phases 1–11 requirements.  
**Overall Project Compliance Status:** **PARTIALLY COMPLIANT (RUNTIME NOT VERIFIED)**

> [!IMPORTANT]
> **Static vs Runtime Evidence Boundary:**  
> - **Compilation (`gcc -std=c11 -O2 -Wall -Wextra -Wpedantic`):** Verified (`0` warnings, `0` errors; `bin/scoreboard.exe` = `102,213` bytes, `bin/run_tests.exe` = `128,755` bytes).  
> - **Python syntax & missing-CSV fallback:** Verified under `D:\Anaconda\python.exe` (`py_compile` exit `0`; missing-CSV run exit `0`).  
> - **Runtime execution of C binaries (`bin/scoreboard.exe`, `bin/run_tests.exe`):** **NOT RUN / NOT VERIFIED** due to Windows Application Control Policy **Error 4551**. Consequently, `output/` and `visualization/generated_graphs/` contain zero generated CSV or PNG files.  
> - **Documentation (`README.md`):** Still reflects Phase 1 placeholder content (Phase 12 documentation expansion has not been run).

---

## 1. Compliance Audit Table

Status legend:
- **PASS**: Directly supported by source code inspection or executed static check.
- **PARTIAL**: Implemented in part or only in phase reports, incomplete in primary documentation/targets.
- **FAIL**: Missing or incorrect in the inspected project files.
- **NOT VERIFIED**: Implemented and compiled in source, but requires runtime execution blocked by Error 4551 (or missing runtime CSV inputs).

### A. Manual DSA

| Requirement | Relevant File / Function | Status | Evidence | Remaining Issue |
| :--- | :--- | :--- | :--- | :--- |
| Max-Heap and Min-Heap | `include/max_heap.h`, `src/max_heap.c`, `include/min_heap.h`, `src/min_heap.c`, `src/heap.c` | **PASS** | `maxHeapInit` sets `isMax=true`; `minHeapInit` sets `isMax=false`; specialized wrappers delegate to `Heap` | Runtime tests not executed (Error 4551) |
| Array-based storage | `include/heap.h:13-18`, `src/heap.c:16` | **PASS** | `Heap.data` (`int32_t *`) allocated dynamically via `malloc` | None (static) |
| Zero-based indexing | `include/heap.h:7-12`, `src/heap.c:53-147` | **PASS** | Root at `data[0]`; `siftUp` stops at `index > 0` | None (static) |
| Parent/child index formulas | `src/heap.c:55,73,75` | **PASS** | `parent = (index - 1) / 2`, `left = 2 * index + 1`, `right = 2 * index + 2` | None (static) |
| Sift-Up and Sift-Down | `src/heap.c:47-100` (`siftUp`, `siftDown`) | **PASS** | Iterative restoration using `higherPriority()` without signed subtraction overflow | Runtime verification pending |
| Root removal and root access | `src/heap.c:116-147` (`heapPeek`, `heapRemoveRoot`), `max_heap.c`, `min_heap.c` | **PASS** | Guarded against `NULL` and empty (`STATUS_ERR_EMPTY`); `heapRemoveRoot` moves last item to index `0` and calls `siftDown` | Runtime verification pending |
| Manual swap | `src/heap.c:41-45` (`swapElements`) | **PASS** | Manual 3-line swap via `int32_t temp` | None |
| Heap rebalancing | `src/median_engine.c:51-82` (`rebalanceHeaps`) | **PASS** | Enforces `lowerSize == upperSize \|\| lowerSize == upperSize + 1` by transferring root across heaps | Runtime verification pending |

### B. Median Engine

| Requirement | Relevant File / Function | Status | Evidence | Remaining Issue |
| :--- | :--- | :--- | :--- | :--- |
| Correct odd and even medians | `src/median_engine.c:97-127` (`getMedian`) | **PASS** | Odd: `2 * (int64_t)lowerRoot`; even: `(int64_t)lowerRoot + (int64_t)upperRoot` | Runtime verification pending |
| Fractional median preservation | `src/median_engine.c:84-95,194-215` (`recordMedian`, `formatMedian`) | **PASS** | Stores exact `int64_t median2`; formats odd `median2` as `"%s%llu.5"` without floating-point loss | Runtime verification pending |
| Negative and duplicate values | `src/median_engine.c:153,207-214` (`insertScore`, `formatMedian`) | **PASS** | Routes `score <= lowerRoot` to `lowerHeap`; `isNegative = (median2 < 0)` formats `-0.5` accurately | Runtime verification pending |
| `INT32_MIN` and `INT32_MAX` | `src/heap.c:30-39`, `src/median_engine.c:115-124,209-213` | **PASS** | Relational comparator (`a > b` / `a < b`), `int64_t` widening before arithmetic, unsigned magnitude conversion | Runtime verification pending |
| Overflow prevention | `src/heap.c:30-39`, `src/median_engine.c:115-124,209-213`, `src/input_manager.c:92-125` | **PASS** | No `a - b` comparators; `int64_t` median sums; `strtoll` + `ERANGE` + `[INT32_MIN, INT32_MAX]` bounds check | None (static) |

### C. Input Management

| Requirement | Relevant File / Function | Status | Evidence | Remaining Issue |
| :--- | :--- | :--- | :--- | :--- |
| Manual score entry | `src/input_manager.c:140-219` (`readManualInput`, `readManualInputFromStream`) | **PASS** | Bounded `fgets` (`256`), long-line drain, `q`/`quit` exit, EOF return, immediate median output | Runtime verification pending |
| Sequential replay file processing | `src/input_manager.c:221-326` (`readReplayFile`) | **PASS** | Line-by-line `readSingleLine()` calling `insertScore()` immediately; no preloading or sorting | Runtime verification pending |
| Invalid-line handling | `src/input_manager.c:56-134` (`parseScoreLine`) | **PASS** | Rejects non-numeric, decimals (`12.5`), trailing text (`42xyz`), lone `+`/`-`, out-of-range, and >255-char lines | Runtime verification pending |
| Empty files and blank lines | `src/input_manager.c:73-78,269-274,311-313` | **PASS** | Blank lines return `PARSE_EMPTY` and increment `skippedEmpty`; 0-line files exit cleanly without accessing empty heaps | Runtime verification pending |
| Signed 32-bit validation | `src/input_manager.c:92-125` (`parseScoreLine`, `validateScore`) | **PASS** | Base-10 `strtoll()`, `errno == ERANGE`, trailing check, `[INT32_MIN, INT32_MAX]` range check | None (static) |
| Maximum 100,000 successful insertions | `include/common.h:12`, `src/median_engine.c:28,140-142`, `src/input_manager.c:192,283` | **PASS** | `MAX_SCORE_CAPACITY = 100000`; `insertScore` returns `STATUS_ERR_FULL` at capacity; callers skip/reject cleanly | Runtime verification pending |

### D. History and Output

| Requirement | Relevant File / Function | Status | Evidence | Remaining Issue |
| :--- | :--- | :--- | :--- | :--- |
| Running median storage | `include/median_engine.h:17`, `src/median_engine.c:41,84-95,180` | **PASS** | `medianHistory` (`int64_t *`) updated via `recordMedian()` on every valid insertion | Runtime verification pending |
| Successful score count | `include/median_engine.h:18`, `src/median_engine.c:129-134,170` | **PASS** | `engine->count` incremented only on valid insertions; read via `getScoreCount()` | Runtime verification pending |
| Latest median | `src/output.c:10-25` (`displayLiveScoreboard`), `src/main.c:137-141` | **PASS** | Reads `getMedian()` and formats via `formatMedian()` (`NO MEDIAN` when empty) | Runtime verification pending |
| Heap sizes | `src/output.c:15-45` (`displayLiveScoreboard`) | **PASS** | Prints `lowerSize`, `upperSize`, and both heap roots (`EMPTY` when size 0) | Runtime verification pending |
| Complete history and score tables | `src/output.c:49-83` (`displayScoreTable`, `displayMedianHistory`) | **PASS** | Iterates `scores[0..rows-1]` and `medianHistory[0..rows-1]` directly without sorting/recomputing | Runtime verification pending |
| CSV exports and data integrity | `src/output.c:85-217`, `src/benchmark.c:483-585` | **NOT VERIFIED** | Exporters (`input_scores.csv`, `median_history.csv`, `running_medians.csv`, `benchmark_results.csv`) audited & compiled, but `output/` is currently empty | Runtime export blocked by Error 4551 |

### E. Independent Baseline

| Requirement | Relevant File / Function | Status | Evidence | Remaining Issue |
| :--- | :--- | :--- | :--- | :--- |
| Manual Merge Sort | `src/baseline.c:6-73` (`mergeWithBuffer`, `manualMergeSortWithBuffer`, `merge`, `manualMergeSort`) | **PASS** | Recursive top-down Merge Sort with `middle = left + (right - left) / 2` and `temp[i] <= temp[j]` | Runtime verification pending |
| Independent median calculation | `src/baseline.c:75-92` (`calculateBaselineMedian`) | **PASS** | Computes exact `int64_t median2` directly from sorted array | Runtime verification pending |
| Separate working array where appropriate | `src/baseline.c:94-129` (`runBaseline`) | **PASS** | Allocates independent `workArray` and `tempBuffer` once outside loop; re-sorts `workArray[0..k]` on each insertion | Runtime verification pending |
| No `qsort`, built-in sorting, or selection | `include/*.h`, `src/*.c` | **PASS** | `Select-String` scan for `\bqsort\b|\bbsearch\b|std::sort` returned `0` matches | None |

### F. Testing

| Requirement | Relevant File / Function | Status | Evidence | Remaining Issue |
| :--- | :--- | :--- | :--- | :--- |
| All required edge cases | `tests/tests.c` (50 registered tests) | **NOT VERIFIED** | Tests cover empty, single, 2-elem, odd/even, duplicates, negatives, zero, alternating, `INT32_MIN/MAX`, `-0.5`, invalid lines, overlong lines | `bin/run_tests.exe` not executed (Error 4551) |
| Independent expected results | `tests/tests.c:221-266,675-788,956-1092,1360-1415` | **NOT VERIFIED** | Hardcoded expected `median2` and formatted strings asserted in test code | `bin/run_tests.exe` not executed (Error 4551) |
| Baseline comparison after every insertion | `tests/tests.c:863-939,956-1002,1322-1358`, `src/validate.c:114-218` | **NOT VERIFIED** | `compareMedianHistories()` and per-insertion loops check every step | Not executed at runtime (Error 4551) |
| Heap invariant validation | `src/heap.c:156-182`, `src/validate.c:6-112`, `tests/tests.c:1173-1320` | **NOT VERIFIED** | Positive invariant checks + fault-injection tests implemented | `bin/run_tests.exe` not executed (Error 4551) |
| Capacity and boundary testing | `tests/tests.c:186-217,289-335,377-413,581-615,1417-1555` | **NOT VERIFIED** | Tests `capacity=1`, `capacity=4` overflow/reset, `100,001`st rejection, invalid pointers/counts | `bin/run_tests.exe` not executed (Error 4551) |
| Large dataset testing | `tests/tests.c:337-375,581-615,790-814,1094-1171,1360-1415` | **NOT VERIFIED** | 100k ascending, decreasing, patterned, replay, and CSV export tests implemented (`--full-verify` enables 100k Merge Sort) | `bin/run_tests.exe` not executed (Error 4551) |

### G. Benchmarking

| Requirement | Relevant File / Function | Status | Evidence | Remaining Issue |
| :--- | :--- | :--- | :--- | :--- |
| All 5 required input sizes | `src/benchmark.c:17-19` (`g_defaultInputSizes`) | **PASS** | `{1000, 5000, 10000, 50000, 100000}` | Runtime execution pending |
| All 6 required dataset types | `include/benchmark.h:12-20`, `src/benchmark.c:28-38,99-177` | **PASS** | `random_signed`, `duplicate_heavy`, `increasing`, `decreasing`, `negative_heavy`, `mixed_extremes` | Runtime execution pending |
| Deterministic datasets | `src/benchmark.c:94-177` (`generateBenchmarkDataset`) | **PASS** | Fixed seed `0x5A17C0DEU` and deterministic LCG generated before timing | None (static) |
| Identical inputs for both algorithms | `src/benchmark.c:275,320,353` (`runSingleBenchmarkCase`) | **PASS** | Both algorithms process the same `scores` array with independent state | None (static) |
| Fair timing procedure | `src/benchmark.c:70-92,317-374` (`getHighResTimeSeconds`) | **PASS** | QPC/`clock_gettime` wraps only algorithm loops; resets, validation, parity, CSV I/O outside timer; same `-O2` flags | Runtime verification pending |
| Actual execution times | `output/benchmark_results.csv` | **NOT VERIFIED** | No measurements recorded; `output/` is empty | `bin/scoreboard.exe --bench` blocked by Error 4551 |
| Correct speedup calculation | `src/benchmark.c:432-438,561-563` | **NOT VERIFIED** | Implements `baseline / optimized` guarded by completion, `> 0.0`, and `BENCH_CORRECT_VERIFIED` | Not executed at runtime |
| Repeated trials and averages | `include/benchmark.h:6`, `src/benchmark.c:462-472,553-560` | **NOT VERIFIED** | `BENCHMARK_DEFAULT_TRIALS = 3`; averages computed over verified completed trials | Not executed at runtime |
| Honest handling of incomplete benchmarks | `src/benchmark.c:23-26,346-395,557-570` | **PASS** | `SIGINT` and `--timeout` mark `INCOMPLETE`, record partial elapsed time in `note`, emit empty `baseline_time`/`speedup` | Runtime interruption untested |
| No fabricated results | `output/`, `PHASE8`–`PHASE11_VERIFICATION_REPORT.md` | **PASS** | Zero estimated or fabricated runtimes in CSVs or reports | None |

### H. Visualization

| Requirement | Relevant File / Function | Status | Evidence | Remaining Issue |
| :--- | :--- | :--- | :--- | :--- |
| Running median graph | `visualization/graphs.py:108-153` (`generate_running_median_graph`) | **NOT VERIFIED** | Plots `insertion_number` vs `running_median` to `visualization/generated_graphs/running_median.png` | Input `output/median_history.csv` missing (`Error 4551`); PNG not generated |
| Performance comparison graph | `visualization/graphs.py:227-370` (`generate_benchmark_comparison_graph`) | **NOT VERIFIED** | Plots baseline vs Two-Heap to `visualization/generated_graphs/benchmark_comparison.png` | Input `output/benchmark_results.csv` missing (`Error 4551`); PNG not generated |
| CSV-based input | `visualization/graphs.py:53-105,156-224` | **PASS** | Reads `output/median_history.csv` and `output/benchmark_results.csv` via `csv.DictReader` | End-to-end run with real CSVs pending |
| Correct labels, legends, and units | `visualization/graphs.py:138-147,334-365` | **PASS** | Axis labels, titles, seconds units, explicit `log scale`/`linear scale` labels, formatted ticks, legends | Visual inspection of generated PNGs pending |
| Fractional and negative values | `visualization/graphs.py:40-50,135-146` | **PASS** | `_parse_float` preserves decimals/negatives; zero baseline drawn when crossing 0; `ScalarFormatter(useOffset=False)` | Visual inspection pending |
| Missing-data handling | `visualization/graphs.py:57-105,160-268,349-363` | **PASS** | Tested under `D:\Anaconda\python.exe` against empty `output/` (exit `0`); missing timings omitted & annotated in callout box | None |
| Python restricted to CSV reading & plotting | `visualization/graphs.py:1-383` | **PASS** | Zero median calculation, score sorting, or benchmark computation in Python | None |

### I. Documentation

| Requirement | Relevant File / Function | Status | Evidence | Remaining Issue |
| :--- | :--- | :--- | :--- | :--- |
| README | `README.md:1-32` | **PARTIAL** | Title, brief overview, Phase 1 status, and basic build command exist | `README.md` still reflects Phase 1 ("expanded in Phase 12") |
| Project architecture | `README.md:12-23`, `PHASE3`–`PHASE11` reports | **PARTIAL** | `README.md` lists Phase 1 tree (`plots/` instead of `visualization/`); full module tables live only in phase reports | Update `README.md` architecture tree & module overview |
| Algorithm explanations | `README.md`, `PHASE3`/`PHASE6_VERIFICATION_REPORT.md` | **FAIL** | Missing from `README.md`; only brief API/complexity summaries in phase reports | Add Two-Heap & Merge Sort explanations to `README.md` |
| Heap walkthrough | `README.md`, `src/heap.c`, `src/median_engine.c` | **FAIL** | Only inline code comments exist; no step-by-step heap walkthrough in documentation | Add concrete insertion/rebalance walkthrough to `README.md` |
| Complexity analysis | `PHASE3`/`PHASE6`/`PHASE8` reports, `src/benchmark.c:587-599` | **PARTIAL** | Documented accurately in phase reports and `printBenchmarkComplexitySummary()`, absent from `README.md` | Add complexity table to `README.md` |
| Testing instructions and results | `README.md`, `PHASE3`–`PHASE11` reports | **PARTIAL** | `mingw32-make test` documented in phase reports, absent from `README.md`; runtime test results do not exist | Add test instructions to `README.md` and run on authorized host |
| Benchmark results | `README.md`, `PHASE8_VERIFICATION_REPORT.md` | **NOT VERIFIED** | No actual benchmark results exist due to Error 4551; no benchmark section in `README.md` | Run `mingw32-make bench` on authorized host and document in `README.md` |
| Known limitations | `PHASE3`–`PHASE11_VERIFICATION_REPORT.md` | **PARTIAL** | Error 4551 and WinLibs `-lasan`/`-lubsan` absence documented in phase reports, missing from `README.md` | Summarize known limitations in `README.md` |

### J. Integration

| Requirement | Relevant File / Function | Status | Evidence | Remaining Issue |
| :--- | :--- | :--- | :--- | :--- |
| Main menu functionality | `src/main.c:114-226` | **PASS** | Menu options `1`–`10` and `0` implemented with `readCleanMenuLine()`, empty/invalid guards | Runtime interactive check pending |
| Reset functionality | `src/main.c:213-215`, `src/median_engine.c:217-230` | **PASS** | Option `10` calls `resetEngine(&engine)`, resetting counts/heaps/history cleanly | Runtime verification pending |
| Correct module connections | `src/main.c:5-10`, `src/validate.c:1-2` | **PASS** | Wires `input_manager`, `median_engine`, `output`, `validate`, `benchmark`, `visualization/graphs.py` | Runtime integration check pending |
| Makefile targets | `Makefile:40-75` | **PARTIAL** | `all`, `dirs`, `clean`, `bin/run_tests.exe` build with `0` warnings; `run`/`test`/`bench` blocked by Error 4551; `asan` unsupported on WinLibs 16.2.0 (`-lasan`/`-lubsan` missing) | Document/guard `asan` limitation on MinGW-w64; run `test`/`bench`/`run` on authorized machine |
| Header and function consistency | `include/*.h`, `src/*.c` | **PASS** | Clean `-std=c11 -O2 -Wall -Wextra -Wpedantic` build across all 10 `src/*.c` files + `tests/tests.c` | Minor: unused `include/input.h`, `include/median.h`, and empty `plots/` dir remain from Phase 1 |
| File paths | `include/output.h`, `include/benchmark.h`, `visualization/graphs.py`, `src/main.c` | **PASS** | Consistent `data/`, `output/`, and `visualization/generated_graphs/` paths relative to project root | Requires running from project root |
| Memory management | `heap.c`, `median_engine.c`, `baseline.c`, `benchmark.c`, `validate.c`, `tests.c` | **PASS** | Matching allocations/frees on normal and error paths; `FILE *` closed on all branches | Runtime ASan/leak check pending |
| Error handling | `include/common.h:18-27`, `src/*.c`, `src/main.c:43-73` | **PASS** | `StatusCode` guards `NULL`, bounds, capacity, empty, I/O, and invariants; Python/Matplotlib availability probed gracefully | Runtime verification pending |

---

## 2. Final Audit Summary

- **Total requirements audited:** **68**
- **Passed (`PASS`):** **47**
- **Partially implemented (`PARTIAL`):** **6**
- **Failed (`FAIL`):** **2**
- **Not runtime-verified (`NOT VERIFIED`):** **13**

### Missing, Incomplete, or Unverified Items & Responsible Files

1. **Documentation gaps (`PARTIAL` / `FAIL` — `README.md`):**
   - `README.md:1-32` still contains Phase 1 placeholder text ("expanded in Phase 12") and omits:
     - Updated architecture tree (`visualization/` vs empty `plots/`, module inventory).
     - Algorithm explanations (`Two-Heap` & `Manual Merge Sort` baseline).
     - Step-by-step heap walkthrough.
     - Complexity analysis summary.
     - Testing & benchmark instructions/results and known limitations (Error `4551`, MinGW `-lasan`/`-lubsan`).
2. **Makefile `asan` target on Windows MinGW-w64 (`PARTIAL` — `Makefile:3,69-71`):**
   - WinLibs MinGW-w64 GCC 16.2.0 lacks `-lasan` / `-lubsan`, preventing `mingw32-make asan` on this toolchain.
3. **Runtime verification blocked (`NOT VERIFIED` — `bin/run_tests.exe`, `bin/scoreboard.exe`, `output/`, `visualization/generated_graphs/`):**
   - All 50 registered C unit/integration tests (`tests/tests.c`), integrated dual-algorithm self-tests (`src/validate.c:runIntegratedCorrectnessTests`), full benchmarks (`src/benchmark.c`), CSV exports (`src/output.c`, `src/benchmark.c`), and PNG graph generation (`visualization/graphs.py`) could not be executed/verified at runtime because Windows Application Control Policy blocks newly compiled `.exe` binaries (`Error 4551`).

### Smallest Recommended Corrections (Pending Your Approval)

1. **Phase 12 (`README.md`):** Expand `README.md` with the current architecture (`include/`, `src/`, `tests/`, `data/`, `output/`, `visualization/`), algorithm explanations, a concrete Two-Heap walkthrough, complexity table, build/test/benchmark/plot commands, and known Windows toolchain limitations. (Optionally remove or note the empty `plots/` folder and Phase 1 forwarding headers `include/input.h`, `include/median.h`.)
2. **Runtime verification on an authorized environment:** Run `mingw32-make test`, `mingw32-make run` (or `mingw32-make bench`), and `python visualization/graphs.py` to verify all 50 tests pass, inspect generated CSVs in `output/`, and visually verify `visualization/generated_graphs/running_median.png` and `benchmark_comparison.png`.
3. **`Makefile` `asan` target (optional):** Document in `Makefile` / `README.md` that `asan` requires a toolchain with libasan/libubsan (e.g., Linux GCC/Clang or MSYS2 Clang64).
