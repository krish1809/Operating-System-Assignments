# Lab 11 — Process Deadlock

**Date:** 03 Nov 2026  
**Topic:** Creating a real deadlock between processes, preventing it with lock ordering, recovering with a watchdog, and deadlock avoidance with the Banker's request algorithm.

## Question — [`question/Lab11_Process_Deadlock_Lab_Sheet.pdf`](question/Lab11_Process_Deadlock_Lab_Sheet.pdf)
| Exercise | Task | Solution |
|---|---|---|
| 1 | **Dining philosophers with processes**: 5 child processes, forks are lock files held with `flock()`. `./philosophers` deadlocks (left then right), `./philosophers fix` locks the lower-numbered fork first, and a parent watchdog detects no progress for 8 s and recovers with `SIGKILL`. | [`solution/philosophers.c`](solution/philosophers.c) |
| 2 | **Banker's resource-request algorithm**: ERROR if request > Need, WAIT if request > Available, otherwise pretend-grant, run `is_safe()`, then GRANT (print safe sequence) or roll back. | [`solution/bankers_request.c`](solution/bankers_request.c) |

`starter-code/` has the supplied two-process `deadlock_demo.c` and the safety-only `bankers_safety.c`.  
Compiler and run output: [`solution/test-results.txt`](solution/test-results.txt). More details: [`solution/README.md`](solution/README.md).

## Run
```bash
cd solution
gcc -Wall philosophers.c -o philosophers
./philosophers        # deadlocks, then the watchdog recovers
./philosophers fix    # ordered locking, all philosophers finish
gcc -Wall bankers_request.c -o bankers_request && ./bankers_request
```
