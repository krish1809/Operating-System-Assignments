#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#define MAX_INPUT_SIZE 1024
#define MAX_TOKEN_SIZE 64
#define MAX_NUM_TOKENS 64

/* Tokenize input */
char **tokenize(char *line)
{
    char **tokens = (char **)malloc(MAX_NUM_TOKENS * sizeof(char *));
    char *token = (char *)malloc(MAX_TOKEN_SIZE * sizeof(char));

    int i, tokenIndex = 0, tokenNo = 0;

    for (i = 0; i < strlen(line); i++)
    {
        char c = line[i];

        if (c == ' ' || c == '\t' || c == '\n')
        {
            token[tokenIndex] = '\0';

            if (tokenIndex != 0)
            {
                tokens[tokenNo] = (char *)malloc(MAX_TOKEN_SIZE);
                strcpy(tokens[tokenNo], token);
                tokenNo++;
                tokenIndex = 0;
            }
        }
        else
        {
            token[tokenIndex++] = c;
        }
    }

    free(token);
    tokens[tokenNo] = NULL;

    return tokens;
}

/* Free tokens */
void free_tokens(char **tokens)
{
    for (int i = 0; tokens[i] != NULL; i++)
        free(tokens[i]);

    free(tokens);
}

/* Reap terminated background processes */
void reap_background_processes()
{
    int status;
    pid_t pid;

    while ((pid = waitpid(-1, &status, WNOHANG)) > 0)
    {
        printf("Shell: Background process finished\n");
    }
}

int main()
{
    char line[MAX_INPUT_SIZE];
    char cwd[256];
    char **tokens;

    while (1)
    {
        /* Reap any finished background processes */
        reap_background_processes();

        /* Display current working directory */
        getcwd(cwd, sizeof(cwd));
        printf("%s $ ", cwd);
        fflush(stdout);

        if (fgets(line, sizeof(line), stdin) == NULL)
            break;

        /* Ignore empty command */
        if (strcmp(line, "\n") == 0)
            continue;

        tokens = tokenize(line);

        if (tokens[0] == NULL)
        {
            free(tokens);
            continue;
        }

        /* Built-in: cd */
        if (strcmp(tokens[0], "cd") == 0)
        {
            if (tokens[1] == NULL || tokens[2] != NULL)
            {
                printf("Usage: cd <directory>\n");
            }
            else
            {
                if (chdir(tokens[1]) != 0)
                    perror("cd");
            }

            free_tokens(tokens);
            continue;
        }

        /* Check for background execution */
        int background = 0;
        int last = 0;

        while (tokens[last] != NULL)
            last++;

        /* If last token is &, run in background */
        if (last > 0 && strcmp(tokens[last - 1], "&") == 0)
        {
            background = 1;

            /* Remove & from arguments */
            free(tokens[last - 1]);
            tokens[last - 1] = NULL;
        }

        /* Create child process */
        pid_t pid = fork();

        if (pid < 0)
        {
            perror("fork");
            free_tokens(tokens);
            continue;
        }

        /* Child process */
        if (pid == 0)
        {
            execvp(tokens[0], tokens);

            /* exec failed */
            perror(tokens[0]);
            exit(1);
        }

        /* Parent process */
        if (background)
        {
            printf("Shell: Background process started\n");
        }
        else
        {
            /* Foreground process:
               wait specifically for this child */
            int status;

            waitpid(pid, &status, 0);

            if (WIFEXITED(status))
            {
                printf("EXITSTATUS: %d\n", WEXITSTATUS(status));
            }
        }

        free_tokens(tokens);
    }

    return 0;
}
