# Viva / Q&A preparation

First, the part that matters most. Your professor knows AI can write a project. What cannot be faked is **understanding**.
Before presenting, make sure you can do the five things below *without looking at the code*. Everything else follows.

1. Explain what `nice` does and why 0 / 5 / 10 gives roughly 70 / 23 / 7 percent.
2. Draw a Gantt chart for FCFS vs SJF on bursts 24, 3, 3 and say why SJF wins average waiting time.
3. Explain why a page fault happens on first touch, not on `mmap`.
4. Name the four Coffman conditions and say which one lock ordering breaks.
5. Trace Banker's safety algorithm on the 5-process example by hand.

If your course requires disclosing AI assistance, disclose it, and describe what you did yourself (ran the experiments,
tested on your machine, extended it). Being upfront is far safer than being found out.

## Likely questions

### About the project as a whole
**Why is this not just another scheduling simulator?**
Because every simulator is compared with the real Linux kernel. The project asks "is the textbook model true?" and answers with measurements.

**What did you actually build?**
Six CPU schedulers (including a vruntime-based one), four page-replacement algorithms with a Belady sweep, Banker's safety and
request algorithms, three real-kernel experiments, a watchdog with a wait-for-graph cycle detector, a REST API, a dashboard and 38 tests.

**What are the limitations?** (Say these before they ask.)
Integer-tick simulations; no I/O or context-switch cost; CPU experiment needs one pinned core; Linux only for the measured halves;
thread deadlock recovery is cooperative, which a real kernel could not do to arbitrary code.

### CPU scheduling
**What is nice?** A per-process hint from -20 to 19. Higher nice = lower priority. It maps to a *weight* (nice 0 = 1024, nice 10 = 110, each step about 1.25x).

**What is vruntime?** Virtual runtime. Each task's runtime is scaled by `1024 / weight`. The scheduler always runs the task with the smallest vruntime, so heavy tasks age slowly and get more CPU. That is fair-share scheduling: equal *virtual* time, unequal real time.

**Is Linux still CFS?** Since kernel 6.6 the default is EEVDF. Both use the same weights, which is why the shares still match. What changed is *how* the next task is chosen (earliest eligible virtual deadline). My simulator models the weighted-fair-share idea, not EEVDF's deadline logic; I measured shares, not latency.

**Why pin to one CPU?** On 16 cores three busy loops would each get their own core and nice would show nothing. Pinning forces competition.

**Why does Round Robin get 33% each?** Round Robin gives every process the same quantum regardless of priority, so it cannot express nice.

**Why does SJF win average waiting time?** Running short jobs first reduces the number of processes that wait behind a long one (the convoy effect). It is optimal for average waiting time but needs burst times in advance and can starve long jobs.

**What does the real "waited on runqueue" number mean?** Time a runnable task spent waiting for the CPU (`schedstat` field 2) - the real-world waiting time.

### Memory
**What is a page fault?** The CPU accessed a virtual page with no valid mapping. The kernel handles it (allocates or loads a frame) and retries the instruction. A *minor* fault needs no disk; a *major* fault does.

**Why zero faults after `mmap`?** `mmap` only creates a virtual-memory area. Physical frames are allocated lazily (demand paging) on first access.

**Why did you call `madvise(NOHUGEPAGE)`?** With transparent huge pages the kernel may map 2 MB at once, so the fault count could be far lower than one per page. (On this machine THP is in `madvise` mode, so it would not have triggered anyway; I kept the call so the experiment is correct on machines where THP is `always`.) Disabling it for the test region makes the one-fault-per-4-KiB-page behaviour visible.

**What is Belady's anomaly?** More frames causing more faults. It happens with FIFO because the set of resident pages for N+1 frames need not contain the set for N. LRU and Optimal are *stack algorithms* and are immune.

**How does Clock work?** A circular buffer with a "referenced" bit per frame and a hand. A page with bit 1 gets a second chance (bit cleared); the first page with bit 0 is evicted. It approximates LRU cheaply.

**Why do FIFO and Clock give the same numbers on the Belady string?** They happen to behave identically on this input; both can show the anomaly because neither is a stack algorithm.

### Deadlock
**Four Coffman conditions?** Mutual exclusion, hold and wait, no preemption, circular wait. All four must hold.

**Safe vs deadlocked?** Safe means *some* order lets everyone finish. Unsafe does not mean deadlocked yet - it means deadlock is *possible*. Banker's refuses to enter unsafe states.

**What does the wait-for graph show?** An edge T1 -> T2 means T1 waits for a lock T2 holds. A cycle means deadlock (for single-instance resources).

**Why did you require three consecutive polls before declaring deadlock?** A transient cycle can appear for a few microseconds while a lock changes hands. Requiring persistence avoids false alarms.

**Detection vs prevention vs avoidance?** Prevention breaks a Coffman condition (lock ordering breaks circular wait). Avoidance checks each request for safety (Banker's). Detection lets deadlock happen, finds it (wait-for graph), then recovers (abort a victim).

## Easy ways to make this project more clearly yours (do at least one)
- Add `SCAN` / `C-SCAN` disk scheduling and compare with a real `ioping` or `fio` run.
- Add an `EEVDF` scheduler and compare latency, not just share.
- Add a `nice` sweep (0..19 on two workers) and plot measured share against the weight formula.
- Run the experiment on a second machine or inside a VM and discuss differences in `docs/RESULTS.md`.
- Add a producer-consumer demo using semaphores, with the same simulate-then-measure structure.
