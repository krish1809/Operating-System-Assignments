#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>

int main(int argc, char *argv[])
{
    int fd;

    if (argc != 2)
        return 1;

    fd = open(argv[1], O_CREAT, 0644);

    if (fd == -1) {
        perror("open");
        return 1;
    }
    else{
        printf("File '%s' created successfully.\n", argv[1]);
    }

    close(fd);

    return 0;
}