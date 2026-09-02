#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>

#define SHM_FILE "shmfile"
#define SHM_KEY_ID 65

#define EMPTY 0
#define FULL 1
#define TERMINATE 2

typedef struct {
    int event_id;
    char event_type[50];
    char event_message[200];
    int status;
} SharedEvent;

int main() {

    key_t key;
    int shmid;
    SharedEvent *event;

    /*
     * Generate the same key used by generator.
     */
    key = ftok(SHM_FILE, SHM_KEY_ID);

    if (key == -1) {
        perror("ftok");
        return 1;
    }

    /*
     * Access the existing shared memory.
     */
    shmid = shmget(key, sizeof(SharedEvent), 0666 | IPC_CREAT);

    if (shmid == -1) {
        perror("shmget");
        return 1;
    }

    /*
     * Attach shared memory.
     */
    event = (SharedEvent *)shmat(shmid, NULL, 0);

    if (event == (void *)-1) {
        perror("shmat");
        return 1;
    }

    printf("=====================================\n");
    printf("         EVENT MONITOR STARTED\n");
    printf("=====================================\n");

    printf("Waiting for events...\n");

    while (1) {

        /*
         * If a new event is available.
         */
        if (event->status == FULL) {

            printf("\n=====================================\n");
            printf("           NEW EVENT RECEIVED\n");
            printf("=====================================\n");

            printf("Event ID      : %d\n", event->event_id);
            printf("Event Type    : %s\n", event->event_type);
            printf("Event Message : %s\n", event->event_message);

            printf("=====================================\n");

            /*
             * Event has now been processed.
             * Generator is allowed to write
             * another event.
             */
            event->status = EMPTY;
        }

        /*
         * If generator wants to terminate,
         * all previous events have already
         * been processed because generator
         * waits for FULL to become EMPTY.
         */
        else if (event->status == TERMINATE) {

            printf("\nTermination signal received.\n");
            printf("No pending events remain.\n");
            printf("Event Monitor terminating...\n");

            break;
        }

        /*
         * No event currently available.
         * Sleep instead of continuously
         * consuming CPU.
         */
        else {
            usleep(100000);
        }
    }

    /*
     * Detach from shared memory.
     */
    if (shmdt(event) == -1) {
        perror("shmdt");
    }

    /*
     * Remove the shared memory segment.
     *
     * The monitor is responsible for final cleanup.
     */
    if (shmctl(shmid, IPC_RMID, NULL) == -1) {
        perror("shmctl");
        return 1;
    }

    printf("Shared memory removed successfully.\n");

    return 0;
}