"""Real-kernel experiments.

Every simulator in ProcessPulse predicts something. The functions here make the *actual*
Linux kernel do the same thing and measure it, so prediction and reality can be compared.
They only read counters; the only side effects are short-lived child processes/threads that
this module starts itself and always cleans up.
"""
import json
import os
import platform
import subprocess
import sys
import time

import psutil

from .scheduler import predicted_shares, simulated_shares, weight_for_nice


def capabilities():
    linux = sys.platform.startswith("linux")
    return {
        "linux": linux,
        "kernel": platform.release(),
        "cpus": os.cpu_count(),
        "schedstat": linux and os.path.exists("/proc/self/schedstat"),
        "can_pin_cpu": hasattr(os, "sched_setaffinity"),
        "experiments_available": linux and hasattr(os, "sched_setaffinity"),
    }


def _require_linux():
    if not capabilities()["experiments_available"]:
        raise ValueError("Real-kernel experiments need Linux (they use /proc and sched_setaffinity).")


# --------------------------------------------------------------------------- CPU / nice

def _cpu_ns(pid):
    """(on-CPU ns, runqueue-wait ns, timeslices) for a pid, from /proc/<pid>/schedstat."""
    try:
        with open(f"/proc/{pid}/schedstat") as fh:
            run_ns, wait_ns, slices = (int(x) for x in fh.read().split())
        return run_ns, wait_ns, slices
    except (OSError, ValueError):
        t = psutil.Process(pid).cpu_times()
        return int((t.user + t.system) * 1e9), None, None


def _quietest_cpu():
    allowed = sorted(os.sched_getaffinity(0))
    load = psutil.cpu_percent(interval=0.2, percpu=True)
    return min(allowed, key=lambda c: load[c] if c < len(load) else 0)


def cpu_nice_experiment(nices=(0, 5, 10), seconds=3.0, algorithm_for_sim="Round Robin"):
    """Start one busy-loop process per nice value, all pinned to ONE core so they must share it.

    Compare the CPU share each one actually received against:
      * the kernel's weight table (the formula),
      * our Round Robin simulation (textbook: ignores nice -> equal shares),
      * our Fair/vruntime simulation.
    """
    _require_linux()
    nices = [int(n) for n in nices]
    seconds = float(seconds)
    if not 2 <= len(nices) <= 6:
        raise ValueError("Use between 2 and 6 worker processes")
    if any(n < 0 or n > 19 for n in nices):
        raise ValueError("Nice must be 0..19 (an unprivileged process can only lower its own priority)")
    if not 1 <= seconds <= 10:
        raise ValueError("Measurement window must be 1-10 seconds")

    cpu = _quietest_cpu()
    workers = []
    try:
        for n in nices:
            proc = subprocess.Popen([sys.executable, "-I", "-c", "while True: pass"])
            os.sched_setaffinity(proc.pid, {cpu})          # force all workers onto one core
            os.setpriority(os.PRIO_PROCESS, proc.pid, n)   # set the nice value
            workers.append(proc)
        time.sleep(0.4)                                    # let the scheduler settle
        before = [_cpu_ns(w.pid) for w in workers]
        t0 = time.monotonic()
        time.sleep(seconds)
        after = [_cpu_ns(w.pid) for w in workers]
        elapsed = time.monotonic() - t0
        invol = [psutil.Process(w.pid).num_ctx_switches().involuntary for w in workers]
    finally:
        for w in workers:
            w.kill()
        for w in workers:
            w.wait()

    used = [a[0] - b[0] for a, b in zip(after, before)]
    total = sum(used) or 1
    measured = [round(100 * u / total, 2) for u in used]
    formula = predicted_shares(nices)
    sim_rr = simulated_shares(nices, "Round Robin")
    sim_fair = simulated_shares(nices, "Fair (CFS-style)")
    rows = []
    for i, n in enumerate(nices):
        wait_ms = None if after[i][2] is None else round((after[i][1] - before[i][1]) / 1e6, 1)
        rows.append({
            "worker": f"W{i+1}", "nice": n, "weight": weight_for_nice(n),
            "cpu_ms": round(used[i] / 1e6, 1),
            "measured_share": measured[i], "formula_share": formula[i],
            "sim_fair_share": sim_fair[i], "sim_rr_share": sim_rr[i],
            "error_vs_formula": round(measured[i] - formula[i], 2),
            "runqueue_wait_ms": wait_ms,
            "timeslices": None if after[i][2] is None else after[i][2] - before[i][2],
            "involuntary_ctx_switches_total": invol[i],
        })
    return {
        "cpu_pinned": cpu, "window_s": round(elapsed, 2), "kernel": platform.release(),
        "rows": rows,
        "max_error_vs_formula": max(abs(r["error_vs_formula"]) for r in rows),
        "max_error_rr_vs_measured": max(abs(r["measured_share"] - r["sim_rr_share"]) for r in rows),
        "max_error_fair_vs_measured": max(abs(r["measured_share"] - r["sim_fair_share"]) for r in rows),
    }


# --------------------------------------------------------------------------- demand paging

_PAGING_SCRIPT = r'''
import mmap, os, resource, json, sys
pages = int(sys.argv[1])
ps = os.sysconf("SC_PAGE_SIZE")
def faults(): return resource.getrusage(resource.RUSAGE_SELF).ru_minflt
def rss_pages():
    with open("/proc/self/statm") as f: return int(f.read().split()[1])
out = {"page_size": ps, "pages": pages}
m = mmap.mmap(-1, pages * ps)                       # ask the kernel for pages*4 KiB of memory
try: m.madvise(mmap.MADV_NOHUGEPAGE)                 # keep faults at 1 per 4 KiB page
except Exception: out["thp_note"] = "madvise unavailable"
f0, r0 = faults(), rss_pages()
f1, r1 = faults(), rss_pages()
out["after_mmap"] = {"new_faults": f1 - f0, "new_resident_pages": r1 - r0}
for i in range(pages): m[i * ps] = 1                 # first touch of every page
f2, r2 = faults(), rss_pages()
out["first_touch"] = {"new_faults": f2 - f1, "new_resident_pages": r2 - r1}
for i in range(pages): m[i * ps] = 2                 # touch them all again
f3, r3 = faults(), rss_pages()
out["second_touch"] = {"new_faults": f3 - f2, "new_resident_pages": r3 - r2}
print(json.dumps(out))
'''


def demand_paging_experiment(pages=2000):
    """Show demand paging: memory is *promised* by mmap, but only *given* on first touch.

    Runs in a fresh child process so the counters are not polluted by this server.
    """
    _require_linux()
    pages = int(pages)
    if not 100 <= pages <= 50000:
        raise ValueError("pages must be between 100 and 50000")
    proc = subprocess.run([sys.executable, "-I", "-c", _PAGING_SCRIPT, str(pages)],
                          capture_output=True, text=True, timeout=30)
    if proc.returncode != 0:
        raise ValueError("Paging experiment failed: " + proc.stderr.strip()[-200:])
    out = json.loads(proc.stdout)
    out["simulator_prediction"] = {
        "reasoning": ("Touching `pages` distinct pages for the first time is `pages` compulsory "
                      "misses. With enough frames, the Optimal/LRU/FIFO simulators all report "
                      "exactly that many faults."),
        "faults": pages,
    }
    out["size_mb"] = round(pages * out["page_size"] / 1048576, 2)
    return out
