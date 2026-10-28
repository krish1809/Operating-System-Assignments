OPERATING SYSTEMS LAB 10 — COMPLETE SUBMISSION BUNDLE
===================================================

Files
-----
OS_Lab10_Report.docx       Complete editable report with all five hands-on sections, tables, and answers to the lab questions.
OS_Lab10_Report.pdf        PDF version of the complete report.
LAB-10_instructions.pdf    Original 3-page lab handout.
source/original/           The five supplied C programs, unchanged.
source/modified/           Parameter variants and requested modified implementations.
experiment_logs/           Raw stdout and timing logs from the runs used in the report.

Experiments included
--------------------
1. Bakery: original x3, NPROC=5, NPROC=8, ITERATIONS=100, and all 20 runs without the choosing wait.
2. Mutex: short critical section and ITERATIONS=1000 / CS_DELAY_US=1000 long critical section, with time logs.
3. Dining philosophers: MEALS=5 and MEALS=20, including total meals and maximum observed eating concurrency.
4. Deadlock detection: original, P3 scanner request, recovery, and seven-process graph.
5. Banker: initial B request, A allocation=4/free=2, A request=1, multi-resource state, B scanner request, and subsequent E scanner request.

Compile commands
----------------
gcc bakery_processes.c -o bakery
gcc mutex_processes.c -o mutex -pthread
gcc dining_philosophers.c -o dining -pthread
gcc deadlock_detection.c -o deadlock
gcc bankers_algorithm.c -o banker

Provenance and limitations
--------------------------
The report records runs performed in the Linux environment used to prepare this bundle; it does not claim that these are screenshots or terminal outputs from the student's own computer. The 20 Bakery no-choosing-wait results are all included. Timing is environment-dependent and the short run is below the timer's displayed resolution. Review student name/roll number on the report cover before submission.
