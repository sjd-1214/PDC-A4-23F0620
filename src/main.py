"""Q3 Part A: serial vs parallel Monte-Carlo pi; `python src/main.py` runs everything."""

import argparse
import csv
import multiprocessing as mp
import statistics
import time
from pathlib import Path

import numpy as np

import metrics
import plot

ROOT = Path(__file__).resolve().parent.parent
RAW_CSV = ROOT / "results" / "raw_timings.csv"

SIZES = [10**6, 10**7, 10**8]
PROCS = [1, 2, 4, 8]
REPEATS = 5
SEED = 2026
CHUNK = 65_536         # points per numpy batch (2 x 512 KB buffers, fit in cache)


def count_hits(n, seed):
    """Count how many of n random points fall inside the quarter circle."""
    rng = np.random.default_rng(seed)
    x = np.empty(CHUNK)
    y = np.empty(CHUNK)
    hits = 0
    remaining = n
    while remaining > 0:
        m = min(CHUNK, remaining)
        xs, ys = x[:m], y[:m]
        rng.random(out=xs)
        rng.random(out=ys)
        np.multiply(xs, xs, out=xs)
        np.multiply(ys, ys, out=ys)
        np.add(xs, ys, out=xs)
        hits += int(np.count_nonzero(xs <= 1.0))
        remaining -= m
    return hits


def pi_serial(n, seed=SEED):
    """Serial version: one process does all n samples (gives T_S)."""
    return 4.0 * count_hits(n, seed) / n


def _worker(task):
    n_local, seed = task
    return count_hits(n_local, seed)


def pi_parallel(n, p, seed=SEED):
    """Parallel version: split n samples across p worker processes."""
    seeds = np.random.SeedSequence(seed).spawn(p)
    sizes = [n // p + (1 if i < n % p else 0) for i in range(p)]
    ctx = mp.get_context("fork")
    with ctx.Pool(processes=p) as pool:
        hits = sum(pool.map(_worker, zip(sizes, seeds)))
    return 4.0 * hits / n


def timed(fn, *args):
    start = time.perf_counter()
    result = fn(*args)
    return time.perf_counter() - start, result


def run_benchmarks(sizes, procs, repeats):
    RAW_CSV.parent.mkdir(parents=True, exist_ok=True)
    rows = []

    pi_serial(10**5)            # warm-up (loads numpy, not recorded)
    pi_parallel(10**5, 2)

    for n in sizes:
        # interleave repeats so CPU boost/heat affects every config equally
        configs = [("pi_serial", 1)] + [("pi_parallel", p) for p in procs]
        times = {cfg: [] for cfg in configs}
        estimate = {}
        for run in range(1, repeats + 1):
            for workload, p in configs:
                if workload == "pi_serial":
                    t, est = timed(pi_serial, n)
                else:
                    t, est = timed(pi_parallel, n, p)
                times[(workload, p)].append(t)
                estimate[(workload, p)] = est
                rows.append([workload, n, p, run, f"{t:.6f}"])

        for workload, p in configs:
            name = "serial" if workload == "pi_serial" else "parallel"
            print(f"{name:<9} n={n:>11,}  p={p}  "
                  f"median={statistics.median(times[(workload, p)]):.4f}s  "
                  f"pi~{estimate[(workload, p)]:.6f}")

    with open(RAW_CSV, "w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["workload", "n", "p", "run", "time_sec"])
        writer.writerows(rows)
    print(f"\nSaved {len(rows)} measurements to {RAW_CSV.relative_to(ROOT)}\n")


def main():
    parser = argparse.ArgumentParser(description="Parallel Performance Analyzer (Monte-Carlo pi)")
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
