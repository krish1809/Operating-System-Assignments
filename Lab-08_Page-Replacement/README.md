# Lab 8 — Page Replacement Policies

**Date:** 06 Oct 2026  
**Topic:** FIFO, LRU and Optimal page replacement applied to real-life caching problems.

## Question — [`question/Page_Replacement_Hands_on.pdf`](question/Page_Replacement_Hands_on.pdf)
| Hands-on | Scenario | Policy | Solution |
|---|---|---|---|
| 1 | Toll plaza FASTag reader with K-slot memory (hit = 1 s, miss = 5 s); find minimum slots within a time limit | FIFO | [`solution/handson1.c`](solution/handson1.c) |
| 2 | Phone RAM manager — evict least recently used app | LRU | [`solution/handson2.c`](solution/handson2.c) |
| 3 | Mechanic's tool belt — evict the tool needed farthest in the future | Optimal | [`solution/handson3.c`](solution/handson3.c) |
| 4 | Offline music storage — compare policies | Optimal & LRU | [`solution/handson4.c`](solution/handson4.c) |

Full write-up: [`solution/NOTES.md`](solution/NOTES.md). `tutorial-code/` has the in-class FIFO, LRU and Optimal implementations.

## Screenshots
| 1 | 2 | 3 | 4 |
|---|---|---|---|
| ![](screenshots/q1.png) | ![](screenshots/q2.png) | ![](screenshots/q3.png) | ![](screenshots/q4.png) |

## Run
```bash
cd solution && for h in handson1 handson2 handson3 handson4; do gcc $h.c -o $h && ./$h; done
```
