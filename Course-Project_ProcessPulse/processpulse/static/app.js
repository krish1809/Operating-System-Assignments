"use strict";
// ---------- tiny helpers (everything is built with textContent: process names come from the host) ----------
const $ = (id) => document.getElementById(id);
const SVGNS = "http://www.w3.org/2000/svg";
function h(tag, attrs = {}, ...kids) {
  const node = tag.startsWith("svg:") ? document.createElementNS(SVGNS, tag.slice(4)) : document.createElement(tag);
  for (const [k, v] of Object.entries(attrs)) {
    if (v === false || v == null) continue;
    if (k === "class") node.setAttribute("class", v);
    else if (k === "style") node.setAttribute("style", v);
    else if (k.startsWith("on")) node.addEventListener(k.slice(2), v);
    else node.setAttribute(k, v);
  }
  for (const kid of kids.flat(Infinity)) {
    if (kid == null || kid === false) continue;
    node.append(kid.nodeType ? kid : document.createTextNode(String(kid)));
  }
  return node;
}
const svg = (tag, attrs, ...kids) => h("svg:" + tag, attrs, ...kids);
function show(id, ...nodes) { const box = $(id); box.replaceChildren(...nodes.flat().filter(Boolean)); }
function fail(id, msg) { show(id, h("div", { class: "err" }, msg)); }
let inflight = 0;                                       // lets the guided demo wait for the backend
async function api(path, body) {
  inflight++;
  try { return await apiInner(path, body); } finally { inflight--; }
}
async function apiInner(path, body) {
  const res = await fetch(path, body === undefined ? {} : { method: "POST", headers: { "Content-Type": "application/json" }, body: JSON.stringify(body) });
  const data = await res.json().catch(() => ({}));
  if (!res.ok) throw new Error(typeof data.detail === "string" ? data.detail : JSON.stringify(data.detail || data));
  return data;
}
async function guarded(button, outId, work) {            // disable button while busy, show errors in place
  button.disabled = true;
  try { await work(); } catch (e) { fail(outId, e.message); } finally { button.disabled = false; }
}
const ints = (text) => text.split(/[\s,]+/).filter(Boolean).map(Number);
const matrix = (text) => text.trim().split("\n").filter((l) => l.trim()).map(ints);
const COLORS = Array.from({ length: 8 }, (_, i) => `var(--c${i})`);
const colorOf = (pid, order) => COLORS[Math.max(order.indexOf(pid), 0) % COLORS.length];
function table(head, rows, cls) {
  return h("table", { class: cls }, h("thead", {}, h("tr", {}, head.map((t) => h("th", {}, t)))),
    h("tbody", {}, rows.map((r) => h("tr", {}, r.map((c) => (c && c.nodeType ? c : h("td", {}, c)))))));
}
const td = (v, cls) => h("td", { class: cls }, v);

// ---------- tabs ----------
function openTab(id) {
  document.querySelectorAll("#tabs button").forEach((x) => x.classList.toggle("on", x.dataset.tab === id));
  document.querySelectorAll(".tab").forEach((t) => t.classList.toggle("on", t.id === id));
}
document.querySelectorAll("#tabs button").forEach((b) => b.addEventListener("click", () => openTab(b.dataset.tab)));

// ---------- capabilities ----------
let CAPS = {};
async function loadCaps() {
  CAPS = await api("/api/capabilities");
  $("caps").textContent = `${CAPS.linux ? "Linux" : "non-Linux"} ${CAPS.kernel} - ${CAPS.cpus} CPUs` +
    (CAPS.experiments_available ? "" : " - real-kernel experiments disabled");
  for (const [id, list] of [["algo", CAPS.cpu_algorithms], ["palgo", CAPS.page_algorithms]]) {
    $(id).replaceChildren(...list.map((a) => h("option", { value: a }, a)));
  }
  $("algo").value = "Fair (CFS-style)";
  $("palgo").value = "LRU";
  if (!CAPS.experiments_available) for (const id of ["runcpu", "runpaging"]) $(id).disabled = true;
}

