"""CPU scheduling simulators. Times are integer time units; lower priority number wins."""
from collections import deque

def _normalize(jobs):
    normalized = []
    for i, job in enumerate(jobs):
        name = str(job.get("pid", job.get("name", f"P{i+1}")))
        arrival = int(job.get("arrival", 0))
        burst = int(job.get("burst", 1))
        priority = int(job.get("priority", 0))
        nice = int(job.get("nice", 0))
        if arrival < 0 or burst <= 0:
            raise ValueError("Arrival must be >= 0 and burst must be > 0")
        if not -20 <= nice <= 19:
            raise ValueError("Nice value must be between -20 and 19")
        normalized.append({"pid": name, "arrival": arrival, "burst": burst,
                           "priority": priority, "nice": nice})
    if not normalized:
        raise ValueError("Provide at least one process")
    if len({j["pid"] for j in normalized}) != len(normalized):
        raise ValueError("Process IDs must be unique")
    return normalized

def _metrics(jobs, finish, first_start, timeline):
    rows = []
    for j in jobs:
        pid = j["pid"]
        completion = finish[pid]
        turnaround = completion - j["arrival"]
        waiting = turnaround - j["burst"]
        response = first_start[pid] - j["arrival"]
        rows.append({
            "pid": pid, "arrival": j["arrival"], "burst": j["burst"],
            "completion": completion, "turnaround": turnaround,
            "waiting": waiting, "response": response
        })
    busy = sum((x["end"] - x["start"]) for x in timeline if x["pid"] != "IDLE")
    total = max(x["end"] for x in timeline) if timeline else 0
    dispatches = sum(1 for x in timeline if x["pid"] != "IDLE")
    return {
        "processes": rows,
        "timeline": timeline,
        "averages": {
            "waiting": round(sum(r["waiting"] for r in rows)/len(rows), 2),
            "turnaround": round(sum(r["turnaround"] for r in rows)/len(rows), 2),
            "response": round(sum(r["response"] for r in rows)/len(rows), 2),
        },
        "cpu_utilization": round(100 * busy / total, 2) if total else 0,
        "makespan": total,
        # every contiguous run of one process is one dispatch; switches = dispatches - 1
        "context_switches": max(dispatches - 1, 0),
    }

def _compress(events):
    out = []
    for t, pid in events:
        if out and out[-1]["pid"] == pid and out[-1]["end"] == t:
            out[-1]["end"] = t + 1
        else:
            out.append({"pid": pid, "start": t, "end": t+1})
    return out

def fcfs(jobs):
    js = _normalize(jobs)
    t, finish, first, events = 0, {}, {}, []
    for j in sorted(js, key=lambda x: (x["arrival"], x["pid"])):
        if t < j["arrival"]:
            while t < j["arrival"]:
                events.append((t, "IDLE")); t += 1
        first[j["pid"]] = t
        for _ in range(j["burst"]):
            events.append((t, j["pid"])); t += 1
        finish[j["pid"]] = t
    return _metrics(js, finish, first, _compress(events))

def sjf(jobs):
    js = _normalize(jobs)
    remaining = {j["pid"]: j["burst"] for j in js}
    byid = {j["pid"]: j for j in js}
    t, done, finish, first, events = 0, set(), {}, {}, []
    while len(done) < len(js):
        ready = [j for j in js if j["arrival"] <= t and j["pid"] not in done]
        if not ready:
            events.append((t, "IDLE")); t += 1; continue
        j = min(ready, key=lambda x: (x["burst"], x["arrival"], x["pid"]))
        pid = j["pid"]; first.setdefault(pid, t)
        while remaining[pid]:
            events.append((t, pid)); t += 1; remaining[pid] -= 1
        finish[pid] = t; done.add(pid)
    return _metrics(js, finish, first, _compress(events))

def srtf(jobs):
    js = _normalize(jobs)
    rem = {j["pid"]: j["burst"] for j in js}
    t, finish, first, events = 0, {}, {}, []
    while len(finish) < len(js):
        ready = [j for j in js if j["arrival"] <= t and rem[j["pid"]] > 0]
        if not ready:
            events.append((t, "IDLE")); t += 1; continue
        j = min(ready, key=lambda x: (rem[x["pid"]], x["arrival"], x["pid"]))
        pid = j["pid"]; first.setdefault(pid, t)
        events.append((t, pid)); rem[pid] -= 1; t += 1
        if rem[pid] == 0: finish[pid] = t
    return _metrics(js, finish, first, _compress(events))

def round_robin(jobs, quantum=2):
    js = _normalize(jobs)
    quantum = int(quantum)
    if quantum <= 0: raise ValueError("Quantum must be positive")
    pending = sorted(js, key=lambda x: (x["arrival"], x["pid"]))
    rem = {j["pid"]: j["burst"] for j in js}
    q, t, idx = deque(), 0, 0
    finish, first, events = {}, {}, []
    while len(finish) < len(js):
        while idx < len(pending) and pending[idx]["arrival"] <= t:
            q.append(pending[idx]); idx += 1
        if not q:
            if idx < len(pending):
                events.append((t, "IDLE")); t += 1; continue
            break
        j = q.popleft(); pid = j["pid"]; first.setdefault(pid, t)
        run_for = min(quantum, rem[pid])
        for _ in range(run_for):
            events.append((t, pid)); t += 1; rem[pid] -= 1
            while idx < len(pending) and pending[idx]["arrival"] <= t:
                q.append(pending[idx]); idx += 1
        if rem[pid] == 0: finish[pid] = t
        else: q.append(j)
    return _metrics(js, finish, first, _compress(events))

