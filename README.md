# Operating Systems (CSL301) — Labs, Assignments & Project

All of my lab work for **CSL301 Operating Systems** (IIT Bhilai, Monsoon semester, Aug – Nov 2026).
Every lab folder contains the **question sheet (PDF)**, any **starter / tutorial code** given in class, my **solution code**, and **screenshots / reports** that were submitted.

**Author:** Rishi Kharya · B.Tech DSAI

---

## Semester timeline

| # | Date | Lab / Work | Topic | Folder |
|---|------|-----------|-------|--------|
| 1 | 04 Aug 2026 | Lab 1 | Intro to Linux tools — `top`, `ps`, `/proc`, `vmstat`, `iostat`, `strace` | [Lab-01_Linux-Tools](Lab-01_Linux-Tools) |
| 2 | 11 Aug 2026 | Lab 2 | Shell — `fork()`, `exec()`, `wait()`, building a mini shell (+ RISC-V bootable shell) | [Lab-02_Shell-fork-exec](Lab-02_Shell-fork-exec) |
| 3 | 18–21 Aug 2026 | Lab 3 | File I/O system calls — own `head`, `cp`, `grep -n`, `fileinfo` | [Lab-03_File-IO-Commands](Lab-03_File-IO-Commands) |
| 4 | 25 Aug 2026 | Lab 4 | CPU scheduling simulator — FCFS/LCFS, SJF/LJF, SRTF, RR, Priority with aging | [Lab-04_CPU-Scheduling](Lab-04_CPU-Scheduling) |
| 5 | 01–02 Sep 2026 | Lab 5 | IPC — pipes & System V shared memory (event system, sleeping barber, job scheduler) | [Lab-05_IPC-Pipes-SharedMemory](Lab-05_IPC-Pipes-SharedMemory) |
| 6 | 08–09 Sep 2026 | Lab 6 | TCP sockets (unit converter, file transfer, remote compile/run) & UNIX signals | [Lab-06_Sockets-Signals](Lab-06_Sockets-Signals) |
| 7 | 29 Sep 2026 | Lab 7 | Segmentation — stack translation, privilege rings, best-fit, compaction | [Lab-07_Segmentation](Lab-07_Segmentation) |
| 8 | 06 Oct 2026 | Lab 8 | Page replacement — FIFO, LRU, Optimal (4 real-world hands-on problems) | [Lab-08_Page-Replacement](Lab-08_Page-Replacement) |
| 9 | 13 Oct 2026 | Lab 9 | Process synchronization — race conditions, strict alternation, Peterson's algorithm | [Lab-09_Process-Synchronization](Lab-09_Process-Synchronization) |
| 10 | 27–28 Oct 2026 | Lab 10 | Locks (Bakery, mutex), Dining Philosophers, deadlock detection, Banker's algorithm | [Lab-10_Locks-Deadlocks](Lab-10_Locks-Deadlocks) |
| 11 | 03 Nov 2026 | Lab 11 | Process deadlock — `flock` philosophers with watchdog recovery, Banker's request algorithm | [Lab-11_Process-Deadlock](Lab-11_Process-Deadlock) |
| 12 | 10 Nov 2026 | Lab 12 | File systems — own `ls -li` (inodes, links) and `mv` with `link()`/`unlink()` | [Lab-12_File-Systems](Lab-12_File-Systems) |
| P | 18 Nov 2026 | Course Project | **ProcessPulse** — OS concepts simulated, then measured on the real Linux kernel | [Course-Project_ProcessPulse](Course-Project_ProcessPulse) |
| E | 23 Nov 2026 | Lab Exam | File I/O, signals, Banker's algorithm, TCP client–server | [Lab-Exam](Lab-Exam) |
| N | 24 Nov 2026 | Notes | End-sem notes & lab-exam prep | [Notes](Notes) |

---

## Repository layout

Each lab follows the same structure (folders only appear when relevant):

```
Lab-XX_Topic/
├── README.md        # what the lab asks, what I did, how to build & run
├── question/        # official question sheet(s) as PDF (+ original .docx where given)
├── starter-code/    # code handed out in the lab (unchanged)
├── tutorial-code/   # in-class tutorial programs
├── solution/        # my solutions
├── screenshots/     # output proof
└── report/          # submitted PDF report (where one was required)
```

## Building

All programs are plain C for Linux (tested on Ubuntu with GCC):

```bash
gcc -Wall -o prog prog.c              # most programs
gcc -Wall -pthread -o prog prog.c     # thread-based ones
```

Per-lab compile/run commands are in each lab's README. Compiled binaries are not committed (see `.gitignore`).

## Topics covered

Processes & system calls · shells · file descriptors & file I/O · CPU scheduling · IPC (pipes, shared memory) · sockets · signals · segmentation · paging & page replacement · critical sections & Peterson's algorithm · locks (Bakery, mutex) · Dining Philosophers · deadlock detection, avoidance (Banker's) & recovery · inodes, hard/soft links & file systems.