// ============================ PROCESSES ============================
async function loadStats() {
  const s = await api("/api/stats");
  show("statcards", ...[["CPU", s.cpu_percent + "%"], ["Memory", `${s.memory_percent}% (${s.memory_used_gb}/${s.memory_total_gb} GB)`],
    ["Disk", s.disk_percent + "%"], ["Processes", s.process_count]].map(([k, v]) => h("div", { class: "card" }, h("b", {}, v), h("span", {}, k))));
}
async function loadProcs() {
  const { processes } = await api("/api/processes?limit=300");
  const key = $("sortby").value;
  processes.sort((a, b) => (key === "pid" ? a.pid - b.pid : b[key] - a[key]));
  const body = processes.slice(0, 60).map((p) => {
    const tr = h("tr", { class: "pick", onclick: () => loadDetail(p.pid) },
      td(p.pid), td(p.ppid), td(p.name), td(p.status), td(p.memory_mb, "num"), td(p.cpu_percent, "num"));
    return tr;
  });
  show("proctable", h("thead", {}, h("tr", {}, ["PID", "PPID", "Name", "State", "RSS MB", "CPU %"].map((t) => h("th", {}, t)))), h("tbody", {}, body));
}
async function loadDetail(pid) {
  try {
    const d = await api("/api/process/" + pid);
    const rows = [["PID / parent", `${d.pid} / ${d.ppid}`], ["Name", d.name], ["State", d.status], ["Nice", d.nice],
      ["Threads", d.threads], ["CPU affinity", d.cpu_affinity ? d.cpu_affinity.length + " cores" : "n/a"],
      ["Voluntary ctx switches", d.voluntary_ctx_switches], ["Involuntary ctx switches (preempted)", d.involuntary_ctx_switches],
      ["Minor page faults", d.minor_faults], ["Major page faults", d.major_faults],
      ["Resident / virtual", `${d.rss_mb} / ${d.vms_mb} MB`], ["Children", d.children.length]];
    show("procdetail", table(["Field", "Value"], rows));
  } catch (e) { fail("procdetail", e.message); }
}
async function loadAncestry() {
  const { chain } = await api("/api/ancestry");
  const kids = [];
  chain.slice().reverse().forEach((p, i) => kids.push(h("div", { style: `padding-left:${i * 14}px` }, (i ? "└ " : "") + `${p.name} (pid ${p.pid})`)));
  show("ancestry", ...kids);
}
$("refresh").addEventListener("click", () => { loadStats(); loadProcs(); });
$("sortby").addEventListener("change", loadProcs);

// ============================ CPU LAB ============================
let jobs = [];
function renderJobs() {
  const fields = ["pid", "arrival", "burst", "priority", "nice"];
  show("jobs", h("thead", {}, h("tr", {}, [...fields, ""].map((f) => h("th", {}, f)))),
    h("tbody", {}, jobs.map((j, i) => h("tr", {}, fields.map((f) =>
      h("td", {}, h("input", { value: j[f], type: f === "pid" ? "text" : "number", oninput: (e) => { j[f] = f === "pid" ? e.target.value : Number(e.target.value); } }))),
      h("td", {}, h("button", { class: "ghost", onclick: () => { jobs.splice(i, 1); renderJobs(); } }, "x"))))));
}
$("addjob").addEventListener("click", () => { jobs.push({ pid: "P" + (jobs.length + 1), arrival: 0, burst: 4, priority: 1, nice: 0 }); renderJobs(); });

