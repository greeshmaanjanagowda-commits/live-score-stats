# Phase 5 Verification Report – Scoreboard Output and Median History

**Project:** The Scoreboard That Couldn't Keep Up (Live Score Statistics System)  
**Phase:** Phase 5 – Scoreboard Output and Median History  
**Status Summary:**
- **Implementation:** COMPLETE
- **Compilation:** PASSED (`0` warnings, `0` errors under `-std=c11 -O2 -Wall -Wextra -Wpedantic`)
- **Static audit:** PASSED
- **Runtime tests:** NOT RUN / NOT VERIFIED (execution of compiled Windows `.exe` binaries blocked by Windows Application Control Policy Error `4551`)
- **Phase 5:** VERIFICATION PENDING

---

## 1. Files Created or Modified

| File | Action | Purpose |
| :--- | :--- | :--- |
| `include/output.h` | Created | Declarations for live scoreboard display, `Step \| Score \| Count \| Median` table, median history display, and CSV export helpers |
| `src/output.c` | Created | Implementation of live scoreboard, history table, `exportInputScoresCSV`, `exportRunningMediansCSV`, and `exportScoreboardCSVs` |
| `src/main.c` | Updated | Added menu options for Live Scoreboard (`3`), Running Median Table & History (`4`), and CSV Export (`5`) |
| `tests/tests.c` | Updated | Added 4 Phase 5 tests covering empty/single history, `[5, 1, 9, 3]`, duplicates, negatives, fractional medians, 32-bit extremes, `100,000` capacity, CSV content verification, and export file error handling |
| Phase 2, 3, 4 modules | Unchanged | `heap.*`, `max_heap.*`, `min_heap.*`, `median_engine.*`, `validate.*`, `input_manager.*` untouched |

---

## 2. Implementation Summary

- **`displayLiveScoreboard(const MedianEngine *engine)`:** Displays latest incoming score (or `NONE` if empty), total successful scores (`count / capacity`), current formatted median (`NO MEDIAN` if empty), lower heap size, upper heap size, and both heap roots (`EMPTY` when empty).
- **`displayScoreTable(const MedianEngine *engine)` & `displayMedianHistory(const MedianEngine *engine)`:** Displays the recorded insertion stream in `Step | Score | Count | Median` format directly from `engine->scores` and `engine->medianHistory`, never sorting or recalculating historical medians. Handles `NULL` and empty history (`count == 0`) safely.
- **`exportInputScoresCSV()` / `exportRunningMediansCSV()` / `exportScoreboardCSVs()`:** Writes insertion-ordered CSV files with explicit `fopen()`, `fprintf() < 0`, `ferror()`, and `fclose() != 0` error checks, returning `STATUS_ERR_NULL` or `STATUS_ERR_IO` on failure.

---

## 3. History Storage Design

- `MedianEngine` (from Phase 3) pre-allocates two parallel arrays up to `capacity` (`MAX_SCORE_CAPACITY = 100000`):
  - `int32_t *scores`: stores each valid incoming score at index `count` ($O(1)$ append).
  - `int64_t *medianHistory`: stores exact `median2` ($2 \times \text{median}$) via `recordMedian()` once per successful `insertScore()` ($O(1)$ append).
- Fractional medians (`.5`) are preserved exactly without floating-point rounding (`7 -> "3.5"`, `-1 -> "-0.5"`), and signed 32-bit extremes (`INT32_MIN`, `INT32_MAX`) never overflow.
- `resetEngine()` resets `count = 0` and `historyCount = 0` cleanly without reallocating memory.

---

## 4. CSV Export Format

1. **`output/input_scores.csv`** (`exportInputScoresCSV`):
   ```csv
   Insertion,Score
   1,12
   2,-5
   ```
2. **`output/running_medians.csv`** (`exportRunningMediansCSV`):
   ```csv
   Insertion,Score,Count,Median
   1,12,1,12
   2,-5,2,3.5
   ```
