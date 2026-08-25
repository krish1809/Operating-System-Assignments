# Lab 4 — CPU Scheduling Simulator

**Date:** 25 Aug 2026  
**Topic:** A modular discrete-time CPU scheduler simulator in C, modified to implement new policies.

## Question — [`question/Tasks.txt`](question/Tasks.txt)
| Task | Requirement | Changed file |
|---|---|---|
| 1 | Turn FCFS into **LCFS** — pick the READY process with the latest arrival | `algorithms/fcfs.c` |
| 2 | Turn SJF into **Longest Job First (LJF)** | `algorithms/sjf.c` |
| 3 | **SRTF** that first prefers READY processes with remaining time ≤ 3 | `algorithms/srtf.c` |
| 4 | **Priority scheduling with aging**: `effective = priority − waiting/3`, never below 1 | `algorithms/priority.c` |

## Code structure (`src/`)
| File | Role |
|---|---|
| `main.c` | Builds the process set (`add_process(&sim, pid, arrival, burst, priority)`) and runs each algorithm |
| `simulator.c/.h` | Time-stepped simulation loop, state transitions, Gantt chart |
| `process.c/.h`, `queue.c/.h` | Process control block and ready queue |
| `metrics.c/.h` | Waiting, turnaround and response time, averages |
| `algorithms/*.c` | FCFS/LCFS, SJF/LJF, SRTF, Round Robin, Priority (+aging) |

## Run
```bash
cd src
gcc -Wall main.c simulator.c process.c queue.c metrics.c algorithms/*.c -o scheduler
./scheduler
```
