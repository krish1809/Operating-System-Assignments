#include <stdio.h>
#include <string.h>

#define MAX 100
#define NAME 32

int findTool(char belt[][NAME], int count, char tool[])
{
    for (int i = 0; i < count; i++)
    {
        if (strcmp(belt[i], tool) == 0)
            return i;
    }

    return -1;
}

// Find which tool should be removed using Optimal policy
int findOptimalVictim(char belt[][NAME], int K,
                      char tools[][NAME], int current, int N)
{
    int farthest = -1;
    int victim = -1;

    for (int i = 0; i < K; i++)
    {
        int nextUse = -1;

        // Search for next use
        for (int j = current + 1; j < N; j++)
        {
            if (strcmp(belt[i], tools[j]) == 0)
            {
                nextUse = j;
                break;
            }
        }

        // Never used again
        if (nextUse == -1)
        {
            return i;
        }

        // Farthest future use
        if (nextUse > farthest)
        {
            farthest = nextUse;
            victim = i;
        }
    }

    return victim;
}

// Count trips using LRU
int countLRU(char tools[][NAME], int K, int N)
{
    char belt[MAX][NAME];
    int count = 0;
    int trips = 0;

    for (int i = 0; i < N; i++)
    {
        int pos = findTool(belt, count, tools[i]);

        if (pos != -1)
        {
            // Move used tool to front
            char temp[NAME];
            strcpy(temp, belt[pos]);

            for (int j = pos; j > 0; j--)
            {
                strcpy(belt[j], belt[j - 1]);
            }

            strcpy(belt[0], temp);
        }
        else
        {
            trips++;

            if (count < K)
            {
                for (int j = count; j > 0; j--)
                {
                    strcpy(belt[j], belt[j - 1]);
                }

                strcpy(belt[0], tools[i]);
                count++;
            }
            else
            {
                // Remove least recently used
                for (int j = K - 1; j > 0; j--)
                {
                    strcpy(belt[j], belt[j - 1]);
                }

                strcpy(belt[0], tools[i]);
            }
        }
    }

    return trips;
}

int main()
{
    int K, N;
    char tools[MAX][NAME];
    char belt[MAX][NAME];

    int count = 0;
    int trips = 0;

    scanf("%d", &K);
    scanf("%d", &N);

    for (int i = 0; i < N; i++)
    {
        scanf("%s", tools[i]);
    }

    /*
       Optimal replacement simulation
    */

    for (int i = 0; i < N; i++)
    {
        int pos = findTool(belt, count, tools[i]);

        // Tool already on belt
        if (pos != -1)
        {
            continue;
        }

        // New tool needed
        trips++;

        printf("Trip %d: take %s", trips, tools[i]);

        if (count < K)
        {
            strcpy(belt[count], tools[i]);
            count++;

            printf("\n");
        }
        else
        {
            int victim = findOptimalVictim(
                belt, K, tools, i, N
            );

            printf(", return %s\n", belt[victim]);

            strcpy(belt[victim], tools[i]);
        }
    }

    printf("Total trips: %d\n", trips);

    int lruTrips = countLRU(tools, K, N);

    printf("Trips if returning least recently used tool: %d\n",
           lruTrips);

    return 0;
}