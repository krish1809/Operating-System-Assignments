# Lab 3 — File I/O System Calls: Re-implementing Unix Commands

**Date:** 18 Aug 2026 (tutorial) · 21 Aug 2026 (submission)  
**Topic:** `open`, `read`, `write`, `lseek`, `stat` — building common commands from system calls.

## Question
- [`question/OS_Lab_Assignment_3.pdf`](question/OS_Lab_Assignment_3.pdf)
- [`question/Lab3_Tutorial_18-08-2026.pdf`](question/Lab3_Tutorial_18-08-2026.pdf) — in-lab tutorial slides

| Q | Task | My solution |
|---|---|---|
| 1 | Implement `head` (first N lines) | [`solution/head5.c`](solution/head5.c) |
| 2 | Implement `cp` with `O_RDONLY` / `O_CREAT\|O_WRONLY\|O_TRUNC` | [`solution/mycp.c`](solution/mycp.c) |
| 3 | Implement `grep` with line numbers | [`solution/mygrep.c`](solution/mygrep.c) |
| 4 | Mini `fileinfo` (size, permissions, inode, timestamps via `stat`) | [`solution/fileinfo.c`](solution/fileinfo.c) |

`solution/*.txt` are the test inputs/outputs used. `tutorial-practice/` holds what I wrote during the 18 Aug tutorial (`touch`, simple `grep`, file-descriptor demos).

## Screenshots
| Q1 | Q2 | Q3 | Q4 |
|---|---|---|---|
| ![](screenshots/q1.png) | ![](screenshots/q2.png) | ![](screenshots/q3.png) | ![](screenshots/q4.png) |

## Run
```bash
cd solution
gcc head5.c -o head5 && ./head5 sample.txt
gcc mycp.c -o mycp && ./mycp source.txt destination.txt
gcc mygrep.c -o mygrep && ./mygrep word sample.txt
gcc fileinfo.c -o fileinfo && ./fileinfo sample.txt
```
