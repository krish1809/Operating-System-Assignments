# Algorithm notes

## CPU scheduling
- **FCFS:** run in arrival order; non-preemptive. Suffers the convoy effect.
- **SJF:** among ready processes pick the smallest burst; non-preemptive. Optimal average waiting time for non-preemptive scheduling.
- **SRTF:** preemptive SJF; every tick run the process with least remaining time.
- **Round Robin:** rotate with a time quantum. Good response time, many context switches.
- **Priority:** pick the smallest priority number; non-preemptive. Can starve low-priority work.
- **Fair (CFS-style):** each process has a `vruntime`. The ready process with the smallest `vruntime` runs, and its `vruntime` grows by `ticks x 1024 / weight`. `weight` comes from the kernel's nice-to-weight table (`NICE_TO_WEIGHT`, nice 0 = 1024, nice 10 = 110, about 1.25x per step). A newly arrived process starts at the minimum `vruntime` of the ready queue so it neither starves others nor gets a catch-up burst. Long-run share of task i = `weight_i / sum(weights)`.

Per process:
- Turnaround = Completion - Arrival
- Waiting = Turnaround - Burst
- Response = First CPU start - Arrival

CPU utilisation = busy time / makespan. Context switches = contiguous runs of one process minus one. Time is in integer ticks; hardware context-switch cost and I/O are not modelled.

## Page replacement
- **FIFO:** evict the page resident longest.
- **LRU:** evict the least recently used page.
- **Optimal:** evict the page whose next use is farthest away (needs the future; a benchmark only).
- **Clock (second chance):** frames form a circle with a use bit each; new pages get bit 1. On a fault the hand clears set bits as it passes and evicts the first frame whose bit is 0.
- **Belady's anomaly:** FIFO (and Clock) can fault more with more frames. LRU and Optimal are *stack algorithms*: the set of pages held with N frames is always a subset of the set held with N+1, so they cannot.

## Banker's algorithm
- Need = Maximum - Allocation. Work = Available.
- **Safety check:** repeatedly find an unfinished process with Need <= Work, assume it finishes and returns its Allocation to Work. All finish => safe.
- **Request check:** (1) request <= Need else error; (2) request <= Available else wait; (3) pretend to grant and run the safety check; grant only if still safe.
- Safe does not mean "no deadlock now"; unsafe does not mean "deadlocked now". Safe = a completion order exists.

## Wait-for graph (deadlock detection)
Nodes are threads. Edge `T1 -> T2` means T1 waits for a lock T2 holds. With single-instance locks, a **cycle is a deadlock**. The watchdog polls every 20 ms and requires the same cycle on three polls (about 60 ms) to avoid false positives from a lock changing hands. Recovery: choose a victim (highest-numbered thread in the cycle), make it release what it holds, and let the rest continue.

## Real-kernel experiments
- **Nice contention:** spawn one `while True: pass` process per nice value, pin all to one core (`os.sched_setaffinity`), set `os.setpriority`, wait 0.4 s, read `/proc/<pid>/schedstat` before and after the window. Field 1 is time on CPU in ns, field 2 is time waiting on the run queue, field 3 is the number of timeslices.
- **Demand paging:** in a fresh child process, `mmap` anonymous memory with `MADV_NOHUGEPAGE`, then compare `getrusage().ru_minflt` and `/proc/self/statm` after mmap, after first touch, and after a second touch.
