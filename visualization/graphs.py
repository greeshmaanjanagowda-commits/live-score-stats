"""
Phase 10: Matplotlib Visualization Script for Live Score Statistics.

Strictly reads exported CSV files from output/ and plots actual recorded values
only. Performs no median recalculation, sorting, algorithm execution, or
benchmark estimation.
"""

from __future__ import annotations

import csv
import math
import os
import sys
from typing import Dict, List, Optional, Tuple

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.ticker import FuncFormatter, MaxNLocator, ScalarFormatter


MEDIAN_CSV_PATH = os.path.join("output", "median_history.csv")
BENCHMARK_CSV_PATH = os.path.join("output", "benchmark_results.csv")
GENERATED_DIR = os.path.join("visualization", "generated_graphs")
RUNNING_MEDIAN_PNG = os.path.join(GENERATED_DIR, "running_median.png")
BENCHMARK_PNG = os.path.join(GENERATED_DIR, "benchmark_comparison.png")


def _parse_int(value: str) -> Optional[int]:
    text = (value or "").strip()
    if not text:
        return None
    try:
        return int(text, 10)
    except ValueError:
        return None


def _parse_float(value: str) -> Optional[float]:
    text = (value or "").strip()
    if not text:
        return None
    try:
        num = float(text)
        if not math.isfinite(num):
            return None
        return num
    except ValueError:
        return None


def load_median_history_csv(
    csv_path: str,
) -> Tuple[List[int], List[float], int, Optional[str]]:
    """Read output/median_history.csv without modifying or recalculating values."""
    if not os.path.isfile(csv_path):
        return [], [], 0, f"Missing CSV file: {csv_path}"

    try:
        with open(csv_path, "r", newline="", encoding="utf-8") as fh:
            reader = csv.DictReader(fh)
            if reader.fieldnames is None:
                return [], [], 0, f"Empty CSV file: {csv_path}"

            required = [
                "insertion_number",
                "incoming_score",
                "running_median",
                "total_count",
            ]
            fields = {name.strip() for name in reader.fieldnames if name is not None}
            if not set(required).issubset(fields):
                return (
                    [],
                    [],
                    0,
                    f"Malformed header in {csv_path}: expected {required}, got {reader.fieldnames}",
                )

            insertions: List[int] = []
            medians: List[float] = []
            malformed_rows = 0

            for row in reader:
                ins = _parse_int(row.get("insertion_number", ""))
                med = _parse_float(row.get("running_median", ""))
                score = _parse_int(row.get("incoming_score", ""))
                count = _parse_int(row.get("total_count", ""))
                if ins is None or med is None or score is None or count is None:
                    malformed_rows += 1
                    continue
                insertions.append(ins)
                medians.append(med)

            if not insertions:
                return (
                    [],
                    [],
                    malformed_rows,
                    f"No valid data rows in {csv_path} (malformed={malformed_rows})",
                )
            return insertions, medians, malformed_rows, None
    except OSError as exc:
        return [], [], 0, f"Failed to read {csv_path}: {exc}"


def generate_running_median_graph(
    csv_path: str = MEDIAN_CSV_PATH,
    out_png: str = RUNNING_MEDIAN_PNG,
) -> bool:
    """Plot insertion_number vs running_median from output/median_history.csv."""
    insertions, medians, malformed_rows, err = load_median_history_csv(csv_path)
    if err is not None:
        print(f"[SKIPPED] Running median graph: {err}")
        return False

    if malformed_rows > 0:
        print(f"[WARN] Skipped {malformed_rows} malformed row(s) in {csv_path}.")

    os.makedirs(os.path.dirname(out_png), exist_ok=True)

    fig, ax = plt.subplots(figsize=(10, 5.5), dpi=150)
    show_markers = len(insertions) <= 100
    ax.plot(
        insertions,
        medians,
        color="#1f77b4",
        linewidth=1.8,
        marker="o" if show_markers else None,
        markersize=4.5 if show_markers else 0,
        label="Running Median (Recorded CSV)",
    )

    if any(m < 0.0 for m in medians) and any(m > 0.0 for m in medians):
        ax.axhline(0.0, color="#666666", linestyle="--", linewidth=0.9, alpha=0.7)

    ax.set_title("Running Median Over Incoming Score Stream", fontsize=13, fontweight="bold")
    ax.set_xlabel("Insertion Number", fontsize=11)
    ax.set_ylabel("Running Median", fontsize=11)
    ax.grid(True, linestyle="--", linewidth=0.6, alpha=0.6)

    ax.xaxis.set_major_locator(MaxNLocator(integer=True, nbins=10))
    y_fmt = ScalarFormatter(useOffset=False)
    y_fmt.set_scientific(False)
    ax.yaxis.set_major_formatter(y_fmt)
    ax.legend(loc="best", frameon=True)

    fig.tight_layout()
    fig.savefig(out_png, dpi=150)
    plt.close(fig)
    print(f"[GENERATED] {out_png} ({len(insertions)} points from {csv_path})")
    return True


