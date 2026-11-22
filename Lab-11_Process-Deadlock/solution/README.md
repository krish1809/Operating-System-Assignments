# CSL301 Operating Systems — Lab 11: Process Deadlock

## Included files
- `philosophers.c` — Exercise 1: five philosopher child processes, fork lock files,
  intentionally deadlocking mode, ordered-lock fix, watchdog and SIGKILL recovery.
- `bankers_request.c` — Exercise 2: Banker's resource-request algorithm, safety
  check, commit of safe requests and rollback of unsafe requests.
- `deadlock_demo.c` — Your original two-process deadlock demonstration.
- `bankers_safety.c` — Your original Banker's safety-only program.
- `test-results.txt` — Compiler and execution output captured during local testing.

## Compile
```bash
gcc -Wall -Wextra -O2 philosophers.c -o philosophers
gcc -Wall -Wextra -O2 bankers_request.c -o bankers_request
gcc -Wall -Wextra -O2 deadlock_demo.c -o deadlock_demo
gcc -Wall -Wextra -O2 bankers_safety.c -o bankers_safety
```

## Run
```bash
# Intentionally deadlocks; watchdog should detect and terminate children.
./philosophers

# Fixed ordering; all five philosophers should finish three meals.
./philosophers fix

# Run the Banker's resource-request sequence from the lab sheet.
./bankers_request

# Optional original supporting demos.
./deadlock_demo
./deadlock_demo fix
./bankers_safety
```

## What the lab demonstrates
1. Deadlock requires mutual exclusion, hold-and-wait, no preemption and circular wait.
2. Acquiring locks in a single global order prevents circular wait.
3. `flock(fd, LOCK_EX)` obtains an exclusive file lock; `LOCK_UN` releases it.
4. `fork()` creates child processes; `waitpid(..., WNOHANG)` checks child completion
   without blocking; `kill(..., SIGKILL)` terminates stuck children.
5. Banker's algorithm grants a request only if the resulting state remains safe.
   Unsafe tentative allocations must be rolled back.

## Notes
- The deadlock mode is intentionally expected to exit with status 1 after the
  watchdog reports the deadlock.
- The fixed philosophers mode and Banker's request program are expected to exit 0.
- Test results are reproducible local command-line output, not a claim of a
  submission to the university LMS or a screenshot of a student's machine.
