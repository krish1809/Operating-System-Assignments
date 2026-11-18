import collections
import itertools
import threading
import time
from pathlib import Path

from fastapi import FastAPI, HTTPException, Request, Response
from fastapi.responses import HTMLResponse
from fastapi.staticfiles import StaticFiles
from pydantic import BaseModel, Field
from starlette.middleware.base import BaseHTTPMiddleware
from starlette.routing import Match

from .deadlock import request_check, safety_check
from .experiments import capabilities, cpu_nice_experiment, demand_paging_experiment
from .memory import ALGORITHMS as PAGE_ALGORITHMS, belady_sweep, simulate_pages
from .monitor import ancestry, list_processes, process_detail, system_stats
from .scheduler import ALGORITHMS as CPU_ALGORITHMS, compare_all, simulate
from .waitfor import run_thread_deadlock

ROOT = Path(__file__).resolve().parent
app = FastAPI(title="ProcessPulse API", version="2.0.0",
              description="OS concepts, simulated and then measured on the real Linux kernel")
app.mount("/static", StaticFiles(directory=ROOT / "static"), name="static")

# ---- backend monitor: every /api call is recorded so the dashboard can show what the server did ----
TRACE = collections.deque(maxlen=200)
_trace_ids = itertools.count(1)
ENGINE = {                                   # which simulator / experiment code serves each endpoint
    "/api/stats": "monitor.system_stats()", "/api/processes": "monitor.list_processes()",
    "/api/ancestry": "monitor.ancestry()", "/api/process/": "monitor.process_detail()",
    "/api/schedule/compare": "scheduler.compare_all()", "/api/schedule": "scheduler.simulate()",
    "/api/experiments/cpu-nice": "experiments.cpu_nice_experiment()  [spawns real processes]",
    "/api/memory/belady": "memory.belady_sweep()", "/api/memory": "memory.simulate_pages()",
    "/api/experiments/demand-paging": "experiments.demand_paging_experiment()  [mmap + getrusage]",
    "/api/deadlock/request": "deadlock.request_check()", "/api/deadlock": "deadlock.safety_check()",
    "/api/experiments/thread-deadlock": "waitfor.run_thread_deadlock()  [real threads + locks]",
    "/api/capabilities": "experiments.capabilities()", "/api/health": "app.health()",
}
_SHORT = 1800


def _engine_for(path):
    for prefix in sorted(ENGINE, key=len, reverse=True):
        if path.startswith(prefix):
            return ENGINE[prefix]
    return ""


def _clip(raw: bytes):
    text = raw.decode("utf-8", "replace")
    return text if len(text) <= _SHORT else text[:_SHORT] + f" ... [{len(text) - _SHORT} more characters]"


class TraceMiddleware(BaseHTTPMiddleware):
    async def dispatch(self, request: Request, call_next):
        path = request.url.path
        if not path.startswith("/api/") or path.startswith("/api/trace"):
            return await call_next(request)
        req_body = await request.body()
        started = time.perf_counter()
        response = await call_next(request)
        raw = b"".join([chunk async for chunk in response.body_iterator])
        ms = round((time.perf_counter() - started) * 1000, 1)
        handler = ""
        for route in request.app.routes:
            if route.matches(request.scope)[0] == Match.FULL and hasattr(route, "endpoint"):
                handler = route.endpoint.__name__
                break
        engine = _engine_for(path)
        entry = {"id": next(_trace_ids), "time": time.strftime("%H:%M:%S"), "method": request.method,
                 "path": path + (("?" + request.url.query) if request.url.query else ""),
                 "status": response.status_code, "ms": ms, "handler": handler, "engine": engine,
                 "request": _clip(req_body) if req_body else "", "response": _clip(raw)}
        TRACE.append(entry)
        print(f"[backend] {entry['method']:<4} {entry['path']:<38} -> {entry['status']} in {ms:>7} ms"
              f"   {handler} -> {engine}", flush=True)
        return Response(content=raw, status_code=response.status_code,
                        media_type=response.media_type, headers=dict(response.headers))


app.add_middleware(TraceMiddleware)

# Experiments measure the whole machine, so two at once would corrupt each other's numbers.
_experiment_lock = threading.Lock()

DEFAULT_JOBS = [
    {"pid": "P1", "arrival": 0, "burst": 8, "priority": 3, "nice": 0},
    {"pid": "P2", "arrival": 1, "burst": 4, "priority": 1, "nice": 5},
    {"pid": "P3", "arrival": 2, "burst": 9, "priority": 4, "nice": 0},
    {"pid": "P4", "arrival": 3, "burst": 5, "priority": 2, "nice": 10},
]


