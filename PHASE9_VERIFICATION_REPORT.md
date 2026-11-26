# Phase 9 Verification Report – Data Export and Integration

**Project:** The Scoreboard That Couldn't Keep Up (Live Score Statistics System)  
**Phase:** Phase 9 – Data Export and Integration  
**Status Summary:**
- **Implementation:** COMPLETE
- **Compilation:** PASSED (`0` warnings, `0` errors under `-std=c11 -O2 -Wall -Wextra -Wpedantic`)
- **Static audit:** PASSED (existing Phase 2–8 modules preserved; `output/running_medians.csv` kept intact; CSV schemas, fractional precision, ordering, and error paths audited)
- **Runtime CSV export & tests:** NOT RUN / NOT VERIFIED (execution of compiled Windows `.exe` binaries blocked by Windows Application Control Policy Error `4551`)
- **Phase 9:** VERIFICATION PENDING

---

## 1. Files Created or Modified

| File | Action | Purpose |
| :--- | :--- | :--- |
| `include/output.h` | Updated | Added `DEFAULT_MEDIAN_HISTORY_CSV` (`"output/median_history.csv"`) and `exportMedianHistoryCSV()`; updated `exportInputScoresCSV()` comment to `insertion_number,score` |
| `src/output.c` | Updated | Updated `exportInputScoresCSV()` header to `insertion_number,score`; added `exportMedianHistoryCSV()` (`insertion_number,incoming_score,running_median,total_count`); preserved `exportRunningMediansCSV()` (`Insertion,Score,Count,Median`) |
| `src/benchmark.c` | Updated | Updated `exportBenchmarkResultsCSV()` to export one averaged row per `(input_size, dataset_type)` combination with header `input_size,dataset_type,baseline_time,optimized_time,speedup` and empty fields when unavailable |
| `src/main.c` | Updated | Updated menu option `5` to export `output/input_scores.csv`, `output/median_history.csv`, and `output/running_medians.csv` together |
| `tests/tests.c` | Updated | Updated Phase 5/8 CSV schema checks and added 2 Phase 9 integration tests (`testPhase9MedianHistoryAndInputScoresCsv`, `testPhase9BenchmarkCsvIntegration`; 49 registered tests total) |
| `PHASE9_VERIFICATION_REPORT.md` | Created | Phase 9 schema summary, expected vs actual file distinction, compilation results, and runtime status |

---

## 2. CSV Schemas & Integration Summary

| Output File | Header | Row Semantics & Ordering |
| :--- | :--- | :--- |
| `output/input_scores.csv` | `insertion_number,score` | One row per valid insertion in original insertion order (`1..N`) |
| `output/median_history.csv` | `insertion_number,incoming_score,running_median,total_count` | One row per successful insertion in insertion order; exact `.5` fractional medians formatted via `formatMedian()` |
| `output/running_medians.csv` | `Insertion,Score,Count,Median` | Preserved intact for backwards compatibility with Phase 5 |
| `output/benchmark_results.csv` | `input_size,dataset_type,baseline_time,optimized_time,speedup` | One row per `(input_size, dataset_type)` combination; averages across completed verified trials; unavailable timings or speedups written as empty fields |

---

## 3. Expected CSV Content vs Actual Exported Files

### Expected CSV Content (Static Audit of Code Paths)
- **Empty scoreboard (`count == 0`):**
  - `output/input_scores.csv`: `insertion_number,score\n` (`0` data rows)
  - `output/median_history.csv`: `insertion_number,incoming_score,running_median,total_count\n` (`0` data rows)
  - `output/running_medians.csv`: `Insertion,Score,Count,Median\n` (`0` data rows)
- **Example stream `data/valid_replay.txt` (`[12, -5, 12, 0, -100, 999999, 12, -5]`):**
  - `output/median_history.csv` (9 lines total):
    ```csv
    insertion_number,incoming_score,running_median,total_count
    1,12,12,1
    2,-5,3.5,2
    3,12,12,3
    4,0,6,4
    5,-100,0,5
    6,999999,6,6
    7,12,12,7
    8,-5,6,8
    ```
- **Benchmark incomplete/unavailable case (example: baseline timed out/interrupted at `100,000`):**
  - `output/benchmark_results.csv` row leaves `baseline_time` and `speedup` empty:
    ```csv
    input_size,dataset_type,baseline_time,optimized_time,speedup
    100000,negative_heavy,,0.015000000,
    ```

### Actual Exported & Verified Files on Disk
- **`output/` directory status:** Currently **empty** (`0` CSV files generated or verified at runtime).
- **Reason:** Executing `bin/scoreboard.exe` and `bin/run_tests.exe` is blocked by Windows Application Control Policy (`Error 4551`). No CSV files were fabricated manually in `output/`.

---

## 4. Compilation Results (Executed)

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
- `bin/scoreboard.exe` (`98,261` bytes)
- `bin/run_tests.exe` (`126,011` bytes)

---

## 5. Runtime Verification Status

- **Runtime tests & exports:** **NOT RUN / NOT VERIFIED** (blocked by Windows Application Control Policy Error `4551`).
- Once local execution is authorized, run:
  ```powershell
  mingw32-make test
  mingw32-make run
  mingw32-make bench
  ```
