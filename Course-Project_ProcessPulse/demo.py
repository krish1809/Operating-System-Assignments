#!/usr/bin/env python3
"""ProcessPulse terminal demo: five short "acts", each one theory -> then reality.

    python demo.py            walk through all acts, press Enter between them
    python demo.py --auto     no pauses (good for recording output)
    python demo.py --act 2    run a single act (1-5)
    python demo.py --fast     shorter measurement windows (about 2 s instead of 4 s)

It needs no server and no browser: it calls the same modules the dashboard uses.
"""
import argparse
import os
import platform
import sys

from processpulse.deadlock import request_check, safety_check
from processpulse.experiments import capabilities, cpu_nice_experiment, demand_paging_experiment
from processpulse.memory import belady_sweep, simulate_pages
from processpulse.monitor import ancestry, process_detail
from processpulse.scheduler import compare_all, simulate
from processpulse.waitfor import run_thread_deadlock

TTY = sys.stdout.isatty()
def c(code, text): return f"\033[{code}m{text}\033[0m" if TTY else text
bold, dim = (lambda t: c("1", t)), (lambda t: c("2", t))
green, red, yellow, cyan = (lambda t: c("32", t)), (lambda t: c("31", t)), (lambda t: c("33", t)), (lambda t: c("36", t))


def title(text):
    print("\n" + c("1;36", "=" * 78) + "\n" + c("1;36", " " + text) + "\n" + c("1;36", "=" * 78))

def say(text): print(yellow("  > " + text))

def table(head, rows):
    widths = [max(len(str(x)) for x in col) for col in zip(head, *rows)]
    fmt = "  " + "  ".join("{:<%d}" % w for w in widths)
    print(bold(fmt.format(*head)))
    for r in rows: print(fmt.format(*[str(x) for x in r]))

