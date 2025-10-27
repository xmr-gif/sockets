#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>

#define PORT 8080
#define BUFFER_SIZE 1024

int new_socket;

// Thread for receiving messages from client
void *receive_messages(void *arg) {
    char buffer[BUFFER_SIZE];
    int bytes_read;

    while ((bytes_read = read(new_socket, buffer, BUFFER_SIZE - 1)) > 0) {
        buffer[bytes_read] = '\0';
        printf("\nClient: %s\nYou: ", buffer);
        fflush(stdout);

        if (strncmp(buffer, "exit", 4) == 0) {
            printf("Client disconnected.\n");
            close(new_socket);
            exit(0);
        }
    }

    printf("Connection closed.\n");
    exit(0);
}

int main() {
    int server_fd;
    struct sockaddr_in address;
    socklen_t addrlen = sizeof(address);
    char message[BUFFER_SIZE];

    // Create socket
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        perror("Socket failed");
        exit(EXIT_FAILURE);
    }

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    // Bind
    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    // Listen
    if (listen(server_fd, 3) < 0) {
        perror("Listen failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    printf("Server listening on port %d...\n", PORT);

    // Accept one client
    if ((new_socket = accept(server_fd, (struct sockaddr*)&address, &addrlen)) < 0) {
        perror("Accept failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    printf("Client connected! Type 'exit' to quit.\n");

    // Start thread for receiving
    pthread_t recv_thread;
    pthread_create(&recv_thread, NULL, receive_messages, NULL);

    // Main thread for sending
    while (1) {
        printf("You: ");
        fflush(stdout);
        if (!fgets(message, BUFFER_SIZE, stdin))
            break;

        message[strcspn(message, "\n")] = '\0';
        if (strlen(message) == 0)
            continue;

        send(new_socket, message, strlen(message), 0);
        if (strncmp(message, "exit", 4) == 0)
            break;
    }

    close(new_socket);
    close(server_fd);
    return 0;
}
