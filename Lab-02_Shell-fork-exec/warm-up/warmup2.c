#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: %s <1|2|3>\n", argv[0]);
        printf("1: execl\n2: execlp\n3: execvp\n");
        return 1;
    }

    int version = atoi(argv[1]);

    if (version == 1) {
        printf("Using execl:\n");
        execl("/bin/ls", "ls", "-l", (char *)NULL);
    } 
    else if (version == 2) {
        printf("Using execlp:\n");
        execlp("ls", "ls", "-l", (char *)NULL);
    } 
    else if (version == 3) {
        printf("Using execvp:\n");
        char *args[] = {"ls", "-l", NULL};
        execvp("ls", args);
    } 
    else {
        printf("Invalid option.\n");
    }

    // If exec fails, the code below is executed
    perror("exec failed");
    return 1;
}
