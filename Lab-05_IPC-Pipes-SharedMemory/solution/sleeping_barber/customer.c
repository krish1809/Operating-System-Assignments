#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>

#define SHM_FILE "barber_shm"
#define SHM_KEY_ID 65

#define MAX_CHAIRS 5

#define EMPTY 0
#define WAITING 1
#define SERVING 2
#define TERMINATE 3

typedef struct {
    int queue[MAX_CHAIRS];

    int front;
    int rear;
    int count;

    int barber_status;
    int terminate;
} SharedShop;

int main()
{
    key_t key;
    int shmid;
    SharedShop *shop;

    /*
     * Generate the same key as barber process.
     */
    key = ftok(SHM_FILE, SHM_KEY_ID);

    if (key == -1) {
        perror("ftok");
        return 1;
    }

    /*
     * Access shared memory.
     */
    shmid = shmget(key, sizeof(SharedShop), 0666 | IPC_CREAT);

    if (shmid == -1) {
        perror("shmget");
        return 1;
    }

    /*
     * Attach shared memory.
     */
    shop = (SharedShop *)shmat(shmid, NULL, 0);

    if (shop == (void *)-1) {
        perror("shmat");
        return 1;
    }

    printf("=====================================\n");
    printf("        CUSTOMER PROCESS STARTED\n");
    printf("=====================================\n");

    while (1)
    {
        int customer_id;

        printf("\nEnter Customer ID (-1 to stop): ");
        scanf("%d", &customer_id);

        /*
         * -1 stops customer generation.
         */
        if (customer_id == -1)
        {
            shop->terminate = 1;

            printf("\nCustomer generation stopped.\n");
            break;
        }

        /*
         * If all five waiting chairs are occupied,
         * customer leaves.
         */
        if (shop->count >= MAX_CHAIRS)
        {
            printf("\nAll waiting chairs are occupied.\n");
            printf("Customer %d leaves the shop.\n", customer_id);

            continue;
        }

        /*
         * Add customer to circular queue.
         */
        shop->queue[shop->rear] = customer_id;

        shop->rear = (shop->rear + 1) % MAX_CHAIRS;

        shop->count++;

        printf("\nCustomer %d entered the shop.\n", customer_id);

        /*
         * Tell the user whether barber is busy.
         */
        if (shop->barber_status == SERVING)
        {
            printf("Barber is busy.\n");
            printf("Customer %d is waiting.\n", customer_id);
        }
        else
        {
            printf("Barber is free.\n");
            printf("Customer %d will be served.\n", customer_id);
        }

        printf("Customers currently waiting: %d\n",
               shop->count);
    }

    /*
     * Detach shared memory.
     */
    if (shmdt(shop) == -1)
    {
        perror("shmdt");
    }

    return 0;
}