#include <stdio.h>
#include <unistd.h>

int main(int argc, char *argv[]) {

    if (argc != 2) {
        printf("Usage: %s <filename>\n", argv[0]);
        return 1;
    }

    execl("/bin/cat", "cat", argv[1], (char *)NULL);

    // Runs only if execl() fails
    perror("exec failed");

    return 1;
}
