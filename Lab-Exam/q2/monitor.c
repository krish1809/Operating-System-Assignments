#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>

volatile sig_atomic_t state = 1;
volatile sig_atomic_t running = 1;

void handle_sigusr1(int sig)
{
    state = 0;

    printf("\nSIGUSR1 received\n");
    printf("Process paused\n");
}

void handle_sigusr2(int sig)
{
    state = 1;

    printf("\nSIGUSR2 received\n");
    printf("Process resumed\n");
}

void handle_sigint(int sig)
{
    printf("\nSIGINT received - process continues running\n");
}

void handle_sigterm(int sig)
{
    printf("\nSIGTERM received\n");
    printf("Terminating gracefully...\n");

    running = 0;
}

int main()
{
    printf("Program started\n");
    printf("PID : %d\n", getpid());

    /*
     * Register signal handlers.
     */
    signal(SIGUSR1, handle_sigusr1);
    signal(SIGUSR2, handle_sigusr2);
    signal(SIGINT, handle_sigint);
    signal(SIGTERM, handle_sigterm);

    /*
     * Main loop.
     */
    while (running)
    {
        if (state == 1)
        {
            printf("State : RUNNING\n");
        }
        else
        {
            printf("State : PAUSED\n");
        }

        fflush(stdout);

        sleep(1);
    }

    printf("Program exited\n");

    return 0;
}
