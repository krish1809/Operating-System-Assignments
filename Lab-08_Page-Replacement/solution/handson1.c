#include <stdio.h>

#define MAX 1000

int simulate(int slots, int vehicles[], int n, int finalMemory[])
{
    int memory[MAX];
    int count = 0;
    int totalTime = 0;

    for (int i = 0; i < n; i++)
    {
        int found = 0;

        // Check whether vehicle is already in memory
        for (int j = 0; j < count; j++)
        {
            if (memory[j] == vehicles[i])
            {
                found = 1;
                break;
            }
        }

        if (found)
        {
            // Hit
            totalTime += 1;
        }
        else
        {
            // Miss
            totalTime += 5;

            if (count < slots)
            {
                memory[count] = vehicles[i];
                count++;
            }
            else
            {
                // FIFO: remove oldest
                for (int j = 0; j < slots - 1; j++)
                {
                    memory[j] = memory[j + 1];
                }

                memory[slots - 1] = vehicles[i];
            }
        }
    }

    for (int i = 0; i < count; i++)
    {
        finalMemory[i] = memory[i];
    }

    return totalTime;
}

int main()
{
    int K, N, T;
    int vehicles[MAX];
    int finalMemory[MAX];

    scanf("%d", &K);
    scanf("%d", &N);

    for (int i = 0; i < N; i++)
    {
        scanf("%d", &vehicles[i]);
    }

    scanf("%d", &T);

    // Time using given K
    int totalTime = simulate(K, vehicles, N, finalMemory);

    printf("Total time with %d slots: %d seconds\n", K, totalTime);

    printf("Memory at end:");
    int finalCount = (N < K) ? N : K;

    for (int i = 0; i < finalCount; i++)
    {
        printf(" %d", finalMemory[i]);
    }

    printf("\n");

    // Find minimum slots
    int answer = -1;

    for (int slots = 1; slots <= N; slots++)
    {
        int temp[MAX];

        int time = simulate(slots, vehicles, N, temp);

        if (time <= T)
        {
            answer = slots;
            break;
        }
    }

    if (answer == -1)
    {
        printf("Minimum slots for time <= %d: Not possible\n", T);
    }
    else
    {
        printf("Minimum slots for time <= %d: %d\n",
               T, answer);
    }

    return 0;
}