#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

#define BUFFER_SIZE 50

typedef struct {
    int job_id;
    char operation[20];
    int value;
} Job;

typedef struct {
    int job_id;
    char operation[20];
    long long result;
} JobResult;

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

    /*
     * ================= PARENT =================
     */
    if (pid > 0)
    {
        Job job;
        JobResult result;

        char read_fd[BUFFER_SIZE];
        char write_fd[BUFFER_SIZE];

        /*
         * Parent writes to pipe1.
         * Parent reads from pipe2.
         */
        close(pipe1[0]);
        close(pipe2[1]);

        /*
         * Pass pipe file descriptors to child.
         */
        sprintf(read_fd, "%d", pipe1[0]);
        sprintf(write_fd, "%d", pipe2[1]);

        /*
         * The child needs the read end of pipe1
         * and write end of pipe2.
         *
         * We cannot close them here because the child
         * inherits them after fork and will use them.
         */

        /*
         * Since the child process needs to execute
         * job_processor, use execl().
         *
         * This code is reached only by the parent,
         * so the child currently created by fork()
         * will execute the processor below.
         */

        /*
         * Wait for jobs from user.
         */
        printf("=====================================\n");
        printf("          JOB PRODUCER STARTED\n");
        printf("=====================================\n");

        while (1)
        {
            printf("\nEnter Job ID (-1 to stop): ");
            fflush(stdout);
            scanf("%d", &job.job_id);

            /*
             * Terminate.
             */
            if (job.job_id == -1)
            {
                /*
                 * Send termination job to child.
                 */
                write(pipe1[1], &job, sizeof(Job));

                printf("\nJob generation stopped.\n");

                break;
            }

            printf("Enter Operation: ");
            scanf("%19s", job.operation);

            printf("Enter Input Value: ");
            scanf("%d", &job.value);

            /*
             * Send job to child.
             */
            write(pipe1[1], &job, sizeof(Job));

            printf("\nJob %d sent to processor.\n",
                   job.job_id);

            /*
             * Receive result from child.
             */
            read(pipe2[0], &result, sizeof(JobResult));

            printf("Result received:\n");
            printf("Job ID    : %d\n", result.job_id);
            printf("Operation : %s\n", result.operation);
            printf("Result    : %lld\n", result.result);
        }

        close(pipe1[1]);
        close(pipe2[0]);

        /*
         * Wait for child to terminate.
         */
        wait(NULL);

        printf("\nParent process terminating.\n");
    }

    /*
     * ================= CHILD =================
     */
    else
    {
        /*
         * Child needs:
         *
         * pipe1[0] -> read
         * pipe2[1] -> write
         *
         * Execute separate processor program.
         */

        char read_fd[BUFFER_SIZE];
        char write_fd[BUFFER_SIZE];

        sprintf(read_fd, "%d", pipe1[0]);
        sprintf(write_fd, "%d", pipe2[1]);

        /*
         * Close unused ends.
         */
        close(pipe1[1]);
        close(pipe2[0]);

        /*
         * Execute job_processor.
         */
        execl("./job_processor",
              "job_processor",
              read_fd,
              write_fd,
              NULL);

        /*
         * execl only returns if there is an error.
         */
        perror("execl");

        close(pipe1[0]);
        close(pipe2[1]);

        exit(1);
    }

    return 0;
}
