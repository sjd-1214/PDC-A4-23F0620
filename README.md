# PDC Assignment 4 – Parallel Performance Analyzer

Benchmarks a serial vs. parallel implementation, computes parallel performance metrics, and plots them automatically.

**Workload: Option 1 – Sum of n numbers (1 + 2 + … + n).** Serial: one process runs `sum(range(1, n+1))`. Parallel: Python `multiprocessing` splits 1…n into `p` equal ranges, each worker sums its range, and the partial sums are added. Both versions use the same pure-Python summation, so the speedup measures only the effect of adding processes. Every result is checked against n(n+1)/2. Each (n, p) is run 5 times (interleaved) and the median is used.

Q1 and Q2 MPI programs are in `Q1-2/`.

## Machine

AMD Ryzen 7 4700U (8 cores / 8 threads) · 13 GiB RAM · Fedora Linux 45 · Python 3.15, Matplotlib 3.11 · performance power profile

## Run

```bash
pip install -r requirements.txt
python src/main.py
```

Outputs `results/raw_timings.csv`, `results/metrics.csv`, and plots in `figures/`.

## Results

```
           n   p   T_S (s)   T_P (s)  Speedup  Effic.  Cost (s)   T_o (s) f (Amdahl)
   1,000,000   1    0.0193    0.0261    0.738   0.738    0.0261    0.0069          -
   1,000,000   2    0.0193    0.0192    1.004   0.502    0.0384    0.0191     0.9918
   1,000,000   4    0.0193    0.0205    0.942   0.235    0.0819    0.0626     1.0827
   1,000,000   8    0.0193    0.0288    0.671   0.084    0.2300    0.2108     1.5614
  10,000,000   1    0.1921    0.1958    0.981   0.981    0.1958    0.0037          -
  10,000,000   2    0.1921    0.1080    1.779   0.889    0.2160    0.0239     0.1243
  10,000,000   4    0.1921    0.0677    2.839   0.710    0.2707    0.0786     0.1364
  10,000,000   8    0.1921    0.0634    3.031   0.379    0.5070    0.3149     0.2342
 100,000,000   1    1.1524    1.1319    1.018   1.018    1.1319   -0.0205          -
 100,000,000   2    1.1524    0.5746    2.006   1.003    1.1492   -0.0032    -0.0028
 100,000,000   4    1.1524    0.3097    3.721   0.930    1.2388    0.0864     0.0250
 100,000,000   8    1.1524    0.1964    5.866   0.733    1.5715    0.4191     0.0520

Bonus – minimum n for E >= 0.6:  p=2: 2.8e6   p=4: 9.2e6   p=8: 4.2e7   p=16: 1.7e8 (extrapolated)
```

## Figures

![Dashboard](figures/dashboard.png)

| | |
|---|---|
| ![Execution time](figures/exec_time_vs_p.png) | ![Speedup](figures/speedup_vs_p.png) |
| ![Efficiency](figures/efficiency_vs_p.png) | ![Overhead](figures/overhead_vs_p.png) |

## Analysis

**Overhead sources.** The parallel version must fork worker processes, set up inter-process queues, send each worker its range, collect the partial sums and join the workers. Workers exchange only two integers in and one out, so overhead is process management, not data transfer. Total overhead T_o grows quickly with p, from about 0.02 s at p = 2 to 0.2–0.4 s at p = 8. At p = 8 it also grows with n, because all cores busy at once run at a lower clock speed than a single core.

**Efficiency trends.** At n = 10⁶ the serial sum takes only 19 ms, about the same as starting the pool, so the parallel version never beats serial by more than 1.0× and is slower at p = 8. At n = 10⁷ speedup reaches 3.0×, but p = 8 adds little over p = 4 and efficiency falls to 0.38. At n = 10⁸ useful work dominates: speedup is 2.0× at p = 2, 3.7× at p = 4 and 5.9× at p = 8, with efficiency 0.73. Efficiency falls as p grows and rises as n grows, the expected behaviour of a scalable system.

**Scalability limits.** Holding E ≥ 0.6 needs n ≈ 2.8 × 10⁶ at p = 2, 9.2 × 10⁶ at p = 4 and 4.2 × 10⁷ at p = 8, so n must grow faster than p because start-up cost itself grows with p. Hardware limits are the 8 physical cores and lower all-core clock speeds. Note that NumPy can sum the same numbers on one core about 30× faster; such memory-bound work would leave too little computation for multiprocessing to pay off, so this experiment isolates parallel scaling of the same algorithm.

**Parallel fraction.** For n = 10⁸ the speedup curve matches the ideal line at p = 2, stays close at p = 4 and bends at p = 8. The Amdahl serial fraction is small (f ≈ 0–0.05), so about 95 % or more of the work is parallel, capping speedup near 1/f ≈ 20×. Because f increases with p, the "serial part" is really growing start-up overhead rather than serial code; at small n this overhead dominates, pushing f close to or above 1.
