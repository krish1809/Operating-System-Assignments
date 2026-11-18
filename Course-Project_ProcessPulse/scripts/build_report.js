// Builds the project report (Word) from results/results.json + figures + screenshots.
//   cd scripts && npm install docx && node build_report.js     -> ../ProcessPulse_Report.docx
const fs = require("fs");
const path = require("path");
const {
  Document, Packer, Paragraph, TextRun, Table, TableRow, TableCell, ImageRun, Header, Footer, AlignmentType, LevelFormat,
  HeadingLevel, BorderStyle, WidthType, ShadingType, PageNumber, PageBreak,
} = require("docx");

const ROOT = path.resolve(__dirname, "..");
const R = JSON.parse(fs.readFileSync(path.join(ROOT, "results", "results.json"), "utf8"));
const SHOT = (n) => path.join(ROOT, "results", "screenshots", n);
const FIG = (n) => path.join(ROOT, "results", "figures", n);

const CW = 9506;                      // content width in DXA (A4, 1200 margins)
const BLUE = "1F4FBF", INK = "1C2430", MUTED = "5D6B7C", LINE = "C9D1DC", HEAD = "DCE6FF", SOFT = "F3F6FA", YEL = "FFF2A8";

// ---------- helpers ----------
function runs(text, base = {}) {                    // **bold** and `code` inline markup
  const out = [];
  for (const part of text.split(/(\*\*[^*]+\*\*|\*[^*\s][^*]*\*|`[^`]+`)/g)) {
    if (!part) continue;
    if (part.startsWith("*") && !part.startsWith("**")) out.push(new TextRun({ ...base, text: part.slice(1, -1), italics: true }));
    else if (part.startsWith("**")) out.push(new TextRun({ ...base, text: part.slice(2, -2), bold: true }));
    else if (part.startsWith("`")) out.push(new TextRun({ ...base, text: part.slice(1, -1), font: "Consolas", size: (base.size || 22) - 2, shading: { type: ShadingType.CLEAR, fill: "EEF1F5" } }));
    else out.push(new TextRun({ ...base, text: part }));
  }
  return out;
}
const P = (text, o = {}) => new Paragraph({ children: runs(text, o.run), spacing: { after: o.after ?? 120, line: 300 }, alignment: o.align, keepNext: o.keepNext });
const H1 = (t) => new Paragraph({ heading: HeadingLevel.HEADING_1, children: [new TextRun(t)] });
const H2 = (t) => new Paragraph({ heading: HeadingLevel.HEADING_2, children: [new TextRun(t)] });
const H3 = (t) => new Paragraph({ heading: HeadingLevel.HEADING_3, children: [new TextRun(t)] });
const bullets = (items) => items.map((t) => new Paragraph({ numbering: { reference: "bul", level: 0 }, children: runs(t), spacing: { after: 60, line: 290 } }));
let numInstance = 0;
const numbered = (items) => { numInstance += 1; const inst = numInstance; return items.map((t) => new Paragraph({ numbering: { reference: "num", level: 0, instance: inst }, children: runs(t), spacing: { after: 60, line: 290 } })); };
const gap = (n = 100) => new Paragraph({ spacing: { after: n }, children: [] });

function code(lines) {
  return lines.map((l, i) => new Paragraph({
    spacing: { after: 0, line: 250 }, shading: { type: ShadingType.CLEAR, fill: "F1F3F6" },
    border: { left: { style: BorderStyle.SINGLE, size: 18, color: "9AA8BC", space: 6 } }, indent: { left: 120 },
    children: [new TextRun({ text: l || " ", font: "Consolas", size: 18 })],
  })).concat(gap(120));
}
function callout(title, text, fill = "EAF2FF", bar = BLUE) {
  return [new Paragraph({
    spacing: { before: 60, after: 160, line: 290 }, shading: { type: ShadingType.CLEAR, fill },
    border: { left: { style: BorderStyle.SINGLE, size: 24, color: bar, space: 8 } }, indent: { left: 160, right: 80 },
    children: [new TextRun({ text: title + "  ", bold: true }), ...runs(text)],
  })];
}
const cellBorder = { style: BorderStyle.SINGLE, size: 4, color: LINE };
const borders = { top: cellBorder, bottom: cellBorder, left: cellBorder, right: cellBorder };
function table(head, rows, widths, opts = {}) {
  const total = widths.reduce((a, b) => a + b, 0);
  const mk = (txt, w, isHead, bold) => new TableCell({
    width: { size: w, type: WidthType.DXA }, borders, margins: { top: 60, bottom: 60, left: 100, right: 100 },
    shading: isHead ? { type: ShadingType.CLEAR, fill: HEAD } : undefined,
    children: [new Paragraph({ spacing: { after: 0 }, children: runs(String(txt), { size: opts.size || 19, bold: isHead || bold }) })],
  });
  return [new Table({
    width: { size: total, type: WidthType.DXA }, columnWidths: widths,
    rows: [new TableRow({ tableHeader: true, children: head.map((h, i) => mk(h, widths[i], true)) }),
      ...rows.map((r) => new TableRow({ cantSplit: true, children: r.map((c, i) => mk(c, widths[i], false, opts.boldFirst && i === 0)) }))],
  }), gap(140)];
}
let figNo = 0;
function image(file, caption, maxW = 600, maxH = 640) {
  const buf = fs.readFileSync(file);
  const w = buf.readUInt32BE(16), h = buf.readUInt32BE(20);     // PNG header holds the size
  const scale = Math.min(maxW / w, maxH / h);
  figNo += 1;
  return [
    new Paragraph({ alignment: AlignmentType.CENTER, keepNext: true, spacing: { before: 80, after: 60 }, children: [new ImageRun({
      type: "png", data: buf, transformation: { width: Math.round(w * scale), height: Math.round(h * scale) },
      altText: { title: caption, description: caption, name: path.basename(file) } })] }),
    new Paragraph({ alignment: AlignmentType.CENTER, spacing: { after: 200 }, children: [new TextRun({ text: `Figure ${figNo}: ${caption}`, italics: true, size: 19, color: MUTED })] }),
  ];
}
const placeholder = (t) => new TextRun({ text: t, highlight: "yellow", bold: true });
const f1 = (x) => Number(x).toFixed(1), f2 = (x) => Number(x).toFixed(2);

// ---------- data from the real runs ----------
const M = R.machine;
const cpuRuns = R.cpu_nice;
const run0 = cpuRuns[0];
const pg = R.demand_paging;
const bel = R.belady;
const sched = R.scheduling.summary;
const tdl = R.thread_deadlock.opposite_order, tok = R.thread_deadlock.same_order;
const bankerSafe = R.banker.safety;
const maxErrAll = Math.max(...cpuRuns.map((r) => r.max_error_vs_formula));
const maxRR = run0.max_error_rr_vs_measured;   // three-process run: Round Robin predicts 1/3 each

// ---------- content ----------
const body = [];
const add = (...x) => body.push(...x.flat());

// ---- cover ----
add(gap(900),
  new Paragraph({ spacing: { after: 100 }, children: [new TextRun({ text: "OPERATING SYSTEMS  |  OPTIONAL PROJECT REPORT", size: 22, color: MUTED, bold: true, characterSpacing: 40 })] }),
  new Paragraph({ spacing: { after: 160 }, children: [new TextRun({ text: "ProcessPulse", size: 84, bold: true, color: BLUE })] }),
  new Paragraph({ spacing: { after: 400, line: 330 }, children: [new TextRun({ text: "Simulate it, then measure it: testing OS scheduling, paging and deadlock models against the real Linux kernel", size: 30, color: INK })] }),
  new Paragraph({ border: { top: { style: BorderStyle.SINGLE, size: 8, color: BLUE, space: 10 } }, spacing: { after: 200 }, children: [] }),
  ...[["Student name", "[Your full name]"], ["Roll number", "[Your roll number]"], ["Course", "[Course name and code]"], ["Instructor / TA", "[Instructor or TA name]"], ["Submission date", "[DD Month YYYY]"]]
    .map(([k, v]) => new Paragraph({ spacing: { after: 100 }, children: [new TextRun({ text: k + ":   ", color: MUTED, size: 24 }), placeholder(v)] })),
  new Paragraph({ spacing: { before: 200, after: 100 }, children: [new TextRun({ text: "GitHub repository:   ", color: MUTED, size: 24, bold: true }), new TextRun({ text: "https://github.com/krish1809/ProcessPulse", bold: true, color: BLUE })] }),
  new Paragraph({ spacing: { after: 100 }, children: [new TextRun({ text: "Source code and results are also submitted as a zip file with this report.", color: MUTED, size: 22 })] }),
  new Paragraph({ children: [new PageBreak()] }));

// ---- contents ----
add(new Paragraph({ spacing: { after: 160 }, children: [new TextRun({ text: "Contents", bold: true, size: 36, color: BLUE })] }),
  ...["1. Abstract", "2. Introduction: what problem are we solving?", "3. Aim and objectives", "4. Background in simple words", "5. What we built and what is original",
    "6. System design (backend and frontend)", "7. Implementation, module by module", "8. Experiments and results", "9. Testing", "10. How to run and demonstrate",
    "11. Limitations (honest list)", "12. Future work", "13. Conclusion", "14. Originality, sources and declaration", "15. References", "Appendix A: API reference", "Appendix B: Project file list"]
    .map((t) => new Paragraph({ spacing: { after: 70 }, children: [new TextRun({ text: t, size: 23 })] })),
  new Paragraph({ children: [new PageBreak()] }));

// ---- 1 abstract ----
add(H1("1. Abstract"),
  P("Operating Systems courses teach important ideas such as CPU scheduling, virtual memory and deadlock. Usually these are practised as pen-and-paper exercises or as small simulators. A simulator is only a model: it shows what an algorithm *should* do, but not whether a real operating system actually behaves that way."),
  P("**ProcessPulse** closes that gap. For each topic it has two halves. First, the textbook algorithm is **simulated** in Python on a workload that can be edited. Second, the **real Linux kernel is made to run the same experiment**, its own counters are read, and the result is compared with the prediction."),
  P(`The measurements agree with the models very closely. When three real processes with different *nice* values fought over one CPU core, the kernel gave them ${run0.rows.map((r) => f1(r.measured_share)).join(" / ")} percent. The weight formula used by Linux predicts ${run0.rows.map((r) => f1(r.formula_share)).join(" / ")} percent, an error of at most ${f2(maxErrAll)} percentage points over five runs. Plain textbook Round Robin predicted one-third each and was wrong by about ${Math.round(maxRR)} points. Real page-fault counts matched the simulator exactly (${pg[1].first_touch.new_faults} faults for ${pg[1].pages} pages), and a real deadlock between two threads was detected by a wait-for-graph watchdog.`),
  P("The project has a Python (FastAPI) backend, a browser dashboard with a live view of what the backend is doing, a one-click guided demo, a terminal demo, and 38 automated tests."));

// ---- 2 introduction ----
add(H1("2. Introduction: what problem are we solving?"),
  P("Think of learning to drive only from a book. You can learn the rules and draw the diagrams, but you do not know if the rules match the real road. Simulating an operating system algorithm is like the book; running an experiment on the real kernel is like driving."),
  P("Most course projects stop at the book. They implement FCFS, Round Robin, LRU and Banker's algorithm, print a table, and finish. That is useful, but it leaves one question unanswered:"),
  ...callout("The question this project asks:", "Do the textbook models actually describe a real operating system, and how close are they?"),
  P("To answer it, every simulator in ProcessPulse is paired with a real experiment on the Linux kernel of the computer it runs on. The kernel is the judge."));

// ---- 3 aim ----
add(H1("3. Aim and objectives"),
  P("**Aim:** build a tool that lets a student see an OS concept three ways: as a theory, as a simulation, and as a measurement on a real system."),
  ...numbered([
    "Implement the standard CPU scheduling algorithms (FCFS, SJF, SRTF, Round Robin, Priority) and add a **fair-share (CFS-style)** scheduler based on how Linux really shares the CPU.",
    "Implement page-replacement algorithms (FIFO, LRU, Optimal, Clock) and demonstrate **Belady's anomaly**.",
    "Implement **Banker's algorithm**, both the safety check and the request (avoidance) check.",
    "Design **real-kernel experiments** that measure CPU share, page faults and a real deadlock, and compare each result with the simulator's prediction.",
    "Show everything through a **backend + frontend** system: a JSON API, a web dashboard, and a live panel that shows each request the backend handles.",
    "Test the work automatically and record real results that others can reproduce.",
  ]));

// ---- 4 background ----
add(H1("4. Background in simple words"),
  table(["Term", "Simple meaning", "Where it appears in this project"], [
    ["Process", "A running program. The kernel keeps a record for it: PID (its number), PPID (its parent's number), state, memory use, counters.", "Process Explorer; the worker processes in the CPU experiment"],
    ["CPU scheduler", "The part of the kernel that decides which process uses the CPU next, and for how long.", "CPU Lab"],
    ["Waiting / turnaround / response time", "Waiting: time spent in the queue. Turnaround: arrival until finished. Response: arrival until first CPU time.", "Scheduling comparison tables"],
    ["Nice value", "A polite request: \"let others go first\". Range -20 to 19. A higher nice number means lower priority.", "CPU experiment (0, 5, 10)"],
    ["Weight and vruntime", "Linux turns each nice value into a weight (nice 0 = 1024, nice 10 = 110). It keeps a *virtual runtime* per task and always runs the task with the smallest one; heavy tasks add to it slowly, so they run more.", "Fair (CFS-style) scheduler"],
    ["Virtual memory and paging", "Programs see a big private address space. The kernel splits it into 4 KiB pages and gives out real memory (frames) only when needed.", "Memory Lab"],
    ["Page fault", "The program touched a page that is not in memory yet. The kernel steps in, provides it, and the program continues.", "Demand-paging experiment"],
    ["Page replacement", "When memory is full, which page should be thrown out? FIFO, LRU, Optimal and Clock are different answers.", "Memory Lab"],
    ["Deadlock", "Two or more tasks wait for each other forever, like two people in a narrow corridor who each wait for the other to step back.", "Deadlock Lab"],
    ["Coffman conditions", "The four things that must all be true for deadlock: mutual exclusion, hold and wait, no preemption, circular wait.", "Real thread deadlock; breaking one prevents it"],
    ["Banker's algorithm", "Before giving a resource, check that the system can still let everyone finish in some order (a *safe* state).", "Deadlock Lab"],
  ], [1900, 4400, 3206], { boldFirst: true }));

// ---- 5 what we built ----
add(H1("5. What we built and what is original"),
  P("The table summarises each topic: what is simulated, what is measured on the real kernel, and what the comparison shows."),
  table(["Topic", "Simulated (the model)", "Measured on the real kernel", "Finding"], [
    ["CPU scheduling", "FCFS, SJF, SRTF, Round Robin, Priority and a vruntime fair-share scheduler", "Real busy-loop processes with different nice values, pinned to one core; CPU time read from /proc/<pid>/schedstat", `Measured shares match the weight formula within ${f2(maxErrAll)} points; Round Robin is off by about ${Math.round(maxRR)}`],
    ["Memory", "FIFO, LRU, Optimal, Clock and a Belady sweep", "A child process uses mmap and touches pages; real page faults counted with getrusage", "Exactly one fault per page touched, matching the simulator"],
    ["Deadlock", "Banker's safety check and request check", "Two real threads on real locks; a watchdog builds a wait-for graph and finds the cycle", "Opposite lock order deadlocks; same order cannot"],
    ["Processes", "-", "Live process table via psutil and /proc", "Shows the counters used by the other labs"],
  ], [1400, 2600, 3000, 2506], { boldFirst: true }),
  H2("What is original in this project"),
  ...bullets([
    "The **simulate-then-measure design** itself: every model is checked against the real kernel instead of being left as a diagram.",
    "A **fair-share scheduler** built from the Linux nice-to-weight table and the vruntime idea, validated against a real measurement.",
    "**Real experiments** written for this project: nice contention on a pinned core, demand paging with real fault counters, and a real thread deadlock.",
    "A **watchdog with a wait-for graph** that detects the deadlock cycle on live threads, picks a victim and recovers.",
    "A **backend monitor and guided demo** that show the frontend and backend working together, with every request, handler and engine function visible.",
    "A reproducible **results pipeline** (scripts that re-run all experiments and rebuild the figures) and 38 automated tests.",
  ]),
  ...callout("Be clear about what is standard:", "The algorithms themselves (FCFS, LRU, Banker's and so on) are standard textbook material, and the nice-to-weight numbers come from the Linux kernel source. The work here is in the implementation, the real-kernel experiments, the comparison, and the tooling around them. See section 14.", "FFF8E1", "C58A00"));

// ---- 6 design ----
add(H1("6. System design (backend and frontend)"),
  P("ProcessPulse has two sides that talk over HTTP. The **frontend** is a web page that the user sees and clicks. The **backend** is a Python server that does all the real work: running simulators, starting experiments, and reading the kernel."),
  ...image(FIG("fig1_architecture.png"), "Architecture of ProcessPulse. The simulators predict; the experiments measure; the kernel is the judge.", 590),
  H2("6.1 How one click travels through the system"),
  ...numbered([
    "The user clicks, for example, **Run on the real kernel** in the CPU Lab.",
    "JavaScript in the browser sends `POST /api/experiments/cpu-nice` with the nice values as JSON.",
    "The FastAPI backend (`app.py`) checks the input, takes the experiment lock (so two measurements never overlap), and calls `experiments.cpu_nice_experiment()`.",
    "That function starts real worker processes, pins them to one core, waits, reads the kernel counters, kills the workers, and compares the result with the simulators.",
    "The backend returns JSON; the browser draws the bars. At the same time the **request tracer** records the call, which the *Backend live* panel shows.",
  ]),
  H2("6.2 Technology used"),
  table(["Part", "Technology", "Why"], [
    ["Backend", "Python 3, FastAPI, Uvicorn", "Small, fast, automatic API documentation at /docs"],
    ["Process and system data", "psutil, /proc, os, resource, mmap, threading", "Direct access to what the kernel reports"],
    ["Frontend", "HTML, CSS, plain JavaScript, inline SVG", "No build step; easy to read and explain"],
    ["Testing", "Python unittest", "No extra installation"],
    ["Report tooling", "matplotlib, Playwright (optional)", "Figures and screenshots generated from real runs"],
  ], [2300, 3500, 3706], { boldFirst: true }),
  H2("6.3 The backend monitor"),
  P("A small middleware in `app.py` records every API request: method, path, status, time taken, the handler function, the simulator or experiment function behind it, and the JSON that went in and out. It prints one readable line in the terminal and also exposes the log at `/api/trace`. The dashboard shows it in a **Backend live** panel beside the labs, so anyone watching the demo can see the backend working in real time."),
  ...code(["[backend] POST /api/schedule/compare   -> 200 in 2.5 ms   schedule_compare -> scheduler.compare_all()",
    "[backend] POST /api/experiments/cpu-nice -> 200 in 4.0 s   exp_cpu -> experiments.cpu_nice_experiment()"]),
  H2("6.4 Design decisions"),
  ...bullets([
    "**Simulators are pure functions.** They take plain values and return dictionaries, so they are easy to test and reuse from both the API and the terminal demo.",
    "**One experiment at a time.** A lock returns HTTP 409 if a second experiment starts, because overlapping CPU measurements would corrupt each other.",
    "**Isolation for measurements.** The paging experiment runs in a fresh child process so the server's own page faults are not counted.",
    "**Safe and read-only.** No endpoint kills or re-prioritises arbitrary processes. Only worker processes started by the experiment are touched, and they are always cleaned up. The server listens on 127.0.0.1 only.",
    "**Safe page rendering.** Process names come from the host, so the dashboard builds the page with `textContent` only.",
  ]));

// ---- 7 implementation ----
add(H1("7. Implementation, module by module"),
  H2("7.1 Process monitor (monitor.py)"),
  P("Uses `psutil` and `/proc` to list processes and to show, for one process: parent, state, nice value, number of threads, context switches (voluntary and involuntary), minor and major page faults, and memory use. It can also print the *ancestry* of the server: the chain of `fork()` calls from PID 1 down to the server."),
  ...image(SHOT("01_processes.png"), "Process Explorer: the live process table and the detail view of one process.", 600),

  H2("7.2 CPU scheduling simulators (scheduler.py)"),
  P("Time is counted in whole ticks. Each algorithm produces a **Gantt chart** (who ran when) and the waiting, turnaround and response time of each process, plus CPU utilisation and the number of context switches."),
  table(["Algorithm", "Rule in one line", "Good at", "Weak at"], [
    ["FCFS", "First come, first served", "Simple", "One long job delays everyone (convoy effect)"],
    ["SJF", "Shortest job first", "Lowest average waiting time", "Needs burst times in advance; long jobs may starve"],
    ["SRTF", "Preemptive SJF", "Very low waiting time", "More context switches"],
    ["Round Robin", "Each gets a time slice in turn", "Good response time", "Many context switches; ignores priority"],
    ["Priority", "Smallest priority number first", "Important work first", "Low priority can starve"],
    ["Fair (CFS-style)", "Always run the smallest vruntime", "Fairness weighted by nice", "More switching; share, not deadline, based"],
  ], [1700, 2500, 2500, 2806], { boldFirst: true }),
  H3("The fair-share scheduler in plain words"),
  P("Every task carries a *virtual clock* called vruntime. The scheduler always runs the task whose virtual clock is lowest. While a task runs, its virtual clock moves forward by `time x 1024 / weight`. A task with a big weight (low nice) moves its clock slowly, so it stays at the front more often and gets more real CPU time."),
  ...code(["# from scheduler.py", "j = min(ready, key=lambda x: (vruntime[x[\"pid\"]], x[\"arrival\"], x[\"pid\"]))   # smallest virtual clock runs", "vruntime[pid] += 1024 / weight[pid]                                          # heavy tasks age slowly"]),
  P("**Worked example.** Two CPU-hungry tasks: A with nice 0 (weight 1024) and B with nice 10 (weight 110). A's clock advances 1.0 per tick, B's advances 9.3 per tick. To keep the clocks level, A must run about 9.3 ticks for every 1 tick of B. So A gets 1024 / (1024 + 110) = 90.3 percent and B gets 9.7 percent. The real kernel measurement later in this report gave 90.32 and 9.68."),
  ...image(SHOT("02_cpu_simulation.png"), "CPU Lab: editable workload and the Gantt chart for the fair-share scheduler.", 600),

  H2("7.3 Real CPU experiment (experiments.py)"),
  P("Question: does the kernel really divide the CPU in the proportions given by the weight table? Steps:"),
  ...numbered([
    "Start one worker process per nice value. Each worker is just `while True: pass`, a pure CPU hog.",
    "Force **all workers onto one CPU core** with `os.sched_setaffinity`. On a 16-core machine, three hogs would otherwise each get their own core and nice would show nothing.",
    "Set each worker's nice value with `os.setpriority`.",
    "Wait 0.4 s for things to settle, then read `/proc/<pid>/schedstat` for every worker, wait the measurement window, read again.",
    "Share of the core = CPU time used by that worker divided by the total used by all workers. Kill the workers.",
    "Compare with three predictions: textbook Round Robin, the weight formula, and the fair-share simulator.",
  ]),
  ...code(["# /proc/<pid>/schedstat has three numbers:", "#   time on CPU (ns)   time waiting on the run queue (ns)   number of timeslices",
    "run_ns, wait_ns, slices = (int(x) for x in open(f\"/proc/{pid}/schedstat\").read().split())"]),
  P("The wait number is useful: it is the real-world *waiting time* from the scheduling theory."),

  H2("7.4 Page-replacement simulators (memory.py)"),
  P("Given a reference string (the order in which pages are used) and a number of frames, each algorithm decides which page to evict when memory is full."),
  ...bullets([
    "**FIFO:** evict the page that has been in memory longest.",
    "**LRU:** evict the page not used for the longest time.",
    "**Optimal:** evict the page that will be needed farthest in the future. Impossible in real life (needs the future) but the best possible benchmark.",
    "**Clock (second chance):** frames sit in a circle with a use bit. The hand clears bits as it passes and evicts the first frame whose bit is already 0. A cheap approximation of LRU.",
  ]),
  P("`belady_sweep()` runs every algorithm for 1 to N frames and flags cases where more frames cause *more* faults (**Belady's anomaly**)."),
  ...image(SHOT("05_memory_simulation.png"), "Memory Lab: step-by-step LRU table with hits (H) and faults (F).", 600),

  H2("7.5 Real demand-paging experiment (experiments.py)"),
  P("The kernel does not give memory when a program asks for it; it gives it when the program first touches it. The experiment shows this with real fault counters."),
  ...numbered([
    "Start a fresh child process (so the server's own faults are not counted).",
    "`mmap` 2000 pages (7.8 MB). Count faults: expected 0.",
    "Write one byte into every page. Count faults: expected 2000.",
    "Write into every page again. Count faults: expected 0.",
  ]),
  P("`MADV_NOHUGEPAGE` is applied to the region so \"transparent huge pages\" cannot combine many pages into one fault and hide the effect."),

  H2("7.6 Banker's algorithm (deadlock.py)"),
  P("Each process declares its maximum need. **Need = Maximum - Allocation.** The **safety check** repeatedly finds a process whose need fits in the free resources, lets it finish, and takes back its allocation. If all processes can finish, the state is *safe* and the order is the *safe sequence*. The **request check** goes one step further: for a new request it pretends to grant it and runs the safety check; it grants only if the result is still safe. A request can be refused even though the resources are free, because granting it would make deadlock possible."),
  ...image(SHOT("08_bankers.png"), "Deadlock Lab: Banker's algorithm with the classic five-process example.", 600),

  H2("7.7 Real deadlock with a wait-for graph (waitfor.py)"),
  P("Two real operating-system threads, T1 and T2, share two locks, A and B. In the first program they take the locks in **opposite order** (T1: A then B, T2: B then A). Each ends up holding one lock and asking for the other, and both wait forever."),
  P("A watchdog thread checks every 20 ms. It builds a **wait-for graph**: an arrow T1 -> T2 means \"T1 waits for a lock that T2 holds\". A cycle in this graph is a deadlock. To avoid a false alarm while a lock is just changing hands, the same cycle must appear on three checks in a row."),
  ...code(["def find_cycle(edges):                      # edges = {thread: thread it waits for}",
    "    for start in edges:", "        seen, node = [], start", "        while node in edges and node not in seen:", "            seen.append(node)", "            node = edges[node]",
    "        if node in seen:", "            return seen[seen.index(node):]   # the cycle", "    return None"]),
  P("When a cycle is confirmed, the watchdog records the evidence (including what the Linux kernel says about each thread's state in `/proc/self/task/<tid>/status`), chooses a victim thread, and makes it release its lock so the other thread can finish. The second program makes both threads take A then B. The circular-wait condition is broken, so no cycle can ever form: this is deadlock **prevention** by lock ordering."),

  H2("7.8 Dashboard, guided demo and terminal demo"),
  P("The dashboard has four tabs: Processes, CPU Lab, Memory Lab and Deadlock Lab. Each lab has a *Simulate* section and a *Measure* section. The **Guided demo** button plays an eight-step tour automatically: it switches tabs, clicks the buttons, waits for the backend, and shows a short explanation at the top. The **Backend live** panel on the right shows each request while this happens. `demo.py` gives the same story in the terminal in five short acts."));

// ---- 8 results ----
add(H1("8. Experiments and results"),
  H2("8.1 Test setup"),
  P(`All results were produced by running \`python scripts/collect_results.py\` on ${R.collected_at}. The full raw output is saved in \`results/results.json\`.`),
  table(["Item", "Value"], [["Operating system", M.os], ["Kernel", M.kernel], ["Processor", M.cpu], ["Logical CPUs", String(M.logical_cpus)], ["Memory", `${M.ram_gb} GB`], ["Python", M.python]], [2600, 6906], { boldFirst: true }),

  H2("8.2 CPU share under different nice values"),
  P("Each row is one real run of the experiment with a 4-second window. \"Formula\" is the share predicted by the weight table; \"error\" is the largest gap between measured and formula, in percentage points."),
  table(["Nice values", "Measured share (%)", "Formula (%)", "Error"],
    cpuRuns.map((r) => [r.rows.map((x) => x.nice).join(", "), r.rows.map((x) => f1(x.measured_share)).join(" / "), r.rows.map((x) => f1(x.formula_share)).join(" / "), f2(r.max_error_vs_formula)]),
    [2000, 3000, 3000, 1506]),
  ...image(FIG("fig2_cpu_shares.png"), `Share of one CPU core for nice 0, 5, 10: textbook Round Robin, fair-share simulator, kernel formula and the real measurement (pinned to core ${run0.cpu_pinned}).`, 520),
  ...image(SHOT("04_cpu_real_kernel.png"), "The same experiment in the dashboard (the measured bars are the green ones).", 600),
  P("Scheduler statistics of the first run, read from the kernel:"),
  table(["Worker", "Nice", "CPU time (ms)", "Waited in run queue (ms)", "Timeslices"],
    run0.rows.map((r) => [r.worker, String(r.nice), f1(r.cpu_ms), f1(r.runqueue_wait_ms), String(r.timeslices)]), [1500, 1200, 2200, 2706, 1900]),
  ...callout("What this means:", `The real kernel shares the CPU in the proportions of the weight table, almost exactly (largest error ${f2(maxErrAll)} points in five runs). A nice 10 process, with weight 110 against 1024, gets only about 7.5 percent and spends most of its time waiting in the run queue. Textbook Round Robin cannot express this at all: it predicts one-third each, wrong by up to ${Math.round(maxRR)} points. The fair-share simulator reproduces the kernel.`, "EAF7F0", "1D9A5B"),

  H2("8.3 Comparing all scheduling algorithms"),
  P("Workload: P1 (arrival 0, burst 8), P2 (1, 4), P3 (2, 9), P4 (3, 5); quantum 2 for Round Robin; nice 0, 5, 0, 10 for the fair scheduler; priorities 3, 1, 4, 2."),
  table(["Algorithm", "Avg waiting", "Avg turnaround", "Avg response", "Context switches"],
    sched.map((s) => [s.algorithm, String(s.avg_waiting), String(s.avg_turnaround), String(s.avg_response), String(s.context_switches)]), [2300, 1600, 1900, 1700, 2006], { boldFirst: true }),
  ...image(SHOT("03_cpu_compare_all.png"), "Dashboard comparison table for all six algorithms (best value in each column is green).", 600, 400),
  ...callout("What this means:", "No algorithm wins everywhere. SRTF has the lowest waiting and turnaround time. The fair scheduler has the best response time (0.75) but pays with the most context switches (20). Round Robin is in between. Choosing a scheduler is a trade-off, not a single best answer."),

  H2("8.4 Real demand paging"),
  table(["Pages touched", "Memory", "Faults after mmap", "Faults on first touch", "Faults on second touch", "Simulator prediction"],
    pg.map((r) => [String(r.pages), `${r.size_mb} MB`, String(r.after_mmap.new_faults), String(r.first_touch.new_faults), String(r.second_touch.new_faults), String(r.simulator_prediction.faults)]), [1300, 1300, 1500, 1800, 1800, 1806]),
  ...image(SHOT("07_demand_paging.png"), "Demand-paging experiment in the dashboard (2000 pages).", 600),
  ...callout("What this means:", "Asking for memory costs nothing; touching it costs exactly one page fault per 4 KiB page. This held at 500, 2000 and 20000 pages. The simulator's prediction (every first touch is a compulsory miss) matched the kernel exactly.", "EAF7F0", "1D9A5B"),

  H2("8.5 Page replacement and Belady's anomaly"),
  P(`On the standard textbook string (7 0 1 2 0 3 0 4 2 3 0 3 2 1 2 0 1 7 0 1) with 3 frames the faults are FIFO ${R.textbook_paging.FIFO}, LRU ${R.textbook_paging.LRU}, Optimal ${R.textbook_paging.Optimal} and Clock ${R.textbook_paging.Clock}. Optimal is always the lowest, as theory says. The table below uses the string 1 2 3 4 1 2 5 1 2 3 4 5.`),
  table(["Frames", ...bel.frames.map(String)], Object.entries(bel.series).map(([name, v]) => [name, ...v.map(String)]), [1700, ...bel.frames.map(() => Math.floor((CW - 1700) / bel.frames.length))], { boldFirst: true }),
  ...image(FIG("fig3_belady.png"), "Page faults against number of frames. FIFO and Clock get worse when going from 3 to 4 frames.", 520),
  ...callout("What this means:", "Giving FIFO a fourth frame increased faults from 9 to 10. That is Belady's anomaly. LRU and Optimal are *stack algorithms*: the pages kept with N frames are always a subset of those kept with N+1, so they can never get worse with more memory.", "FDECEC", "D23F3F"),

  H2("8.6 Banker's algorithm"),
  P(`The classic example (5 processes, 3 resource types, available 3 3 2) is **safe**, with the safe sequence **${bankerSafe.safe_sequence.join(" -> ")}**. P1 asking for (1, 0, 2) is **${R.banker.request_P1_1_0_2.decision}** because the state after granting is still safe. After that grant, P0 asking for (0, 2, 0) is **${R.banker.request_P0_0_2_0_after_grant.decision}**: the resources are free, but granting would leave the system in an unsafe state.`),

  H2("8.7 Real deadlock"),
  P("Event log of the real run with opposite lock order (times in milliseconds from the start):"),
  table(["Time (ms)", "Event"], tdl.events.map((e) => [String(e.t_ms), e.event]), [1500, 8006], { size: 18 }),
  P(`The watchdog found the cycle **${tdl.detection.cycle.concat(tdl.detection.cycle[0]).join(" -> ")}**. At that moment the kernel reported both threads as **${Object.values(tdl.detection.kernel_thread_states)[0]}**: they were not spinning, only asleep waiting for a lock that would never be released. The watchdog aborted ${tdl.detection.victim}, which released its lock, and the other thread completed.`),
  ...image(SHOT("09_real_deadlock.png"), "Real deadlock in the dashboard: wait-for graph with the cycle, Coffman conditions, event log.", 600),
  P(`With the same lock order for both threads, deadlock detected = **${tok.deadlock_detected ? "yes" : "no"}**, and both threads completed (${tok.completed.join(", ")}).`),
  ...image(SHOT("10_deadlock_prevented.png"), "Same program with lock ordering: the circular-wait condition is broken and nothing deadlocks.", 560),

  H2("8.8 Frontend and backend working together"),
  P("The screenshot below shows the guided demo in progress. The blue banner explains the current step. The left side is the frontend (the lab). The right side is the **Backend live** panel: every row is a real request the frontend sent, with the handler function and the simulator or experiment function that served it."),
  ...image(SHOT("11_guided_demo_with_backend.png"), "Guided demo: frontend on the left, live backend log on the right.", 600),
);

// ---- 9 testing ----
add(H1("9. Testing"),
  P("Run with `python -m unittest discover -s tests -v`. All 38 tests pass on the test machine."),
  table(["Test file", "Tests", "What it checks"], [
    ["test_scheduler.py", "14", "All six algorithms finish every job and conserve total work; textbook answers (FCFS average waiting 17.0 and SJF 3.0 for bursts 24, 3, 3); SRTF never worse than SJF; idle gaps; invalid input; kernel weight table values; fair-share simulator matches the weight formula; Round Robin ignores nice; a late arrival cannot monopolise the CPU"],
    ["test_memory_deadlock.py", "14", "Textbook fault counts (FIFO 15, LRU 12, Optimal 9); Clock worked by hand; Optimal is a lower bound; Belady's anomaly 9 -> 10 for FIFO and never for LRU or Optimal; Banker's safe sequence P1 P3 P4 P0 P2; unsafe state; request GRANT, DENY, WAIT, ERROR"],
    ["test_real_kernel.py", "10", "Cycle finder; real deadlock detected and recovered; ordered locks never deadlock; real page faults equal pages touched; real CPU share follows nice; process detail; skipped automatically on non-Linux systems"],
  ], [2400, 800, 6306], { boldFirst: true }),
  P("Beyond unit tests, the dashboard was driven end to end in a real browser (Chrome) to check that every button works and that bad input produces a clear message instead of a crash. The API also refuses overlapping experiments (HTTP 409) and invalid values (HTTP 400)."));

// ---- 10 how to run ----
add(H1("10. How to run and demonstrate"),
  ...code(["cd processpulse", "python3 -m venv .venv && source .venv/bin/activate", "python -m pip install -r requirements.txt", "",
    "python run.py                         # backend + dashboard at http://127.0.0.1:8000", "python demo.py                        # 5-act terminal demo",
    "python scripts/collect_results.py     # re-run every experiment, save results/results.json", "python -m unittest discover -s tests -v"]),
  P("In the dashboard, click **Guided demo** for an automatic tour, or use the labs by hand. Keep the **Backend live** panel visible to show the backend working. The terminal running `python run.py` also prints one line per request. A written demo script with timings is in `docs/DEMO.md`."),
  P("**Requirements:** Python 3.10 or newer. The simulators run on any system; the real-kernel experiments need Linux (a virtual machine or WSL2 is fine)."));

// ---- 11 limitations ----
add(H1("11. Limitations (honest list)"),
  ...bullets([
    "The scheduling simulators work in whole ticks and ignore context-switch cost and I/O waiting.",
    "The CPU experiment uses purely CPU-bound workers pinned to one core. Real workloads mix I/O and CPU and run on many cores. On a busy or virtualised machine the numbers will drift a little.",
    "The experiment can only *raise* nice values (0 to 19). Lowering below 0 needs administrator rights, which the tool never asks for.",
    "Linux 6.6 and later use the EEVDF scheduler instead of CFS. Both use the same weights, which is why shares still match, but the fair-share simulator models the weighted-share idea, not EEVDF's deadline logic. Only shares were measured, not latency.",
    "The thread deadlock demo uses Python threads and a cooperative recovery (the victim releases its lock). A real kernel cannot roll back an arbitrary thread; this models the detect-then-recover policy from the textbook.",
    "Simulated page replacement is not the kernel's real page-reclaim code, and no memory pressure was created, so real *eviction* was not measured. Only demand paging (first touch) was.",
    "Results are from one machine. Re-running on other computers would add useful comparison.",
  ]));

// ---- 12 future ----
add(H1("12. Future work"),
  ...bullets([
    "Add an EEVDF model and measure latency, not just CPU share.",
    "Add disk scheduling (FCFS, SSTF, SCAN, C-SCAN) and compare with a real disk benchmark.",
    "Add semaphore demos (producer-consumer, readers-writers) with the same simulate-and-measure structure.",
    "Use cgroup memory limits to provoke real page replacement and thrashing.",
    "Save experiment history and export results to CSV.",
  ]));

// ---- 13 conclusion ----
add(H1("13. Conclusion"),
  P("ProcessPulse turns three classic Operating Systems topics into experiments with a real answer. The fair-share model of CPU scheduling predicted real CPU shares to within a few hundredths of a percentage point, while textbook Round Robin was wrong by more than thirty points. The demand-paging model predicted real page-fault counts exactly. A real deadlock was created, detected through a wait-for graph, and prevented by changing the lock order."),
  P("The main lesson is that simulations are valuable but become convincing only when they are checked against reality. The project also shows that a clear backend and frontend, with a visible log of what the backend does, makes OS ideas much easier to explain and demonstrate."));

// ---- 14 originality ----
add(H1("14. Originality, sources and declaration"),
  H3("Own work in this project"),
  ...bullets(["The simulate-then-measure design and all three real-kernel experiments.", "The fair-share (vruntime) scheduler, the Clock and Belady tools, the Banker's request check, and the wait-for-graph watchdog.",
    "The backend API, request tracer, dashboard, guided demo, terminal demo, tests, and the results and report pipeline."]),
  H3("Standard material used"),
  ...bullets(["Textbook algorithms: FCFS, SJF, SRTF, Round Robin, Priority, FIFO, LRU, Optimal, Clock, Banker's algorithm, Coffman conditions.", "The nice-to-weight table, copied from the Linux kernel's `sched_prio_to_weight`.",
    "Libraries: FastAPI, Uvicorn, psutil (and matplotlib, Playwright, docx for the report tooling)."]),
  H3("Declaration"),
  new Paragraph({ shading: { type: ShadingType.CLEAR, fill: YEL }, spacing: { after: 160, line: 300 }, children: [
    new TextRun({ text: "[EDIT THIS PARAGRAPH SO IT IS TRUE FOR YOU]  ", bold: true }),
    new TextRun("This project was developed with the help of an AI coding assistant (Claude, by Anthropic), which was used to help write and review code and documentation. I ran the experiments myself on my own computer, reviewed the code, and the numbers in this report come from those runs. I understand the algorithms and can explain every part of the system.")] }));

// ---- 15 references ----
add(H1("15. References"),
  ...numbered([
    "A. Silberschatz, P. B. Galvin, G. Gagne, *Operating System Concepts*, Wiley (CPU scheduling, memory management, deadlocks).",
    "Linux kernel documentation: *CFS Scheduler* and *EEVDF Scheduler*; kernel source file `kernel/sched/core.c` (`sched_prio_to_weight`).",
    "Linux manual pages: `proc(5)` (including `schedstat`), `sched(7)`, `sched_setaffinity(2)`, `setpriority(2)`, `mmap(2)`, `madvise(2)`, `getrusage(2)`.",
    "E. G. Coffman, M. J. Elphick, A. Shoshani, *System Deadlocks*, ACM Computing Surveys, 1971.",
    "L. A. Belady, R. A. Nelson, G. S. Shedler, *An anomaly in space-time characteristics of certain programs running in a paging machine*, CACM, 1969.",
    "FastAPI documentation, https://fastapi.tiangolo.com; psutil documentation, https://psutil.readthedocs.io",
  ]));

// ---- appendices ----
add(new Paragraph({ children: [new PageBreak()] }), H1("Appendix A: API reference"),
  table(["Method", "Path", "What it does", "Engine function"], [
    ["GET", "/api/health, /api/capabilities", "Status, kernel version, available algorithms", "experiments.capabilities()"],
    ["GET", "/api/stats, /api/processes", "Live system and process data", "monitor.*"],
    ["GET", "/api/process/{pid}, /api/ancestry", "One process in detail; parent chain", "monitor.process_detail(), ancestry()"],
    ["POST", "/api/schedule", "Run one scheduling algorithm", "scheduler.simulate()"],
    ["POST", "/api/schedule/compare", "Run all algorithms on one workload", "scheduler.compare_all()"],
    ["POST", "/api/experiments/cpu-nice", "Real nice-contention experiment", "experiments.cpu_nice_experiment()"],
    ["POST", "/api/memory", "One page-replacement run", "memory.simulate_pages()"],
    ["POST", "/api/memory/belady", "Frame sweep, anomaly detection", "memory.belady_sweep()"],
    ["POST", "/api/experiments/demand-paging", "Real page-fault measurement", "experiments.demand_paging_experiment()"],
    ["POST", "/api/deadlock", "Banker's safety check", "deadlock.safety_check()"],
    ["POST", "/api/deadlock/request", "Banker's request check", "deadlock.request_check()"],
    ["POST", "/api/experiments/thread-deadlock", "Real deadlock and watchdog", "waitfor.run_thread_deadlock()"],
    ["GET", "/api/trace", "Recent backend requests (for the live panel)", "app.trace()"],
  ], [800, 2900, 2900, 2906], { size: 17 }),
  H1("Appendix B: Project file list"),
  table(["File or folder", "Purpose"], [
    ["processpulse/scheduler.py", "CPU algorithms, weight table, comparison, simulated shares"],
    ["processpulse/memory.py", "FIFO, LRU, Optimal, Clock, Belady sweep"],
    ["processpulse/deadlock.py", "Banker's safety and request checks"],
    ["processpulse/experiments.py", "Real CPU and demand-paging experiments"],
    ["processpulse/waitfor.py", "Real thread deadlock, tracked locks, wait-for graph"],
    ["processpulse/monitor.py", "Process and system information"],
    ["processpulse/app.py", "FastAPI backend and request tracer"],
    ["processpulse/static/", "Dashboard: index.html, style.css, app.js"],
    ["demo.py", "Five-act terminal demo"],
    ["scripts/", "collect_results.py, capture_screenshots.py, make_figures.py, build_report.js"],
    ["tests/", "38 automated tests"],
    ["results/", "results.json, screenshots/, figures/"],
    ["docs/", "Architecture, algorithms, testing, demo script, viva Q&A, results"],
  ], [3300, 6206], { size: 18, boldFirst: true }));

// ---------- document ----------
const doc = new Document({
  creator: "ProcessPulse project", title: "ProcessPulse - OS Project Report",
  styles: {
    default: { document: { run: { font: "Calibri", size: 22, color: INK } } },
    paragraphStyles: [
      { id: "Heading1", name: "Heading 1", basedOn: "Normal", next: "Normal", quickFormat: true, run: { font: "Calibri", size: 34, bold: true, color: BLUE }, paragraph: { spacing: { before: 360, after: 140 }, keepNext: true, outlineLevel: 0, border: { bottom: { style: BorderStyle.SINGLE, size: 6, color: LINE, space: 4 } } } },
      { id: "Heading2", name: "Heading 2", basedOn: "Normal", next: "Normal", quickFormat: true, run: { font: "Calibri", size: 27, bold: true, color: INK }, paragraph: { spacing: { before: 280, after: 100 }, keepNext: true, outlineLevel: 1 } },
      { id: "Heading3", name: "Heading 3", basedOn: "Normal", next: "Normal", quickFormat: true, run: { font: "Calibri", size: 23, bold: true, color: MUTED }, paragraph: { spacing: { before: 200, after: 80 }, keepNext: true, outlineLevel: 2 } },
    ],
  },
  numbering: { config: [
    { reference: "bul", levels: [{ level: 0, format: LevelFormat.BULLET, text: "•", alignment: AlignmentType.LEFT, style: { paragraph: { indent: { left: 540, hanging: 270 } } } }] },
    { reference: "num", levels: [{ level: 0, format: LevelFormat.DECIMAL, text: "%1.", alignment: AlignmentType.LEFT, style: { paragraph: { indent: { left: 540, hanging: 320 } } } }] },
  ] },
  sections: [{
    properties: { titlePage: true, page: { size: { width: 11906, height: 16838 }, margin: { top: 1200, right: 1200, bottom: 1200, left: 1200 } } },
    headers: { default: new Header({ children: [new Paragraph({ border: { bottom: { style: BorderStyle.SINGLE, size: 4, color: LINE, space: 4 } }, children: [new TextRun({ text: "ProcessPulse - Operating Systems project report", size: 18, color: MUTED })] })] }), first: new Header({ children: [new Paragraph({ children: [] })] }) },
    footers: { default: new Footer({ children: [new Paragraph({ alignment: AlignmentType.CENTER, children: [new TextRun({ text: "Page ", size: 18, color: MUTED }), new TextRun({ children: [PageNumber.CURRENT], size: 18, color: MUTED })] })] }), first: new Footer({ children: [new Paragraph({ children: [] })] }) },
    children: body,
  }],
});
Packer.toBuffer(doc).then((buf) => { const out = path.join(ROOT, "ProcessPulse_Report.docx"); fs.writeFileSync(out, buf); console.log("wrote", out, Math.round(buf.length / 1024), "KB"); });
