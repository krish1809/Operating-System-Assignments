
# CSL301 – Operating System
## Lab 7: Segmentation Lab

This repository contains the C programs for all four modules of Lab 7.

## Files

| File | Module |
|---|---|
| `q1.c` | Downward-Growing Stack Translation |
| `q2.c` | Multi-Ring Hardware Privilege Checker |
| `q3.c` | Best-Fit Allocation with Block Splitting |
| `q4.c` | Memory Compaction & Byte Migration |

---

## Q1: Downward-Growing Stack Translation

**Explanation:**

1. The program defines a segment with a base address, limit, and growth direction.
2. It checks whether the given offset is within the segment's limit.
3. For a downward-growing stack, the physical address is calculated as `Base - Offset`.
4. If the offset is invalid, the program generates a segmentation fault.

**Expected Output:**

```text
Physical Address: 4600
SEGMENTATION FAULT
```

---

## Q2: Multi-Ring Hardware Privilege Checker

**Explanation:**

1. The program defines a segment with a minimum privilege ring and read, write, and execute permissions.
2. It checks whether the current CPU ring is permitted to access the segment.
3. It verifies the requested permissions and checks the offset before granting access.
4. Invalid access generates a trap, while valid access prints SUCCESS.

**Expected Output:**

```text
Ring 3 (User): TRAP: Privilege Violation
Ring 0 (Kernel): SUCCESS
```

---

## Q3: Best-Fit Allocation with Block Splitting

**Explanation:**

1. The program maintains a list of free memory blocks with their base addresses and sizes.
2. The best-fit algorithm selects the smallest free block that can accommodate the requested memory.
3. It allocates the requested memory from the selected block and splits the remaining space into a new free block.
4. If no suitable block is available, the allocation fails.

**Expected Output:**

```text
Allocated at Base: 700 (Size: 150)
New Leftover Hole: Base 850 (Size 50)
```

---

## Q4: Memory Compaction & Byte Migration

**Explanation:**

1. The program initializes a simulated RAM array containing two active segments, HELLO and WORLD.
2. The `memmove()` function moves the segment payloads to contiguous locations in low memory.
3. The base addresses of the segments are updated after migration.
4. The `memset()` function clears the old memory locations after migration.

**Expected Output:**

```text
Starting Memory Compaction
Segment 0: Old Base = 200, New Base = 0
Segment 1: Old Base = 600, New Base = 6

Compaction Complete
RAM[0..4] = "HELLO"
RAM[6..10] = "WORLD"
```

---

## Compilation and Execution

Each program can be compiled and executed separately using GCC.

**Q1**
```bash
gcc q1.c -o q1
./q1
```

**Q2**
```bash
gcc q2.c -o q2
./q2
```

**Q3**
```bash
gcc q3.c -o q3
./q3
```

**Q4**
```bash
gcc q4.c -o q4
./q4
```

---

## Technologies Used

- **Language:** C
- **Compiler:** GCC
- **Concepts:** Segmentation, address translation, memory allocation, privilege checking, and memory compaction.
- **Libraries:** `stdio.h`, `stdbool.h`, and `string.h`

---

## Conclusion

All four modules demonstrate important operating system memory
management concepts, including address translation, privilege
checking, best-fit allocation, and memory compaction.