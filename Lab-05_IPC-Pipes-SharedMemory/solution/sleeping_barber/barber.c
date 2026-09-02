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

    key = ftok(SHM_FILE, SHM_KEY_ID);

    if (key == -1) {
        perror("ftok");
        return 1;
    }

    shmid = shmget(key, sizeof(SharedShop), 0666 | IPC_CREAT);

    if (shmid == -1) {
        perror("shmget");
        return 1;
    }

    shop = (SharedShop *)shmat(shmid, NULL, 0);

    if (shop == (void *)-1) {
        perror("shmat");
        return 1;
    }

    /*
     * Initialize shared memory.
     */
    shop->front = 0;
    shop->rear = 0;
    shop->count = 0;
    shop->barber_status = EMPTY;
    shop->terminate = 0;

    printf("=====================================\n");
    printf("          BARBER SHOP STARTED\n");
    printf("=====================================\n");
    printf("Number of waiting chairs: %d\n", MAX_CHAIRS);

    while (1)
    {
        /*
         * If customer process has stopped
         * and no customers are left, close shop.
         */
        if (shop->terminate == 1 && shop->count == 0)
        {
            printf("\nNo customers remaining.\n");
            printf("Barber is closing the shop.\n");
            break;
        }

        /*
         * No customers -> barber sleeps.
         */
        if (shop->count == 0)
        {
            if (shop->barber_status != EMPTY)
                shop->barber_status = EMPTY;

            printf("\nBarber is sleeping...\n");

            usleep(500000);
            continue;
        }

        /*
         * Customer available -> barber serves.
         */
        shop->barber_status = SERVING;

        int customer_id = shop->queue[shop->front];

        shop->front = (shop->front + 1) % MAX_CHAIRS;
        shop->count--;

        printf("\n-------------------------------------\n");
        printf("Barber is serving Customer %d\n", customer_id);
        printf("Customers waiting: %d\n", shop->count);
        printf("-------------------------------------\n");

        /*
         * Simulate haircut.
         */
        sleep(2);

        printf("Customer %d finished haircut.\n", customer_id);

        shop->barber_status = EMPTY;
    }

    /*
     * Detach shared memory.
     */
    if (shmdt(shop) == -1)
    {
        perror("shmdt");
    }

    /*
     * Remove shared memory.
     */
    if (shmctl(shmid, IPC_RMID, NULL) == -1)
    {
        perror("shmctl");
        return 1;
    }

    printf("Shared memory removed successfully.\n");

    return 0;
}