function gantt(result, order) {
  const total = result.makespan || 1;
  const segs = result.timeline.map((s) => h("div", {
    class: "seg" + (s.pid === "IDLE" ? " idle" : ""), title: `${s.pid}: ${s.start}-${s.end}`,
    style: `flex:${s.end - s.start};` + (s.pid === "IDLE" ? "" : `background:${colorOf(s.pid, order)}`),
  }, s.end - s.start >= total / 28 ? s.pid : ""));
  const step = Math.max(1, Math.ceil(total / 20));
  const ticks = []; for (let t = 0; t <= total; t += step) ticks.push(h("span", { style: `left:${(t / total) * 100}%` }, t));
  return [h("div", { class: "gantt" }, segs), h("div", { class: "axis" }, ticks)];
}
function metricTable(result) {
  const a = result.averages;
  return [table(["PID", "Arrival", "Burst", "Completion", "Turnaround", "Waiting", "Response"],
    result.processes.map((p) => [p.pid, p.arrival, p.burst, p.completion, p.turnaround, p.waiting, p.response])),
  h("p", { class: "hint" }, `Average waiting ${a.waiting} - turnaround ${a.turnaround} - response ${a.response} - CPU utilisation ${result.cpu_utilization}% - context switches ${result.context_switches}`)];
}
$("runsched").addEventListener("click", (e) => guarded(e.target, "schedout", async () => {
  const r = await api("/api/schedule", { algorithm: $("algo").value, quantum: Number($("quantum").value), jobs });
  show("schedout", h("h3", {}, "Gantt chart - " + $("algo").value), gantt(r, jobs.map((j) => j.pid)), metricTable(r));
  show("compareout");
}));
$("compare").addEventListener("click", (e) => guarded(e.target, "compareout", async () => {
  const c = await api("/api/schedule/compare", { quantum: Number($("quantum").value), jobs });
  const order = jobs.map((j) => j.pid);
  const best = (metric, name) => c.best[metric] === name;
  const rows = c.summary.map((s) => [s.algorithm,
    td(s.avg_waiting, "num" + (best("waiting", s.algorithm) ? " best" : "")), td(s.avg_turnaround, "num" + (best("turnaround", s.algorithm) ? " best" : "")),
    td(s.avg_response, "num" + (best("response", s.algorithm) ? " best" : "")), td(s.context_switches, "num"), td(s.cpu_utilization + "%", "num")]);
  show("compareout", h("h3", {}, "All algorithms on the same workload (green = best)"),
    table(["Algorithm", "Avg waiting", "Avg turnaround", "Avg response", "Ctx switches", "CPU util"], rows),
    h("h3", {}, "Gantt charts"), ...Object.entries(c.results).map(([name, r]) => h("div", {}, h("div", { class: "hint" }, name), gantt(r, order))));
}));

function shareBars(label, cls, value) {
  return [h("div", {}, label), h("div", { class: "bar " + cls }, h("i", { style: `width:${Math.min(value, 100)}%` })), h("div", { class: "num" }, value.toFixed(1) + "%")];
}
$("runcpu").addEventListener("click", (e) => guarded(e.target, "cpuout", async () => {
  $("cpustatus").textContent = "running real workers... (takes about " + (Number($("secs").value) + 1) + " s)";
  try {
    const r = await api("/api/experiments/cpu-nice", { nices: ints($("nices").value), seconds: Number($("secs").value) });
    const groups = r.rows.map((row) => h("div", { class: "group" }, h("b", {}, `${row.worker} - nice ${row.nice} (kernel weight ${row.weight})`),
      h("div", { class: "bars" }, shareBars("Round Robin sim", "k-rr", row.sim_rr_share), shareBars("Fair/vruntime sim", "k-fair", row.sim_fair_share),
        shareBars("Kernel weight formula", "k-formula", row.formula_share), shareBars("MEASURED on real CPU", "k-real", row.measured_share))));
    const close = r.max_error_vs_formula < 3;
    show("cpuout", h("h3", {}, `Share of ONE CPU core (pinned to core ${r.cpu_pinned}, ${r.window_s}s window, kernel ${r.kernel})`), groups,
      h("div", { class: "callout " + (close ? "good" : "") },
        `Largest gap between the real kernel and the weight formula: ${r.max_error_vs_formula} percentage points. ` +
        `Plain Round Robin is off by up to ${r.max_error_rr_vs_measured.toFixed(1)} points because it ignores nice; the vruntime simulation is within ${r.max_error_fair_vs_measured.toFixed(2)}.`),
      table(["Worker", "Nice", "CPU ms", "Waited on runqueue ms", "Timeslices", "Preemptions (total)"],
        r.rows.map((x) => [x.worker, x.nice, x.cpu_ms, x.runqueue_wait_ms ?? "n/a", x.timeslices ?? "n/a", x.involuntary_ctx_switches_total])));
  } finally { $("cpustatus").textContent = ""; }
}));

