
#include <stdio.h>

#define READ  1
#define WRITE 2
#define EXEC  4

typedef struct {
    int base;
    int limit;
    int perms;
    int min_ring;
} Segment;

void check_access(Segment seg, int current_cpu_ring,
                  int offset, int req_perm) {
    if (current_cpu_ring > seg.min_ring) {
        printf("TRAP: Privilege Violation\n");
    }
    else if ((seg.perms & req_perm) != req_perm) {
        printf("TRAP: Permission Violation\n");
    }
    else if (offset < 0 || offset >= seg.limit) {
        printf("TRAP: Segmentation Fault\n");
    }
    else {
        printf("SUCCESS\n");
    }
}

int main() {
    Segment kernel = {1000, 500, READ | EXEC, 0};

    printf("Ring 3 (User): ");
    check_access(kernel, 3, 100, READ);

    printf("Ring 0 (Kernel): ");
    check_access(kernel, 0, 100, READ);

    return 0;
}