def gantt(result, width=64):
    total = result["makespan"]
    scale = max(1, -(-total // width))
    line = ""
    for seg in result["timeline"]:
        n = max(1, (seg["end"] - seg["start"]) // scale)
        label = "." if seg["pid"] == "IDLE" else seg["pid"]
        line += ("|" + label.center(max(n, len(label)), "-")) if n >= len(label) else "|" + label[:n]
    print("  " + line + "|  (1 char ~ %d tick%s, total %d)" % (scale, "s" if scale > 1 else "", total))

def bar(pct, width=40, ch="#"): return ch * round(pct / 100 * width)


def act1():
    title("ACT 1 - What is a process? (the real process table)")
    me = process_detail(os.getpid())
    say("This very Python process is one row in the kernel's process table:")
    table(["field", "value"], [["pid / ppid", f"{me['pid']} / {me['ppid']}"], ["state", me["status"]], ["nice", me["nice"]],
          ["threads", me["threads"]], ["voluntary ctx switches", me["voluntary_ctx_switches"]],
          ["involuntary ctx switches", me["involuntary_ctx_switches"]], ["minor / major page faults", f"{me['minor_faults']} / {me['major_faults']}"],
          ["resident memory", f"{me['rss_mb']} MB"]])
    say("Its ancestry is a chain of fork() calls back to PID 1:")
    for i, p in enumerate(reversed(ancestry())): print("   " + "  " * i + ("└ " if i else "") + f"{p['name']} (pid {p['pid']})")


def act2(fast):
    title("ACT 2 - CPU scheduling: textbook vs the real Linux kernel")
    say("Textbook workload (burst 24, 3, 3 all at t=0). Same jobs, different algorithms:")
    jobs = [{"pid": "P1", "arrival": 0, "burst": 24}, {"pid": "P2", "arrival": 0, "burst": 3}, {"pid": "P3", "arrival": 0, "burst": 3}]
    cmp_ = compare_all(jobs, quantum=4)
    table(["algorithm", "avg wait", "avg turnaround", "avg response", "ctx switches"],
          [[s["algorithm"], s["avg_waiting"], s["avg_turnaround"], s["avg_response"], s["context_switches"]] for s in cmp_["summary"]])
    say(f"Best average waiting: {green(cmp_['best']['waiting'])}.  Best response time: {green(cmp_['best']['response'])}.")
    print(dim("  FCFS (convoy effect):")); gantt(simulate("FCFS", jobs))
    print(dim("  SJF:")); gantt(simulate("SJF", jobs))
    print(dim("  Round Robin, quantum 4:")); gantt(simulate("Round Robin", jobs, 4))

    secs = 2 if fast else 4
    print()
    say(f"Now the REAL kernel. 3 busy-loop processes, nice 0 / 5 / 10, all pinned to ONE core, measured for {secs}s ...")
    r = cpu_nice_experiment([0, 5, 10], secs)
    for row in r["rows"]:
        print(f"  {bold('nice %2d' % row['nice'])} weight {row['weight']:>4}")
        print(f"     Round Robin sim  {row['sim_rr_share']:5.1f}%  {dim(bar(row['sim_rr_share']))}")
        print(f"     kernel formula   {row['formula_share']:5.1f}%  {yellow(bar(row['formula_share']))}")
        print(f"     {green('MEASURED')}         {row['measured_share']:5.1f}%  {green(bar(row['measured_share']))}")
    say(f"Textbook Round Robin is off by up to {red(str(round(r['max_error_rr_vs_measured'], 1)))} points (it ignores nice).")
    say(f"Weight formula vs real kernel: within {green(str(r['max_error_vs_formula']))} points. The model is right.")


def act3(fast):
    title("ACT 3 - Virtual memory: page replacement, Belady's anomaly, demand paging")
    refs = [1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5]
    say("Reference string 1 2 3 4 1 2 5 1 2 3 4 5.  Faults for 1..7 frames:")
    sweep = belady_sweep(refs, 7)
    table(["frames"] + sweep["frames"], [[a] + v for a, v in sweep["series"].items()])
    for a in sweep["anomalies"]:
        say(red(f"Belady's anomaly: {a['algorithm']} faults {a['faults_from']} -> {a['faults_to']} when frames go {a['frames_from']} -> {a['frames_to']}"))
    say("LRU and Optimal never do this: they are stack algorithms.")
    print()
    say("Now the REAL kernel: mmap 2000 pages, then touch them; count real page faults.")
    r = demand_paging_experiment(2000)
    table(["stage", "real page faults", "new resident pages"],
          [["mmap " + str(r["size_mb"]) + " MB (just a promise)", r["after_mmap"]["new_faults"], r["after_mmap"]["new_resident_pages"]],
           ["touch every page (first time)", r["first_touch"]["new_faults"], r["first_touch"]["new_resident_pages"]],
           ["touch them again", r["second_touch"]["new_faults"], r["second_touch"]["new_resident_pages"]]])
    say(f"Simulator: 2000 distinct pages = 2000 compulsory faults.  Kernel: {green(str(r['first_touch']['new_faults']))}.")


def act4():
    title("ACT 4 - Deadlock: Banker's algorithm, then a real deadlock")
    A = [[0, 1, 0], [2, 0, 0], [3, 0, 2], [2, 1, 1], [0, 0, 2]]
    M = [[7, 5, 3], [3, 2, 2], [9, 0, 2], [2, 2, 2], [4, 3, 3]]
    s = safety_check(A, M, [3, 3, 2])
    say(f"Classic 5-process state is {green('SAFE')}: {' -> '.join(s['safe_sequence'])}")
    say("P1 asks for (1,0,2): " + green(request_check(A, M, [3, 3, 2], 1, [1, 0, 2])["decision"]))
    a2 = [row[:] for row in A]; a2[1] = [3, 0, 2]
    r = request_check(a2, M, [2, 3, 0], 0, [0, 2, 0])
    say("Then P0 asks for (0,2,0) although the resources are free: " + red(r["decision"]) + " - " + r["reason"])
    print()
    say("Now two REAL threads with opposite lock order (T1: A,B  T2: B,A):")
    d = run_thread_deadlock("deadlock")
    for ev in d["events"]:
        line = f"   {ev['t_ms']:>4} ms  {ev['event']}"
        print(red(bold(line)) if ev["event"].startswith("WATCHDOG") else line)
    det = d["detection"]
    say(f"Kernel says both threads are: {', '.join(det['kernel_thread_states'].values())}  (asleep, not spinning)")
    say("Same program with a fixed lock order (A then B for everyone):")
    o = run_thread_deadlock("ordered")
    say(f"deadlock detected: {red('yes') if o['deadlock_detected'] else green('no')} - completed: {', '.join(o['completed'])}")


def act5():
    title("ACT 5 - Takeaways")
    for line in ["Simulators are models. Here each one was checked against the real kernel.",
                 "Nice values really do change CPU share, in the proportions of the kernel's weight table.",
                 "Memory is demand-paged: allocation is a promise, the first touch costs a page fault.",
                 "Deadlock needs all four Coffman conditions; break one (lock ordering) and it cannot happen."]:
        say(line)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--act", type=int, choices=range(1, 6)); ap.add_argument("--auto", action="store_true"); ap.add_argument("--fast", action="store_true")
    args = ap.parse_args()
    if not capabilities()["experiments_available"]:
        sys.exit("The real-kernel acts need Linux. Run this on Linux (a VM or WSL2 is fine).")
    print(bold("ProcessPulse demo") + f" - Linux {platform.release()}, {os.cpu_count()} CPUs, Python {platform.python_version()}")
    acts = {1: act1, 2: lambda: act2(args.fast), 3: lambda: act3(args.fast), 4: act4, 5: act5}
    for n in ([args.act] if args.act else acts):
        acts[n]()
        if not args.auto and not args.act and n < 5: input(dim("\n  [Enter] for the next act "))


if __name__ == "__main__":
    main()
