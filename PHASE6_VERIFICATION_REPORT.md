# Phase 6 Verification Report – Manual Merge Sort Baseline

**Project:** The Scoreboard That Couldn't Keep Up (Live Score Statistics System)  
**Phase:** Phase 6 – Independent Manual Merge Sort Baseline  
**Status Summary:**
- **Implementation:** COMPLETE
- **Compilation:** PASSED (`0` warnings, `0` errors under `-std=c11 -O2 -Wall -Wextra -Wpedantic`)
- **Static audit:** PASSED (no forbidden DSA functions; existing Phase 2–5 modules unchanged)
- **Runtime comparisons:** NOT RUN / NOT VERIFIED (execution of compiled Windows `.exe` binaries blocked by Windows Application Control Policy Error `4551`)
- **Phase 6:** VERIFICATION PENDING

---

## 1. Files Created or Modified

| File | Action | Purpose |
| :--- | :--- | :--- |
| `include/baseline.h` | Created | Declarations for `mergeWithBuffer`, `manualMergeSortWithBuffer`, `merge`, `manualMergeSort`, `calculateBaselineMedian`, `runBaseline`, and `compareMedianHistories` |
| `src/baseline.c` | Created | Manual Merge Sort implementation (no `qsort`, `bsearch`, or shortcut insertion) and per-insertion baseline comparison |
| `tests/tests.c` | Updated | Added 4 Phase 6 tests covering standalone Merge Sort, per-insertion parity on empty + Tests 1–8, 1,000 deterministic LCG scores, and invalid argument handling |
| Phase 2–5 modules | Unchanged | `heap.*`, `max_heap.*`, `min_heap.*`, `median_engine.*`, `validate.*`, `input_manager.*`, `output.*`, `main.c` untouched |

---

## 2. Implementation Summary

- **Manual Merge Sort (`manualMergeSortWithBuffer`, `mergeWithBuffer`, `manualMergeSort`, `merge`):**
  - Uses overflow-safe midpoint calculation `middle = left + (right - left) / 2`.
  - Uses stable comparison `temp[i] <= temp[j]` when merging `[left..middle]` and `[middle+1..right]`.
  - Zero library sorting or searching calls (`qsort`, `bsearch`, etc. are not used anywhere).
- **Baseline Median (`calculateBaselineMedian`):**
  - Widens to `int64_t` before computing `2 * (int64_t)sortedArray[count / 2]` (odd) or `(int64_t)sortedArray[count / 2 - 1] + (int64_t)sortedArray[count / 2]` (even), matching the Two-Heap `median2` representation exactly without overflow.
- **Full Per-Insertion Baseline (`runBaseline`):**
  - Pre-allocates `workArray` and `tempBuffer` **once** outside the loop.
  - For each incoming score `k`, appends `scores[k]` to `workArray[k]`, sorts the entire accumulated slice `workArray[0..k]` from scratch via `manualMergeSortWithBuffer()`, and records `outMedians2[k]`.
- **Per-Insertion Parity Checker (`compareMedianHistories`):**
  - Compares `heapMedians2[i]` vs `baselineMedians2[i]` for every `i` from `0` to `count - 1`.
  - On any mismatch, reports the 1-based insertion number, incoming score, formatted optimized median, and formatted baseline median.

---

## 3. Complexity Comparison (Static Analysis)

| Operation | Two-Heap Engine | Manual Merge Sort Baseline |
| :--- | :--- | :--- |
| Per-insertion work | $O(\log n)$ | $O(n \log n)$ |
| Median retrieval | $O(1)$ | $O(1)$ after sorting |
| Total for $N$ scores | **$O(N \log N)$** | **$O(N^2 \log N)$** |
| Auxiliary storage | $O(N)$ | $O(N)$ |

---

## 4. Static Audit & Memory Safety Review

- **Allocation & leak safety:** `runBaseline()` checks both `workArray` and `tempBuffer` allocations, freeing any partial allocation on failure and freeing both buffers before returning.
- **Boundary safety:** `manualMergeSortWithBuffer()` returns immediately on `left >= right`; `mergeWithBuffer()` guards `left > middle || middle >= right`; `calculateBaselineMedian()` returns `STATUS_ERR_EMPTY` when `count <= 0`.
- **Signed 32-bit overflow safety:** No `a - b` comparators; `middle = left + (right - left) / 2`; `int64_t` widening before median arithmetic.
- **Test coverage added in `tests/tests.c`:**
  1. `testManualMergeSortStandalone()`: sorts `[INT32_MAX, -5, 4, INT32_MIN, 4, 0, -100]`, single-element array, and empty/odd `calculateBaselineMedian()`.
  2. `testBaselineVsHeapMandatorySequences()`: verifies per-insertion `median2` parity between `MedianEngine` and `runBaseline()` on empty stream `[]` and Tests 1–8 (`[7]`, `[5,1,9,3]`, `[4,4,4,4]`, `[-8,-2,-10]`, `[1..6]`, `[6..1]`, `[INT32_MIN, INT32_MAX]`, `[12,-5,12,0,-100,999999,12,-5]`).
  3. `testBaselineVsHeapDeterministic1000()`: compares every single insertion across 1,000 deterministic LCG signed integers.
  4. `testBaselineInvalidInputs()`: checks invalid counts (`-1`, `MAX_SCORE_CAPACITY + 1`) and `NULL` pointers.

---

## 5. Compilation & Runtime Status

### Compilation Results (Executed)
Commands executed from project root:
```powershell
mingw32-make clean
mingw32-make all
mingw32-make bin/run_tests.exe
```
Observed output (exit code `0`, `0` warnings, `0` errors):
```text
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/baseline.c -o build/baseline.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/heap.c -o build/heap.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/input_manager.c -o build/input_manager.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/main.c -o build/main.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/max_heap.c -o build/max_heap.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/median_engine.c -o build/median_engine.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/min_heap.c -o build/min_heap.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/output.c -o build/output.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/validate.c -o build/validate.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude build/baseline.o build/heap.o build/input_manager.o build/main.o build/max_heap.o build/median_engine.o build/min_heap.o build/output.o build/validate.o -o bin/scoreboard.exe
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude  build/baseline.o  build/heap.o  build/input_manager.o  build/max_heap.o  build/median_engine.o  build/min_heap.o  build/output.o  build/validate.o tests/tests.c -o bin/run_tests.exe
```
Generated binaries:
- `bin/scoreboard.exe` (`85,871` bytes)
- `bin/run_tests.exe` (`100,776` bytes)

### Runtime Status
- **Runtime comparisons:** **NOT RUN / NOT VERIFIED** (blocked by Windows Application Control Policy Error `4551`; no `.exe` executed). Run `mingw32-make test` when execution is authorized.