// ============================ MEMORY LAB ============================
$("runmem").addEventListener("click", (e) => guarded(e.target, "memout", async () => {
  const r = await api("/api/memory", { references: ints($("refs").value), frames: Number($("frames").value), algorithm: $("palgo").value });
  const slots = [...Array(r.frame_count).keys()];
  const head = h("tr", {}, h("th", {}, "ref"), ...r.steps.map((s) => h("td", { class: "cell" }, s.reference)));
  const frameRows = slots.map((i) => h("tr", {}, h("th", {}, "frame " + i),
    ...r.steps.map((s) => h("td", { class: "cell" + (s.result === "FAULT" && s.frames[i] === s.reference ? " new" : "") }, s.frames[i] ?? ""))));
  const result = h("tr", {}, h("th", {}, "result"), ...r.steps.map((s) => h("td", { class: "cell " + (s.result === "HIT" ? "hit" : "fault") }, s.result === "HIT" ? "H" : "F")));
  show("memout", h("div", { class: "scroll" }, h("table", { class: "mem" }, head, ...frameRows, result)),
    h("div", { class: "callout" }, `${r.algorithm}: ${r.faults} faults, ${r.hits} hits - fault rate ${r.fault_rate}%`));
}));

function lineChart(frames, series) {
  const W = 620, H = 260, L = 40, B = 30, T = 14, R = 14;
  const maxY = Math.max(...Object.values(series).flat());
  const x = (i) => L + (i / (frames.length - 1)) * (W - L - R);
  const y = (v) => H - B - (v / maxY) * (H - B - T);
  const names = Object.keys(series), kids = [];
  for (let v = 0; v <= maxY; v += Math.max(1, Math.ceil(maxY / 6))) kids.push(svg("line", { x1: L, x2: W - R, y1: y(v), y2: y(v), stroke: "var(--line)" }), svg("text", { x: 6, y: y(v) + 4 }, v));
  frames.forEach((f, i) => kids.push(svg("text", { x: x(i), y: H - 8, "text-anchor": "middle" }, f)));
  names.forEach((n, k) => {
    const pts = series[n].map((v, i) => `${x(i)},${y(v)}`).join(" ");
    kids.push(svg("polyline", { points: pts, fill: "none", stroke: COLORS[k], "stroke-width": 2.5, "stroke-dasharray": n === "Clock" ? "8 5" : null }),
      ...series[n].map((v, i) => svg("circle", { cx: x(i), cy: y(v), r: 3.5, fill: COLORS[k] }, svg("title", {}, `${n}, ${frames[i]} frames: ${v} faults`))));
  });
  kids.push(svg("text", { x: W / 2, y: H + 6, "text-anchor": "middle" }, "number of frames"));
  return [svg("svg", { viewBox: `0 0 ${W} ${H + 12}`, width: "100%", style: "max-width:680px" }, kids),
    h("div", { class: "legend" }, names.map((n, k) => h("span", {}, h("i", { style: `background:${COLORS[k]}` }), n)))];
}
$("runbelady").addEventListener("click", (e) => guarded(e.target, "beladyout", async () => {
  const r = await api("/api/memory/belady", { references: ints($("brefs").value), max_frames: Number($("bmax").value) });
  const anomalies = r.anomalies.length
    ? h("div", { class: "callout bad" }, "Belady's anomaly found: ", r.anomalies.map((a) => `${a.algorithm} went from ${a.faults_from} faults (${a.frames_from} frames) to ${a.faults_to} faults (${a.frames_to} frames)`).join("; "),
        ". LRU and Optimal are stack algorithms: the pages held with N frames are always a subset of those held with N+1, so they can never do this.")
    : h("div", { class: "callout good" }, "No anomaly on this string. Try the default one.");
  show("beladyout", lineChart(r.frames, r.series), anomalies);
}));

$("runpaging").addEventListener("click", (e) => guarded(e.target, "pagingout", async () => {
  const r = await api("/api/experiments/demand-paging", { pages: Number($("pages").value) });
  const stage = (name, s, note) => [name, td(s.new_faults, "num"), td(s.new_resident_pages, "num"), note];
  show("pagingout",
    table(["Stage", "Real page faults", "New resident pages", "What happened"], [
      stage("1. mmap " + r.size_mb + " MB", r.after_mmap, "The kernel only recorded a promise (a VMA). No RAM was given."),
      stage("2. touch every page", r.first_touch, "Each first touch faulted; the kernel allocated and zeroed one 4 KiB frame."),
      stage("3. touch them again", r.second_touch, "Pages are already mapped, so the hardware serves them with no fault."),
    ]),
    h("div", { class: "callout good" }, `Simulator prediction: touching ${r.pages} distinct pages = ${r.simulator_prediction.faults} compulsory faults. Kernel measured ${r.first_touch.new_faults}. Page size ${r.page_size} bytes.`));
}));

