#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

int main(int argc, char *argv[])
{
    int fd, n;
    char buffer[1024];
    char line[1024];
    int line_pos = 0;
    int line_number = 1;

    if (argc != 3) {
        printf("Usage: ./mygrep <search_word> <filename>\n");
        return 1;
    }

    /* Open the file for reading */
    fd = open(argv[2], O_RDONLY);

    if (fd == -1) {
        perror("open");
        return 1;
    }

    /* Read the file in chunks */
    while ((n = read(fd, buffer, sizeof(buffer))) > 0)
    {
        for (int i = 0; i < n; i++)
        {
            if (buffer[i] == '\n')
            {
                line[line_pos] = '\0';

                /* Search for the word in the current line */
                if (strstr(line, argv[1]) != NULL)
                {
                    printf("%d: %s\n", line_number, line);
                }

                line_number++;
                line_pos = 0;
            }
            else
            {
                if (line_pos < sizeof(line) - 1)
                {
                    line[line_pos] = buffer[i];
                    line_pos++;
                }
            }
        }
    }

    /* Handle last line if it doesn't end with newline */
    if (line_pos > 0)
    {
        line[line_pos] = '\0';

        if (strstr(line, argv[1]) != NULL)
        {
            printf("%d: %s\n", line_number, line);
        }
    }

    close(fd);

    return 0;
}
