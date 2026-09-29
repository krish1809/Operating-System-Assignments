# Lab 7 — Segmentation

**Date:** 29 Sep 2026  
**Topic:** Simulating segmented memory: address translation, protection and allocation.

## Question — [`question/LAB-7_Segmentation.pdf`](question/LAB-7_Segmentation.pdf)
| Module | Task | Solution |
|---|---|---|
| 1 | **Downward-growing stack translation** — `PA = Base − Offset`, bound check raises a segmentation fault | [`solution/q1.c`](solution/q1.c) |
| 2 | **Multi-ring privilege checker** — `min_ring` per segment (Ring 0 kernel … Ring 3 user), deny with *PRIVILEGE VIOLATION* | [`solution/q2.c`](solution/q2.c) |
| 3 | **Best-fit allocation with block splitting** — `best_fit_allocate(req_size)` | [`solution/q3.c`](solution/q3.c) |
| 4 | **Memory compaction & byte migration** — `compact_memory()` using `memmove()` on simulated `char RAM[1000]` | [`solution/q4.c`](solution/q4.c) |

Detailed explanation and expected output: [`solution/NOTES.md`](solution/NOTES.md).  
`tutorial-29-09/` contains the segment-table programs from the morning tutorial.

## Screenshots
| Q1 | Q2 | Q3 | Q4 |
|---|---|---|---|
| ![](screenshots/q1.png) | ![](screenshots/q2.png) | ![](screenshots/q3.png) | ![](screenshots/q4.png) |

## Run
```bash
cd solution && for q in q1 q2 q3 q4; do gcc $q.c -o $q && ./$q; done
```
