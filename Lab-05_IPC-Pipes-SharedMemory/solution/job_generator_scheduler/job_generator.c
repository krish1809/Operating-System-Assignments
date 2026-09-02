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
     * Attach to the shared memory created by scheduler.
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
     * Wait until scheduler initializes shared memory.
     */
    while (shared->initialized != 1) {
        sleep(1);
    }

    printf("=====================================\n");
    printf("       JOB GENERATOR STARTED\n");
    printf("=====================================\n");

    while (1) {

        /*
         * Count currently waiting jobs.
         */
        int count = 0;

        for (int i = 0; i < MAX_JOBS; i++) {
            if (shared->jobs[i].status == READY) {
                count++;
            }
        }

        /*
         * Maximum 5 jobs.
         */
        if (count >= MAX_JOBS) {

            printf("\nMaximum 5 jobs reached.\n");
            printf("Waiting for scheduler to process a job...\n");

            while (1) {

                count = 0;

                for (int i = 0; i < MAX_JOBS; i++) {
                    if (shared->jobs[i].status == READY) {
                        count++;
                    }
                }

                if (count < MAX_JOBS)
                    break;

                sleep(1);
            }
        }

        /*
         * Find an empty slot.
         */
        int index = -1;

        for (int i = 0; i < MAX_JOBS; i++) {

            if (shared->jobs[i].status == EMPTY) {
                index = i;
                break;
            }
        }

        if (index == -1)
            continue;

        int job_id;
        int priority;
        char job_name[50];

        printf("\nEnter Job ID (-1 to stop): ");
        fflush(stdout);

        scanf("%d", &job_id);

        /*
         * Stop generating jobs.
         */
        if (job_id == -1) {

            shared->terminate = 1;

            printf("Job generation stopped.\n");

            break;
        }

        printf("Enter Job Priority (lower number = higher priority): ");
        fflush(stdout);

        scanf("%d", &priority);

        printf("Enter Job Name: ");
        fflush(stdout);

        scanf(" %[^\n]", job_name);

        /*
         * Write job into shared memory.
         */
        shared->jobs[index].job_id = job_id;
        shared->jobs[index].priority = priority;

        strcpy(shared->jobs[index].job_name, job_name);

        shared->jobs[index].status = READY;

        printf("\nJob added successfully.\n");
        printf("Job ID       : %d\n", job_id);
        printf("Priority     : %d\n", priority);
        printf("Job Name     : %s\n", job_name);

        /*
         * Display current number of jobs.
         */
        count = 0;

        for (int i = 0; i < MAX_JOBS; i++) {
            if (shared->jobs[i].status == READY) {
                count++;
            }
        }

        printf("Jobs in queue: %d/5\n", count);
    }

    shmdt(shared);

    return 0;
}
