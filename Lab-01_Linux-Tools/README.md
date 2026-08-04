# Lab 1 — Introduction to Linux Tools

**Date:** 04 Aug 2026  
**Topic:** Exploring process monitoring, `/proc`, virtual memory, disk I/O and system calls.

## Question
[`question/OS_Lab_Assignment_1.pdf`](question/OS_Lab_Assignment_1.pdf) (original `.docx` alongside)

| Exercise | Focus |
|---|---|
| 1 | Monitoring a CPU-bound process (`top`, `ps`) |
| 2 | Parent–child process chains (`pstree`, `/proc/<pid>/status`) |
| 3 | Shell builtins vs. executables |
| 4 | Virtual vs. physical memory (`/proc/<pid>/maps`, VSZ vs RSS) |
| 5 | Disk I/O (`iostat`, `vmstat`) |
| 6 | Tracing system calls with `strace` |

## Contents
| Path | Description |
|---|---|
| `starter-code/cpu.c`, `cpu-print.c` | CPU-bound loops used to observe scheduling/CPU usage |
| `starter-code/memory1.c`, `memory2.c` | Programs that allocate/touch memory (virtual vs physical) |
| `starter-code/disk.c`, `disk1.c` | Programs generating disk I/O |
| `starter-code/make-copies.sh` | Helper script to create test files |
| `report/Lab1_Linux_Tools_Report.pdf` | My submitted report with answers and terminal screenshots |

## Run
```bash
cd starter-code
gcc cpu.c -o cpu && ./cpu &      # then observe with: top -p $!
gcc memory1.c -o memory1 && ./memory1
strace -c ./cpu-print            # count system calls
```
