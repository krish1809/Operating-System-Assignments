#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <endian.h>

#define PORT 8080
#define BUFFER_SIZE 4096
#define MAX_FILENAME 255

int send_all(int sock, const void *buffer, size_t length)
{
    size_t total = 0;
    const char *ptr = buffer;

    while (total < length)
    {
        ssize_t bytes = send(sock,
                             ptr + total,
                             length - total,
                             0);

        if (bytes <= 0)
            return -1;

        total += bytes;
    }

    return 0;
}

int recv_all(int sock, void *buffer, size_t length)
{
    size_t total = 0;
    char *ptr = buffer;

    while (total < length)
    {
        ssize_t bytes = recv(sock,
                             ptr + total,
                             length - total,
                             0);

        if (bytes <= 0)
            return -1;

        total += bytes;
    }

    return 0;
}

int main(int argc, char *argv[])
{
    int sock;
    struct sockaddr_in server_addr;

    char filename[MAX_FILENAME + 1];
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

    memset(&server_addr, 0, sizeof(server_addr));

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

    printf("Connected to server.\n");

    printf("Enter C source filename: ");
    scanf("%255s", filename);

    FILE *file = fopen(filename, "rb");

    if (file == NULL)
    {
        perror("Failed to open source file");
        close(sock);
        return 1;
    }

    /*
     * Find file size.
     */
    fseek(file, 0, SEEK_END);

    long file_size = ftell(file);

    fseek(file, 0, SEEK_SET);

    if (file_size < 0)
    {
        perror("Could not determine file size");
        fclose(file);
        close(sock);
        return 1;
    }

    /*
     * Send filename length.
     */
    uint32_t filename_length =
        strlen(filename);

    uint32_t network_filename_length =
        htonl(filename_length);

    if (send_all(sock,
                 &network_filename_length,
                 sizeof(network_filename_length)) < 0)
    {
        printf("Failed to send filename length.\n");
        fclose(file);
        close(sock);
        return 1;
    }

    /*
     * Send filename.
     */
    if (send_all(sock,
                 filename,
                 filename_length) < 0)
    {
        printf("Failed to send filename.\n");
        fclose(file);
        close(sock);
        return 1;
    }

    /*
     * Send file size.
     */
    uint64_t size = (uint64_t)file_size;

    uint64_t network_size = htobe64(size);

    if (send_all(sock,
                 &network_size,
                 sizeof(network_size)) < 0)
    {
        printf("Failed to send file size.\n");
        fclose(file);
        close(sock);
        return 1;
    }

    /*
     * Send source file.
     */
    printf("Sending C source file...\n");

    uint64_t total_sent = 0;

    while (total_sent < size)
    {
        size_t bytes_read =
            fread(buffer,
                  1,
                  BUFFER_SIZE,
                  file);

        if (bytes_read == 0)
            break;

        if (send_all(sock,
                     buffer,
                     bytes_read) < 0)
        {
            printf("File transfer failed.\n");
            fclose(file);
            close(sock);
            return 1;
        }

        total_sent += bytes_read;

        printf("\rSent: %lu / %lu bytes",
               (unsigned long)total_sent,
               (unsigned long)size);

        fflush(stdout);
    }

    fclose(file);

    printf("\nFile sent successfully.\n");
    printf("Waiting for server to compile and execute...\n");

    /*
     * Receive result type.
     *
     * 0 = compilation failed
     * 1 = execution result
     */
    uint32_t network_type;

    if (recv_all(sock,
                 &network_type,
                 sizeof(network_type)) < 0)
    {
        printf("Failed to receive result.\n");
        close(sock);
        return 1;
    }

    uint32_t type = ntohl(network_type);

    /*
     * Receive result length.
     */
    uint32_t network_result_length;

    if (recv_all(sock,
                 &network_result_length,
                 sizeof(network_result_length)) < 0)
    {
        printf("Failed to receive result length.\n");
        close(sock);
        return 1;
    }

    uint32_t result_length =
        ntohl(network_result_length);

    char *result =
        malloc(result_length + 1);

    if (result == NULL)
    {
        printf("Memory allocation failed.\n");
        close(sock);
        return 1;
    }

    if (recv_all(sock,
                 result,
                 result_length) < 0)
    {
        printf("Failed to receive result.\n");
        free(result);
        close(sock);
        return 1;
    }

    result[result_length] = '\0';

    if (type == 0)
    {
        printf("\nCompilation failed:\n");
        printf("--------------------------------\n");
        printf("%s", result);
        printf("--------------------------------\n");
    }
    else if (type == 1)
    {
        printf("\nProgram Output:\n");
        printf("--------------------------------\n");
        printf("%s", result);
        printf("--------------------------------\n");
    }
    else
    {
        printf("Invalid response from server.\n");
    }

    free(result);

    close(sock);

    printf("\nConnection closed.\n");

    return 0;
}