#!/usr/bin/env python3
"""Draw the report figures from results/results.json (needs matplotlib)."""
import json
from pathlib import Path
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, FancyArrowPatch

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "results" / "figures"; OUT.mkdir(parents=True, exist_ok=True)
R = json.loads((ROOT / "results" / "results.json").read_text())
BLUE, ORANGE, GREEN, GREY, PURPLE, INK = "#2f6fed", "#e0732b", "#1d9a5b", "#98a4b3", "#a64ac9", "#1c2430"

# ---------- architecture ----------
fig, ax = plt.subplots(figsize=(10, 6.6)); ax.set_xlim(0, 100); ax.set_ylim(0, 66); ax.axis("off")
def box(x, y, w, h, text, fc, ec=INK, fs=10, bold=False):
    ax.add_patch(FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0.4,rounding_size=1.2", fc=fc, ec=ec, lw=1.3))
    ax.text(x + w / 2, y + h / 2, text, ha="center", va="center", fontsize=fs, color=INK, fontweight="bold" if bold else "normal")
def arrow(x1, y1, x2, y2, text="", both=False):
    ax.add_patch(FancyArrowPatch((x1, y1), (x2, y2), arrowstyle="<|-|>" if both else "-|>", mutation_scale=14, lw=1.5, color=INK))
    if text: ax.text((x1 + x2) / 2 + 1, (y1 + y2) / 2, text, fontsize=8.5, color=INK, va="center")
box(2, 54, 30, 9, "Browser dashboard\n(HTML + CSS + JavaScript)", "#dbe6ff", bold=True)
box(36, 54, 26, 9, "Backend live panel\n+ Guided demo", "#dbe6ff")
box(68, 54, 30, 9, "Terminal demo (demo.py)\ncalls the same modules directly", "#e3e7ee")
box(2, 35, 96, 10, "FastAPI backend (app.py):  JSON API  |  request tracer  |  one-experiment-at-a-time lock", "#d6f2e6", bold=True, fs=10)
box(2, 19, 15, 10, "scheduler.py\n6 CPU\nalgorithms", "#fff1d6", fs=9)
box(19, 19, 15, 10, "memory.py\nFIFO LRU\nOptimal Clock", "#fff1d6", fs=9)
box(36, 19, 15, 10, "deadlock.py\nBanker's safety\n+ request check", "#fff1d6", fs=9)
box(53, 19, 14, 10, "monitor.py\nlive process\ninformation", "#e6f0ff", fs=9)
box(70, 19, 28, 10, "experiments.py + waitfor.py\nreal-kernel experiments", "#f6dcf0", bold=True, fs=9.5)
box(2, 2, 96, 10, "Linux kernel\n/proc/<pid>/schedstat    getrusage()    mmap()    sched_setaffinity()    setpriority()    futex-blocked threads", "#e3e7ee", bold=True, fs=8.3)
arrow(17, 54, 17, 45.6, "HTTP / JSON", both=True); arrow(49, 54, 49, 45.6, "polls /api/trace")
for x in (9.5, 26.5, 43.5, 60, 84): arrow(x, 35, x, 29.6)
ax.text(26, 16.2, "PREDICT: pure-Python simulators, no kernel access", ha="center", fontsize=8.8, color="#8a5a00", fontweight="bold")
ax.text(84, 16.2, "MEASURE", ha="center", fontsize=8.8, color="#8a1f78", fontweight="bold")
arrow(84, 19, 84, 12.6); arrow(60, 19, 60, 12.6)
ax.text(50, 65, "ProcessPulse architecture", ha="center", fontsize=13, fontweight="bold", color=INK)
fig.savefig(OUT / "fig1_architecture.png", dpi=170, bbox_inches="tight", facecolor="white"); plt.close(fig)

# ---------- CPU shares (first configuration) ----------
r = R["cpu_nice"][0]; rows = r["rows"]
labels = [f"nice {x['nice']}\n(weight {x['weight']})" for x in rows]
fig, ax = plt.subplots(figsize=(8.2, 4.2)); w = 0.2; xs = range(len(rows))
series = [("Textbook Round Robin (simulated)", "sim_rr_share", GREY), ("Fair / vruntime (simulated)", "sim_fair_share", BLUE),
          ("Kernel weight formula", "formula_share", ORANGE), ("MEASURED on real kernel", "measured_share", GREEN)]
for i, (name, key, col) in enumerate(series):
    vals = [x[key] for x in rows]
    bars = ax.bar([p + (i - 1.5) * w for p in xs], vals, w, label=name, color=col)
    for b, v in zip(bars, vals): ax.text(b.get_x() + b.get_width() / 2, v + 1, f"{v:.1f}", ha="center", fontsize=7.5)
ax.set_xticks(list(xs)); ax.set_xticklabels(labels); ax.set_ylabel("share of one CPU core (%)"); ax.set_ylim(0, 85)
ax.set_title("Who gets the CPU? Prediction versus reality", fontsize=11); ax.legend(fontsize=8, frameon=False)
for s in ("top", "right"): ax.spines[s].set_visible(False)
fig.savefig(OUT / "fig2_cpu_shares.png", dpi=170, bbox_inches="tight", facecolor="white"); plt.close(fig)

# ---------- Belady ----------
b = R["belady"]; fig, ax = plt.subplots(figsize=(7.6, 4)); cols = {"FIFO": BLUE, "LRU": ORANGE, "Optimal": GREEN, "Clock": PURPLE}
for name, vals in b["series"].items():
    ax.plot(b["frames"], vals, marker="o", color=cols[name], label=name, lw=2.2, ls="--" if name == "Clock" else "-")
ax.annotate("Belady's anomaly:\nFIFO goes from 9 to 10 faults\nwhen frames go from 3 to 4", xy=(4, 10), xytext=(4.7, 10.6), fontsize=8.5, arrowprops=dict(arrowstyle="->"))
ax.set_xlabel("number of frames"); ax.set_ylabel("page faults"); ax.set_title("Page faults for reference string 1 2 3 4 1 2 5 1 2 3 4 5", fontsize=10.5)
ax.legend(frameon=False, fontsize=8.5, loc="lower left"); ax.set_ylim(0, 14)
for s in ("top", "right"): ax.spines[s].set_visible(False)
fig.savefig(OUT / "fig3_belady.png", dpi=170, bbox_inches="tight", facecolor="white"); plt.close(fig)
print("figures saved:", sorted(p.name for p in OUT.glob("*.png")))