def load_benchmark_results_csv(
    csv_path: str,
) -> Tuple[List[Dict[str, object]], int, Optional[str]]:
    """Read output/benchmark_results.csv without modifying or fabricating results."""
    if not os.path.isfile(csv_path):
        return [], 0, f"Missing CSV file: {csv_path}"

    try:
        with open(csv_path, "r", newline="", encoding="utf-8") as fh:
            reader = csv.DictReader(fh)
            if reader.fieldnames is None:
                return [], 0, f"Empty CSV file: {csv_path}"

            required = [
                "input_size",
                "dataset_type",
                "baseline_time",
                "optimized_time",
                "speedup",
            ]
            fields = {name.strip() for name in reader.fieldnames if name is not None}
            if not set(required).issubset(fields):
                return (
                    [],
                    0,
                    f"Malformed header in {csv_path}: expected {required}, got {reader.fieldnames}",
                )

            rows: List[Dict[str, object]] = []
            malformed_rows = 0

            for raw in reader:
                size = _parse_int(raw.get("input_size", ""))
                dataset = (raw.get("dataset_type") or "").strip()
                if size is None or size <= 0 or not dataset:
                    malformed_rows += 1
                    continue

                base_raw = (raw.get("baseline_time") or "").strip()
                opt_raw = (raw.get("optimized_time") or "").strip()
                spd_raw = (raw.get("speedup") or "").strip()

                base_time = _parse_float(base_raw)
                opt_time = _parse_float(opt_raw)
                speedup = _parse_float(spd_raw)

                if (base_raw and base_time is None) or (opt_raw and opt_time is None):
                    malformed_rows += 1
                    continue

                rows.append(
                    {
                        "input_size": size,
                        "dataset_type": dataset,
                        "baseline_time": base_time,
                        "optimized_time": opt_time,
                        "speedup": speedup,
                    }
                )

            if not rows:
                return (
                    [],
                    malformed_rows,
                    f"No valid benchmark rows in {csv_path} (malformed={malformed_rows})",
                )
            return rows, malformed_rows, None
    except OSError as exc:
        return [], 0, f"Failed to read {csv_path}: {exc}"


