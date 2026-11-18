"""Read-only host process inspection."""
import os

import psutil

def list_processes(limit=100):
    result = []
    attrs = ["pid", "ppid", "name", "username", "status", "memory_info"]
    for proc in psutil.process_iter(attrs=attrs):
        try:
            info = proc.info
            mem = info.get("memory_info")
            result.append({
                "pid": info.get("pid"), "ppid": info.get("ppid"),
                "name": info.get("name") or "unknown",
                "username": info.get("username") or "",
                "status": info.get("status") or "unknown",
                "memory_mb": round(mem.rss / (1024*1024), 2) if mem else 0,
                "cpu_percent": proc.cpu_percent(interval=None)
            })
        except (psutil.NoSuchProcess, psutil.AccessDenied, psutil.ZombieProcess):
            continue
    result.sort(key=lambda p: (p["memory_mb"], p["pid"] or 0), reverse=True)
    return result[:max(1, min(int(limit), 300))]

def system_stats():
    vm = psutil.virtual_memory()
    disk = psutil.disk_usage("/")
    return {
        "cpu_percent": psutil.cpu_percent(interval=0.15),
        "memory_percent": vm.percent,
        "memory_used_gb": round(vm.used / (1024**3), 2),
        "memory_total_gb": round(vm.total / (1024**3), 2),
        "disk_percent": disk.percent,
        "process_count": len(psutil.pids())
    }


def _read_proc_stat_faults(pid):
    """Minor/major page faults of a process, straight from /proc/<pid>/stat (Linux only)."""
    try:
        with open(f"/proc/{pid}/stat") as fh:
            raw = fh.read()
        # The command name is in parentheses and may contain spaces, so split after the last ')'.
        fields = raw.rpartition(")")[2].split()
        return {"minor_faults": int(fields[7]), "major_faults": int(fields[9])}
    except (OSError, IndexError, ValueError):
        return {"minor_faults": None, "major_faults": None}


def process_detail(pid):
    """Everything the kernel will tell us about one process (read-only)."""
    try:
        p = psutil.Process(int(pid))
        with p.oneshot():
            ctx = p.num_ctx_switches()
            mem = p.memory_info()
            try:
                affinity = p.cpu_affinity()
            except (AttributeError, psutil.AccessDenied):
                affinity = None
            try:
                niceness = p.nice()
            except psutil.AccessDenied:
                niceness = None
            detail = {
                "pid": p.pid, "ppid": p.ppid(), "name": p.name(), "status": p.status(),
                "nice": niceness, "threads": p.num_threads(), "cpu_affinity": affinity,
                "voluntary_ctx_switches": ctx.voluntary,
                "involuntary_ctx_switches": ctx.involuntary,
                "rss_mb": round(mem.rss / 1048576, 2), "vms_mb": round(mem.vms / 1048576, 2),
                "children": [c.pid for c in p.children()],
            }
        detail.update(_read_proc_stat_faults(p.pid))
        return detail
    except psutil.NoSuchProcess:
        raise ValueError(f"No such process: {pid}")
    except psutil.AccessDenied:
        raise ValueError(f"Access denied for process {pid}")


def ancestry(pid=None):
    """Parent chain from a process up to init: the fork() tree seen from the bottom."""
    chain = []
    try:
        p = psutil.Process(pid or os.getpid())
        while p is not None:
            chain.append({"pid": p.pid, "name": p.name()})
            p = p.parent()
    except (psutil.NoSuchProcess, psutil.AccessDenied):
        pass
    return chain
