# Build status and next steps

## Delivered
- [x] FastAPI application, local run command, browser dashboard, terminal demo
- [x] Live process table, process detail (nice, context switches, page faults), fork ancestry
- [x] FCFS, SJF, SRTF, Round Robin, Priority, **Fair (CFS-style) vruntime scheduler**
- [x] Compare-all-algorithms view and Gantt charts
- [x] FIFO, LRU, Optimal, **Clock**, **Belady's anomaly sweep**
- [x] Banker's safety algorithm **and request (avoidance) check**
- [x] **Real-kernel experiments:** nice contention, demand paging, real thread deadlock with wait-for graph
- [x] 38 unit and integration tests
- [x] Demo script, viva Q&A and results document

## Ideas that were deliberately not built
1. Disk scheduling (FCFS, SSTF, SCAN, C-SCAN).
2. Producer-consumer / readers-writers with semaphores.
3. EEVDF scheduler model (latency, not just share).
4. Saved experiment history in SQLite and CSV export.
5. cgroup memory limits to provoke real thrashing (needs privileges).

Do not claim these are implemented.
