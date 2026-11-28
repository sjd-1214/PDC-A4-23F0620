# PDC Assignment 4 – Parallel Performance Analyzer

A small benchmarking tool that measures how well a parallel program scales. It
times a serial and a parallel implementation of the same problem, computes the
standard parallel performance metrics (speedup, efficiency, cost, overhead,
Amdahl serial fraction), and plots the results automatically.

**Chosen workload: Option 3 – Monte-Carlo estimation of π with n samples.**
Random points are thrown into the unit square; the fraction landing inside the
quarter circle x² + y² ≤ 1 approaches π/4.

- **Serial version (T_S):** vectorised NumPy on a single core, processing the
  samples in cache-sized batches with pre-allocated buffers (no memory
  allocation inside the loop).
- **Parallel version (T_P):** Python `multiprocessing` with `p` worker
  processes. The n samples are split evenly; each worker gets an independent
  random stream (`numpy.random.SeedSequence.spawn`) and the hit counts are
  summed. Pool start-up is included in T_P.

Measurements were taken with the laptop in the *performance* power profile.
Every (n, p) combination is run 5 times and the **median** is used. Repeats are
interleaved (one serial run, then one run for each p, repeated 5 times) so that
CPU boost / thermal changes affect every configuration equally.

## Machine specs

| Item | Value |
|---|---|
| CPU | AMD Ryzen 7 4700U with Radeon Graphics |
| Cores / threads | 8 cores / 8 threads (no SMT) |
| RAM | 13 GiB usable |
| OS | Fedora Linux 45, kernel 7.2.11 (x86_64) |
| Python | 3.15.2 · NumPy 2.5.5 · Matplotlib 3.11.2 |

## How to run

```bash
python -m venv venv
source venv/bin/activate
pip install -r requirements.txt
python src/main.py
```

`python src/main.py` runs everything end-to-end: benchmarks →
`results/raw_timings.csv` → metrics (`results/metrics.csv` + terminal table) →
plots in `figures/`. Useful options:

```bash
python src/main.py --skip-bench          # recompute metrics + plots from existing CSV
python src/main.py --sizes 1000000 --repeats 3   # quick test run
python src/metrics.py                    # metrics only
python src/plot.py                       # plots only
```

## Project structure

```
Q1-2/Q1/          Question 1 MPI C programs (point-to-point, ring, all-to-all)
Q1-2/Q2/          Question 2 MPI C programs (collective operations)
src/main.py       serial + parallel implementations, timing loop, runs everything
src/metrics.py    speedup, efficiency, cost, overhead, serial fraction, bonus estimate
src/plot.py       the 4 plots + dashboard
results/          raw_timings.csv, metrics.csv
figures/          generated plots
```

## Results

```
------------------------------------------------------------------------------------
           n   p   T_S (s)   T_P (s)  Speedup  Effic.  Cost (s)   T_o (s) f (Amdahl)
------------------------------------------------------------------------------------
   1,000,000   1    0.0124    0.0250    0.496   0.496    0.0250    0.0126          -
   1,000,000   2    0.0124    0.0228    0.544   0.272    0.0456    0.0332     2.6757
   1,000,000   4    0.0124    0.0279    0.444   0.111    0.1116    0.0992     2.6663
   1,000,000   8    0.0124    0.0413    0.300   0.038    0.3305    0.3181     3.6649
------------------------------------------------------------------------------------
  10,000,000   1    0.1188    0.1274    0.932   0.932    0.1274    0.0086          -
  10,000,000   2    0.1188    0.0735    1.616   0.808    0.1470    0.0282     0.2377
  10,000,000   4    0.1188    0.0503    2.359   0.590    0.2014    0.0826     0.2320
  10,000,000   8    0.1188    0.0496    2.395   0.299    0.3967    0.2779     0.3343
------------------------------------------------------------------------------------
 100,000,000   1    0.7341    0.7164    1.025   1.025    0.7164   -0.0178          -
 100,000,000   2    0.7341    0.3725    1.971   0.985    0.7450    0.0109     0.0148
 100,000,000   4    0.7341    0.2049    3.584   0.896    0.8194    0.0853     0.0387
 100,000,000   8    0.7341    0.1316    5.578   0.697    1.0529    0.3188     0.0620
------------------------------------------------------------------------------------

Bonus - problem size needed to keep efficiency E >= 0.6 as p doubles
(model: T_S = a*n with a = 7.387e-09 s/sample;  T_o = c_p + d_p*n)
----------------------------------------------------------------
   p    c_p (s)  d_p (s/sample)     minimum n for E>=0.6
----------------------------------------------------------------
   2     0.0319      -2.121e-10                6,219,177
   4     0.0917      -7.193e-11               18,351,099
   8     0.2980       1.879e-10               62,910,113
  16     0.6548       7.208e-10              155,756,935  (extrapolated)
----------------------------------------------------------------
```

