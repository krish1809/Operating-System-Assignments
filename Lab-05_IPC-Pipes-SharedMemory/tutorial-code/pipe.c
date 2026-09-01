#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main() {
    int pipe1[2];   // Parent -> Child
    int pipe2[2];   // Child -> Parent

    int num1, num2;
    int sum, difference, product;

    // Create first pipe
    if (pipe(pipe1) == -1) {
        perror("pipe1");
        return 1;
    }

    // Create second pipe
    if (pipe(pipe2) == -1) {
        perror("pipe2");
        return 1;
    }

    // Create child process
    pid_t pid = fork();

    if (pid < 0) {
        perror("fork");
        return 1;
    }

    // ================= PARENT =================
    if (pid > 0) {

        // Parent only writes to pipe1
        // Parent only reads from pipe2

        close(pipe1[0]);  // Don't need pipe1 read end
        close(pipe2[1]);  // Don't need pipe2 write end

        // Take input
        printf("Enter two numbers: ");
        scanf("%d %d", &num1, &num2);

        // Send numbers to child
        write(pipe1[1], &num1, sizeof(num1));
        write(pipe1[1], &num2, sizeof(num2));

        // Done writing
        close(pipe1[1]);

        // Read results from child
        read(pipe2[0], &sum, sizeof(sum));
        read(pipe2[0], &difference, sizeof(difference));
        read(pipe2[0], &product, sizeof(product));

        printf("\nResults received from child:\n");
        printf("Addition       = %d\n", sum);
        printf("Subtraction    = %d\n", difference);
        printf("Multiplication = %d\n", product);

        close(pipe2[0]);

        // Wait for child
        wait(NULL);
    }

    // ================= CHILD =================
    else {

        // Child only reads from pipe1
        // Child only writes to pipe2

        close(pipe1[1]);  // Don't need pipe1 write end
        close(pipe2[0]);  // Don't need pipe2 read end

        // Read numbers from parent
        read(pipe1[0], &num1, sizeof(num1));
        read(pipe1[0], &num2, sizeof(num2));

        // Done reading
        close(pipe1[0]);

        // Perform operations
        sum = num1 + num2;
        difference = num1 - num2;
        product = num1 * num2;

        // Send results to parent
        write(pipe2[1], &sum, sizeof(sum));
        write(pipe2[1], &difference, sizeof(difference));
        write(pipe2[1], &product, sizeof(product));

        close(pipe2[1]);

        exit(0);
    }

    return 0;
}
