#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
     * Generate a common key.
     * Both generator and monitor must use
     * the same file and project ID.
     */
    key = ftok(SHM_FILE, SHM_KEY_ID);

    if (key == -1) {
        perror("ftok");
        return 1;
    }

    /*
     * Create or access shared memory.
     */
    shmid = shmget(key, sizeof(SharedEvent), 0666 | IPC_CREAT);

    if (shmid == -1) {
        perror("shmget");
        return 1;
    }

    /*
     * Attach shared memory to this process.
     */
    event = (SharedEvent *)shmat(shmid, NULL, 0);

    if (event == (void *)-1) {
        perror("shmat");
        return 1;
    }

    /*
     * Initialize shared memory if it is empty.
     */
    if (event->status != FULL && event->status != TERMINATE) {
        event->status = EMPTY;
    }

    int event_id = 1;

    printf("=====================================\n");
    printf("       EVENT GENERATOR STARTED\n");
    printf("=====================================\n");

    while (1) {

        /*
         * Wait until monitor has processed
         * the previous event.
         */
        while (event->status == FULL) {
            usleep(100000);
        }

        char event_type[50];
        char event_message[200];

        printf("\nEnter Event Type (-1 to terminate): ");
        fgets(event_type, sizeof(event_type), stdin);

        event_type[strcspn(event_type, "\n")] = '\0';

        /*
         * User enters -1 to terminate.
         */
        if (strcmp(event_type, "-1") == 0) {

            /*
             * Wait until previous event is processed.
             */
            while (event->status == FULL) {
                usleep(100000);
            }

            event->status = TERMINATE;

            printf("\nEvent Generator terminating...\n");

            break;
        }

        printf("Enter Event Message: ");
        fgets(event_message, sizeof(event_message), stdin);

        event_message[strcspn(event_message, "\n")] = '\0';

        /*
         * Write event into shared memory.
         */
        event->event_id = event_id++;

        strcpy(event->event_type, event_type);
        strcpy(event->event_message, event_message);

        /*
         * Tell monitor that a new event is available.
         */
        event->status = FULL;

        printf("\nEvent sent successfully.\n");
    }

    /*
     * Detach shared memory.
     */
    if (shmdt(event) == -1) {
        perror("shmdt");
    }

    return 0;
}