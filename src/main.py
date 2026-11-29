"""Q3 Part A: serial vs parallel sum of 1..n (pure Python); `python src/main.py` runs everything."""

import argparse
import csv
import multiprocessing as mp
import statistics
import time
from pathlib import Path

import metrics
import plot

ROOT = Path(__file__).resolve().parent.parent
RAW_CSV = ROOT / "results" / "raw_timings.csv"

SIZES = [10**6, 10**7, 10**8]
PROCS = [1, 2, 4, 8]
REPEATS = 5


def sum_range(lo, hi):
    """Sum the integers lo .. hi-1."""
    return sum(range(lo, hi))


def serial_sum(n):
    """Serial version: one process sums 1..n (gives T_S)."""
    return sum_range(1, n + 1)


def parallel_sum(n, p):
    """Parallel version: split 1..n into p equal parts, sum each in a worker, add the results."""
    bounds = [1 + i * n // p for i in range(p)] + [n + 1]
    with mp.get_context("fork").Pool(processes=p) as pool:
        return sum(pool.starmap(sum_range, zip(bounds[:-1], bounds[1:])))


def timed(fn, *args):
    start = time.perf_counter()
    result = fn(*args)
    return time.perf_counter() - start, result


def run_benchmarks(sizes, procs, repeats):
    RAW_CSV.parent.mkdir(parents=True, exist_ok=True)
    rows = []

    serial_sum(10**5)           # warm-up, not recorded
    parallel_sum(10**5, 2)

    for n in sizes:
        expected = n * (n + 1) // 2
        # interleave repeats so CPU boost/heat affects every config equally
        configs = [("sum_serial", 1)] + [("sum_parallel", p) for p in procs]
        times = {cfg: [] for cfg in configs}
        for run in range(1, repeats + 1):
            for workload, p in configs:
                if workload == "sum_serial":
                    t, total = timed(serial_sum, n)
                else:
                    t, total = timed(parallel_sum, n, p)
                if total != expected:
                    raise RuntimeError(f"wrong sum for n={n}, p={p}: {total} != {expected}")
                times[(workload, p)].append(t)
                rows.append([workload, n, p, run, f"{t:.6f}"])

        for workload, p in configs:
            name = "serial" if workload == "sum_serial" else "parallel"
            print(f"{name:<9} n={n:>11,}  p={p}  "
                  f"median={statistics.median(times[(workload, p)]):.4f}s  sum={expected} OK")

    with open(RAW_CSV, "w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["workload", "n", "p", "run", "time_sec"])
        writer.writerows(rows)
    print(f"\nSaved {len(rows)} measurements to {RAW_CSV.relative_to(ROOT)}\n")


def main():
    parser = argparse.ArgumentParser(description="Parallel Performance Analyzer (sum of n numbers)")
    parser.add_argument("--sizes", type=int, nargs="+", default=SIZES, help="problem sizes n")
    parser.add_argument("--procs", type=int, nargs="+", default=PROCS, help="worker counts p")
    parser.add_argument("--repeats", type=int, default=REPEATS, help="runs per (n, p)")
    parser.add_argument("--skip-bench", action="store_true",
                        help="reuse existing raw_timings.csv, only redo metrics and plots")
    args = parser.parse_args()

    if not args.skip_bench:
        run_benchmarks(args.sizes, args.procs, args.repeats)
    metrics.main()
    plot.main()


if __name__ == "__main__":
    main()