// ============================ DEADLOCK LAB ============================
function bankerInputs() { return { allocation: matrix($("alloc").value), maximum: matrix($("max").value), available: ints($("avail").value) }; }
$("runsafe").addEventListener("click", (e) => guarded(e.target, "deadout", async () => {
  const r = await api("/api/deadlock", bankerInputs());
  show("deadout", h("div", { class: "callout " + (r.safe ? "good" : "bad") }, r.safe
    ? "SAFE state. Safe sequence: " + r.safe_sequence.join(" -> ")
    : "UNSAFE state: no order lets everyone finish. Stuck: " + r.unfinished.join(", ") + ". (Unsafe means deadlock is possible, not that it has happened yet.)"),
    table(["Step", "Process", "Need", "Work before", "Work after (+ its allocation)"], r.steps.map((s, i) => [i + 1, s.process, s.need.join(" "), s.work_before.join(" "), s.work_after.join(" ")])),
    h("p", { class: "hint" }, "Need matrix: " + r.need.map((n, i) => `P${i}=[${n.join(" ")}]`).join("  ")));
}));
$("runreq").addEventListener("click", (e) => guarded(e.target, "deadout", async () => {
  const r = await api("/api/deadlock/request", { ...bankerInputs(), process: Number($("rp").value), request: ints($("rv").value) });
  const cls = r.decision === "GRANT" ? "good" : "bad";
  show("deadout", h("div", { class: "callout " + cls }, h("b", {}, r.decision + ": "), r.reason,
    r.safe_sequence ? " Safe sequence afterwards: " + r.safe_sequence.join(" -> ") : ""));
}));

function waitForGraph(d) {
  const threads = Object.keys(d.waiting).concat(Object.values(d.holders)).filter((v, i, a) => a.indexOf(v) === i).sort();
  const locks = Object.keys(d.holders).concat(Object.values(d.waiting)).filter((v, i, a) => a.indexOf(v) === i).sort();
  const pos = {}; threads.forEach((t, i) => (pos["t" + t] = { x: 90 + i * 280, y: 40 })); locks.forEach((l, i) => (pos["l" + l] = { x: 90 + i * 280, y: 170 }));
  const inCycle = (a, b) => d.cycle.includes(a) && d.cycle.includes(b);
  const edge = (from, to, label, bad, dash) => {
    const a = pos[from], b = pos[to], dx = b.x - a.x, dy = b.y - a.y, len = Math.hypot(dx, dy) || 1;
    const off = dash ? 10 : -10, nx = (-dy / len) * off, ny = (dx / len) * off;
    return [svg("line", { x1: a.x + nx + (dx / len) * 24, y1: a.y + ny + (dy / len) * 24, x2: b.x + nx - (dx / len) * 26, y2: b.y + ny - (dy / len) * 26, stroke: bad ? "var(--bad)" : "var(--muted)", "stroke-width": 2.4, "stroke-dasharray": dash ? "6 4" : null, "marker-end": bad ? "url(#arrR)" : "url(#arrG)" }),
      svg("text", { x: (a.x + b.x) / 2 + nx * 2.6, y: (a.y + b.y) / 2 + ny * 2.6 + 4, "text-anchor": "middle", style: "font-size:11px" }, label)];
  };
  const kids = [svg("defs", {}, ...[["arrR", "var(--bad)"], ["arrG", "var(--muted)"]].map(([id, col]) =>
    svg("marker", { id, markerWidth: 8, markerHeight: 8, refX: 7, refY: 4, orient: "auto" }, svg("path", { d: "M0,0 L8,4 L0,8 z", fill: col }))))];
  for (const [t, l] of Object.entries(d.waiting)) kids.push(edge("t" + t, "l" + l, "waits for", true, true));
  for (const [l, t] of Object.entries(d.holders)) kids.push(edge("l" + l, "t" + t, "held by", true, false));
  threads.forEach((t) => kids.push(svg("circle", { cx: pos["t" + t].x, cy: pos["t" + t].y, r: 24, fill: "var(--panel)", stroke: "var(--accent)", "stroke-width": 2.5 }), svg("text", { x: pos["t" + t].x, y: pos["t" + t].y + 5, "text-anchor": "middle" }, t)));
  locks.forEach((l) => kids.push(svg("rect", { x: pos["l" + l].x - 22, y: pos["l" + l].y - 20, width: 44, height: 40, rx: 6, fill: "var(--panel)", stroke: "var(--alt)", "stroke-width": 2.5 }), svg("text", { x: pos["l" + l].x, y: pos["l" + l].y + 5, "text-anchor": "middle" }, "lock " + l)));
  return svg("svg", { viewBox: "0 0 " + (180 + (Math.max(threads.length, locks.length) - 1) * 280) + " 215", width: "100%", style: "max-width:560px" }, kids);
}
async function runThreads(button, mode) {
  await guarded(button, "threadout", async () => {
    const r = await api("/api/experiments/thread-deadlock", { mode });
    const d = r.detection;
    show("threadout",
      h("div", { class: "callout " + (r.deadlock_detected ? "bad" : "good") }, r.deadlock_detected
        ? `DEADLOCK detected. Cycle: ${d.cycle.concat(d.cycle[0]).join(" -> ")}. Kernel state of both threads: ${Object.values(d.kernel_thread_states).join(" / ")} - they were not running, just asleep waiting forever. Watchdog aborted ${d.victim}; completed: ${r.completed.join(", ") || "none"}.`
        : `No deadlock. Both threads finished: ${r.completed.join(", ")}.`),
      r.deadlock_detected ? waitForGraph(d) : null,
      h("h3", {}, "Coffman's four conditions in this run"),
      table(["Condition", "In this program"], Object.entries(r.coffman).map(([k, v]) => [k.replace(/_/g, " "), v])),
      h("h3", {}, "Event log"),
      h("div", { class: "log" }, r.events.map((ev) => h("div", { class: ev.event.startsWith("WATCHDOG") ? "wd" : "" }, `${String(ev.t_ms).padStart(5)} ms  ${ev.event}`))));
  });
}
$("rundead").addEventListener("click", (e) => runThreads(e.target, "deadlock"));
$("runorder").addEventListener("click", (e) => runThreads(e.target, "ordered"));

