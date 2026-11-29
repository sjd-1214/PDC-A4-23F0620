# PDC Assignment 4 – Parallel Performance Analyzer

An end-to-end benchmark that times a serial and a parallel program, computes standard parallel performance metrics, and plots the results automatically. The repo also contains the MPI programs for Questions 1 and 2.

**Key result:** summing 10⁸ numbers runs **5.9× faster on 8 cores** (73 % efficiency), while for 10⁶ numbers process start-up costs more than the work itself.

## Workload – Option 1: Sum of n numbers

| Version | Implementation |
|---|---|
| Serial (T_S) | One process computes `sum(range(1, n+1))` |
| Parallel (T_P) | `multiprocessing.Pool` splits 1…n into `p` equal ranges; each worker sums its range and the partial sums are added |

- Both versions use the same pure-Python summation, so the speedup reflects only the added processes.
- Every result is verified against n(n+1)/2.
- Grid: n ∈ {10⁶, 10⁷, 10⁸} × p ∈ {1, 2, 4, 8}, 5 interleaved runs each, median reported. Pool start-up is included in T_P.

## Machine

| CPU | Cores / threads | RAM | OS | Software |
|---|---|---|---|---|
| AMD Ryzen 7 4700U | 8 / 8 | 14 GB | Fedora Linux 45 (kernel 7.2) | Python 3.15, Matplotlib 3.11 |

Measured in the *performance* power profile.

## Run

```bash
python -m venv venv && source venv/bin/activate
pip install -r requirements.txt
python src/main.py                # benchmark → metrics → plots (~25 s)
```

`python src/main.py --skip-bench` rebuilds metrics and plots from the existing CSV.

## Structure

```
src/main.py       serial + parallel sum, timing loop (Part A)
src/metrics.py    speedup, efficiency, cost, overhead, serial fraction (Part B)
src/plot.py       4 plots + dashboard (Part C)
results/          raw_timings.csv, metrics.csv
figures/          generated plots
Q1-2/Q1, Q1-2/Q2  MPI C programs for Questions 1 and 2
```

Metrics: S = T_S / T_P · E = S / p · C = p·T_P · T_o = p·T_P − T_S · f = (1/S − 1/p) / (1 − 1/p)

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

**Overhead sources.** The parallel version pays costs the serial one never does: forking workers, creating inter-process queues, sending each worker its range, collecting partial sums and joining the pool. Each worker receives two integers and returns one, so the overhead is process management, not data transfer. Total overhead T_o grows with p, from about 0.02 s at p = 2 to 0.2–0.4 s at p = 8. At p = 8 it also grows with n, because a CPU with all cores busy runs at a lower clock than a single boosted core.

**Efficiency trends.** At n = 10⁶ the serial sum takes 19 ms, roughly the cost of starting the pool, so parallelism never helps and p = 8 is slower than serial. At n = 10⁷ speedup reaches 3.0×, but p = 8 adds little over p = 4 and efficiency drops to 0.38. At n = 10⁸ useful work dominates: 2.0× at p = 2, 3.7× at p = 4 and 5.9× at p = 8. Efficiency falls as p grows and rises as n grows – the signature of a scalable parallel system.

**Scalability limits.** Keeping E ≥ 0.6 requires n ≈ 2.8 × 10⁶ at p = 2, 9.2 × 10⁶ at p = 4 and 4.2 × 10⁷ at p = 8: the problem must grow faster than p because the start-up cost itself grows with p. Hard limits are the 8 physical cores and the lower all-core clock speed. On one core NumPy can sum the same range about 30× faster; that memory-bound work leaves too little computation for multiprocessing to pay off, so this experiment deliberately measures the scaling of one algorithm.

**Parallel fraction.** For n = 10⁸ the speedup curve matches the ideal line at p = 2, stays close at p = 4 and bends at p = 8. The Amdahl serial fraction is small (f ≈ 0–0.05), meaning about 95 % or more of the work is parallel and speedup is capped near 1/f ≈ 20×. Because f rises with p, the "serial part" is really growing start-up overhead rather than serial code; at small n that overhead dominates and pushes f to 1 or above.

## Questions 1 & 2 (MPI)

```bash
cd Q1-2/Q1   # or Q1-2/Q2
mpicc -Wall -o prog Q01_part_a_chain.c && mpirun -np 4 ./prog
```

| Program | Run with | Description |
|---|---|---|
| `Q01_part_a_chain.c` | `-np 4` | Point-to-point chain 42 → 84 → 94 |
| `Q01_part_b_blocking.c` | `-np 4`, `-np 6` | Ring with blocking send/recv, even/odd ordering |
| `Q01_part_b_nonblocking.c` | `-np 4`, `-np 6` | Ring with `MPI_Isend`/`MPI_Irecv` + `MPI_Waitall` |
| `Q01_part_c_alltoall.c` | `-np 3` | All-to-all exchange, deadlock-free pairwise ordering |
| `Q02_part_a_scatter_reduce_sum.c` | `-np 1, 2, 4` | Array sum with `MPI_Scatter` + `MPI_Reduce` |
| `Q02_part_b_bcast_gather_primes.c` | `-np 4 ./prog 2 100000` | Prime counter with `MPI_Bcast` + `MPI_Gather` (9592 primes) |
| `Q02_part_c_matvec_scatter_gather.c` | `-np 2`, `-np 4` | Matrix-vector product with `MPI_Scatter` + `MPI_Gather` |