## Figures

### Dashboard
![Dashboard](figures/dashboard.png)

### Execution time vs. p
![Execution time vs p](figures/exec_time_vs_p.png)

### Speedup vs. p
![Speedup vs p](figures/speedup_vs_p.png)

### Efficiency vs. p
![Efficiency vs p](figures/efficiency_vs_p.png)

### Total overhead vs. p
![Total overhead vs p](figures/overhead_vs_p.png)

## Analysis

**Overhead sources.** The parallel version pays costs the serial version never
does: forking `p` worker processes, creating the pool's inter-process queues,
pickling the tasks and results, and joining the workers at the end. These costs
are almost independent of n but grow with p, which is exactly what the total
overhead plot shows: T_o = p·T_P − T_S rises from about 0.03 s at p = 2 to about
0.3 s at p = 8 for *every* problem size. The bonus fit confirms this – the
fixed term c_p roughly triples each time p doubles, while the per-sample term
d_p stays tiny. Monte-Carlo π has no communication during the computation
(each worker returns a single integer), so almost all overhead is process
management rather than data transfer.

**Efficiency trends.** Because the overhead is roughly fixed for a given p, its
impact depends on how much useful work there is. For n = 10⁶ the serial run
takes only 12 ms, which is smaller than the cost of starting the pool, so the
parallel version is *slower* than serial for every p (speedup < 1, efficiency
falling to 0.04 at p = 8). For n = 10⁷ the work is large enough to give a
speedup of 2.4×, but going from p = 4 to p = 8 gives almost no gain and
efficiency drops to 0.30. For n = 10⁸ the useful work dominates: speedup
reaches 5.6× on 8 cores and efficiency stays at 0.70. Efficiency therefore falls as p increases and rises
as n increases – the classic behaviour of a scalable parallel system.

**Scalability limits.** Keeping efficiency constant requires the problem size
to grow with p. The isoefficiency estimate says that to hold E ≥ 0.6 the
required n grows from about 6 × 10⁶ at p = 2 to 1.8 × 10⁷ at p = 4,
6.3 × 10⁷ at p = 8 and roughly 1.6 × 10⁸ at p = 16, i.e. n must grow faster than
linearly in p because the start-up overhead itself grows with p. Other limits
on this laptop are the 8 physical cores (no hyper-threading, so p > 8 cannot
help), the shared L3 cache and memory bus, and the CPU lowering its clock speed
when all cores are busy; a single-core run boosts higher than an 8-core run.

**What the speedup curve says about the parallel fraction.** For n = 10⁸ the
speedup curve follows the ideal S = p line almost exactly at p = 2 (1.97×),
stays close at p = 4 (3.58×) and bends away at p = 8 (5.58×). The Amdahl
serial fraction computed from the measurements is small, f ≈ 0.015–0.06,
meaning roughly 94–98 % of the program behaves as parallel work. However, f
*increases* with p (0.015 → 0.039 → 0.062), which a truly fixed serial part
would not do: the growing f is the process start-up overhead, which gets larger
as more workers are created. Taking f ≈ 0.06, Amdahl's law caps the speedup at
this size near 1/f ≈ 16×. For
the small sizes the computed f is large (and even above 1 for n = 10⁶). This
does not mean the algorithm is serial – it shows that the "serial part" Amdahl's
law sees is really the fixed parallel overhead, which is relatively huge when
the problem is small. The p = 1 row for n = 10⁸ shows a speedup of 1.03, i.e.
the same as serial within measurement noise. (The first two rounds at
n = 10⁸ were consistently slower for every configuration while the CPU
settled; interleaving the repeats and using the median keeps that from
biasing any single configuration.)
