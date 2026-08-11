#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main(int argc, char *argv[])
{
    // Check command-line arguments
    if (argc != 3)
    {
        printf("Usage: %s <command> <argument>\n", argv[0]);
        return 1;
    }

    // Create child process
    pid_t pid = fork();

    if (pid < 0)
    {
        // Fork failed
        perror("fork");
        return 1;
    }
    
    
    else if (pid == 0)
    {
        // Child process
        execvp(argv[1], &argv[1]);

        // exec only returns if there is an error
        perror("exec");
        exit(1);
    }
    else
    {
        // Parent process
        int status;

        // Wait for child to finish
        wait(&status);

        // Report child's exit status
        if (WIFEXITED(status))
        {
            if (WEXITSTATUS(status) == 0)
            {
                printf("Child completed successfully.\n");
            }
            else
            {
                printf("Child exited with status %d.\n",
                       WEXITSTATUS(status));
            }
        }
    }

    return 0;
}
