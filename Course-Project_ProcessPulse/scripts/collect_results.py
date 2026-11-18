#!/usr/bin/env python3
"""Run every experiment and save the raw numbers to results/results.json.

    python scripts/collect_results.py            # about 40 s
Re-run it on your own machine and use *your* numbers in the report.
"""
import json
import os
import platform
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT))

import psutil  # noqa: E402
from processpulse.deadlock import request_check, safety_check  # noqa: E402
from processpulse.experiments import cpu_nice_experiment, demand_paging_experiment  # noqa: E402
from processpulse.memory import belady_sweep, simulate_pages  # noqa: E402
from processpulse.scheduler import compare_all  # noqa: E402
from processpulse.waitfor import run_thread_deadlock  # noqa: E402

def cpu_model():
    try:
        for line in open("/proc/cpuinfo"):
            if line.startswith("model name"):
                return line.split(":", 1)[1].strip()
    except OSError:
        pass
    return platform.processor() or "unknown"

def distro():
    try:
        for line in open("/etc/os-release"):
            if line.startswith("PRETTY_NAME="):
                return line.split("=", 1)[1].strip().strip('"')
    except OSError:
        pass
    return platform.system()

out = {"collected_at": time.strftime("%Y-%m-%d %H:%M:%S"),
       "machine": {"os": distro(), "kernel": platform.release(), "cpu": cpu_model(), "logical_cpus": os.cpu_count(),
                   "ram_gb": round(psutil.virtual_memory().total / 1024**3, 1), "python": platform.python_version()}}

print("1/5 CPU nice experiments (5 configurations x 4 s)")
out["cpu_nice"] = []
for nices in ([0, 5, 10], [0, 10], [0, 0, 19], [0, 3, 6, 9], [0, 5, 10]):
    r = cpu_nice_experiment(nices, 4)
    out["cpu_nice"].append(r)
    print("  ", nices, [x["measured_share"] for x in r["rows"]], "max error", r["max_error_vs_formula"])

print("2/5 demand paging")
out["demand_paging"] = [demand_paging_experiment(n) for n in (500, 2000, 20000)]
for r in out["demand_paging"]:
    print("  ", r["pages"], "pages ->", r["first_touch"]["new_faults"], "faults")

print("3/5 page replacement")
belady = [1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5]
textbook = [7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2, 1, 2, 0, 1, 7, 0, 1]
out["belady"] = belady_sweep(belady, 7)
out["textbook_paging"] = {a: simulate_pages(textbook, 3, a)["faults"] for a in ("FIFO", "LRU", "Optimal", "Clock")}
print("  ", out["textbook_paging"], "anomalies:", [(a["algorithm"], a["faults_from"], a["faults_to"]) for a in out["belady"]["anomalies"]])

print("4/5 scheduling comparison")
jobs = [{"pid": "P1", "arrival": 0, "burst": 8, "priority": 3, "nice": 0}, {"pid": "P2", "arrival": 1, "burst": 4, "priority": 1, "nice": 5},
        {"pid": "P3", "arrival": 2, "burst": 9, "priority": 4, "nice": 0}, {"pid": "P4", "arrival": 3, "burst": 5, "priority": 2, "nice": 10}]
c = compare_all(jobs, 2)
out["scheduling"] = {"jobs": jobs, "quantum": 2, "summary": c["summary"], "best": c["best"]}
for row in c["summary"]:
    print("  ", row)

print("5/5 deadlock")
A = [[0, 1, 0], [2, 0, 0], [3, 0, 2], [2, 1, 1], [0, 0, 2]]
M = [[7, 5, 3], [3, 2, 2], [9, 0, 2], [2, 2, 2], [4, 3, 3]]
a2 = [r[:] for r in A]; a2[1] = [3, 0, 2]
out["banker"] = {"safety": safety_check(A, M, [3, 3, 2]),
                 "request_P1_1_0_2": request_check(A, M, [3, 3, 2], 1, [1, 0, 2]),
                 "request_P0_0_2_0_after_grant": request_check(a2, M, [2, 3, 0], 0, [0, 2, 0])}
out["thread_deadlock"] = {"opposite_order": run_thread_deadlock("deadlock"), "same_order": run_thread_deadlock("ordered")}
print("  ", out["banker"]["safety"]["safe_sequence"], out["banker"]["request_P0_0_2_0_after_grant"]["decision"],
      "| deadlock detected:", out["thread_deadlock"]["opposite_order"]["deadlock_detected"],
      "| ordered detected:", out["thread_deadlock"]["same_order"]["deadlock_detected"])

(ROOT / "results").mkdir(exist_ok=True)
(ROOT / "results" / "results.json").write_text(json.dumps(out, indent=2))
print("saved results/results.json")
