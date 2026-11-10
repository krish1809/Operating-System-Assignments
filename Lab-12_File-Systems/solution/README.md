# CSL301 OS Lab 12 — File Systems

This submission contains the two required hands-on programs.

## Files
- `myls.c` — lists non-hidden directory entries with inode, permissions, hard-link count, owner, group, size, and symbolic-link target; prints entry count and total size.
- `mymv.c` — moves a file by calling `link()` followed by `unlink()`, and reports inode/link counts before and after.

## Compile
```bash
gcc -Wall -Wextra -std=c11 -o myls myls.c
gcc -Wall -Wextra -std=c11 -o mymv mymv.c
```

## Run Hands-On 1
```bash
mkdir -p demo/sub
echo hi > demo/notes.txt
ln -s notes.txt demo/link.txt
./myls demo
```
Expected total size is 4108 bytes on a typical Linux filesystem with 4096-byte directory metadata size: `sub` (4096) + `notes.txt` (3) + `link.txt` (9).

You can also omit the directory argument to list the current directory:
```bash
./myls
```

## Run Hands-On 2
```bash
echo data > f1.txt
./mymv f1.txt f2.txt
```
The inode number before and after should be identical. The program also handles an existing destination (`EEXIST`), cross-filesystem move (`EXDEV`), directory source (`EPERM`), and other errors with `perror()`.

Try the error cases:
```bash
touch report.sh
./mymv f2.txt report.sh       # destination exists
./mymv demo dd                # directory source
./mymv f2.txt /dev/shm/f2.txt # usually a different filesystem; test EXDEV
```

## Important concept
This lab's `mymv` intentionally demonstrates the hard-link/unlink method. It works only within one filesystem and for files that may be hard-linked. The real system `mv` command is more general and can copy data when a rename across filesystems is required.
