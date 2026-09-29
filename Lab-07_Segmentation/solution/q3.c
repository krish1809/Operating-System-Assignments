
#include <stdio.h>

typedef struct {
    int base;
    int size;
    int free;
} Block;

Block memory[10] = {
    {200, 300, 1},  // Hole A
    {700, 200, 1}   // Hole B
};

int count = 2;

void best_fit_allocate(int req_size) {
    int best = -1;

    // Find the smallest suitable free hole
    for (int i = 0; i < count; i++) {
        if (memory[i].free && memory[i].size >= req_size) {
            if (best == -1 ||
                memory[i].size < memory[best].size) {
                best = i;
            }
        }
    }

    if (best == -1) {
        printf("Allocation Failed\n");
        return;
    }

    int base = memory[best].base;
    int leftover = memory[best].size - req_size;

    memory[best].size = req_size;
    memory[best].free = 0;

    // Split the remaining free space
    if (leftover > 0) {
        for (int i = count; i > best + 1; i--) {
            memory[i] = memory[i - 1];
        }

        memory[best + 1].base = base + req_size;
        memory[best + 1].size = leftover;
        memory[best + 1].free = 1;
        count++;
    }

    printf("Allocated at Base: %d (Size: %d)\n",
           base, req_size);

    if (leftover > 0) {
        printf("New Leftover Hole: Base %d (Size %d)\n",
               base + req_size, leftover);
    }
}

int main() {
    best_fit_allocate(150);
    return 0;
}