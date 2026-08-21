#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    int source_fd, dest_fd;
    int n;
    char buffer[1024];

    if (argc != 3) {
        printf("Usage: ./mycp <source> <destination>\n");
        return 1;
    }

    /* Open source file for reading */
    source_fd = open(argv[1], O_RDONLY);

    if (source_fd == -1) {
        perror("open source");
        return 1;
    }

    /* Create/open destination file for writing */
    dest_fd = open(argv[2], O_CREAT | O_WRONLY | O_TRUNC, 0644);

    if (dest_fd == -1) {
        perror("open destination");
        close(source_fd);
        return 1;
    }

    /* Read from source and write to destination */
    while ((n = read(source_fd, buffer, sizeof(buffer))) > 0)
    {
        write(dest_fd, buffer, n);
    }

    /* Close both files */
    close(source_fd);
    close(dest_fd);

    printf("File copied successfully.\n");

    return 0;
}