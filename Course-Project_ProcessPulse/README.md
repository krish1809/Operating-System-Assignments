# Course Project — ProcessPulse

**Date:** Nov 2026 (final version 18 Nov 2026)  
**Main repository:** https://github.com/krish1809/ProcessPulse

ProcessPulse covers four core OS topics in two halves each. First it **simulates** the textbook algorithm, then it **measures the real Linux kernel** doing the same thing and compares the two.

| Topic | Simulated | Measured on the real kernel |
|---|---|---|
| CPU scheduling | FCFS, SJF, SRTF, RR, Priority, CFS-style vruntime | `nice`'d busy loops pinned to one core, `/proc/<pid>/schedstat` |
| Memory | FIFO, LRU, Optimal, Clock, Belady's anomaly | `mmap` + touch, page faults counted with `getrusage` |
| Deadlock | Banker's safety and request checks | Two real threads deadlock; a watchdog builds the wait-for graph |
| Processes | — | psutil + `/proc`: PID/PPID, context switches, faults |

- **Report:** [`ProcessPulse_Report.pdf`](ProcessPulse_Report.pdf)
- **Full project README:** [`PROJECT_README.md`](PROJECT_README.md)
- **Docs:** [`docs/`](docs): architecture, algorithms, results, testing, demo script, viva Q&A
- **Results:** [`results/`](results): figures, dashboard screenshots, `results.json`

## Quick start
```bash
python3 -m venv .venv && source .venv/bin/activate
pip install -r requirements.txt
python demo.py        # terminal walkthrough
python run.py         # dashboard at http://127.0.0.1:8000
python -m unittest discover -s tests -v
```
