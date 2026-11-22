/*
 * CSL301 OS Lab 11 - Exercise 1: Dining Philosophers with processes
 *
 * Default mode intentionally creates a circular wait: each philosopher
 * locks the left fork first and then waits for the right fork.
 *
 * Fixed mode (argument "fix") imposes a global lock order: lower-numbered
 * fork first. This removes circular wait.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <signal.h>
#include <unistd.h>
#include <sys/file.h>
#include <sys/wait.h>

#define N 5

static void philosopher(int id, int fixed) {
    int left = id;
    int right = (id + 1) % N;
    int first = left, second = right;

    if (fixed && first > second) {
        int temp = first;
        first = second;
        second = temp;
    }

    char path[64];
    snprintf(path, sizeof(path), "/tmp/fork%d.lock", first);
    int f1 = open(path, O_RDWR | O_CREAT, 0644);
    if (f1 < 0) { perror("open first fork"); _exit(1); }

    snprintf(path, sizeof(path), "/tmp/fork%d.lock", second);
    int f2 = open(path, O_RDWR | O_CREAT, 0644);
    if (f2 < 0) { perror("open second fork"); close(f1); _exit(1); }

    for (int meal = 1; meal <= 3; meal++) {
        usleep(100000); /* thinking */

        if (flock(f1, LOCK_EX) < 0) {
            perror("flock first fork");
            close(f1); close(f2); _exit(1);
        }
        printf("P%d picked fork %d\n", id, first);
        fflush(stdout);

        usleep(300000); /* make the deadlock reproducible in default mode */

        if (flock(f2, LOCK_EX) < 0) {
            perror("flock second fork");
            flock(f1, LOCK_UN);
            close(f1); close(f2); _exit(1);
        }
        printf("P%d picked fork %d -> EATING meal %d\n", id, second, meal);
        fflush(stdout);

        usleep(100000);
        flock(f2, LOCK_UN);
        flock(f1, LOCK_UN);
    }

    close(f1);
    close(f2);
    _exit(0);
}

int main(int argc, char *argv[]) {
    int fixed = (argc > 1 && strcmp(argv[1], "fix") == 0);
    pid_t pid[N];
    int spawned = 0;

    for (int i = 0; i < N; i++) {
        pid[i] = fork();
        if (pid[i] < 0) {
            perror("fork");
            for (int j = 0; j < spawned; j++) kill(pid[j], SIGKILL);
            while (wait(NULL) > 0) {}
            return 1;
        }
        if (pid[i] == 0) philosopher(i, fixed);
        spawned++;
    }

    int finished = 0;
    int reaped[N] = {0};

    /* 80 x 100 ms = 8-second watchdog. */
    for (int t = 0; t < 80 && finished < N; t++) {
        int status;
        pid_t ended = waitpid(-1, &status, WNOHANG);
        if (ended > 0) {
            finished++;
            for (int i = 0; i < N; i++)
                if (pid[i] == ended) reaped[i] = 1;
        } else {
            usleep(100000);
        }
    }

    if (finished < N) {
        printf("Watchdog: %d of %d philosophers finished -> DEADLOCK\n",
               finished, N);
        fflush(stdout);
        for (int i = 0; i < N; i++)
            if (!reaped[i]) kill(pid[i], SIGKILL);
        while (wait(NULL) > 0) {}
        return 1;
    }

    printf("All %d philosophers ate 3 meals. No deadlock.\n", N);
    return 0;
}
