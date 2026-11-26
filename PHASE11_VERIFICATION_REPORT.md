# Phase 11 Verification Report – Full Project Integration

**Project:** The Scoreboard That Couldn't Keep Up (Live Score Statistics System)  
**Phase:** Phase 11 – Full Project Integration  
**Status Summary:**
- **Implementation:** COMPLETE
- **Compilation:** **PASSED** (`0` warnings, `0` errors via existing `Makefile` under `gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude`)
- **Static audit:** **PASSED** (all Phase 1–10 modules integrated cleanly; safe input handling, 100,000-score capacity enforcement, Python/Matplotlib availability guard, and dual-algorithm test integration verified by inspection)
- **Runtime verification:** **NOT RUN / NOT VERIFIED** (execution of compiled Windows `.exe` binaries blocked by Windows Application Control Policy Error `4551`)
- **Phase 11:** VERIFICATION PENDING

---

## 1. Files Modified & Created

| File | Action | Purpose |
| :--- | :--- | :--- |
| `include/validate.h`, `src/validate.c` | Updated | Added `runIntegratedCorrectnessTests()` reusing `MedianEngine`, `validateEngine()`, `runBaseline()`, and `compareMedianHistories()` to compare Two-Heap and Merge Sort after every insertion |
| `src/main.c` | Updated | Implemented the full Phase 11 console menu (`1`–`10`, `0`), safe `readCleanMenuLine()` input trimming/long-line draining, `--bench` CLI handling, and `runPythonGraphsOption()` |
| `tests/tests.c` | Updated | Added Phase 11 test calling `runIntegratedCorrectnessTests()` (50 registered tests total) |
| `PHASE11_VERIFICATION_REPORT.md` | Created | Phase 11 integration summary distinguishing compilation, static audit, and runtime verification |
| `Makefile`, `visualization/graphs.py`, Phase 2–10 core modules | Preserved | Compiled cleanly through existing `Makefile`; core algorithms, exporters, benchmarks, and Python script preserved unchanged |

---

## 2. Integrated Console Menu (`src/main.c`)

| Option | Action | Backing Module(s) |
| :--- | :--- | :--- |
| `1. Manual entry` | Reads manual integer scores into Two-Heap engine (`q`/`quit` to return) | `input_manager.c`, `median_engine.c` |
| `2. Replay file` | Loads replay file line-by-line into Two-Heap engine with skip diagnostics | `input_manager.c`, `median_engine.c` |
| `3. Current scoreboard` | Displays latest score, count/100,000, current median, heap sizes & roots | `output.c` |
| `4. Running median history` | Displays summary header and full insertion-ordered median history | `output.c` |
| `5. Complete score table` | Displays `Step \| Score \| Count \| Median` table from recorded history | `output.c` |
| `6. Correctness tests` | Runs `runIntegratedCorrectnessTests()` comparing Two-Heap vs Merge Sort after every insertion | `validate.c`, `baseline.c`, `median_engine.c` |
| `7. Performance benchmarks` | Runs Phase 8 benchmark suite (`1k`–`100k`, 6 datasets) -> `output/benchmark_results.csv` | `benchmark.c` |
| `8. Export CSV files` | Writes `output/input_scores.csv`, `output/median_history.csv`, and `output/running_medians.csv` | `output.c` |
| `9. Generate Python graphs` | Probes Python + Matplotlib availability (`python`, `py -3`, `python3`) and invokes `visualization/graphs.py` only when available; handles failures gracefully | `main.c`, `visualization/graphs.py` |
| `10. Reset scoreboard` | Resets `MedianEngine` counts/heaps/history to `0` while keeping capacity `100,000` | `median_engine.c` |
| `0. Exit` | Frees all heap/engine memory and exits cleanly | `median_engine.c` |

---

## 3. Static Audit Findings

- **Input & menu safety:** `readCleanMenuLine()` handles EOF cleanly, strips leading/trailing whitespace, drains overlong lines (>255 chars), rejects empty selections without corrupting state, and rejects unknown options with clear guidance (`0`–`10`).
- **Capacity enforcement:** `MedianEngine` is initialized with `MAX_SCORE_CAPACITY = 100000`, and both manual entry and replay file modes reject the `100,001`st score via `STATUS_ERR_FULL`.
- **Dual-algorithm correctness (`Option 6`):** `runIntegratedCorrectnessTests()` tests empty stream, single element, `[5, 1, 9, 3]`, duplicates, negatives, increasing/decreasing, `INT32_MIN`/`INT32_MAX`, `[12, -5, 12, 0, -100, 999999, 12, -5]`, and a 1,000-score deterministic LCG stream, checking `validateEngine()` and Two-Heap vs `runBaseline()` after every insertion.
- **Python graph guard (`Option 9`):** Never calls Python to compute medians or benchmarks; verifies `import matplotlib` succeeds before running `visualization/graphs.py`, and prints a non-fatal notice if Python/Matplotlib is missing on `PATH` or if execution returns non-zero.

---

## 4. Compilation Results (Executed)

Commands run through the existing `Makefile`:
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
- `bin/scoreboard.exe` (`102,213` bytes)
- `bin/run_tests.exe` (`128,755` bytes)

---

## 5. Runtime Verification Status

- **Runtime execution:** **NOT RUN / NOT VERIFIED**
  - Executing `bin/scoreboard.exe` and `bin/run_tests.exe` is blocked by Windows Application Control Policy Error `4551`.
  - No runtime test passes, benchmark measurements, or generated PNGs are claimed.
- Once local execution is authorized, verify end-to-end with:
  ```powershell
  mingw32-make test
  mingw32-make run
  ```
