"""Q3 Part B: metrics engine (raw_timings.csv -> metrics.csv + table + bonus)."""

import csv
import math
import statistics
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RAW_CSV = ROOT / "results" / "raw_timings.csv"
METRICS_CSV = ROOT / "results" / "metrics.csv"

TARGET_E = 0.6


# ---- the five metric functions -------------------------------------------

def speedup(t_s, t_p):
    return t_s / t_p


def efficiency(s, p):
    return s / p


def cost(p, t_p):
    return p * t_p


def total_overhead(p, t_p, t_s):
    return p * t_p - t_s


def serial_fraction(s, p):
    if p == 1:
        return math.nan          # formula divides by (1 - 1/p) = 0
    return (1 / s - 1 / p) / (1 - 1 / p)


# ---- loading and computing -----------------------------------------------

def load_medians(path=RAW_CSV):
    """Return {(workload, n, p): median time} from the raw timings file."""
    samples = defaultdict(list)
    with open(path, newline="") as f:
        for row in csv.DictReader(f):
            key = (row["workload"], int(row["n"]), int(row["p"]))
            samples[key].append(float(row["time_sec"]))
    return {key: statistics.median(times) for key, times in samples.items()}


def compute_metrics(medians):
    rows = []
    sizes = sorted({n for (w, n, _) in medians if w == "sum_serial"})
    for n in sizes:
        t_s = medians[("sum_serial", n, 1)]
        procs = sorted(p for (w, nn, p) in medians if w == "sum_parallel" and nn == n)
        for p in procs:
            t_p = medians[("sum_parallel", n, p)]
            s = speedup(t_s, t_p)
            rows.append({
                "n": n,
                "p": p,
                "T_S": t_s,
                "T_P": t_p,
                "speedup": s,
                "efficiency": efficiency(s, p),
                "cost": cost(p, t_p),
                "overhead": total_overhead(p, t_p, t_s),
                "serial_fraction": serial_fraction(s, p),
            })
    return rows


def write_metrics(rows, path=METRICS_CSV):
    fields = ["n", "p", "T_S", "T_P", "speedup", "efficiency", "cost", "overhead",
              "serial_fraction"]
    with open(path, "w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=fields)
        writer.writeheader()
        for r in rows:
            writer.writerow({k: (r[k] if k in ("n", "p") else f"{r[k]:.6f}") for k in fields})


def print_table(rows):
    header = (f"{'n':>12} {'p':>3} {'T_S (s)':>9} {'T_P (s)':>9} {'Speedup':>8} "
              f"{'Effic.':>7} {'Cost (s)':>9} {'T_o (s)':>9} {'f (Amdahl)':>10}")
    line = "-" * len(header)
    print(line)
    print(header)
    print(line)
    last_n = None
    for r in rows:
        if last_n is not None and r["n"] != last_n:
            print(line)
        last_n = r["n"]
        f_str = "   -" if math.isnan(r["serial_fraction"]) else f"{r['serial_fraction']:.4f}"
        print(f"{r['n']:>12,} {r['p']:>3} {r['T_S']:>9.4f} {r['T_P']:>9.4f} "
              f"{r['speedup']:>8.3f} {r['efficiency']:>7.3f} {r['cost']:>9.4f} "
              f"{r['overhead']:>9.4f} {f_str:>10}")
    print(line)


# ---- bonus: isoefficiency estimate ---------------------------------------

def _fit_line(xs, ys):
    """Least-squares fit y = c + d*x, returns (c, d)."""
    k = len(xs)
    mx, my = sum(xs) / k, sum(ys) / k
    sxx = sum((x - mx) ** 2 for x in xs)
    d = sum((x - mx) * (y - my) for x, y in zip(xs, ys)) / sxx if sxx else 0.0
    return my - d * mx, d


def isoefficiency_estimate(rows, medians, target=TARGET_E):
    """Estimate the smallest n that keeps E >= target for p = 2, 4, 8, 16."""
    k = (1 - target) / target
    serial = [(n, t) for (w, n, _), t in medians.items() if w == "sum_serial"]
    a = sum(n * t for n, t in serial) / sum(n * n for n, _ in serial)

    fits = {}
    for p in sorted({r["p"] for r in rows if r["p"] > 1}):
        pts = [(r["n"], r["overhead"]) for r in rows if r["p"] == p]
        fits[p] = _fit_line([x for x, _ in pts], [y for _, y in pts])

    measured = sorted(fits)
    if len(measured) >= 2:
        c_line = _fit_line(measured, [fits[p][0] for p in measured])
        d_line = _fit_line(measured, [fits[p][1] for p in measured])
        p_next = measured[-1] * 2
        fits[p_next] = (c_line[0] + c_line[1] * p_next, d_line[0] + d_line[1] * p_next)

    print(f"\nBonus - problem size needed to keep efficiency E >= {target} as p doubles")
    print(f"(model: T_S = a*n with a = {a:.3e} s/number;  T_o = c_p + d_p*n)")
    print("-" * 64)
    print(f"{'p':>4} {'c_p (s)':>10} {'d_p (s/number)':>15} {'minimum n for E>=0.6':>24}")
    print("-" * 64)
    for p, (c, d) in sorted(fits.items()):
        denom = k * a - d
        if denom <= 0:
            need = "not reachable (per-number overhead too high)"
        else:
            need = f"{max(c / denom, 0):,.0f}"
        tag = "  (extrapolated)" if p not in measured else ""
        print(f"{p:>4} {c:>10.4f} {d:>15.3e} {need:>24}{tag}")
    print("-" * 64)


def main():
    medians = load_medians()
    rows = compute_metrics(medians)
    write_metrics(rows)
    print_table(rows)
    print(f"Saved metrics to {METRICS_CSV.relative_to(ROOT)}")
    isoefficiency_estimate(rows, medians)
    return rows


if __name__ == "__main__":
    main()
