# Phase 4 Verification Report – Input Manager

**Project:** The Scoreboard That Couldn't Keep Up (Live Score Statistics System)  
**Phase:** Phase 4 – Input Manager (Manual Entry & Sequential Replay File)  
**Status Summary:**
- **Implementation:** COMPLETE
- **Compilation:** PASSED (`0` warnings, `0` errors under `-std=c11 -O2 -Wall -Wextra -Wpedantic`)
- **Static audit:** PASSED (no defects found; Phase 2 and Phase 3 modules unchanged)
- **Runtime tests:** NOT RUN / NOT VERIFIED (execution of compiled Windows `.exe` binaries blocked by Windows Application Control Policy Error `4551`)
- **Phase 4:** VERIFICATION PENDING

---

## 1. Files Audited

| File | Role | Status |
| :--- | :--- | :--- |
| `include/input_manager.h`, `include/input.h` | Public Phase 4 declarations (`ParseResult`, `ReplaySummary`, `parseScoreLine`, `validateScore`, `readManualInput`, `readManualInputFromStream`, `readReplayFile`) | Verified |
| `src/input_manager.c` | Manual entry loop, sequential replay reader, strict `strtoll` + `errno` + `endptr` validator | Verified |
| `src/main.c` | Interactive menu wiring Mode 1, Mode 2, Reset, and Exit | Verified |
| `data/*.txt` | `valid_replay.txt`, `invalid_replay.txt`, `empty_replay.txt`, `single_score.txt`, `extreme_values.txt` | Verified |
| `tests/tests.c` | Phase 4 unit & edge-case tests (`testInputValidationCases`, `testManualStreamMode`, `testReplayValidFile`, `testReplayEdgeFiles`, `testReplayOver100kLimit`) | Verified |
| `Makefile` | `test` target (`dirs $(TEST_TARGET)` -> builds `bin/run_tests.exe` from `$(CORE_OBJS) tests/tests.c`) | Verified |
| Phase 2 & Phase 3 modules | `heap.*`, `max_heap.*`, `min_heap.*`, `median_engine.*`, `validate.*` | Unchanged |

---

## 2. Static Audit Findings

1. **Mode 1 (`readManualInput` / `readManualInputFromStream`):**
   - Reads one line at a time via bounded `fgets()` (`INPUT_LINE_BUFFER_SIZE = 256`), draining overlong lines safely.
   - Supports `q`, `Q`, `quit` (case-insensitive) and EOF to return cleanly to the main menu.
   - Calls `insertScore()` for every valid score, checks `STATUS_ERR_FULL`, and immediately prints the inserted score, total count, formatted running median, and heap sizes.
   - Skipped/invalid entries never increment `engine->count`.
2. **Mode 2 (`readReplayFile`):**
   - Opens file via `fopen(path, "r")`; returns `STATUS_ERR_IO` cleanly on missing/unreadable files.
   - Reads sequentially line-by-line without preloading or sorting input.
   - Calls `insertScore()` after each valid line so the running median updates immediately.
   - Reports exact line numbers and skip reasons for blank lines, malformed lines, overlong lines, and over-capacity lines (`MAX_SCORE_CAPACITY = 100000`), and prints a complete `ReplaySummary`.
   - Handles empty files (`totalLines == 0`, `insertedCount == 0`) without accessing empty heaps.
3. **Signed 32-Bit Validation (`parseScoreLine` / `validateScore`):**
   - Uses base-10 `strtoll(p, &endptr, 10)` with `errno = 0`, rejecting `endptr == p` (non-numeric, lone `+`/`-`), non-whitespace trailing characters (`12.5`, `12abc`, `12 34`, `0x10`), and `errno == ERANGE` or values outside `[INT32_MIN, INT32_MAX]`.
4. **Expected Running Medians for `[12, -5, 12, 0, -100, 999999, 12, -5]`:**
   - Static trace of `data/valid_replay.txt` and `testManualStreamMode()` produces exact `median2` values `[24, 7, 24, 12, 0, 12, 24, 12]`, formatted as `[12, 3.5, 12, 6, 0, 6, 12, 6]`.
5. **File Handling & Memory Safety:**
   - `FILE *fp` is always closed via `fclose(fp)` on both normal completion and error paths.
   - Zero dynamic allocations inside `input_manager.c`; bounded stack buffers (`256`, `128`, `64`) checked before `fgets` / `snprintf`.
6. **Makefile `test` Target:**
   - Verified `CORE_OBJS` includes `src/input_manager.o` via `$(wildcard src/*.c)` and links cleanly with `tests/tests.c` into `bin/run_tests.exe`.

---

## 3. Compilation & Runtime Status

- **Compilation (verified in previous Phase 4 build; no files modified afterward except this report):**
  - `bin/scoreboard.exe` (`79,800` bytes) and `bin/run_tests.exe` (`90,822` bytes) built with `0` warnings and `0` errors under `gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude`.
- **Runtime tests:** **NOT RUN / NOT VERIFIED**
  - Blocked `.exe` binaries were not executed (Windows Application Control Policy Error `4551`).
  - Run `mingw32-make test` and `mingw32-make run` once local execution is authorized on your machine.
