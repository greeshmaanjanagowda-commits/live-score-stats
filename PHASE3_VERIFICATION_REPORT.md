# Phase 3 Verification Report – Two-Heap Incremental Median Engine

**Project:** The Scoreboard That Couldn't Keep Up (Live Score Statistics System)  
**Phase:** Phase 3 – Two-Heap Incremental Median Engine  
**Status Summary:**
- **Implementation:** COMPLETE
- **Compilation:** PASSED (`0` warnings, `0` errors under `-std=c11 -O2 -Wall -Wextra -Wpedantic`)
- **Static audit:** PASSED
- **Runtime tests:** NOT RUN / NOT VERIFIED (execution of compiled Windows `.exe` binaries blocked by Windows Application Control Policy Error `4551`)
- **Phase 3:** VERIFICATION PENDING

---

## 1. Files Inspected

| Layer | File(s) | Purpose |
| :--- | :--- | :--- |
| Shared types | `include/common.h` | `MAX_SCORE_CAPACITY` (`100000`) and `StatusCode` enum |
| Core Heap | `include/heap.h`, `src/heap.c` | Zero-based `Heap` (`isMax`), `siftUp`, `siftDown`, `swapElements`, `higherPriority`, `validateHeap` |
| Max/Min Heaps | `include/max_heap.h`, `src/max_heap.c`, `include/min_heap.h`, `src/min_heap.c` | Phase 2 `MaxHeap` and `MinHeap` interfaces reusing `Heap` directly (no replacement heaps) |
| Median Engine | `include/median_engine.h`, `src/median_engine.c`, `include/median.h` | `MedianEngine`, `insertScore`, `rebalanceHeaps`, `getMedian`, `getScoreCount`, `recordMedian`, `formatMedian`, `resetEngine`, `freeMedianEngine` |
| Validation | `include/validate.h`, `src/validate.c` | `validateEngine()` structural & partition invariant checks |
| Tests & Build | `tests/tests.c`, `Makefile` | Phase 2 + Phase 3 test suite and GCC/MinGW build targets |

---

## 2. Changes Made During Audit

1. **`src/validate.c` (`validateEngine`):** Added full element-wise partition verification on top of root-only checks. After confirming `lowerRoot <= upperRoot`, `validateEngine()` scans all `lowerHeap.data[0..lowerSize-1]` for `maxLower` and all `upperHeap.data[0..upperSize-1]` for `minUpper`, verifying `maxLower <= minUpper` so every element in `lowerHeap` is verified $\le$ every element in `upperHeap`.
2. **`src/median_engine.c` (`initMedianEngine`, `resetEngine`):**
   - Zero-initialized all `MedianEngine` fields and heap pointers *before* validating `capacity` in `initMedianEngine()`, preventing uninitialized pointer `free()` if a caller invokes `freeMedianEngine()` after an invalid-capacity error.
   - Added `scores == NULL`, `medianHistory == NULL`, and `capacity <= 0` guards to `resetEngine()` so resetting an uninitialized engine safely returns `STATUS_ERR_NULL`.
3. **`tests/tests.c`:** Added three Phase 3 edge-case tests without modifying existing tests:
   - `testMedianCapacityAndReset()` (capacity overflow rejection + `resetEngine()` reuse).
   - `testMedianMaxCapacity100k()` (`MAX_SCORE_CAPACITY = 100000` insertions with checkpoint validation + 100,001st rejection).
   - `testMedianInvalidOperations()` (`NULL` pointers, invalid capacities `0`, `-1`, `100001`, and empty `getMedian()`).
4. **`Makefile`:** Added order-only prerequisite `$(APP_OBJS) $(CORE_OBJS): | dirs` and `dirs` on `$(TEST_TARGET)` so running `mingw32-make bin/run_tests.exe` after `mingw32-make clean` creates `build/` and `bin/` cleanly without launching the blocked binary.

---

## 3. API Verification (Static Audit)

