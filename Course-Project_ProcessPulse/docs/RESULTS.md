# Measured results

Everything below came from real runs of this repository on **2026-11-18** (full raw output: `results/results.json`; the report `ProcessPulse_Report.docx` section 8 presents these with screenshots).
Machine: Ubuntu 24.04.3 LTS, Linux 7.0.0-43-generic, 16 logical CPUs (13th Gen Intel(R) Core(TM) i7-13620H), Python 3.12.3, otherwise idle desktop.
Replace or extend these with your own runs before submitting; numbers on other machines will differ slightly.

## Experiment 1 - CPU share under different nice values (all workers pinned to one core)

Produced by `python scripts/collect_results.py` (raw data in `results/results.json`), 4-second window per run.

| Nice values | Measured share (%) | Kernel weight formula (%) | Max error (points) |
|---|---|---|---|
| 0, 5, 10 | 69.70 / 22.80 / 7.50 | 69.71 / 22.80 / 7.49 | 0.01 |
| 0, 10 | 90.32 / 9.68 | 90.30 / 9.70 | 0.02 |
| 0, 0, 19 | 49.65 / 49.60 / 0.75 | 49.64 / 49.64 / 0.73 | 0.04 |
| 0, 3, 6, 9 | 52.26 / 26.89 / 13.88 / 6.98 | 52.27 / 26.85 / 13.88 / 6.99 | 0.04 |
| 0, 5, 10 | 69.76 / 22.82 / 7.43 | 69.71 / 22.80 / 7.49 | 0.06 |

Textbook Round Robin (equal quantum, ignores nice) predicts 33.3 / 33.3 / 33.3 for the first row, so it is wrong by about 36 percentage points.
The vruntime simulator in `scheduler.py` reproduces the formula within 0.6 points (see `tests/test_scheduler.py`).

**Interpretation.** The weighted-fair-share model that the Linux scheduler is built on predicts real CPU distribution very closely when tasks are purely CPU-bound.
The 4-second window, single pinned core and idle machine are favourable conditions; a loaded machine would add noise.

Per-process scheduler statistics of the first run (read from `/proc/<pid>/schedstat`):

| Worker | Nice | CPU time (ms) | Waited on run queue (ms) | Timeslices |
|---|---|---|---|---|
| W1 | 0 | 2787.9 | 1212.1 | 414 |
| W2 | 5 | 912.1 | 3089.0 | 305 |
| W3 | 10 | 300.0 | 3701.0 | 101 |

The low-priority task spends most of the window waiting, matching its small share.

## Experiment 2 - Demand paging (2000 pages x 4 KiB = 7.81 MB)

| Stage | Real minor page faults | New resident pages |
|---|---|---|
| after `mmap` (no access yet) | 0 | 0 |
| touch every page for the first time | 2000 | 2000 |
| touch every page again | 0 | 0 |

Simulator prediction: 2000 distinct pages are 2000 compulsory faults. Measured: 2000.
(`MADV_NOHUGEPAGE` is applied so transparent huge pages do not merge faults.)

## Experiment 3 - Belady's anomaly (reference string 1 2 3 4 1 2 5 1 2 3 4 5)

| Frames | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|---|
| FIFO | 12 | 12 | 9 | **10** | 5 | 5 | 5 |
| LRU | 12 | 12 | 10 | 8 | 5 | 5 | 5 |
| Optimal | 12 | 9 | 7 | 6 | 5 | 5 | 5 |
| Clock | 12 | 12 | 9 | **10** | 5 | 5 | 5 |

FIFO and Clock fault *more* with 4 frames than with 3. LRU and Optimal never increase.

## Experiment 4 - Real thread deadlock

Opposite lock order (T1: A then B, T2: B then A):

```
  0 ms  T1 acquired A
  0 ms  T2 acquired B
 50 ms  T2 requests A (held by T1) -> BLOCKS
 51 ms  T1 requests B (held by T2) -> BLOCKS
101 ms  WATCHDOG: cycle T2 -> T1 -> T2 - DEADLOCK; aborting T2
111 ms  T2 released B ; T1 acquired B ; T1 completes
```

Kernel state of both threads at detection time: `S (sleeping)` - blocked, consuming no CPU.
Same lock order for both threads: no cycle, both threads complete, watchdog never fires.

## Experiment 5 - Scheduling comparison on the dashboard's default workload

P1 (arrival 0, burst 8), P2 (1, 4), P3 (2, 9), P4 (3, 5), quantum 2.

| Algorithm | Avg waiting | Avg turnaround | Avg response | Context switches |
|---|---|---|---|---|
| FCFS | 8.75 | 15.25 | 8.75 | 3 |
| SJF | 7.75 | 14.25 | 7.75 | 3 |
| SRTF | **6.50** | **13.00** | 4.25 | 4 |
| Round Robin | 12.75 | 19.25 | 2.00 | 12 |
| Priority | 7.75 | 14.25 | 7.75 | 3 |
| Fair (CFS-style) | 13.50 | 20.00 | **0.75** | 20 |

No algorithm wins everywhere: SRTF minimises waiting, the fair scheduler minimises response time but pays in context switches.
(Fair uses the *nice* column: P2 nice 5, P4 nice 10.)

## Test suite

`python -m unittest discover -s tests` -> 38 tests, all passing on this machine.
