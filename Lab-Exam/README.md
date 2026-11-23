# OS Lab Exam

**Date:** 23 Nov 2026  
Programs written during the end-semester lab exam. Each question builds on a lab from the semester.

| Q | Files | Topic | Related lab |
|---|---|---|---|
| 1 | [`q1/fileinfo.c`](q1/fileinfo.c), [`q1/mygrep.c`](q1/mygrep.c) | File information via `open`/`stat`; `grep` with line numbers using `read()` | Lab 3 |
| 2 | [`q2/monitor.c`](q2/monitor.c) | Signal-controlled process: `SIGUSR1` pauses, `SIGUSR2` resumes, `SIGINT` is ignored, `SIGTERM` stops it cleanly | Lab 6 |
| 3 | [`q3/bank.c`](q3/bank.c) | Banker's algorithm resource request: max-claim check, availability check, tentative allocation, safety check, rollback. This is the `request_resources()` function written into the exam's template, so it does not compile on its own. | Labs 10 and 11 |
| 4 | [`q4/kvserver.c`](q4/kvserver.c), [`q4/kvclient.c`](q4/kvclient.c) | TCP client–server (port 8080): conversions `CM_TO_M`, `M_TO_KM`, `C_TO_F`, `KG_TO_G`, ended with `EXIT` | Lab 6 |

### Q1 question (recovered from my notes)
> **Directory backup (`mybackup`)**: `./mybackup src_dir dst_dir` copies the regular files of one directory into another using system calls only (no `fopen()`, `fread()`, `fwrite()`, `system()`).
> 1. Check the arguments, open the source with `opendir()`, create `dst_dir` with `mkdir()` (an existing directory is fine), report any other failure with `perror()`.
> 2. For each entry whose name does not start with `.`, call `lstat()` …

`q1/` holds the `fileinfo.c` / `mygrep.c` system-call programs (from Lab 3) used for this question.

## Run
```bash
gcc q1/mygrep.c -o mygrep && ./mygrep word file.txt
gcc q2/monitor.c -o monitor && ./monitor   # in another terminal: kill -USR1 <pid>
gcc q4/kvserver.c -o server && ./server    # terminal 1
gcc q4/kvclient.c -o client && ./client    # terminal 2
```
