#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <unistd.h>

#define MAX_JOBS 5
#define SHM_FILE "job_shm"
#define SHM_KEY_ID 65

#define EMPTY 0
#define READY 1

typedef struct {
    int job_id;
    int priority;
    char job_name[50];
    int status;
} Job;

typedef struct {
    Job jobs[MAX_JOBS];
    int initialized;
    int terminate;
} SharedJobs;

int main()
{
    key_t key;
    int shmid;
    SharedJobs *shared;

    FILE *file = fopen(SHM_FILE, "a");
    if (file == NULL) {
        perror("fopen");
        return 1;
    }
    fclose(file);

    key = ftok(SHM_FILE, SHM_KEY_ID);

    if (key == -1) {
        perror("ftok");
        return 1;
    }

    /*
     * Create shared memory.
     */
    shmid = shmget(key, sizeof(SharedJobs), 0666 | IPC_CREAT);

    if (shmid == -1) {
        perror("shmget");
        return 1;
    }

    shared = (SharedJobs *)shmat(shmid, NULL, 0);

    if (shared == (void *)-1) {
        perror("shmat");
        return 1;
    }

    /*
     * Initialize shared memory.
     */
    shared->initialized = 0;
    shared->terminate = 0;

    for (int i = 0; i < MAX_JOBS; i++) {
        shared->jobs[i].status = EMPTY;
    }

    shared->initialized = 1;

    printf("=====================================\n");
    printf("          SCHEDULER STARTED\n");
    printf("=====================================\n");

    while (1) {

        /*
         * Find the READY job having the highest priority.
         * Lower priority number = higher priority.
         */
        int selected = -1;

        for (int i = 0; i < MAX_JOBS; i++) {

            if (shared->jobs[i].status == READY) {

                if (selected == -1 ||
                    shared->jobs[i].priority <
                    shared->jobs[selected].priority) {

                    selected = i;
                }
            }
        }

        /*
         * If no job is available.
         */
        if (selected == -1) {

            if (shared->terminate == 1) {

                printf("\nNo remaining jobs.\n");
                printf("Scheduler terminating.\n");

                break;
            }

            printf("\nNo jobs available. Scheduler waiting...\n");
            sleep(1);
            continue;
        }

        /*
         * Process selected job.
         */
        Job job = shared->jobs[selected];

        printf("\n-------------------------------------\n");
        printf("Processing Job\n");
        printf("Job ID     : %d\n", job.job_id);
        printf("Priority   : %d\n", job.priority);
        printf("Job Name   : %s\n", job.job_name);
        printf("-------------------------------------\n");

        /*
         * Mark slot empty before processing.
         * This allows the generator to add another job.
         */
        shared->jobs[selected].status = EMPTY;

        /*
         * Simulate job execution.
         */
        sleep(5);

        printf("Job %d completed.\n", job.job_id);
    }

    shmdt(shared);

    if (shmctl(shmid, IPC_RMID, NULL) == -1) {
        perror("shmctl");
        return 1;
    }

    printf("Shared memory removed successfully.\n");

    return 0;
}
