# Phase 10 Verification Report – Python Visualization Using Matplotlib

**Project:** The Scoreboard That Couldn't Keep Up (Live Score Statistics System)  
**Phase:** Phase 10 – Python Visualization Using Matplotlib  
**Status Summary:**
- **Implementation:** COMPLETE
- **Static & syntax checks (`py_compile` + Matplotlib import + missing-CSV graceful handling):** PASSED (exit code `0` under `D:\Anaconda\python.exe`)
- **Actual PNG graph generation from exported C CSVs:** **NOT RUN / NOT VERIFIED** (required inputs `output/median_history.csv` and `output/benchmark_results.csv` are missing because compiled C executables are blocked by Windows Application Control Policy Error `4551`)
- **Phase 10:** VERIFICATION PENDING

---

## 1. Files Created

| File / Directory | Action | Purpose |
| :--- | :--- | :--- |
| `visualization/graphs.py` | Created | Python + Matplotlib script reading `output/median_history.csv` and `output/benchmark_results.csv` strictly read-only to generate PNG charts |
| `visualization/generated_graphs/` | Created automatically | Target output directory created by `os.makedirs(..., exist_ok=True)` |
| `PHASE10_VERIFICATION_REPORT.md` | Created | Phase 10 specification, static check results, and honest graph generation status |
| C source & CSV files | Unchanged | Zero C modules modified; no CSV or PNG data fabricated |

---

## 2. CSV Inputs & Graph Specifications

1. **Running Median Graph (`visualization/generated_graphs/running_median.png`):**
   - **CSV input:** `output/median_history.csv` (`insertion_number,incoming_score,running_median,total_count`)
   - **Axes & style:** X-axis = `Insertion Number` (integer ticks), Y-axis = `Running Median` (non-scientific `ScalarFormatter`, preserving fractional `.5` and negative values, with `y=0` reference line when negative and positive values coexist), gridlines, legend, and title.
   - **Strict read-only policy:** Plots CSV values verbatim in file order without recalculating medians or sorting scores.
2. **Performance Comparison Graph (`visualization/generated_graphs/benchmark_comparison.png`):**
   - **CSV input:** `output/benchmark_results.csv` (`input_size,dataset_type,baseline_time,optimized_time,speedup`)
   - **Axes & series:** X-axis = `Number of Scores (N)` with comma-formatted ticks at recorded input sizes; Y-axis = `Execution Time (seconds)`. Series 1 = `Manual Merge Sort Baseline (O(N^2 log N))`; Series 2 = `Optimized Two-Heap (O(N log N))`.
   - **Scale handling:** Automatically selects logarithmic scale (`log scale`) when positive runtimes span $\ge 20\times$, labeling both axis and title explicitly with the active scale.
   - **Incomplete / missing measurement transparency:** Never estimates or interpolates missing `baseline_time` or `optimized_time` fields; prints missing entries to stdout and renders a callout box on the chart listing incomplete/unavailable cases.

---

## 3. How to Run (From Project Root)

After generating `output/median_history.csv` and `output/benchmark_results.csv` with the C program on an authorized machine:
```sh
python visualization/graphs.py
```
*(Note: On this Windows machine, `D:\Anaconda\python.exe` includes Matplotlib, whereas `Python313\python.exe` does not have `matplotlib` installed and the default `python` PATH shim points to the WindowsApps stub.)*

---

## 4. Static Checks & Actual Graph Generation Status

### Executed Checks
1. `D:\Anaconda\python.exe -m py_compile visualization/graphs.py` -> **PASSED** (exit code `0`).
2. `D:\Anaconda\python.exe visualization/graphs.py` against empty `output/` -> **PASSED** graceful missing-CSV handling (exit code `0`):
   ```text
   [SKIPPED] Running median graph: Missing CSV file: output\median_history.csv
   [SKIPPED] Benchmark comparison graph: Missing CSV file: output\benchmark_results.csv
   [INFO] No graphs were generated because required input CSVs were missing or empty.
   ```

### Missing / Incomplete Data & PNG Generation Status
- **Missing inputs:** `output/median_history.csv` and `output/benchmark_results.csv` do not exist yet because executing `bin/scoreboard.exe` is blocked by Windows Application Control Policy Error `4551`.
- **Generated PNGs on disk:** `visualization/generated_graphs/running_median.png` and `visualization/generated_graphs/benchmark_comparison.png` are **NOT GENERATED** (**NOT RUN / NOT VERIFIED**). No synthetic CSVs or placeholder PNGs were created.
