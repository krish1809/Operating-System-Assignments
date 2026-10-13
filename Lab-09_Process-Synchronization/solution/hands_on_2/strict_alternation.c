#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

#define ITERATIONS 100

typedef struct {
    volatile int counter;
    volatile int turn;
    volatile int flag[2];
} SharedData;

static void worker(SharedData *sh, int me) {
    int other = 1 - me;

    for (int i = 0; i < ITERATIONS; ++i) {

        /* Entry section: strict alternation */
        // TODO: wait until turn == me
	while (sh->turn != me) {
	    /* Busy waiting */
	}

        /* Critical section */
        // TODO: increment sh->counter
	int temp = sh->counter;
	sh->counter = temp + 1;
        /* Exit section */
        // TODO: give the turn to the other process
    	sh->turn = other;
	}
}

int main(void) {
    SharedData *sh = mmap(NULL, sizeof(*sh),
                          PROT_READ | PROT_WRITE,
                          MAP_SHARED | MAP_ANONYMOUS, -1, 0);

    if (sh == MAP_FAILED) {
        perror("mmap");
        return EXIT_FAILURE;
    }

    sh->counter = 0;
    sh->turn = 0;
    sh->flag[0] = 0;
    sh->flag[1] = 0;

    pid_t pid = fork();

    if (pid < 0) {
        perror("fork");
        munmap(sh, sizeof(*sh));
        return EXIT_FAILURE;
    }

    if (pid == 0) {
        worker(sh, 1);
        munmap(sh, sizeof(*sh));
        _exit(EXIT_SUCCESS);
    }

    worker(sh, 0);
    waitpid(pid, NULL, 0);

    printf("Expected counter: %d\n", 2 * ITERATIONS);
    printf("Observed counter: %d\n", sh->counter);

    munmap(sh, sizeof(*sh));
    return EXIT_SUCCESS;
}
