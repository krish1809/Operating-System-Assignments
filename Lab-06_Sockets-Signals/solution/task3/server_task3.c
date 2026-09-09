#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <arpa/inet.h>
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
    int server_fd;
    int client_fd;

    struct sockaddr_in server_addr;
    struct sockaddr_in client_addr;

    socklen_t addr_len =
        sizeof(client_addr);

    char buffer[BUFFER_SIZE];

    /*
     * Create socket.
     */
    server_fd =
        socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0)
    {
        perror("Socket creation failed");
        exit(1);
    }

    printf("Socket created successfully.\n");

    /*
     * Allow port reuse.
     */
    int opt = 1;

    setsockopt(server_fd,
               SOL_SOCKET,
               SO_REUSEADDR,
               &opt,
               sizeof(opt));

    /*
     * Configure server address.
     */
    memset(&server_addr,
           0,
           sizeof(server_addr));

    server_addr.sin_family =
        AF_INET;

    server_addr.sin_addr.s_addr =
        INADDR_ANY;

    server_addr.sin_port =
        htons(PORT);

    /*
     * Bind.
     */
    if (bind(server_fd,
             (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0)
    {
        perror("Bind failed");
        close(server_fd);
        exit(1);
    }

    printf("Bind successful.\n");

    /*
     * Listen.
     */
    if (listen(server_fd, 5) < 0)
    {
        perror("Listen failed");
        close(server_fd);
        exit(1);
    }

    printf("Server listening on port %d...\n",
           PORT);

    /*
     * Accept client.
     */
    client_fd =
        accept(server_fd,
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
     * Receive filename length.
     */
    uint32_t network_filename_length;

    if (recv_all(client_fd,
                 &network_filename_length,
                 sizeof(network_filename_length)) < 0)
    {
        printf("Failed to receive filename length.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    uint32_t filename_length =
        ntohl(network_filename_length);

    if (filename_length == 0 ||
        filename_length > MAX_FILENAME)
    {
        printf("Invalid filename length.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    /*
     * Receive filename.
     */
    char filename[MAX_FILENAME + 1];

    memset(filename,
           0,
           sizeof(filename));

    if (recv_all(client_fd,
                 filename,
                 filename_length) < 0)
    {
        printf("Failed to receive filename.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    filename[filename_length] = '\0';

    printf("Source file: %s\n",
           filename);

    /*
     * Receive file size.
     */
    uint64_t network_file_size;

    if (recv_all(client_fd,
                 &network_file_size,
                 sizeof(network_file_size)) < 0)
    {
        printf("Failed to receive file size.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    uint64_t file_size =
        be64toh(network_file_size);

    printf("File size: %lu bytes\n",
           (unsigned long)file_size);

    /*
     * Save source file.
     */
    char source_file[] =
        "received_source.c";

    FILE *file =
        fopen(source_file, "wb");

    if (file == NULL)
    {
        perror("Failed to create source file");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    printf("Receiving source file...\n");

    uint64_t total_received = 0;

    while (total_received < file_size)
    {
        uint64_t remaining =
            file_size - total_received;

        size_t bytes_to_receive =
            BUFFER_SIZE;

        if (remaining < BUFFER_SIZE)
        {
            bytes_to_receive =
                (size_t)remaining;
        }

        ssize_t bytes_received =
            recv(client_fd,
                 buffer,
                 bytes_to_receive,
                 0);

        if (bytes_received <= 0)
        {
            printf("Connection lost during transfer.\n");
            fclose(file);
            close(client_fd);
            close(server_fd);
            return 1;
        }

        fwrite(buffer,
               1,
               bytes_received,
               file);

        total_received +=
            bytes_received;

        printf("\rReceived: %lu / %lu bytes",
               (unsigned long)total_received,
               (unsigned long)file_size);

        fflush(stdout);
    }

    fclose(file);

    printf("\nSource file received successfully.\n");

    /*
     * Compile the received C program.
     *
     * Compilation errors are stored in
     * compilation_errors.txt.
     */
    char compile_command[512];

    snprintf(compile_command,
             sizeof(compile_command),
             "gcc %s -o received_program 2> compilation_errors.txt",
             source_file);

    printf("Compiling program...\n");

    int compile_status =
        system(compile_command);

    /*
     * ==============================
     * COMPILATION FAILED
     * ==============================
     */
    if (compile_status != 0)
    {
        printf("Compilation failed.\n");

        FILE *error_file =
            fopen("compilation_errors.txt",
                  "rb");

        if (error_file == NULL)
        {
            char error_message[] =
                "Compilation failed.\n";

            uint32_t type = htonl(0);

            uint32_t length =
                htonl(strlen(error_message));

            send_all(client_fd,
                     &type,
                     sizeof(type));

            send_all(client_fd,
                     &length,
                     sizeof(length));

            send_all(client_fd,
                     error_message,
                     strlen(error_message));
        }
        else
        {
            fseek(error_file,
                  0,
                  SEEK_END);

            long error_size =
                ftell(error_file);

            fseek(error_file,
                  0,
                  SEEK_SET);

            if (error_size < 0)
                error_size = 0;

            char *errors =
                malloc(error_size + 1);

            if (errors == NULL)
            {
                fclose(error_file);
                close(client_fd);
                close(server_fd);
                return 1;
            }

            fread(errors,
                  1,
                  error_size,
                  error_file);

            errors[error_size] =
                '\0';

            uint32_t type =
                htonl(0);

            uint32_t length =
                htonl((uint32_t)error_size);

            send_all(client_fd,
                     &type,
                     sizeof(type));

            send_all(client_fd,
                     &length,
                     sizeof(length));

            send_all(client_fd,
                     errors,
                     error_size);

            free(errors);

            fclose(error_file);
        }

        remove(source_file);
        remove("compilation_errors.txt");

        close(client_fd);
        close(server_fd);

        return 0;
    }

    /*
     * ==============================
     * COMPILATION SUCCESSFUL
     * ==============================
     */

    printf("Compilation successful.\n");
    printf("Executing program...\n");

    /*
     * Create pipe.
     *
     * child -> pipe -> parent
     */
    int pipe_fd[2];

    if (pipe(pipe_fd) < 0)
    {
        perror("Pipe failed");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    /*
     * Create child process.
     */
    pid_t pid = fork();

    if (pid < 0)
    {
        perror("Fork failed");
        close(pipe_fd[0]);
        close(pipe_fd[1]);
        close(client_fd);
        close(server_fd);
        return 1;
    }

    /*
     * CHILD PROCESS
     */
    if (pid == 0)
    {
        /*
         * Child does not read from pipe.
         */
        close(pipe_fd[0]);

        /*
         * Send stdout to pipe.
         */
        dup2(pipe_fd[1],
             STDOUT_FILENO);

        /*
         * Send stderr to pipe too.
         */
        dup2(pipe_fd[1],
             STDERR_FILENO);

        close(pipe_fd[1]);

        /*
         * Execute compiled program.
         */
        execl("./received_program",
              "./received_program",
              (char *)NULL);

        /*
         * If exec fails.
         */
        perror("exec failed");

        exit(1);
    }

    /*
     * PARENT PROCESS
     */
    close(pipe_fd[1]);

    /*
     * Wait for child to finish.
     */
    waitpid(pid,
            NULL,
            0);

    /*
     * Read output from pipe.
     */
    char output[8192];

    size_t total_output = 0;

    ssize_t bytes_read;

    while ((bytes_read =
                read(pipe_fd[0],
                     output + total_output,
                     sizeof(output) -
                     total_output - 1)) > 0)
    {
        total_output +=
            bytes_read;

        if (total_output >=
            sizeof(output) - 1)
        {
            break;
        }
    }

    output[total_output] =
        '\0';

    close(pipe_fd[0]);

    printf("Program executed successfully.\n");

    printf("Program output:\n");
    printf("--------------------------------\n");
    printf("%s", output);
    printf("--------------------------------\n");

    /*
     * Send execution-result type = 1.
     */
    uint32_t type =
        htonl(1);

    uint32_t output_length =
        htonl((uint32_t)total_output);

    send_all(client_fd,
             &type,
             sizeof(type));

    send_all(client_fd,
             &output_length,
             sizeof(output_length));

    send_all(client_fd,
             output,
             total_output);

    /*
     * Clean up files.
     */
    remove(source_file);
    remove("received_program");
    remove("compilation_errors.txt");

    close(client_fd);
    close(server_fd);

    printf("Connection closed.\n");

    return 0;
}