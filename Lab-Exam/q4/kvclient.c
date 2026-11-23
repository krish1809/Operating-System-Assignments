#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080
#define BUFFER_SIZE 1024

int main(int argc, char *argv[])
{
    int sock;
    struct sockaddr_in server_addr;
    char buffer[BUFFER_SIZE];

    if (argc != 2)
    {
        printf("Usage: %s <server_ip>\n", argv[0]);
        return 1;
    }

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);

    if (inet_pton(AF_INET,
                  argv[1],
                  &server_addr.sin_addr) <= 0)
    {
        perror("Invalid server IP");
        close(sock);
        return 1;
    }

    if (connect(sock,
                (struct sockaddr *)&server_addr,
                sizeof(server_addr)) < 0)
    {
        perror("Connection failed");
        close(sock);
        return 1;
    }

    printf("Connected to unit converter server.\n");
    printf("Supported commands:\n");
    printf("CM_TO_M <value>\n");
    printf("M_TO_KM <value>\n");
    printf("C_TO_F <value>\n");
    printf("KG_TO_G <value>\n");
    printf("EXIT\n");

    while (1)
    {
        printf("\nEnter request: ");

        if (fgets(buffer, sizeof(buffer), stdin) == NULL)
            break;

        buffer[strcspn(buffer, "\n")] = '\0';

        send(sock,
             buffer,
             strlen(buffer),
             0);

        memset(buffer, 0, sizeof(buffer));

        int bytes = read(sock,
                         buffer,
                         sizeof(buffer) - 1);

        if (bytes <= 0)
        {
            printf("Server disconnected.\n");
            break;
        }

        buffer[bytes] = '\0';

        printf("Server: %s", buffer);

        if (strcmp(buffer, "Session ended.\n") == 0)
            break;
    }

    close(sock);

    return 0;
}
