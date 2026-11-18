# Testing and verification

```bash
python -m unittest discover -s tests -v      # 38 tests, about 5 s
```

## What is tested
| File | Covers |
|---|---|
| `tests/test_scheduler.py` | All six algorithms complete every job and conserve work; textbook answers (FCFS avg wait 17.0, SJF 3.0 on bursts 24/3/3); SRTF <= SJF; idle gaps; input validation; kernel weight table anchors (1024, 110, 88761, 15); vruntime simulator matches the weight formula; Round Robin ignores nice; late arrivals do not monopolise the CPU |
| `tests/test_memory_deadlock.py` | Textbook page-fault counts (FIFO 15, LRU 12, Optimal 9); Clock hand-computed example; Optimal is a lower bound; Belady's anomaly 9 -> 10 for FIFO and never for LRU/Optimal; Banker's classic safe sequence P1 P3 P4 P0 P2; unsafe state; request GRANT / DENY / WAIT / ERROR |
| `tests/test_real_kernel.py` | Cycle finder; real-thread deadlock is detected and recovered; ordered locks never deadlock; real page faults equal pages touched; real CPU share follows nice; process detail and ancestry. Kernel tests skip automatically when not on Linux |

## Manual checks (before the demo)
1. `python run.py`, open `http://127.0.0.1:8000/api/health` and `/docs`.
2. In the dashboard click every button once; none should show a red error.
3. Start two experiments at once (two tabs): the second must get "Another experiment is running".
4. `python demo.py --auto --fast` should finish with no traceback.

## Known sources of noise
Real CPU measurements assume the rest of the machine is quiet. In the tests the tolerance for the nice experiment is deliberately generous (8 points); on an idle machine the observed error is below 0.1.
