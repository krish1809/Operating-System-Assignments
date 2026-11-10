# Lab 12 — File Systems: Inodes & Links

**Date:** 10 Nov 2026  
**Topic:** Inodes, hard links and soft links, and how directory operations work at the system-call level.

## Questions
- [`question/LAB-12_assign.pdf`](question/LAB-12_assign.pdf) — assignment
- [`question/LAB-12_tutorial.pdf`](question/LAB-12_tutorial.pdf) — in-lab handout

`starter-code/` has the supplied `mystat.c` (prints `stat()` fields) and `links_demo.c` (hard vs. soft links).

## My solutions (`solution/`)
| Hands-on | Task | File |
|---|---|---|
| 1 | **Own `ls -li`**: `./myls [dir]` prints inode, permission string, link count, owner, group, size, name, and `-> target` for symlinks, then the entry count and total size | [`myls.c`](solution/myls.c) |
| 2 | **Own `mv` using `link()` + `unlink()`**: renaming inside one file system adds a new name for the same inode and removes the old one, so no data is copied | [`mymv.c`](solution/mymv.c) |

`demo/` is the test directory (it contains a symlink `lnik.txt -> notes.txt`), and `report.sh` and `f2.txt` were used for the demo.

## Run
```bash
cd solution
gcc myls.c -o myls && ./myls demo
gcc mymv.c -o mymv && ./mymv f2.txt demo/f2.txt && ls -li demo
```
