# ProcessPulse - simulate the OS textbook, then measure your real kernel

Most OS course projects implement scheduling and page-replacement algorithms and stop there. You never learn whether the
simulation resembles a real operating system. **ProcessPulse closes that loop.** For each core OS topic it has two halves:

1. **Simulate** - the textbook algorithm, in plain Python, on a workload you can edit.
2. **Measure** - make the *real Linux kernel* do the same thing, read its counters, and compare.

| Topic | Simulated (textbook) | Measured on the real kernel | What the comparison shows |
|---|---|---|---|
| **CPU scheduling** | FCFS, SJF, SRTF, Round Robin, Priority, plus a **CFS-style vruntime scheduler** built from Linux's nice-to-weight table | Real busy-loop processes with different `nice` values, pinned to one core, CPU time read from `/proc/<pid>/schedstat` | Textbook Round Robin predicts equal shares and is off by 36 points. The weight formula and the vruntime simulator match the kernel to within 0.05 points. |
| **Memory** | FIFO, LRU, Optimal, Clock; **Belady's anomaly sweep** | A child process `mmap`s memory and touches it; real page faults counted with `getrusage` | The kernel faults exactly once per first-touched page: simulation says 2000 compulsory faults, kernel counts 2000. |
| **Deadlock** | Banker's safety check **and** request (avoidance) check | Two real threads on real locks deadlock; a watchdog builds the **wait-for graph** and finds the cycle | Both threads are in kernel state `S (sleeping)`. Changing lock order removes the cycle. |
| **Processes** | - | psutil + `/proc`: PID/PPID, nice, context switches, page faults, fork ancestry | Connects every other lab to real process data. |

It is a teaching tool. It does not modify the kernel, change other processes' priorities, or kill anything.

## Quick start

Requires Python 3.10+ and **Linux** for the "measure" halves (a Linux VM or WSL2 works). The simulators run anywhere.

```bash
cd processpulse
python3 -m venv .venv
source .venv/bin/activate          # Windows: .venv\Scripts\Activate.ps1
python -m pip install -r requirements.txt

python demo.py                     # terminal walkthrough (no browser needed), Enter between acts
python run.py                      # backend + dashboard at http://127.0.0.1:8000 (click 'Guided demo')
python scripts/collect_results.py  # re-run every experiment -> results/results.json
python -m unittest discover -s tests -v
```

Everything binds to `127.0.0.1` only. Interactive API docs are at `/docs`.

## Where to look

| File | Role |
|---|---|
| `processpulse/scheduler.py` | All six CPU schedulers, the kernel nice-to-weight table, `compare_all`, `simulated_shares` |
| `processpulse/memory.py` | FIFO/LRU/Optimal/Clock, `belady_sweep` |
| `processpulse/deadlock.py` | Banker's `safety_check` and `request_check` |
| `processpulse/experiments.py` | The real-kernel CPU and demand-paging experiments |
| `processpulse/waitfor.py` | Real-thread deadlock, tracked locks, wait-for graph, cycle detection |
| `processpulse/monitor.py` | Read-only process/system inspection |
| `processpulse/app.py`, `static/` | FastAPI JSON API and the browser dashboard |
| `demo.py` | The 5-act terminal demo |
| `scripts/` | `collect_results.py`, `make_figures.py`, `capture_screenshots.py`, `build_report.js` |
| `results/` | `results.json` (raw numbers), `screenshots/`, `figures/` |
| `docs/DEMO.md` | **Word-for-word demo script with timings and a fallback plan** |
| `docs/VIVA_QA.md` | Questions your professor is likely to ask, with answers |
| `docs/RESULTS.md` | Measurements from real runs (use these in your report) |
| `docs/ALGORITHMS.md`, `ARCHITECTURE.md`, `TESTING.md`, `REPORT_OUTLINE.md`, `BUILD_PLAN.md` | Supporting documentation |

## Honest limitations

- CPU results depend on the machine. A busy laptop, a VM with CPU quotas, or a different scheduler (kernels before 6.6
  use CFS, newer ones EEVDF) will shift numbers slightly. The *weights* are the same in both, so shares stay close.
- The scheduling simulators use integer ticks and ignore context-switch cost and I/O.
- The nice experiment can only *raise* nice (0 to 19); lowering below 0 needs root, which this tool never asks for.
- The thread-deadlock demo uses Python threads and a cooperative "victim aborts" recovery. Real kernels cannot
  roll back a thread; this models the *detect-then-recover* policy from the textbook.
- Measurements are pinned to a single core so processes *must* compete; on a real multi-core system they would spread out.

## Tests

`python -m unittest discover -s tests -v` runs 38 tests: textbook-known answers (FCFS wait 17, SJF 3, Belady 9 -> 10, the
classic Banker's safe sequence), invariants (Optimal is a lower bound, work is conserved), error handling, and
the real-kernel experiments (skipped automatically on non-Linux machines).
