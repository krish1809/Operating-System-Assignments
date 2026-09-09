# Lab 6 — TCP Sockets & UNIX Signals

**Date:** 08 Sep 2026 (tutorial) · 09 Sep 2026 (submission)  
**Topic:** Client–server programming with TCP sockets and signal-based process control.

## Question — [`question/OS_LAB6.pdf`](question/OS_LAB6.pdf)
| Task | Requirement | Solution |
|---|---|---|
| 1 | **TCP unit converter** — client sends a conversion request, server converts and replies | `solution/task1/server_task1.c`, `client_task1.c` |
| 2 | **TCP file transfer** — menu: upload / download / exit | `solution/task2/server_task2.c`, `client_task2.c` |
| 3 | **Remote C program execution** — client sends a `.c` file, server compiles + runs it and sends the *output* back | `solution/task3/server_task3.c`, `client_task3.c` (`hello.c`, `bad.c` are test programs: valid and with a compile error) |
| 4 | **Signal-based process control** — pause/resume/terminate gracefully via `SIGUSR1`, `SIGUSR2`, `SIGINT`, `SIGTERM` | `solution/task4/signal_task4.c` |

`screenshot_other_device*.png` show the server tested from a **different machine** on the network.

## Tutorial code (`tutorial-code/`)
Calculator client/server, file client/server, signal demo and the base TCP client/server shown in class.

## Run
```bash
cd solution/task1
gcc server_task1.c -o server && gcc client_task1.c -o client
./server            # terminal 1
./client            # terminal 2 (edit the server IP in the client to test across machines)

cd ../task4 && gcc signal_task4.c -o sig && ./sig
kill -USR1 <pid>; kill -USR2 <pid>; kill -TERM <pid>
```
