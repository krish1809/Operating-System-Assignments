# Lab 2 — Shell: `fork()`, `exec()`, `wait()`

**Date:** 11 Aug 2026  
**Topic:** Process creation and how a shell runs commands.

## Question
- [`question/LAB-2_Assignment.pdf`](question/LAB-2_Assignment.pdf) — predict-the-output questions on `fork`/`wait` ordering, writing `cat`, a command runner, and a mini shell.
- [`question/Warm-up_exercises.pdf`](question/Warm-up_exercises.pdf) — fork/wait/exec warm-ups.

## Contents
| Path | Description |
|---|---|
| `warm-up/warmup1.c`, `warmup2.c` | Fork a child, parent reaps it with `wait()`; `exec` warm-up |
| `warm-up/hello.c` | First test program |
| `solution/que2.c` | Q1/Q2 — fork ordering without `wait()` |
| `solution/que3a.c`, `que3_1.c`, `cat_command.c` | Own `cat` using `open`/`read`/`write` |
| `solution/runcmd.c` | `./runcmd <cmd> <arg>` — forks a child and `execvp`s the command, parent waits |
| `solution/parta.c` | Mini shell: prompt → tokenize → `fork` + `execvp` → `wait`, with a `cd` builtin |
| `report/Rishi_12341790_lab2.pdf` | Submitted answers with output screenshots |
| `bonus_riscv-bootable-shell/` | Tiny bootable C shell on an emulated RISC-V CPU (QEMU): `boot.S` boot loader, `uart.c` driver, `shell.c`, `Makefile`, how-to guide (the `linker.ld` from the guide was not part of the handout files) |

## Run
```bash
gcc solution/parta.c -o shell && ./shell
gcc solution/runcmd.c -o runcmd && ./runcmd ls -l

# Bonus (needs: sudo apt install gcc-riscv64-unknown-elf qemu-system-misc)
cd bonus_riscv-bootable-shell && make && make run
```
