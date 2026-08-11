#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>

int main() {
    pid_t pid = fork();

    if (pid < 0) {
        perror("Fork failed");
        exit(1);
    } else if (pid == 0) {
        // Child process
        printf("I am child (PID: %d)\n", getpid());
        exit(0);
    } else {
        // Parent process
        // Using wait(NULL) ensures the parent waits for the child to finish
        // so the child ALWAYS prints before the parent.
        wait(NULL);
        printf("I am parent (PID: %d)\n", getpid());
    }

    return 0;
}
