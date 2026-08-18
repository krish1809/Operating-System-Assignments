#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[])
{
    FILE *fp;
    char buffer[1024];

    if (argc != 3)
        return 1;

    fp = fopen(argv[2], "r");

    if (fp == NULL) {
        perror("fopen");
        return 1;
    }

    while (fgets(buffer, sizeof(buffer), fp) != NULL)
    {
        if (strstr(buffer, argv[1]) != NULL)
            printf("%s", buffer);
    }

    fclose(fp);

    return 0;
}