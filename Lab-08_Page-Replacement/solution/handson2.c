#include <stdio.h>
#include <string.h>

#define MAX 100
#define NAME 32

int main()
{
    int K, N;

    char apps[MAX][NAME];
    char ram[MAX][NAME];
    char killed[MAX][NAME];

    int ramCount = 0;
    int killedCount = 0;
    int totalTime = 0;

    scanf("%d", &K);
    scanf("%d", &N);

    for (int i = 0; i < N; i++)
    {
        scanf("%s", apps[i]);
    }

    for (int i = 0; i < N; i++)
    {
        int pos = -1;

        // Search app in RAM
        for (int j = 0; j < ramCount; j++)
        {
            if (strcmp(ram[j], apps[i]) == 0)
            {
                pos = j;
                break;
            }
        }

        if (pos != -1)
        {
            // Warm start
            totalTime += 1;

            // Move app to front = most recently used
            char temp[NAME];
            strcpy(temp, ram[pos]);

            for (int j = pos; j > 0; j--)
            {
                strcpy(ram[j], ram[j - 1]);
            }

            strcpy(ram[0], temp);
        }
        else
        {
            // Cold start
            totalTime += 4;

            if (ramCount < K)
            {
                // Space available
                for (int j = ramCount; j > 0; j--)
                {
                    strcpy(ram[j], ram[j - 1]);
                }

                strcpy(ram[0], apps[i]);
                ramCount++;
            }
            else
            {
                // RAM full
                // Last element is least recently used
                strcpy(killed[killedCount], ram[K - 1]);
                killedCount++;

                // Shift everything right
                for (int j = K - 1; j > 0; j--)
                {
                    strcpy(ram[j], ram[j - 1]);
                }

                // New app becomes most recently used
                strcpy(ram[0], apps[i]);
            }
        }
    }

    printf("Total time: %d seconds\n", totalTime);

    printf("Apps killed:");

    if (killedCount == 0)
    {
        printf(" none");
    }
    else
    {
        for (int i = 0; i < killedCount; i++)
        {
            printf(" %s", killed[i]);
        }
    }

    printf("\n");

    printf("Recent apps:");

    for (int i = 0; i < ramCount; i++)
    {
        printf(" %s", ram[i]);
    }

    printf("\n");

    return 0;
}