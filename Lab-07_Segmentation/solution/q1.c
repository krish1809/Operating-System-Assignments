
#include <stdio.h>
#include <stdbool.h>

typedef struct {
    int segment_id;
    int base;
    int limit;
    bool downward;
} Segment;

bool translate(Segment seg, int offset, int *physical_address) {
    if (offset < 0 || offset >= seg.limit) {
        return false;
    }

    if (seg.downward) {
        *physical_address = seg.base - offset;
    } else {
        *physical_address = seg.base + offset;
    }

    return true;
}

int main() {
    Segment stack = {2, 4700, 400, true};
    int physical_address;

    if (translate(stack, 100, &physical_address)) {
        printf("Physical Address: %d\n", physical_address);
    } else {
        printf("SEGMENTATION FAULT\n");
    }

    if (translate(stack, 500, &physical_address)) {
        printf("Physical Address: %d\n", physical_address);
    } else {
        printf("SEGMENTATION FAULT\n");
    }

    return 0;
}