#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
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

int main()
{
    int server_fd, client_fd;

    struct sockaddr_in server_addr;
    struct sockaddr_in client_addr;

    socklen_t addr_len = sizeof(client_addr);

    char buffer[BUFFER_SIZE];

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0)
    {
        perror("Socket creation failed");
        exit(1);
    }

    printf("Socket created successfully.\n");

    int opt = 1;

    setsockopt(server_fd,
               SOL_SOCKET,
               SO_REUSEADDR,
               &opt,
               sizeof(opt));

    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_fd,
             (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0)
    {
        perror("Bind failed");
        close(server_fd);
        exit(1);
    }

    printf("Bind successful.\n");

    if (listen(server_fd, 5) < 0)
    {
        perror("Listen failed");
        close(server_fd);
        exit(1);
    }

    printf("Server listening on port %d...\n", PORT);

    client_fd = accept(server_fd,
                       (struct sockaddr *)&client_addr,
                       &addr_len);

    if (client_fd < 0)
    {
        perror("Accept failed");
        close(server_fd);
        exit(1);
    }

    printf("\nClient connected: %s:%d\n",
           inet_ntoa(client_addr.sin_addr),
           ntohs(client_addr.sin_port));

    /*
     * Persistent connection:
     * Keep communicating with the same client.
     */

    while (1)
    {
        int command;

        if (recv_all(client_fd,
                     &command,
                     sizeof(command)) < 0)
        {
            printf("Client disconnected.\n");
            break;
        }

        command = ntohl(command);

        /*
         * ==========================
         * UPLOAD
         * ==========================
         */
        if (command == 1)
        {
            uint32_t filename_length;
            uint64_t file_size;

            char filename[MAX_FILENAME + 1];

            if (recv_all(client_fd,
                         &filename_length,
                         sizeof(filename_length)) < 0)
                break;

            filename_length = ntohl(filename_length);

            if (filename_length == 0 ||
                filename_length > MAX_FILENAME)
            {
                printf("Invalid filename length.\n");
                break;
            }

            memset(filename, 0, sizeof(filename));

            if (recv_all(client_fd,
                         filename,
                         filename_length) < 0)
                break;

            if (recv_all(client_fd,
                         &file_size,
                         sizeof(file_size)) < 0)
                break;

            file_size = be64toh(file_size);

            printf("\nUpload request received.\n");
            printf("Filename: %s\n", filename);
            printf("File size: %lu bytes\n",
                   (unsigned long)file_size);

            FILE *file = fopen(filename, "wb");

            if (file == NULL)
            {
                perror("Failed to create file");

                uint32_t status = htonl(0);
                send_all(client_fd,
                         &status,
                         sizeof(status));

                continue;
            }

            uint64_t total_received = 0;

            while (total_received < file_size)
            {
                uint64_t remaining =
                    file_size - total_received;

                size_t bytes_to_receive = BUFFER_SIZE;

                if (remaining < BUFFER_SIZE)
                    bytes_to_receive = (size_t)remaining;

                ssize_t bytes_received =
                    recv(client_fd,
                         buffer,
                         bytes_to_receive,
                         0);

                if (bytes_received <= 0)
                {
                    printf("Connection lost during upload.\n");
                    fclose(file);
                    close(client_fd);
                    close(server_fd);
                    return 1;
                }

                fwrite(buffer,
                       1,
                       bytes_received,
                       file);

                total_received += bytes_received;

                printf("\rReceived: %lu / %lu bytes",
                       (unsigned long)total_received,
                       (unsigned long)file_size);

                fflush(stdout);
            }

            fclose(file);

            printf("\nUpload completed successfully.\n");

            uint32_t status = htonl(1);

            send_all(client_fd,
                     &status,
                     sizeof(status));
        }

        /*
         * ==========================
         * DOWNLOAD
         * ==========================
         */
        else if (command == 2)
        {
            uint32_t filename_length;

            char filename[MAX_FILENAME + 1];

            if (recv_all(client_fd,
                         &filename_length,
                         sizeof(filename_length)) < 0)
                break;

            filename_length = ntohl(filename_length);

            if (filename_length == 0 ||
                filename_length > MAX_FILENAME)
            {
                printf("Invalid filename length.\n");
                break;
            }

            memset(filename, 0, sizeof(filename));

            if (recv_all(client_fd,
                         filename,
                         filename_length) < 0)
                break;

            printf("\nDownload request received.\n");
            printf("Filename: %s\n", filename);

            FILE *file = fopen(filename, "rb");

            /*
             * File does not exist.
             */
            if (file == NULL)
            {
                printf("File not found.\n");

                uint32_t status = htonl(0);

                send_all(client_fd,
                         &status,
                         sizeof(status));

                continue;
            }

            /*
             * Tell client that file exists.
             */
            uint32_t status = htonl(1);

            send_all(client_fd,
                     &status,
                     sizeof(status));

            /*
             * Find file size.
             */
            fseek(file, 0, SEEK_END);

            long size = ftell(file);

            fseek(file, 0, SEEK_SET);

            uint64_t file_size = (uint64_t)size;

            uint64_t network_file_size =
                htobe64(file_size);

            send_all(client_fd,
                     &network_file_size,
                     sizeof(network_file_size));

            printf("Sending file...\n");

            uint64_t total_sent = 0;

            while (total_sent < file_size)
            {
                size_t bytes_read =
                    fread(buffer,
                          1,
                          BUFFER_SIZE,
                          file);

                if (bytes_read == 0)
                    break;

                if (send_all(client_fd,
                             buffer,
                             bytes_read) < 0)
                {
                    printf("Download failed.\n");
                    fclose(file);
                    close(client_fd);
                    close(server_fd);
                    return 1;
                }

                total_sent += bytes_read;

                printf("\rSent: %lu / %lu bytes",
                       (unsigned long)total_sent,
                       (unsigned long)file_size);

                fflush(stdout);
            }

            fclose(file);

            printf("\nDownload completed successfully.\n");
        }

        /*
         * ==========================
         * EXIT
         * ==========================
         */
        else if (command == 3)
        {
            printf("\nClient requested exit.\n");
            break;
        }

        /*
         * ==========================
         * INVALID COMMAND
         * ==========================
         */
        else
        {
            printf("Invalid command received.\n");

            uint32_t status = htonl(0);

            send_all(client_fd,
                     &status,
                     sizeof(status));
        }
    }

    close(client_fd);
    close(server_fd);

    printf("Server connection closed.\n");

    return 0;
}