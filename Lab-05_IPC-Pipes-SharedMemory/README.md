# Lab 5 — Inter-Process Communication: Pipes & Shared Memory

**Date:** 01 Sep 2026 (in-lab) · 02 Sep 2026 (assignment)  
**Topic:** Anonymous pipes and System V shared memory (`shmget`, `shmat`, `shmdt`, `shmctl`) with producer/consumer synchronization.

## Questions
- [`question/LAB_5_InLab.pdf`](question/LAB_5_InLab.pdf) — in-lab: job generator + scheduler
- [`question/LAB_5_Assignment.pdf`](question/LAB_5_Assignment.pdf) — assignment problems

## Tutorial code (`tutorial-code/`)
`pipe_basic.c`, `pipe.c` (parent↔child pipes) and `shmemProducer/Consumer.c`, `shmemProducerBB/ConsumerBB.c` (shared memory, bounded buffer).

## My solutions (`solution/`)
| Folder | Problem | IPC used |
|---|---|---|
| `event_notification/` | Interactive event/notification system — generator reads events from keyboard, monitor displays them; no overwrite until consumed; clean shutdown removes the segment | System V shared memory (two terminals) |
| `sleeping_barber/` | Sleeping-barber problem: barber sleeps when no customers, customers wait in chairs or leave | Shared memory |
| `message_Service/` | Parent–child message service | Pipes |
| `job_generator_scheduler/` | Job generator creates jobs (ID, burst, priority); scheduler picks and runs them | Shared memory |
| `job_processor/` | Job producer → processor (two pipes, request + reply) | Pipes |
| `arithmetic_pipes/` | Parent sends operands, child computes and returns results | Pipes (two-way) |

Each folder has a `screenshots/` directory with the program output.

## Run (example)
```bash
cd solution/event_notification
gcc event_monitor.c -o event_monitor && gcc event_generator.c -o event_generator
./event_monitor        # terminal 1
./event_generator      # terminal 2
```
