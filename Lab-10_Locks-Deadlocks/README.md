# Lab 10 — Locks, Dining Philosophers & Deadlocks

**Date:** 27 Oct 2026 (lab) · 28 Oct 2026 (submission)  
**Topic:** Lamport's Bakery lock, mutex between processes, Dining Philosophers, deadlock detection and the Banker's algorithm.

## Question — [`question/LAB-10.pdf`](question/LAB-10.pdf)
Five hands-on sections. `starter-code/` holds the five supplied programs unchanged; `solution/` holds every variant I built.

| Hands-on | Starter | My modified versions |
|---|---|---|
| 1 — Bakery algorithm | `bakery_processes.c` | `bakery_nproc5.c`, `bakery_nproc8.c`, `bakery_iter100.c`, `bakery_without_choosing_wait.c` (shows why `choosing[]` is needed) |
| 2 — Mutex between processes | `mutex_processes.c` | `mutex_long_cs.c` (long critical section, timing comparison) |
| 3 — Dining Philosophers | `dining_philosophers.c` | `dining_meals20.c` |
| 4 — Deadlock detection | `deadlock_detection.c` | `deadlock_seven_process_graph.c`, `deadlock_p3_scanner.c`, `deadlock_recovery.c` |
| 5 — Banker's algorithm | `bankers_algorithm.c` | `banker_a_alloc4_free2.c`, `banker_a_requests1.c`, `banker_multiresource.c` |

`experiment_logs/` contains the raw output of every run used in the report.

## Report
[`report/OS_Lab10_Report.pdf`](report/OS_Lab10_Report.pdf) (editable `.docx` alongside): tables, observations and answers for all five sections.

## Run
```bash
cd solution
gcc bakery_nproc5.c -o bakery5 && ./bakery5
gcc deadlock_recovery.c -o recovery && ./recovery
gcc banker_multiresource.c -o banker && ./banker
```
