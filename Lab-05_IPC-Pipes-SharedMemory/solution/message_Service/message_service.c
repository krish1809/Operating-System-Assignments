#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

#define BUFFER_SIZE 200

int main()
{
    int pipe1[2];   // Parent -> Child
    int pipe2[2];   // Child -> Parent

    pid_t pid;

    /*
     * Create first pipe.
     */
    if (pipe(pipe1) == -1)
    {
        perror("pipe1");
        return 1;
    }

    /*
     * Create second pipe.
     */
    if (pipe(pipe2) == -1)
    {
        perror("pipe2");
        return 1;
    }

    /*
     * Create child process.
     */
    pid = fork();

    if (pid < 0)
    {
        perror("fork");
        return 1;
    }

    /* ================= PARENT ================= */
    if (pid > 0)
    {
        char message[BUFFER_SIZE];
        char acknowledgement[BUFFER_SIZE];

        /*
         * Parent:
         * pipe1 -> write
         * pipe2 -> read
         */

        close(pipe1[0]);
        close(pipe2[1]);

        printf("=====================================\n");
        printf("       PARENT MESSAGE SERVICE\n");
        printf("=====================================\n");

        while (1)
        {
            printf("\nEnter message (type 'exit' to stop): ");

            fgets(message, BUFFER_SIZE, stdin);

            /*
             * Remove newline.
             */
            message[strcspn(message, "\n")] = '\0';

            /*
             * Send message to child.
             */
            write(pipe1[1], message, strlen(message) + 1);

            /*
             * Wait for acknowledgement.
             */
            read(pipe2[0], acknowledgement,
                 sizeof(acknowledgement));

            printf("Acknowledgement from child: %s\n",
                   acknowledgement);

            /*
             * Stop communication.
             */
            if (strcmp(message, "exit") == 0)
            {
                break;
            }
        }

        close(pipe1[1]);
        close(pipe2[0]);

        /*
         * Wait for child to finish.
         */
        wait(NULL);

        printf("\nParent process terminating.\n");
    }

    /* ================= CHILD ================= */
    else
    {
        char message[BUFFER_SIZE];
        char acknowledgement[BUFFER_SIZE];

        /*
         * Child:
         * pipe1 -> read
         * pipe2 -> write
         */

        close(pipe1[1]);
        close(pipe2[0]);

        while (1)
        {
            /*
             * Read message from parent.
             */
            read(pipe1[0], message, sizeof(message));

            printf("\nChild received: %s\n", message);

            /*
             * Check for exit.
             */
            if (strcmp(message, "exit") == 0)
            {
                strcpy(acknowledgement,
                       "Communication terminated.");

                write(pipe2[1],
                      acknowledgement,
                      strlen(acknowledgement) + 1);

                break;
            }

            /*
             * Send acknowledgement.
             */
            strcpy(acknowledgement,
                   "Message received successfully.");

            write(pipe2[1],
                  acknowledgement,
                  strlen(acknowledgement) + 1);
        }

        close(pipe1[0]);
        close(pipe2[1]);

        printf("Child process terminating.\n");

        exit(0);
    }

    return 0;
}
