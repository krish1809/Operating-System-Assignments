#!/usr/bin/env python3
"""Capture the dashboard screenshots used in the report (optional tool).

    pip install playwright          # no browser download needed if Chrome/Chromium is installed
    python run.py &                 # the dashboard must be running
    python scripts/capture_screenshots.py [/path/to/chrome]
"""
import sys
from pathlib import Path
from playwright.sync_api import sync_playwright

OUT = Path(__file__).resolve().parent.parent / "results" / "screenshots"
OUT.mkdir(parents=True, exist_ok=True)
chrome = sys.argv[1] if len(sys.argv) > 1 else "/usr/bin/google-chrome"

with sync_playwright() as p:
    b = p.chromium.launch(executable_path=chrome, args=["--no-sandbox"])
    pg = b.new_page(viewport={"width": 1050, "height": 950}, device_scale_factor=1.3)
    pg.goto("http://127.0.0.1:8000"); pg.wait_for_timeout(1500)
    pg.click("#toggledock")                                    # element shots without the dock

    def shot(name, selector, nth=0):
        pg.locator(selector).nth(nth).screenshot(path=str(OUT / name)); print("saved", name)

    pg.click("#proctable tbody tr >> nth=0"); pg.wait_for_timeout(500)
    shot("01_processes.png", "#proc .split")
    pg.click("[data-tab=cpu]"); pg.click("#runsched"); pg.wait_for_timeout(500); shot("02_cpu_simulation.png", "#cpu .panel", 0)
    pg.click("#compare"); pg.wait_for_timeout(600); shot("03_cpu_compare_all.png", "#compareout table", 0)
    pg.click("#runcpu"); pg.wait_for_selector("#cpuout .callout", timeout=20000); shot("04_cpu_real_kernel.png", "#cpu .panel", 1)
    pg.click("[data-tab=mem]"); pg.click("#runmem"); pg.wait_for_timeout(400); shot("05_memory_simulation.png", "#mem .panel", 0)
    pg.click("#runbelady"); pg.wait_for_timeout(500); shot("06_belady_anomaly.png", "#mem .panel", 1)
    pg.click("#runpaging"); pg.wait_for_selector("#pagingout .callout", timeout=20000); shot("07_demand_paging.png", "#mem .panel", 2)
    pg.click("[data-tab=dead]"); pg.click("#runsafe"); pg.wait_for_timeout(400); pg.click("#runreq"); pg.wait_for_timeout(400); shot("08_bankers.png", "#dead .panel", 0)
    pg.click("#rundead"); pg.wait_for_selector("#threadout .log", timeout=20000); pg.wait_for_timeout(400); shot("09_real_deadlock.png", "#dead .panel", 1)
    pg.click("#runorder"); pg.wait_for_selector("#threadout .log", timeout=20000); pg.wait_for_timeout(400); shot("10_deadlock_prevented.png", "#dead .panel", 1)

    # full layout with the backend panel and the guided-demo banner
    pg.set_viewport_size({"width": 1500, "height": 950})
    pg.click("#toggledock"); pg.click("[data-tab=cpu]"); pg.click("#playdemo")
    pg.wait_for_timeout(1500)
    pg.click("#demoskip"); pg.wait_for_timeout(2500)           # step 2 -> step 3 (the real CPU run)
    pg.click("#demoskip"); pg.wait_for_timeout(8000)           # let the real experiment finish
    pg.screenshot(path=str(OUT / "11_guided_demo_with_backend.png")); print("saved 11_guided_demo_with_backend.png")
    pg.click("#demostop"); b.close()