| Function | Signature (`include/median_engine.h`) | Verified Behavior |
| :--- | :--- | :--- |
| `insertScore` | `StatusCode insertScore(MedianEngine *engine, int32_t score)` | Checks `NULL` and `count >= capacity` (`STATUS_ERR_FULL`); inserts into `lowerHeap` if empty or `score <= lowerRoot`, else `upperHeap`; calls `rebalanceHeaps()`; records score, increments `count`, computes `median2`, calls `recordMedian()`; invokes `validateEngine()` when `validationEnabled == true`. |
| `rebalanceHeaps` | `StatusCode rebalanceHeaps(MedianEngine *engine)` | Moves `lowerHeap` root to `upperHeap` if `lowerSize > upperSize + 1`; moves `upperHeap` root to `lowerHeap` if `upperSize > lowerSize`. |
| `getMedian` | `StatusCode getMedian(const MedianEngine *engine, int64_t *outMedian2)` | Returns `STATUS_ERR_EMPTY` if `count <= 0`; for odd count sets `*outMedian2 = 2 * (int64_t)lowerRoot`; for even count sets `*outMedian2 = (int64_t)lowerRoot + (int64_t)upperRoot`. |
| `getScoreCount` | `int getScoreCount(const MedianEngine *engine)` | Returns `0` if `engine == NULL`, otherwise `engine->count`. |
| `recordMedian` | `StatusCode recordMedian(MedianEngine *engine, int64_t median2)` | Checks `NULL` and `historyCount >= capacity`; appends `median2` to `medianHistory[historyCount++]`. |

---

## 4. Algorithmic Complexity (Static Analysis)

- **Insertion (`insertScore`):** $O(\log n)$ — at most one `heapInsert` ($O(\log n)$ `siftUp`) and at most one rebalance transfer (`heapRemoveRoot` $O(\log n)$ `siftDown` + `heapInsert` $O(\log n)$ `siftUp`), plus $O(1)$ `getMedian` and `recordMedian`.
- **Median Retrieval (`getMedian`):** $O(1)$ — reads root(s) via `heapPeek`.
- **Total for $N$ scores (without validation):** $O(N \log N)$ time, $O(N)$ space (`lowerHeap`, `upperHeap`, `scores`, `medianHistory` each bounded by `MAX_SCORE_CAPACITY = 100000`).
- **Validation (`validateEngine`):** $O(n)$ per call (checks all heap parent-child pairs and scans all elements of both heaps to verify full partition ordering). Enabled on small/medium correctness tests and at checkpoints for 100k stress test; disabled during timed benchmarks.

---

## 5. Numerical Correctness & Signed 32-Bit Extremes

- **No floating-point internal storage:** Medians are stored as exact `int64_t median2` ($2 \times \text{median}$).
- **Zero signed overflow on `[-2147483648, 2147483647]`:**
  - `higherPriority()` uses direct relational operators (`a > b` / `a < b`), never `a - b`.
  - `getMedian()` casts `int32_t` roots to `int64_t` *before* addition/doubling: `[-2147483648, 2147483647]` produces `(int64_t)(-2147483648) + (int64_t)2147483647 = -1LL` (representing `-0.5`).
  - Even `INT32_MIN + INT32_MIN = -4294967296LL` and `INT32_MAX + INT32_MAX = 4294967294LL` fit comfortably inside `int64_t`.
- **Exact formatting (`formatMedian`):**
  - Even `median2`: divides by `2` cleanly.
  - Odd `median2`: checks `isNegative = (median2 < 0)` first, converts via `uint64_t magnitude = isNegative ? (uint64_t)(-(median2 + 1)) + 1ULL : (uint64_t)median2;`, and prints `"%s%llu.5"`, yielding `"-0.5"` for `-1LL` (never `0.-5` or `-0`).

---

## 6. Heap Invariant Validation

`validateEngine()` verifies after every insertion (when `validationEnabled` is `true`, and explicitly in `tests/tests.c`):
1. `maxHeapValidate(&engine->lowerHeap)`: Every parent $i$ satisfies `data[i] >= data[2i+1]` and `data[i] >= data[2i+2]` (within `[0, size - 1]`).
2. `minHeapValidate(&engine->upperHeap)`: Every parent $i$ satisfies `data[i] <= data[2i+1]` and `data[i] <= data[2i+2]` (within `[0, size - 1]`).
3. Size invariant: `lowerSize == upperSize || lowerSize == upperSize + 1`.
4. Root partition ordering: `lowerRoot <= upperRoot` when both heaps are non-empty.
5. Full element-wise partition ordering: `max(lowerHeap.data) <= min(upperHeap.data)` when both heaps are non-empty.
6. Count consistency: `lowerSize + upperSize == engine->count == engine->historyCount`.

---

## 7. Exact Test Cases & Expected Outputs