- Empty history writes a valid header-only CSV file without accessing unpopulated array indices.
- `formatMedian()` is applied directly to each recorded `int64_t median2` so exact fractional and extreme values (`-2147483648`, `-0.5`, `3.5`) are written verbatim.

---

## 5. Memory Safety Review (Static Audit)

- **Null & bounds checks:** All display and export functions check `engine != NULL` and guard array pointers (`scores`, `medianHistory`) before indexing when `count > 0`; `displayScoreTable()` caps loop iterations at `min(engine->count, engine->historyCount)`.
- **File handle hygiene:** Every `fopen()` failure returns `STATUS_ERR_IO` immediately; every write or `ferror()` failure calls `fclose(fp)` before returning `STATUS_ERR_IO`.
- **Format string safety:** Uses `(long long)score` with `%lld` and fixed `char medStr[64]` buffers with `snprintf` (`formatMedian`).
- **Zero new dynamic allocations** in `src/output.c`.

---

## 6. Test Cases & Expected Outputs

| Test Case / Sequence | Expected Running Median History |
| :--- | :--- |
| Empty history (`[]`) | `0` entries, `NO MEDIAN`, header-only CSV `Insertion,Score,Count,Median\n`, no crash |
| One score (`[7]`) | `[7]` (`median2`: `[14]`) |
| Multiple scores (`[5, 1, 9, 3]`) | `[5, 3, 5, 4]` (`median2`: `[10, 6, 10, 8]`) |
| Duplicate scores (`[4, 4, 4, 4]`) | `[4, 4, 4, 4]` (`median2`: `[8, 8, 8, 8]`) |
| Negative scores (`[-8, -2, -10]`) | `[-8, -5, -8]` (`median2`: `[-16, -10, -16]`) |
| Fractional medians (`[12, -5, 12, 0, -100, 999999, 12, -5]`) | `[12, 3.5, 12, 6, 0, 6, 12, 6]` (`median2`: `[24, 7, 24, 12, 0, 12, 24, 12]`) |
| Extreme 32-bit values (`[-2147483648, 2147483647]`) | `[-2147483648, -0.5]` (`median2`: `[-4294967296, -1]`) |
| Maximum capacity (`1..100,000`) | `historyCount == 100000`, `medianHistory[0] == 2`, `medianHistory[99999] == 100001` (`50000.5`), CSV export succeeds |
| Export correctness | Byte-for-byte match against expected CSV strings for demo & extreme sequences |
| Export file errors | `NULL` engine / `NULL` or empty path -> `STATUS_ERR_NULL`; nonexistent directory -> `STATUS_ERR_IO` |

---

## 7. Compilation & Runtime Verification Status

### Compilation Results (Executed)
Commands run from project root:
```powershell
mingw32-make clean
mingw32-make all
mingw32-make bin/run_tests.exe
```
Observed output (exit code `0`, `0` warnings, `0` errors):
```text
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/heap.c -o build/heap.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/input_manager.c -o build/input_manager.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/main.c -o build/main.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/max_heap.c -o build/max_heap.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/median_engine.c -o build/median_engine.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/min_heap.c -o build/min_heap.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/output.c -o build/output.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -c src/validate.c -o build/validate.o
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude build/heap.o build/input_manager.o build/main.o build/max_heap.o build/median_engine.o build/min_heap.o build/output.o build/validate.o -o bin/scoreboard.exe
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude  build/heap.o  build/input_manager.o  build/max_heap.o  build/median_engine.o  build/min_heap.o  build/output.o  build/validate.o tests/tests.c -o bin/run_tests.exe
```
Generated binaries:
- `bin/scoreboard.exe` (`83,678` bytes)
- `bin/run_tests.exe` (`96,982` bytes)

### Static Audit & Runtime Status
- **Static audit:** **PASSED** (code paths, bounds, error handling, CSV formatting, and test assertions inspected).
- **Runtime tests:** **NOT RUN / NOT VERIFIED** (blocked by Windows Application Control Policy Error `4551`; no `.exe` executed). Run `mingw32-make test` and `mingw32-make run` once execution is authorized.
