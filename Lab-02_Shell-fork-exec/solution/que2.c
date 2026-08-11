#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>

int main() {
    pid_t pid = fork();

    if (pid < 0) {
        // Fork failed
        perror("fork");
        return 1;
    }
    else if (pid == 0) {
        // Child process
        printf("I am child. PID = %d\n", getpid());
    }
    else {
        // Parent process
        printf("I am parent. PID = %d\n", getpid());
    }

    return 0;
}
