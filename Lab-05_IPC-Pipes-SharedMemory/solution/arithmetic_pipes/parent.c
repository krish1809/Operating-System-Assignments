#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

typedef struct {
    int num1;
    int num2;
} Numbers;

typedef struct {
    int sum;
    int difference;
    int product;
} Results;

int main()
{
    int pipe1[2];   // Parent -> Child
    int pipe2[2];   // Child -> Parent

    pid_t pid;

    Numbers numbers;
    Results results;

    /*
     * Create first pipe.
     */
    if (pipe(pipe1) == -1) {
        perror("pipe1");
        return 1;
    }

    /*
     * Create second pipe.
     */
    if (pipe(pipe2) == -1) {
        perror("pipe2");
        return 1;
    }

    /*
     * Create child process.
     */
    pid = fork();

    if (pid < 0) {
        perror("fork");
        return 1;
    }

    /*
     * Child process.
     */
    if (pid == 0) {

        /*
         * Child reads from pipe1.
         * Child writes to pipe2.
         */
        close(pipe1[1]);
        close(pipe2[0]);

        /*
         * Receive two numbers from parent.
         */
        read(pipe1[0], &numbers, sizeof(numbers));

        printf("\n=====================================\n");
        printf("          CHILD PROCESS\n");
        printf("=====================================\n");

        printf("Received Number 1 : %d\n", numbers.num1);
        printf("Received Number 2 : %d\n", numbers.num2);

        /*
         * Perform arithmetic operations.
         */
        results.sum = numbers.num1 + numbers.num2;
        results.difference = numbers.num1 - numbers.num2;
        results.product = numbers.num1 * numbers.num2;

        printf("\nCalculating results...\n");

        printf("Addition       : %d\n", results.sum);
        printf("Subtraction    : %d\n", results.difference);
        printf("Multiplication : %d\n", results.product);

        /*
         * Send results back to parent.
         */
        write(pipe2[1], &results, sizeof(results));

        close(pipe1[0]);
        close(pipe2[1]);

        exit(0);
    }

    /*
     * Parent process.
     */
    else {

        /*
         * Parent writes to pipe1.
         * Parent reads from pipe2.
         */
        close(pipe1[0]);
        close(pipe2[1]);

        printf("=====================================\n");
        printf("          PARENT PROCESS\n");
        printf("=====================================\n");

        printf("\nEnter first number: ");
        fflush(stdout);
        scanf("%d", &numbers.num1);

        printf("Enter second number: ");
        fflush(stdout);
        scanf("%d", &numbers.num2);

        /*
         * Send numbers to child.
         */
        write(pipe1[1], &numbers, sizeof(numbers));

        printf("\nNumbers sent to child successfully.\n");

        /*
         * Receive results from child.
         */
        read(pipe2[0], &results, sizeof(results));

        printf("\n=====================================\n");
        printf("        RESULTS FROM CHILD\n");
        printf("=====================================\n");

        printf("Addition       : %d\n", results.sum);
        printf("Subtraction    : %d\n", results.difference);
        printf("Multiplication : %d\n", results.product);

        /*
         * Close pipes.
         */
        close(pipe1[1]);
        close(pipe2[0]);

        /*
         * Wait for child to finish.
         */
        wait(NULL);

        printf("\nParent process terminating.\n");
    }

    return 0;
}
