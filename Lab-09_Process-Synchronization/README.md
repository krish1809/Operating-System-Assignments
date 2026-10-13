# Lab 9 — Process Synchronization

**Date:** 13 Oct 2026  
**Topic:** Race conditions on shared memory between processes, failed software locks, and Peterson's algorithm.

## Questions
- [`question/process_synchronization.pdf`](question/process_synchronization.pdf) — hands-on steps
- [`question/LAB-9_Submission_Checklist.pdf`](question/LAB-9_Submission_Checklist.pdf)

`starter-code/` has the supplied `race_condition.c` and `peterson_processes.c`.

## My work (`solution/`)
| Hands-on | Files | What it shows |
|---|---|---|
| 1 — Race condition | `race_condition.c`, `race_condition_nodelay.c`, `race_condition_100000.c` | Two processes increment a shared counter; the final value is wrong and varies. Tested with 100 iterations, without the delay, and with a 100 000-iteration workload. |
| 2 — Naïve locks | `strict_alternation.c`, `check_then_set.c`, `set_then_wait.c` | Strict alternation (progress violated), check-then-set (mutual exclusion violated), set-then-wait (deadlock). |
| 3 — Peterson's algorithm | `peterson.c`, `peterson_no_wait.c` | Correct mutual exclusion with `flag[]` + `turn`, and what breaks when the wait loop is removed. |

Full analysis tables and screenshots: [`report/OS_Lab9_Process_Synchronization_Report.pdf`](report/OS_Lab9_Process_Synchronization_Report.pdf)

## Screenshots
| | |
|---|---|
| ![](screenshots/hands_on_1_original.png) | ![](screenshots/hands_on_1_no_delay.png) |
| ![](screenshots/hands_on_2_check_then_set.png) | ![](screenshots/hands_on_2_set_then_wait.png) |
| ![](screenshots/hands_on_3_peterson_wait.png) | ![](screenshots/hands_on_3_peterson_no_wait.png) |

## Run
```bash
cd solution/hands_on_3 && gcc peterson.c -o peterson && ./peterson
```