def priority(jobs):
    """Non-preemptive priority scheduling; smaller numeric priority means higher priority."""
    js = _normalize(jobs)
    remaining = {j["pid"] for j in js}
    t, finish, first, events = 0, {}, {}, []
    while remaining:
        ready = [j for j in js if j["arrival"] <= t and j["pid"] in remaining]
        if not ready:
            events.append((t, "IDLE")); t += 1; continue
        j = min(ready, key=lambda x: (x["priority"], x["arrival"], x["pid"]))
        pid = j["pid"]; first[pid] = t
        for _ in range(j["burst"]):
            events.append((t, pid)); t += 1
        finish[pid] = t; remaining.remove(pid)
    return _metrics(js, finish, first, _compress(events))

# The Linux kernel's nice -> weight table (kernel/sched/core.c: sched_prio_to_weight).
# Each nice step changes the weight by about 1.25x, so ten steps is roughly 9-10x:
# weight(nice 0) = 1024 and weight(nice 10) = 110. Index 0 is nice -20, index 39 is nice +19.
NICE_TO_WEIGHT = [
    88761, 71755, 56483, 46273, 36291, 29154, 23254, 18705, 14949, 11916,
     9548,  7620,  6100,  4904,  3906,  3121,  2501,  1991,  1586,  1277,
     1024,   820,   655,   526,   423,   335,   272,   215,   172,   137,
      110,    87,    70,    56,    45,    36,    29,    23,    18,    15,
]

def weight_for_nice(nice):
    nice = int(nice)
    if not -20 <= nice <= 19:
        raise ValueError("Nice value must be between -20 and 19")
    return NICE_TO_WEIGHT[nice + 20]

def predicted_shares(nices):
    """Share of one CPU each CPU-bound task should get under weighted fair scheduling."""
    weights = [weight_for_nice(n) for n in nices]
    total = sum(weights)
    return [round(100 * w / total, 2) for w in weights]

def fair_share(jobs, slice_ticks=1):
    """CFS-style scheduler built on virtual runtime (vruntime).

    The task with the smallest vruntime runs next. While running, vruntime grows by
    ticks * (1024 / weight), so heavy (low-nice) tasks age slowly and keep winning the CPU.
    A newly arrived task starts at the smallest vruntime of the runnable tasks, so it
    neither starves everybody nor gets a huge catch-up burst.
    `slice_ticks` plays the role of the kernel's minimum granularity.
    """
    js = _normalize(jobs)
    slice_ticks = max(1, int(slice_ticks))
    weight = {j["pid"]: weight_for_nice(j["nice"]) for j in js}
    rem = {j["pid"]: j["burst"] for j in js}
    vruntime, t, finish, first, events = {}, 0, {}, {}, []
    while len(finish) < len(js):
        ready = [j for j in js if j["arrival"] <= t and rem[j["pid"]] > 0]
        if not ready:
            events.append((t, "IDLE")); t += 1; continue
        known = [vruntime[j["pid"]] for j in ready if j["pid"] in vruntime]
        for j in ready:
            vruntime.setdefault(j["pid"], min(known) if known else 0.0)
        j = min(ready, key=lambda x: (vruntime[x["pid"]], x["arrival"], x["pid"]))
        pid = j["pid"]; first.setdefault(pid, t)
        for _ in range(min(slice_ticks, rem[pid])):
            events.append((t, pid)); t += 1; rem[pid] -= 1
            vruntime[pid] += 1024 / weight[pid]
        if rem[pid] == 0:
            finish[pid] = t
    result = _metrics(js, finish, first, _compress(events))
    result["final_vruntime"] = {k: round(v, 2) for k, v in vruntime.items()}
    return result

ALGORITHMS = {"FCFS": fcfs, "SJF": sjf, "SRTF": srtf, "Round Robin": round_robin,
              "Priority": priority, "Fair (CFS-style)": fair_share}

def simulate(algorithm, jobs, quantum=2):
    if algorithm not in ALGORITHMS:
        raise ValueError(f"Unknown algorithm: {algorithm}")
    if algorithm == "Round Robin":
        return round_robin(jobs, quantum)
    return ALGORITHMS[algorithm](jobs)

def compare_all(jobs, quantum=2):
    """Run every algorithm on the same workload and rank them on each metric."""
    results = {name: simulate(name, jobs, quantum) for name in ALGORITHMS}
    summary = [{
        "algorithm": name,
        "avg_waiting": r["averages"]["waiting"],
        "avg_turnaround": r["averages"]["turnaround"],
        "avg_response": r["averages"]["response"],
        "context_switches": r["context_switches"],
        "cpu_utilization": r["cpu_utilization"],
    } for name, r in results.items()]
    best = {m: min(summary, key=lambda row: row[f"avg_{m}"])["algorithm"]
            for m in ("waiting", "turnaround", "response")}
    return {"summary": summary, "best": best, "results": results}

def simulated_shares(nices, algorithm, ticks=1000, quantum=2):
    """CPU share each of several never-ending CPU-bound tasks gets in the first `ticks` ticks.

    This is what the *simulator* predicts for the same experiment the kernel is asked to run,
    so the two can be compared side by side.
    """
    jobs = [{"pid": f"T{i+1}", "arrival": 0, "burst": ticks, "nice": n, "priority": n}
            for i, n in enumerate(nices)]
    result = simulate(algorithm, jobs, quantum)
    used = {j["pid"]: 0 for j in jobs}
    for seg in result["timeline"]:
        lo, hi = seg["start"], min(seg["end"], ticks)
        if seg["pid"] in used and hi > lo:
            used[seg["pid"]] += hi - lo
    return [round(100 * used[j["pid"]] / ticks, 2) for j in jobs]
