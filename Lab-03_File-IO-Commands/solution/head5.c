#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    int fd, n;
    char buffer[1024];
    int lines = 0;

    if (argc != 2) {
        printf("Usage: ./head5 <filename>\n");
        return 1;
    }

    fd = open(argv[1], O_RDONLY);

    if (fd == -1) {
        perror("open");
        return 1;
    }

    while ((n = read(fd, buffer, sizeof(buffer))) > 0)
    {
        for (int i = 0; i < n; i++)
        {
            write(STDOUT_FILENO, &buffer[i], 1);

            if (buffer[i] == '\n')
            {
                lines++;

                if (lines == 5)
                {
                    close(fd);
                    return 0;
                }
            }
        }
    }

    close(fd);

    return 0;
}