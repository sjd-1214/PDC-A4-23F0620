"""Q3 Part C: plots from metrics.csv saved to figures/."""

import csv
from collections import defaultdict
from pathlib import Path

import matplotlib

matplotlib.use("Agg")            # draw to files, no window needed
import matplotlib.pyplot as plt  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
METRICS_CSV = ROOT / "results" / "metrics.csv"
FIG_DIR = ROOT / "figures"


def load(path=METRICS_CSV):
    """Return {n: list of row dicts sorted by p}."""
    by_n = defaultdict(list)
    with open(path, newline="") as f:
        for row in csv.DictReader(f):
            r = {k: float(v) for k, v in row.items()}
            r["n"], r["p"] = int(r["n"]), int(r["p"])
            by_n[r["n"]].append(r)
    for rows in by_n.values():
        rows.sort(key=lambda r: r["p"])
    return dict(sorted(by_n.items()))


def _label(n):
    return f"n = $10^{{{len(str(n)) - 1}}}$" if str(n).strip("0") == "1" else f"n = {n:,}"


def _setup(ax, procs, title, ylabel):
    ax.set_title(title)
    ax.set_xlabel("Number of processes p")
    ax.set_ylabel(ylabel)
    ax.set_xscale("log", base=2)
    ax.set_xticks(procs)
    ax.set_xticklabels([str(p) for p in procs])
    ax.grid(True, which="both", alpha=0.3)
    ax.legend()


def draw_time(ax, data):
    for n, rows in data.items():
        ax.plot([r["p"] for r in rows], [r["T_P"] for r in rows], marker="o", label=_label(n))
    ax.set_yscale("log")
    _setup(ax, _procs(data), "Execution time vs. p", "Parallel time T_P (seconds, log scale)")


def draw_speedup(ax, data):
    procs = _procs(data)
    for n, rows in data.items():
        ax.plot([r["p"] for r in rows], [r["speedup"] for r in rows], marker="o", label=_label(n))
    ax.plot(procs, procs, "k--", label="Ideal (S = p)")
    _setup(ax, procs, "Speedup vs. p", "Speedup S = T_S / T_P (×)")


def draw_efficiency(ax, data):
    for n, rows in data.items():
        ax.plot([r["p"] for r in rows], [r["efficiency"] for r in rows], marker="o", label=_label(n))
    ax.axhline(1.0, color="k", linestyle="--", linewidth=1, label="Ideal (E = 1)")
    ax.set_ylim(bottom=0)
    _setup(ax, _procs(data), "Efficiency vs. p", "Efficiency E = S / p (fraction)")


def draw_overhead(ax, data):
    for n, rows in data.items():
        ax.plot([r["p"] for r in rows], [r["overhead"] for r in rows], marker="o", label=_label(n))
    ax.axhline(0.0, color="k", linewidth=0.8)
    _setup(ax, _procs(data), "Total overhead vs. p", "T_o = p·T_P − T_S (seconds)")


def _procs(data):
    return sorted({r["p"] for rows in data.values() for r in rows})


PLOTS = [
    ("exec_time_vs_p.png", draw_time),
    ("speedup_vs_p.png", draw_speedup),
    ("efficiency_vs_p.png", draw_efficiency),
    ("overhead_vs_p.png", draw_overhead),
]


def main():
    data = load()
    FIG_DIR.mkdir(exist_ok=True)

    for filename, draw in PLOTS:
        fig, ax = plt.subplots(figsize=(7, 5))
        draw(ax, data)
        fig.tight_layout()
        fig.savefig(FIG_DIR / filename, dpi=150)
        plt.close(fig)

    fig, axes = plt.subplots(2, 2, figsize=(14, 10))
    for ax, (_, draw) in zip(axes.flat, PLOTS):
        draw(ax, data)
    fig.suptitle("Sum of n Numbers: Parallel Performance Dashboard", fontsize=16)
    fig.tight_layout()
    fig.savefig(FIG_DIR / "dashboard.png", dpi=150)
    plt.close(fig)

    print(f"Saved {len(PLOTS) + 1} figures to {FIG_DIR.relative_to(ROOT)}/")


if __name__ == "__main__":
    main()