def generate_benchmark_comparison_graph(
    csv_path: str = BENCHMARK_CSV_PATH,
    out_png: str = BENCHMARK_PNG,
) -> bool:
    """Plot actual baseline vs Two-Heap timings from output/benchmark_results.csv."""
    rows, malformed_rows, err = load_benchmark_results_csv(csv_path)
    if err is not None:
        print(f"[SKIPPED] Benchmark comparison graph: {err}")
        return False

    if malformed_rows > 0:
        print(f"[WARN] Skipped {malformed_rows} malformed row(s) in {csv_path}.")

    by_dataset: Dict[str, List[Dict[str, object]]] = {}
    missing_entries: List[str] = []
    positive_times: List[float] = []
    all_sizes_set = set()

    for r in rows:
        ds = str(r["dataset_type"])
        sz = int(r["input_size"])  # type: ignore[arg-type]
        all_sizes_set.add(sz)
        by_dataset.setdefault(ds, []).append(r)

        bt = r["baseline_time"]
        ot = r["optimized_time"]
        if isinstance(bt, float) and bt > 0.0:
            positive_times.append(bt)
        if isinstance(ot, float) and ot > 0.0:
            positive_times.append(ot)

        if bt is None or ot is None:
            missing = []
            if bt is None:
                missing.append("baseline")
            if ot is None:
                missing.append("optimized")
            missing_entries.append(f"N={sz:,} ({ds}: missing {'/'.join(missing)})")

    if not positive_times:
        print(f"[SKIPPED] Benchmark comparison graph: no positive timing values in {csv_path}.")
        return False

    os.makedirs(os.path.dirname(out_png), exist_ok=True)

    ordered_sizes: List[int] = []
    for sz in all_sizes_set:
        ordered_sizes.append(sz)
    for i in range(1, len(ordered_sizes)):
        key = ordered_sizes[i]
        j = i - 1
        while j >= 0 and ordered_sizes[j] > key:
            ordered_sizes[j + 1] = ordered_sizes[j]
            j -= 1
        ordered_sizes[j + 1] = key

    min_t = min(positive_times)
    max_t = max(positive_times)
    use_log_y = (min_t > 0.0) and ((max_t / min_t) >= 20.0)
    use_log_x = (len(ordered_sizes) > 1) and ((ordered_sizes[-1] / ordered_sizes[0]) >= 20.0)

    fig, ax = plt.subplots(figsize=(10.5, 6.0), dpi=150)

    base_labeled = False
    opt_labeled = False
    multi_dataset = len(by_dataset) > 1

    for ds, ds_rows in by_dataset.items():
        base_x: List[int] = []
        base_y: List[float] = []
        opt_x: List[int] = []
        opt_y: List[float] = []

        for r in ds_rows:
            sz = int(r["input_size"])  # type: ignore[arg-type]
            bt = r["baseline_time"]
            ot = r["optimized_time"]
            if isinstance(bt, float) and (not use_log_y or bt > 0.0):
                base_x.append(sz)
                base_y.append(bt)
            if isinstance(ot, float) and (not use_log_y or ot > 0.0):
                opt_x.append(sz)
                opt_y.append(ot)

        if base_x:
            ax.plot(
                base_x,
                base_y,
                color="#d62728",
                linewidth=1.5 if multi_dataset else 2.2,
                alpha=0.75 if multi_dataset else 1.0,
                marker="s",
                markersize=5,
                linestyle="--" if multi_dataset else "-",
                label="Manual Merge Sort Baseline (O(N^2 log N))" if not base_labeled else None,
            )
            base_labeled = True

        if opt_x:
            ax.plot(
                opt_x,
                opt_y,
                color="#1f77b4",
                linewidth=1.5 if multi_dataset else 2.2,
                alpha=0.80 if multi_dataset else 1.0,
                marker="o",
                markersize=5,
                linestyle="-",
                label="Optimized Two-Heap (O(N log N))" if not opt_labeled else None,
            )
            opt_labeled = True

    if use_log_x:
        ax.set_xscale("log")
    if use_log_y:
        ax.set_yscale("log")

    ax.set_xticks(ordered_sizes)
    ax.xaxis.set_major_formatter(FuncFormatter(lambda x, _pos: f"{int(x):,}"))
    ax.xaxis.set_minor_formatter(FuncFormatter(lambda _x, _pos: ""))

    y_scale_label = "log scale" if use_log_y else "linear scale"
    x_scale_label = "log scale" if use_log_x else "linear scale"
    ax.set_title(
        f"Benchmark Comparison: Manual Merge Sort Baseline vs Two-Heap ({y_scale_label})",
        fontsize=12.5,
        fontweight="bold",
    )
    ax.set_xlabel(f"Number of Scores (N, {x_scale_label})", fontsize=11)
    ax.set_ylabel(f"Execution Time (seconds, {y_scale_label})", fontsize=11)
    ax.grid(True, which="major", linestyle="--", linewidth=0.6, alpha=0.6)

    if missing_entries:
        preview = "; ".join(missing_entries[:4])
        if len(missing_entries) > 4:
            preview += f"; +{len(missing_entries) - 4} more"
        note = f"Incomplete / Unavailable Measurements (omitted from series): {preview}"
        ax.text(
            0.01,
            0.98,
            note,
            transform=ax.transAxes,
            fontsize=8.5,
            verticalalignment="top",
            bbox={"boxstyle": "round,pad=0.35", "facecolor": "#fff3cd", "edgecolor": "#d39e00"},
        )
        print(f"[INFO] Missing/incomplete benchmark entries in {csv_path}: {', '.join(missing_entries)}")

    ax.legend(loc="lower right" if missing_entries else "best", frameon=True)
    fig.tight_layout()
    fig.savefig(out_png, dpi=150)
    plt.close(fig)
    print(f"[GENERATED] {out_png} ({len(rows)} row(s) from {csv_path})")
    return True


def main() -> int:
    os.makedirs(GENERATED_DIR, exist_ok=True)
    ok_median = generate_running_median_graph()
    ok_bench = generate_benchmark_comparison_graph()
    if not ok_median and not ok_bench:
        print("[INFO] No graphs were generated because required input CSVs were missing or empty.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
