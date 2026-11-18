# Course project report outline

1. **Title:** ProcessPulse - Validating OS Scheduling, Paging and Deadlock Models Against the Real Linux Kernel
2. **Abstract:** OS courses teach algorithms as idealised models. This project implements them as simulators and then measures the corresponding behaviour of a real Linux kernel to test how well each model predicts reality.
3. **Problem statement:** Simulations alone cannot show whether a model is accurate or only plausible.
4. **Objectives:** (a) implement textbook algorithms; (b) design real-kernel experiments for CPU share, page faults and deadlock; (c) quantify the gap between prediction and measurement.
5. **Background:** Process states, scheduling criteria, nice and weights, vruntime / CFS / EEVDF, demand paging, page replacement, Belady's anomaly, Coffman conditions, Banker's algorithm, wait-for graphs.
6. **System design:** Include the diagram from ARCHITECTURE.md; explain the simulate / measure / compare structure.
7. **Implementation:** One subsection per module; key data structures (ready queue, vruntime map, frame list with use bits, wait-for graph as a dict).
8. **Experiments and results:** Use `docs/RESULTS.md` as a template, but **re-run on your own machine** and paste your own numbers and screenshots. Discuss each gap between simulation and measurement.
9. **Testing:** Test command, categories (known textbook answers, invariants, real-kernel tests) and your results.
10. **Limitations:** Integer-tick simulation, one pinned core, Linux only, cooperative deadlock recovery, noise on busy machines, EEVDF vs CFS.
11. **Future scope:** EEVDF latency model, disk scheduling, semaphores / producer-consumer with the same two-halves structure, cgroup-limited memory for real thrashing.
12. **Conclusion:** What the measurements confirmed (nice weights, demand paging) and what the simulators cannot capture.
13. **References:** Silberschatz et al., *Operating System Concepts*; Linux `sched(7)`, `proc(5)`, `mmap(2)`, `getrusage(2)`; kernel documentation for the scheduler.

Write the results section from experiments you actually ran. Do not copy numbers you did not measure.