| Test ID | Input Sequence | Expected `median2` Sequence | Expected Formatted Medians |
| :--- | :--- | :--- | :--- |
| Test 1 | `[7]` | `[14]` | `[7]` |
| Test 2 | `[5, 1, 9, 3]` | `[10, 6, 10, 8]` | `[5, 3, 5, 4]` |
| Test 3 | `[4, 4, 4, 4]` | `[8, 8, 8, 8]` | `[4, 4, 4, 4]` |
| Test 4 | `[-8, -2, -10]` | `[-16, -10, -16]` | `[-8, -5, -8]` |
| Test 5 | `[1, 2, 3, 4, 5, 6]` | `[2, 3, 4, 5, 6, 7]` | `[1, 1.5, 2, 2.5, 3, 3.5]` |
| Test 6 | `[6, 5, 4, 3, 2, 1]` | `[12, 11, 10, 9, 8, 7]` | `[6, 5.5, 5, 4.5, 4, 3.5]` |
| Test 7 | `[-2147483648, 2147483647]` | `[-4294967296, -1]` | `[-2147483648, -0.5]` |
| Test 8 | `[12, -5, 12, 0, -100, 999999, 12, -5]` | `[24, 7, 24, 12, 0, 12, 24, 12]` | `[12, 3.5, 12, 6, 0, 6, 12, 6]` |

### Additional Edge-Case Tests Covered in `tests/tests.c`
- **Phase 2 Heap Suite (12 tests):** Max-Heap & Min-Heap `[5, 1, 9, 3]` peek/remove/drain, empty & single-element safety, duplicates/negatives/`INT32` extremes, increasing (`1..50`) and decreasing (`50..1`) sequences, capacity limit & reuse.
- **Phase 3 Median Engine Suite (12 tests):** Empty stream (`Test 9`, `NO MEDIAN`), Tests 1–8 above (printing score, count, `LowerSize`, `UpperSize`, `Median`, and `Valid` on every insertion), capacity overflow (`capacity = 4`) + `resetEngine()` reuse, `MAX_SCORE_CAPACITY` (`100000`) + `100001`st rejection, and invalid pointers/capacities/empty operations.

---

## 8. Memory Safety Review (Static Audit)

- **Array boundaries:** `siftUp` stops at `index > 0`; `siftDown` checks `left < size` and `right < size` before indexing; `insertScore` checks `count < capacity`; `recordMedian` checks `historyCount < capacity`.
- **Allocation & leaks:** `initMedianEngine` cleans up previously allocated buffers (`maxHeapFree` / `freeMedianEngine`) on partial allocation failure; all test functions call `freeMedianEngine` / `freeHeap` on both success and failure return paths.
- **Invalid pointers:** Public functions guard against `NULL` struct and output pointers (`STATUS_ERR_NULL`).
- **Integer overflow:** No `int32_t` subtraction in comparators; `int64_t` widening before median sums/doubles; unsigned magnitude conversion in `formatMedian`.

---

## 9. Compilation Results (Executed)

Commands executed from project root:
```powershell
mingw32-make clean
mingw32-make all
mingw32-make bin/run_tests.exe
```

Observed output (exit code `0`, zero warnings):
```text
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/heap.c -o build/heap.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/main.c -o build/main.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/max_heap.c -o build/max_heap.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/median_engine.c -o build/median_engine.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/min_heap.c -o build/min_heap.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/validate.c -o build/validate.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude build/heap.o build/main.o build/max_heap.o build/median_engine.o build/min_heap.o build/validate.o -o bin/scoreboard.exe
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude  build/heap.o  build/max_heap.o  build/median_engine.o  build/min_heap.o  build/validate.o tests/tests.c -o bin/run_tests.exe
```
Generated binaries:
- `bin/scoreboard.exe` (70,598 bytes)
- `bin/run_tests.exe` (79,442 bytes)

---

## 10. Runtime Test Status & Outstanding Issues

- **Runtime tests:** **NOT RUN / NOT VERIFIED**
  - Executing compiled `.exe` binaries from `C:\Users\CSE-NB-201\.gemini\antigravity\scratch\live-score-stats\bin\` is blocked by Windows Application Control Policy (`Error 4551`).
  - Per strict policy rules, execution was **not** attempted or bypassed.
- **Sanitizers:** AddressSanitizer/UBSan (`mingw32-make asan`) remain **NOT RUN** (WinLibs MinGW-w64 16.2.0 linker lacks `-lasan` / `-lubsan`).
- **Authorized local testing command (for when execution is authorized):**
  ```powershell
  mingw32-make test
  ```
