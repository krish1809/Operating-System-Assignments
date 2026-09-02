#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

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


/*
 * Calculate factorial.
 */
long long factorial(int n)
{
    long long result = 1;

    for (int i = 1; i <= n; i++)
    {
        result = result * i;
    }

    return result;
}


int main(int argc, char *argv[])
{
    int read_fd;
    int write_fd;

    Job job;
    JobResult result;

    /*
     * Pipe file descriptors are passed
     * from the parent program.
     */
    if (argc != 3)
    {
        printf("Invalid arguments.\n");
        return 1;
    }

    read_fd = atoi(argv[1]);
    write_fd = atoi(argv[2]);

    printf("=====================================\n");
    printf("          JOB PROCESSOR STARTED\n");
    printf("=====================================\n");

    while (1)
    {
        /*
         * Read job from parent.
         */
        int bytes_read =
            read(read_fd, &job, sizeof(Job));

        if (bytes_read <= 0)
        {
            break;
        }

        /*
         * Check termination.
         */
        if (job.job_id == -1)
        {
            printf("\nTermination signal received.\n");
            printf("Job Processor terminating.\n");
            break;
        }

        printf("\nProcessing Job %d\n",
               job.job_id);

        printf("Operation : %s\n",
               job.operation);

        printf("Input     : %d\n",
               job.value);

        /*
         * Store job information in result.
         */
        result.job_id = job.job_id;

        strcpy(result.operation,
               job.operation);

        /*
         * Perform requested operation.
         */
        if (strcmp(job.operation, "square") == 0)
        {
            result.result =
                (long long)job.value * job.value;
        }

        else if (strcmp(job.operation, "cube") == 0)
        {
            result.result =
                (long long)job.value *
                job.value *
                job.value;
        }

        else if (strcmp(job.operation, "double") == 0)
        {
            result.result =
                (long long)job.value * 2;
        }

        else if (strcmp(job.operation, "factorial") == 0)
        {
            if (job.value < 0)
            {
                result.result = -1;
            }
            else
            {
                result.result =
                    factorial(job.value);
            }
        }

        else
        {
            printf("Invalid operation.\n");

            result.result = -1;
        }

        printf("Calculated Result: %lld\n",
               result.result);

        /*
         * Send result to parent.
         */
        write(write_fd,
              &result,
              sizeof(JobResult));
    }

    close(read_fd);
    close(write_fd);

    return 0;
}
