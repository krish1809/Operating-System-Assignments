# Architecture

```text
Browser dashboard (static/)            Terminal demo (demo.py)
        |  HTTP / JSON                         |  direct imports
        v                                      v
FastAPI app (processpulse/app.py) ------------------+
   |            |             |              |
   v            v             v              v
scheduler.py  memory.py   deadlock.py    monitor.py
(6 CPU algos) (4 page     (Banker's      (psutil, /proc)
 + weight      algos +     safety +
 table)        Belady)     request)
   \            |             /
    \           |            /
     +---- experiments.py  waitfor.py ----+
           (real-kernel measurement)
                   |
                   v
   Linux kernel: /proc/<pid>/schedstat, getrusage, mmap,
                 sched_setaffinity, setpriority, futex-blocked threads
```

## Backend monitor
`TraceMiddleware` in `app.py` records every `/api` call (method, path, status, time, handler, engine function, request and response JSON) in a 200-entry ring buffer, prints a one-line log to the terminal, and serves the buffer at `/api/trace`. The dashboard polls it and shows it beside the labs, so a demo can show the frontend and backend working together.

## Design decisions
- **Simulate, then measure.** Pure algorithm modules (`scheduler`, `memory`, `deadlock`) make a *prediction*. `experiments` and `waitfor` run the same scenario on the real kernel. The API returns both so they can be compared in one view.
- **Pure functions for the simulators.** Plain Python values in, dictionaries out: easy to unit test and to reuse from both the API and `demo.py`.
- **Measurements are isolated.** The paging experiment runs in a fresh child process so the server's own page faults do not pollute the counters. CPU workers are separate processes pinned to one core and always killed in a `finally`.
- **One experiment at a time.** A lock in `app.py` returns HTTP 409 for overlapping experiments, since two simultaneous CPU measurements would corrupt each other.
- **Read-only and local.** No endpoint kills or re-prioritises arbitrary processes; only the short-lived workers this program started are touched. The server binds to `127.0.0.1`.
- **Safe UI rendering.** Process names come from the host, so the dashboard builds DOM nodes with `textContent` only.
- **Graceful degradation.** `/api/capabilities` reports whether Linux features are available; on other platforms the simulators work and the "measure" buttons are disabled.

## API
| Method | Path | Purpose |
|---|---|---|
| GET | `/api/health`, `/api/capabilities` | Status, kernel version, available algorithms |
| GET | `/api/stats`, `/api/processes`, `/api/process/{pid}`, `/api/ancestry` | Live host data |
| POST | `/api/schedule`, `/api/schedule/compare` | One algorithm / all algorithms |
| POST | `/api/experiments/cpu-nice` | Real nice-contention experiment |
| POST | `/api/memory`, `/api/memory/belady` | Page replacement / frame sweep |
| POST | `/api/experiments/demand-paging` | Real page-fault measurement |
| POST | `/api/deadlock`, `/api/deadlock/request` | Banker's safety / request check |
| POST | `/api/experiments/thread-deadlock` | Real deadlock + wait-for graph |
| GET | `/api/trace` | Recent backend requests (handler, engine function, JSON in/out) for the dashboard's **Backend live** panel |
| GET | `/docs` | Interactive OpenAPI documentation |