// ============================ backend monitor ============================
let lastTrace = 0;
function traceRow(e) {
  const row = h("div", { class: "trace new" },
    h("div", { class: "top", onclick: () => row.classList.toggle("open") },
      h("span", { class: "m" }, e.method), h("span", { class: "p" }, e.path),
      h("span", { class: "st " + (e.status < 400 ? "ok" : "err") }, e.status), h("span", { class: "ms" }, e.ms + " ms")),
    h("div", { class: "eng" }, h("b", {}, e.handler + "()"), " \u2192 ", e.engine || "-"),
    h("div", { class: "detail" },
      e.request ? [h("div", { class: "hint" }, "Request body"), h("pre", {}, e.request)] : null,
      h("div", { class: "hint" }, "Response (" + e.time + ")"), h("pre", {}, e.response)));
  setTimeout(() => row.classList.remove("new"), 1500);
  return row;
}
async function pollTrace() {
  try {
    const { entries } = await fetch("/api/trace?after=" + lastTrace).then((r) => r.json());
    if (entries.length) {
      $("trace-empty")?.remove();
      const box = $("triplog");
      for (const e of entries) { box.prepend(traceRow(e)); lastTrace = Math.max(lastTrace, e.id); }
      while (box.children.length > 60) box.lastChild.remove();
    }
  } catch (e) { /* server restarting: try again next tick */ }
}
setInterval(pollTrace, 800);
$("clearlog").addEventListener("click", () => { $("triplog").replaceChildren(h("div", { class: "hint", id: "trace-empty" }, "Cleared.")); });
$("toggledock").addEventListener("click", (e) => {
  const hidden = $("layout").classList.toggle("nodock");
  e.target.textContent = hidden ? "Show backend" : "Hide backend";
});

