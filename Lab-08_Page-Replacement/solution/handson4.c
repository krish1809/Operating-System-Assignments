#include <stdio.h>
#include <string.h>

#define MAX 100
#define NAME 32

typedef struct
{
    char name[NAME];
    int size;
} Song;

typedef struct
{
    char name[NAME];
    int size;
    int lastUsed;
    int loadedAt;
} StoredSong;


int findSong(Song songs[], int S, char name[])
{
    for (int i = 0; i < S; i++)
    {
        if (strcmp(songs[i].name, name) == 0)
            return i;
    }

    return -1;
}


int findStored(StoredSong storage[], int count, char name[])
{
    for (int i = 0; i < count; i++)
    {
        if (strcmp(storage[i].name, name) == 0)
            return i;
    }

    return -1;
}


void simulate(
    int capacity,
    Song songs[],
    int S,
    char plays[][NAME],
    int P,
    int useLRU,
    int *hits,
    int *misses,
    int *downloaded,
    StoredSong finalStorage[],
    int *finalCount
)
{
    StoredSong storage[MAX];

    int count = 0;
    int usedSpace = 0;

    *hits = 0;
    *misses = 0;
    *downloaded = 0;

    for (int i = 0; i < P; i++)
    {
        int songIndex = findSong(songs, S, plays[i]);

        if (songIndex == -1)
            continue;

        int size = songs[songIndex].size;

        int pos = findStored(storage, count, plays[i]);

        // HIT
        if (pos != -1)
        {
            (*hits)++;

            // Update last used time for LRU
            storage[pos].lastUsed = i;
        }

        // MISS
        else
        {
            (*misses)++;

            // Song larger than capacity
            if (size > capacity)
            {
                // Stream it
                continue;
            }

            // Delete songs until enough space exists
            while (usedSpace + size > capacity)
            {
                int victim = 0;

                if (useLRU)
                {
                    // Find least recently used
                    for (int j = 1; j < count; j++)
                    {
                        if (storage[j].lastUsed <
                            storage[victim].lastUsed)
                        {
                            victim = j;
                        }
                    }
                }
                else
                {
                    // FIFO: earliest loaded
                    for (int j = 1; j < count; j++)
                    {
                        if (storage[j].loadedAt <
                            storage[victim].loadedAt)
                        {
                            victim = j;
                        }
                    }
                }

                usedSpace -= storage[victim].size;

                // Remove victim
                for (int j = victim; j < count - 1; j++)
                {
                    storage[j] = storage[j + 1];
                }

                count--;
            }

            // Download new song
            strcpy(storage[count].name, songs[songIndex].name);
            storage[count].size = size;
            storage[count].lastUsed = i;
            storage[count].loadedAt = i;

            count++;

            usedSpace += size;
            *downloaded += size;
        }
    }

    /*
       Arrange final storage in deletion order:
       the song that would be deleted next comes first.
    */

    while (count > 0)
    {
        int victim = 0;

        if (useLRU)
        {
            for (int j = 1; j < count; j++)
            {
                if (storage[j].lastUsed <
                    storage[victim].lastUsed)
                {
                    victim = j;
                }
            }
        }
        else
        {
            for (int j = 1; j < count; j++)
            {
                if (storage[j].loadedAt <
                    storage[victim].loadedAt)
                {
                    victim = j;
                }
            }
        }

        finalStorage[*finalCount] = storage[victim];
        (*finalCount)++;

        for (int j = victim; j < count - 1; j++)
        {
            storage[j] = storage[j + 1];
        }

        count--;
    }
}


int main()
{
    int C, S, P;

    Song songs[MAX];
    char plays[MAX][NAME];

    scanf("%d", &C);
    scanf("%d", &S);

    for (int i = 0; i < S; i++)
    {
        scanf("%s %d", songs[i].name, &songs[i].size);
    }

    scanf("%d", &P);

    for (int i = 0; i < P; i++)
    {
        scanf("%s", plays[i]);
    }

    int lruHits, lruMisses, lruDownloaded;
    int fifoHits, fifoMisses, fifoDownloaded;

    StoredSong lruStorage[MAX];
    StoredSong fifoStorage[MAX];

    int lruCount = 0;
    int fifoCount = 0;

    // LRU simulation
    simulate(
        C,
        songs,
        S,
        plays,
        P,
        1,
        &lruHits,
        &lruMisses,
        &lruDownloaded,
        lruStorage,
        &lruCount
    );

    // FIFO simulation
    simulate(
        C,
        songs,
        S,
        plays,
        P,
        0,
        &fifoHits,
        &fifoMisses,
        &fifoDownloaded,
        fifoStorage,
        &fifoCount
    );

    // LRU output
    printf(
        "LRU: hits %d, misses %d, downloaded %d MB, stored:",
        lruHits,
        lruMisses,
        lruDownloaded
    );

    for (int i = 0; i < lruCount; i++)
    {
        printf(" %s", lruStorage[i].name);
    }

    printf("\n");

    // FIFO output
    printf(
        "FIFO: hits %d, misses %d, downloaded %d MB, stored:",
        fifoHits,
        fifoMisses,
        fifoDownloaded
    );

    for (int i = 0; i < fifoCount; i++)
    {
        printf(" %s", fifoStorage[i].name);
    }

    printf("\n");

    // Compare
    if (lruDownloaded < fifoDownloaded)
    {
        printf("Better policy: LRU\n");
    }
    else if (fifoDownloaded < lruDownloaded)
    {
        printf("Better policy: FIFO\n");
    }
    else
    {
        printf("Better policy: Both equal\n");
    }

    return 0;
}