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

    printf("Connected to file transfer server.\n");

    while (1)
    {
        int choice;

        printf("\n");
        printf("====================================\n");
        printf("       FILE TRANSFER SYSTEM\n");
        printf("====================================\n");
        printf("1. Upload File\n");
        printf("2. Download File\n");
        printf("3. Exit\n");
        printf("====================================\n");

        printf("Enter choice: ");

        if (scanf("%d", &choice) != 1)
        {
            printf("Invalid input.\n");

            while (getchar() != '\n');

            continue;
        }

        /*
         * ==========================
         * UPLOAD
         * ==========================
         */
        if (choice == 1)
        {
            printf("Enter filename to upload: ");

            scanf("%255s", filename);

            FILE *file = fopen(filename, "rb");

            if (file == NULL)
            {
                perror("Failed to open file");
                continue;
            }

            fseek(file, 0, SEEK_END);

            long size = ftell(file);

            fseek(file, 0, SEEK_SET);

            uint64_t file_size = (uint64_t)size;

            /*
             * Send command = 1
             */
            uint32_t command = htonl(1);

            send_all(sock,
                     &command,
                     sizeof(command));

            /*
             * Send filename length.
             */
            uint32_t filename_length =
                strlen(filename);

            uint32_t network_filename_length =
                htonl(filename_length);

            send_all(sock,
                     &network_filename_length,
                     sizeof(network_filename_length));

            /*
             * Send filename.
             */
            send_all(sock,
                     filename,
                     filename_length);

            /*
             * Send file size.
             */
            uint64_t network_file_size =
                htobe64(file_size);

            send_all(sock,
                     &network_file_size,
                     sizeof(network_file_size));

            printf("\nUploading file...\n");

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
                       (unsigned long)file_size);

                fflush(stdout);
            }

            fclose(file);

            printf("\n");

            /*
             * Receive server status.
             */
            uint32_t status;

            if (recv_all(sock,
                         &status,
                         sizeof(status)) < 0)
            {
                printf("Server disconnected.\n");
                break;
            }

            status = ntohl(status);

            if (status == 1)
                printf("Server: Upload successful.\n");
            else
                printf("Server: Upload failed.\n");
        }

        /*
         * ==========================
         * DOWNLOAD
         * ==========================
         */
        else if (choice == 2)
        {
            printf("Enter filename to download: ");

            scanf("%255s", filename);

            /*
             * Send command = 2
             */
            uint32_t command = htonl(2);

            send_all(sock,
                     &command,
                     sizeof(command));

            /*
             * Send filename length.
             */
            uint32_t filename_length =
                strlen(filename);

            uint32_t network_filename_length =
                htonl(filename_length);

            send_all(sock,
                     &network_filename_length,
                     sizeof(network_filename_length));

            /*
             * Send filename.
             */
            send_all(sock,
                     filename,
                     filename_length);

            /*
             * Receive status.
             */
            uint32_t status;

            if (recv_all(sock,
                         &status,
                         sizeof(status)) < 0)
            {
                printf("Server disconnected.\n");
                break;
            }

            status = ntohl(status);

            if (status == 0)
            {
                printf("Server: File not found.\n");
                continue;
            }

            /*
             * Receive file size.
             */
            uint64_t network_file_size;

            if (recv_all(sock,
                         &network_file_size,
                         sizeof(network_file_size)) < 0)
            {
                printf("Failed to receive file size.\n");
                break;
            }

            uint64_t file_size =
                be64toh(network_file_size);

            /*
             * Create downloaded filename.
             */
            char output_filename[MAX_FILENAME + 20];

            snprintf(output_filename,
                     sizeof(output_filename),
                     "downloaded_%s",
                     filename);

            FILE *file =
                fopen(output_filename, "wb");

            if (file == NULL)
            {
                perror("Failed to create output file");
                continue;
            }

            printf("\nDownloading file...\n");

            uint64_t total_received = 0;

            while (total_received < file_size)
            {
                uint64_t remaining =
                    file_size - total_received;

                size_t bytes_to_receive =
                    BUFFER_SIZE;

                if (remaining < BUFFER_SIZE)
                    bytes_to_receive =
                        (size_t)remaining;

                ssize_t bytes_received =
                    recv(sock,
                         buffer,
                         bytes_to_receive,
                         0);

                if (bytes_received <= 0)
                {
                    printf("Connection lost during download.\n");

                    fclose(file);
                    close(sock);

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

            printf("\nDownloaded successfully.\n");
            printf("Saved as: %s\n",
                   output_filename);
        }

        /*
         * ==========================
         * EXIT
         * ==========================
         */
        else if (choice == 3)
        {
            uint32_t command = htonl(3);

            send_all(sock,
                     &command,
                     sizeof(command));

            printf("Exiting...\n");

            break;
        }

        else
        {
            printf("Invalid choice!\n");
        }
    }

    close(sock);

    printf("Connection closed.\n");

    return 0;
}