class ScheduleRequest(BaseModel):
    algorithm: str = "Round Robin"
    quantum: int = Field(default=2, ge=1, le=100)
    jobs: list[dict] = Field(default_factory=lambda: [dict(j) for j in DEFAULT_JOBS])


class MemoryRequest(BaseModel):
    references: list[int] = Field(default=[7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2], max_length=500)
    frames: int = Field(default=3, ge=1, le=20)
    algorithm: str = "LRU"


class BeladyRequest(BaseModel):
    references: list[int] = Field(default=[1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5], max_length=500)
    max_frames: int = Field(default=7, ge=2, le=20)


class DeadlockRequest(BaseModel):
    allocation: list[list[int]]
    maximum: list[list[int]]
    available: list[int]


class ResourceRequest(DeadlockRequest):
    process: int = Field(ge=0)
    request: list[int]


class CpuExperimentRequest(BaseModel):
    nices: list[int] = Field(default=[0, 5, 10])
    seconds: float = Field(default=3.0, ge=1, le=10)


class PagingExperimentRequest(BaseModel):
    pages: int = Field(default=2000, ge=100, le=50000)


class ThreadDeadlockRequest(BaseModel):
    mode: str = "deadlock"


def _bad_request(fn, *args):
    try:
        return fn(*args)
    except (ValueError, TypeError, KeyError, IndexError) as exc:
        raise HTTPException(status_code=400, detail=str(exc))


def _exclusive(fn, *args):
    """Run a measuring experiment, refusing to overlap with another one."""
    if not _experiment_lock.acquire(blocking=False):
        raise HTTPException(status_code=409, detail="Another experiment is running; wait for it to finish.")
    try:
        return _bad_request(fn, *args)
    finally:
        _experiment_lock.release()


@app.get("/", response_class=HTMLResponse)
def home():
    return (ROOT / "static" / "index.html").read_text(encoding="utf-8")


@app.get("/api/health")
def health():
    return {"status": "ok", "project": "ProcessPulse", "version": app.version}


@app.get("/api/trace")
def trace(after: int = 0):
    """What the backend has done recently (newest last). The dashboard polls this."""
    return {"entries": [e for e in TRACE if e["id"] > after]}


@app.get("/api/capabilities")
def caps():
    return {**capabilities(), "cpu_algorithms": list(CPU_ALGORITHMS), "page_algorithms": list(PAGE_ALGORITHMS)}


@app.get("/api/stats")
def stats():
    return system_stats()


@app.get("/api/processes")
def processes(limit: int = 100):
    return {"processes": list_processes(limit)}


@app.get("/api/process/{pid}")
def process(pid: int):
    return _bad_request(process_detail, pid)


@app.get("/api/ancestry")
def parents():
    return {"chain": ancestry()}


@app.get("/api/defaults/jobs")
def default_jobs():
    return {"jobs": DEFAULT_JOBS}


@app.post("/api/schedule")
def schedule(req: ScheduleRequest):
    return _bad_request(simulate, req.algorithm, req.jobs, req.quantum)


@app.post("/api/schedule/compare")
def schedule_compare(req: ScheduleRequest):
    return _bad_request(compare_all, req.jobs, req.quantum)


@app.post("/api/experiments/cpu-nice")
def exp_cpu(req: CpuExperimentRequest):
    return _exclusive(cpu_nice_experiment, req.nices, req.seconds)


@app.post("/api/memory")
def memory(req: MemoryRequest):
    return _bad_request(simulate_pages, req.references, req.frames, req.algorithm)


@app.post("/api/memory/belady")
def belady(req: BeladyRequest):
    return _bad_request(belady_sweep, req.references, req.max_frames)


@app.post("/api/experiments/demand-paging")
def exp_paging(req: PagingExperimentRequest):
    return _exclusive(demand_paging_experiment, req.pages)


@app.post("/api/deadlock")
def deadlock(req: DeadlockRequest):
    return _bad_request(safety_check, req.allocation, req.maximum, req.available)


@app.post("/api/deadlock/request")
def deadlock_request(req: ResourceRequest):
    return _bad_request(request_check, req.allocation, req.maximum, req.available, req.process, req.request)


@app.post("/api/experiments/thread-deadlock")
def exp_deadlock(req: ThreadDeadlockRequest):
    return _exclusive(run_thread_deadlock, req.mode)
