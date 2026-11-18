"""A real deadlock between real OS threads, caught by a wait-for-graph detector.

Two worker threads really block on real locks. A watchdog thread keeps a *wait-for graph*
(edge  T1 -> T2  means "T1 is waiting for a lock that T2 holds") and reports a cycle, which is
exactly the OS-textbook definition of deadlock for single-instance resources.
"""
import os
import sys
import threading
import time


class Aborted(Exception):
    pass


class Registry:
    """Who holds which lock and who waits for which: the data a deadlock detector needs."""

    def __init__(self):
        self._mutex = threading.Lock()
        self.owner = {}      # lock name -> thread name
        self.waiting = {}    # thread name -> lock name
        self.tids = {}       # thread name -> kernel thread id (for /proc evidence)
        self.events = []
        self._t0 = time.monotonic()

    def log(self, message):
        with self._mutex:
            self.events.append({"t_ms": round((time.monotonic() - self._t0) * 1000), "event": message})

    def snapshot(self):
        with self._mutex:
            return dict(self.owner), dict(self.waiting)

    def wait_for_graph(self):
        owner, waiting = self.snapshot()
        return {t: owner[l] for t, l in waiting.items() if l in owner and owner[l] != t}, owner, waiting


def find_cycle(edges):
    """Cycle in a directed graph given as {node: next_node}; returns the node list or None."""
    for start in edges:
        seen, node = [], start
        while node in edges and node not in seen:
            seen.append(node)
            node = edges[node]
        if node in seen:
            return seen[seen.index(node):]
    return None


class TrackedLock:
    def __init__(self, name, registry):
        self.name, self.reg, self._lock = name, registry, threading.Lock()

    def acquire(self, who, abort):
        self.reg.waiting[who] = self.name
        holder = self.reg.owner.get(self.name)
        self.reg.log(f"{who} requests {self.name}" + (f" (held by {holder}) -> BLOCKS" if holder else ""))
        while not self._lock.acquire(timeout=0.02):      # really blocked in the kernel (futex)
            if abort.is_set():
                self.reg.waiting.pop(who, None)
                raise Aborted()
        self.reg.waiting.pop(who, None)
        self.reg.owner[self.name] = who
        self.reg.log(f"{who} acquired {self.name}")

    def release(self, who):
        self.reg.owner.pop(self.name, None)
        self._lock.release()
        self.reg.log(f"{who} released {self.name}")


def _kernel_state(tid):
    """State letter the Linux kernel reports for a thread: R running, S sleeping, ..."""
    try:
        with open(f"/proc/{os.getpid()}/task/{tid}/status") as fh:
            for line in fh:
                if line.startswith("State:"):
                    return line.split(None, 1)[1].strip()
    except OSError:
        pass
    return "n/a"


def run_thread_deadlock(mode="deadlock", timeout_s=4.0):
    """mode='deadlock': opposite lock order (A,B vs B,A).  mode='ordered': same order for both."""
    if mode not in ("deadlock", "ordered"):
        raise ValueError("mode must be 'deadlock' or 'ordered'")
    reg = Registry()
    locks = {"A": TrackedLock("A", reg), "B": TrackedLock("B", reg)}
    plans = {"T1": ["A", "B"],
             "T2": ["B", "A"] if mode == "deadlock" else ["A", "B"]}
    abort = {name: threading.Event() for name in plans}
    barrier = threading.Barrier(2)       # deadlock mode: both hold their 1st lock before asking for the 2nd
    done, aborted = set(), set()

    def worker(name):
        reg.tids[name] = threading.get_native_id() if hasattr(threading, "get_native_id") else 0
        first, second = plans[name]
        held = []
        try:
            locks[first].acquire(name, abort[name]); held.append(first)
            if mode == "deadlock":   # force the unlucky interleaving so the demo is repeatable
                try:
                    barrier.wait(timeout=2)
                except threading.BrokenBarrierError:
                    pass
            time.sleep(0.05)
            locks[second].acquire(name, abort[name]); held.append(second)
            reg.log(f"{name} is in its critical section (holds {', '.join(held)})")
            time.sleep(0.05)
            done.add(name)
        except Aborted:
            aborted.add(name)
            reg.log(f"{name} was chosen as victim: rolling back")
        finally:
            for l in reversed(held):
                locks[l].release(name)

    threads = {n: threading.Thread(target=worker, args=(n,), daemon=True, name=n) for n in plans}
    for t in threads.values():
        t.start()

    detection, deadline, strikes = None, time.monotonic() + timeout_s, 0
    while time.monotonic() < deadline and any(t.is_alive() for t in threads.values()):
        edges, owner, waiting = reg.wait_for_graph()
        cycle = find_cycle(edges)
        strikes = strikes + 1 if cycle else 0
        if strikes >= 3 and detection is None:           # same cycle on 3 polls: it is persistent
            detection = {
                "cycle": cycle, "edges": edges, "holders": owner, "waiting": waiting,
                "kernel_thread_states": {n: _kernel_state(reg.tids.get(n, 0)) for n in plans},
            }
            victim = sorted(cycle)[-1]                    # simple policy: abort the highest-numbered thread
            detection["victim"] = victim
            reg.log(f"WATCHDOG: cycle {' -> '.join(cycle + [cycle[0]])} - DEADLOCK; aborting {victim}")
            abort[victim].set()
        time.sleep(0.02)
    for t in threads.values():
        t.join(timeout=1)
    for e in abort.values():
        e.set()

    return {
        "mode": mode,
        "lock_order": plans,
        "deadlock_detected": detection is not None,
        "detection": detection,
        "completed": sorted(done), "aborted": sorted(aborted),
        "events": reg.events,
        "coffman": {
            "mutual_exclusion": "locks A and B can be held by one thread at a time",
            "hold_and_wait": "each thread keeps its first lock while asking for the second",
            "no_preemption": "a lock can only be released by its owner",
            "circular_wait": ("T1 waits for T2 and T2 waits for T1" if mode == "deadlock"
                              else "BROKEN: both threads lock A before B, so no cycle can form"),
        },
    }
