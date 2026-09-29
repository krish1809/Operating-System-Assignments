
#include <stdio.h>
#include <string.h>

#define RAM_SIZE 1000
#define SEGMENTS 2

char RAM[RAM_SIZE];

typedef struct {
    int id;
    int base;
    int size;
} Segment;

Segment seg[SEGMENTS] = {
    {0, 200, 6},
    {1, 600, 6}
};

void compact_memory() {
    int new_base = 0;

    for (int i = 0; i < SEGMENTS; i++) {
        int old_base = seg[i].base;
        int size = seg[i].size;

        // Move the segment to low memory
        memmove(&RAM[new_base], &RAM[old_base], size);

        // Update the segment's base address
        seg[i].base = new_base;

        // Clear the old memory location
        if (old_base != new_base) {
            memset(&RAM[old_base], 0, size);
        }

        printf("Segment %d: Old Base = %d, New Base = %d\n",
               seg[i].id, old_base, new_base);

        new_base += size;
    }

    printf("\nCompaction Complete\n");
    printf("RAM[0..4] = \"%s\"\n", &RAM[seg[0].base]);
    printf("RAM[6..10] = \"%s\"\n", &RAM[seg[1].base]);
}

int main() {
    memset(RAM, 0, sizeof(RAM));

    // Initialize segment payloads
    strcpy(&RAM[200], "HELLO");
    strcpy(&RAM[600], "WORLD");

    printf("Starting Memory Compaction\n");
    compact_memory();

    return 0;
}