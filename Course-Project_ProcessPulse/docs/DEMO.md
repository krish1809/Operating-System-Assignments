# Demo script (about 7 minutes)

**Goal of the demo:** show that you did not just code algorithms - you *tested them against a real operating system*.
Say that sentence in the first 20 seconds.

## Before you present (2 minutes, do it 10 minutes early)

```bash
cd processpulse && source .venv/bin/activate
python -m unittest discover -s tests          # expect: OK
python demo.py --act 2 --fast                 # expect: MEASURED close to "kernel formula"
python run.py                                 # leave running; open http://127.0.0.1:8000 in the browser
```

- Close heavy programs (browsers with many tabs, builds) before the CPU measurement. Noise is the only thing that can hurt it.
- Keep **two windows ready**: the terminal (`python demo.py`) and the dashboard. If the browser misbehaves, the terminal demo covers everything.
- Plug in the laptop. Battery saver / CPU-frequency throttling makes the numbers wobble.

## Fastest option: the guided demo (about 1.5 minutes, hands-free)

Open the dashboard and click **Guided demo**. It plays eight steps by itself (switching tabs, clicking buttons, explaining each step in the blue banner) while the **Backend live** panel on the right shows every request the page sends: method, path, handler function, the simulator or experiment behind it, and the JSON in and out. Keep the terminal running `python run.py` visible too; it prints one `[backend] ...` line per request. Use **Pause** to talk over a step.

Suggested one-line framing: "The left is the frontend, the right is the backend; every click you see becomes one of these API calls, and the real-kernel ones really start processes on this machine."

## Run of show (manual, about 7 minutes)

| Time | What you do | What you say |
|---|---|---|
| 0:00 | Show the dashboard header | "ProcessPulse simulates OS algorithms and then measures the real Linux kernel on the same question, so I can check whether the textbook model is true. This machine runs Linux 7.0 with 16 cores." |
| 0:30 | **Processes** tab; click a row | "This is the kernel's process table. Each process has a PID, a parent, a nice value, context-switch counters and page-fault counters. These counters are what I measure later." Point at the fork ancestry: "systemd to my shell to this server: a chain of `fork()` calls." |
| 1:30 | **CPU Lab** > *Compare all algorithms* (default workload) | "Same four jobs, six algorithms. SRTF wins waiting time, the fair scheduler wins response time, Round Robin pays with many context switches. There is no single best, only a trade-off." |
| 2:30 | Scroll to *Measure*; leave nice `0, 5, 10`; click **Run on the real kernel** (3 s wait) | "Now the real kernel. I start three busy-loop processes with nice 0, 5, 10 and force them onto one core with `sched_setaffinity` so they must share it. Textbook Round Robin says one third each. Watch." |
| 3:15 | Point at the four bars | "Grey is Round Robin: 33% each, wrong by 36 points because it ignores nice. Blue is my vruntime simulation, yellow is the kernel's weight table, green is **measured**. Green matches blue and yellow within a few hundredths of a percent. Nice 10 gets 7.5% because its weight is 110 against 1024: the kernel keeps virtual runtime, `vruntime += time * 1024 / weight`, and always runs the smallest." |
| 4:00 | **Memory Lab** > run *Belady's anomaly* sweep | "More frames should mean fewer page faults. On this string FIFO goes from 9 faults with 3 frames to **10** with 4. That is Belady's anomaly. LRU and Optimal never do it because they are stack algorithms." |
| 4:50 | Click *demand paging* (Run on the real kernel) | "I ask the kernel for 8 MB with `mmap`: zero page faults, zero RAM used. It was only a promise. I touch each page: exactly 2000 faults, one per page. Touch again: zero. My simulator predicted 2000 compulsory faults." |
| 5:40 | **Deadlock Lab** > click the first thread button (opposite order) | "Two real threads, opposite lock order. Each holds one lock and waits for the other: hold-and-wait plus circular wait. A watchdog builds the wait-for graph and found the cycle. The kernel reports both threads sleeping, not spinning: that is what a deadlock looks like." |
| 6:30 | Click the second button (same order) | "Same program, but both threads lock A then B. The cycle cannot form, so it never deadlocks. Breaking one Coffman condition is deadlock *prevention*." |
| 6:50 | Close | "So: three textbook models, each validated against the kernel. The CPU model matched within 0.05 points; page faults matched exactly." |

## Fallback plan

| Problem | Do this |
|---|---|
| Browser or server will not start | `python demo.py` in the terminal - same five acts, no browser. |
| Measured CPU shares look off | Say so. "The machine is busy; the weights are the same, the shares drift." Re-run once with a 5 s window. Honesty scores better than a hidden problem. |
| Question you cannot answer | "I have not tested that. My guess is ..., and here is how I would check." |
| Time is short | Do only Compare all, the nice experiment, and the deadlock demo. |

## Optional live add-ons (impress, don't depend on them)

- While the nice experiment runs, in another terminal run `top -p <pid>` or `htop` to show the same split in a standard tool.
- Change nice values live: `0, 0, 19` shows two equal tasks and one starved task (about 49.6 / 49.6 / 0.7 percent on the reference run).
- Edit one burst in the CPU table and re-run *Compare all* to show how the ranking changes.
