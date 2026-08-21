#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <ctype.h>

int main(int argc, char *argv[])
{
    int fd, n;
    char buffer[1024];

    long lines = 0;
    long words = 0;
    long bytes = 0;

    int in_word = 0;

    if (argc != 2) {
        printf("Usage: ./fileinfo <filename>\n");
        return 1;
    }

    /* Open the file */
    fd = open(argv[1], O_RDONLY);

    if (fd == -1) {
        perror("open");
        return 1;
    }

    /* Read and calculate file information */
    while ((n = read(fd, buffer, sizeof(buffer))) > 0)
    {
        bytes += n;

        for (int i = 0; i < n; i++)
        {
            if (buffer[i] == '\n')
                lines++;

            if (isspace((unsigned char)buffer[i]))
            {
                in_word = 0;
            }
            else if (!in_word)
            {
                words++;
                in_word = 1;
            }
        }
    }

    close(fd);
   
    
    

    /* Display file information */
    printf("File: %s\n", argv[1]);
    printf("Lines: %ld\n", lines);
    printf("Words: %ld\n", words);
    printf("Bytes: %ld\n", bytes);

    /* Check readability */
    if (access(argv[1], R_OK) == 0)
        printf("Readable: Yes\n");
    else
        printf("Readable: No\n");

    /* Check writability */
    if (access(argv[1], W_OK) == 0)
        printf("Writable: Yes\n");
    else
        printf("Writable: No\n");

    return 0;
}