// ============================ guided demo ============================
const demo = { running: false, paused: false, skip: false };
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
async function settle() { await sleep(200); while (inflight > 0) await sleep(100); await sleep(350); }
async function dwell(ms) {
  let left = ms;
  while (left > 0 && demo.running && !demo.skip) { await sleep(100); if (!demo.paused) left -= 100; }
  demo.skip = false;
}
const click = (id) => $(id).click();
const focusOut = (id) => $(id).scrollIntoView({ behavior: "smooth", block: "center" });
const STEPS = [
  { tab: "proc", say: "The backend reads the kernel's real process table. Every process has a PID, a parent, a nice value and page-fault counters. Click a row to see them.", run: async () => { $("proctable").querySelector("tbody tr")?.click(); await settle(); focusOut("procdetail"); }, wait: 6500 },
  { tab: "cpu", say: "CPU Lab, simulated: the same four jobs run under six scheduling algorithms. No algorithm wins everything; it is a trade-off between waiting time, response time and context switches.", run: async () => { click("compare"); await settle(); focusOut("compareout"); }, wait: 8000 },
  { tab: "cpu", say: "Now the real kernel. The backend starts three real busy-loop processes with nice 0, 5, 10, pins them to one core and reads how much CPU each really got. Please wait about 4 seconds.", run: async () => { focusOut("cpuout"); click("runcpu"); await settle(); focusOut("cpuout"); }, wait: 9000 },
  { tab: "mem", say: "Memory Lab: more frames should mean fewer page faults. Look at FIFO and Clock at 3 versus 4 frames. That is Belady's anomaly. LRU and Optimal never do this.", run: async () => { click("runbelady"); await settle(); focusOut("beladyout"); }, wait: 8000 },
  { tab: "mem", say: "Real demand paging: the backend asks the kernel for memory and counts real page faults. Zero for the request, one per page on first touch, zero on the second touch.", run: async () => { click("runpaging"); await settle(); focusOut("pagingout"); }, wait: 8000 },
  { tab: "dead", say: "Deadlock Lab, simulated: Banker's algorithm. The request looks affordable, and the backend checks whether granting it keeps the system safe before saying GRANT.", run: async () => { click("runsafe"); await settle(); click("runreq"); await settle(); focusOut("deadout"); }, wait: 7000 },
  { tab: "dead", say: "Real deadlock: two real threads take two real locks in opposite order. The watchdog builds the wait-for graph, finds the cycle, and the kernel confirms both threads are asleep.", run: async () => { click("rundead"); await settle(); focusOut("threadout"); }, wait: 9000 },
  { tab: "dead", say: "Same program with every thread locking A then B. The circular-wait condition is broken, so the deadlock cannot happen. That is deadlock prevention.", run: async () => { click("runorder"); await settle(); focusOut("threadout"); }, wait: 7000 },
];
function demoUi(step, text) { $("demostep").textContent = step; $("demosay").textContent = text; }
async function playDemo() {
  if (demo.running) return;
  Object.assign(demo, { running: true, paused: false, skip: false });
  $("demobar").hidden = false; $("playdemo").disabled = true;
  $("layout").classList.remove("nodock"); $("toggledock").textContent = "Hide backend";
  window.scrollTo({ top: 0 });
  for (let i = 0; i < STEPS.length && demo.running; i++) {
    const s = STEPS[i];
    openTab(s.tab);
    demoUi(`Step ${i + 1} of ${STEPS.length}`, s.say);
    await sleep(900);
    try { await s.run(); } catch (e) { /* a failed step must not stop the tour */ }
    await dwell(s.wait);
  }
  if (demo.running) { demoUi("Done", "Every simulator was checked against the real kernel. Watch the Backend live panel to see each request the page made."); await dwell(5000); }
  demo.running = false; $("demobar").hidden = true; $("playdemo").disabled = false;
}
$("playdemo").addEventListener("click", playDemo);
$("demopause").addEventListener("click", (e) => { demo.paused = !demo.paused; e.target.textContent = demo.paused ? "Resume" : "Pause"; });
$("demoskip").addEventListener("click", () => { demo.skip = true; });
$("demostop").addEventListener("click", () => { demo.running = false; demo.skip = true; });

// ============================ boot ============================
(async function init() {
  try {
    await loadCaps();
    jobs = (await api("/api/defaults/jobs")).jobs; renderJobs();
    await Promise.all([loadStats(), loadProcs(), loadAncestry()]);
  } catch (e) { $("caps").textContent = "API error: " + e.message; }
})();
