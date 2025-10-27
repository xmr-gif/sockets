#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>

#define PORT 8080
#define BUFFER_SIZE 1024

// Structure to pass the socket descriptor to the thread function
struct thread_data {
    int socket_desc;
};

// Function executed by the receive thread
void *receive_messages(void *socket_desc_ptr) {
    int sock = ((struct thread_data*)socket_desc_ptr)->socket_desc;
    char buffer[BUFFER_SIZE];
    int valread;

    while (1) {
        memset(buffer, 0, BUFFER_SIZE);
        // read blocks until data is available or the connection closes
        valread = read(sock, buffer, BUFFER_SIZE);

        if (valread <= 0) {
            // Use \r to clear the "You:" prompt before printing the disconnection message
            printf("\rServer disconnected. Closing chat.\n");
            break;
        }

        buffer[valread] = '\0';
        
        // Use \r (carriage return) to clear the "You:" prompt line
        printf("\rServer: %s\n", buffer);
        
        // Then, re-print the prompt for the user to continue typing
        printf("You: "); 
        fflush(stdout);

        if (strncmp(buffer, "exit", 4) == 0) {
            break;
        }
    }
    pthread_exit(NULL);
}

int main() {
    int sock = 0;
    struct sockaddr_in serv_addr;
    
    // --- CRITICAL MODIFICATION ---
    // Using the confirmed IP address of your UTM server machine
    const char *SERVER_IP = "0.0.0.0"; // put the client ip address here 

    // 1. Create socket
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Socket creation error");
        exit(EXIT_FAILURE);
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);

    // 2. Convert IP address and connect
    if (inet_pton(AF_INET, SERVER_IP, &serv_addr.sin_addr) <= 0) {
        perror("Invalid address / Address not supported");
        exit(EXIT_FAILURE);
    }

    // 3. Connect to server
    if (connect(sock, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("Connection Failed");
        exit(EXIT_FAILURE);
    }

    printf("Connected to server. Start chatting (type 'exit' to quit):\n");

    pthread_t recv_thread;
    struct thread_data data;
    data.socket_desc = sock;

    // Create a thread to handle receiving messages
    if (pthread_create(&recv_thread, NULL, receive_messages, (void*)&data) < 0) {
        perror("Could not create receive thread");
        close(sock);
        return 1;
    }

    char message[BUFFER_SIZE];
    
    // Main thread handles sending messages (reading from stdin)
    while (1) {
        printf("You: ");
        if (fgets(message, BUFFER_SIZE, stdin) == NULL)
            break;

        message[strcspn(message, "\n")] = '\0'; // remove newline

        if (strncmp(message, "exit", 4) == 0) {
            send(sock, message, strlen(message), 0);
            break;
        }

        send(sock, message, strlen(message), 0);
    }

    // Clean up
    close(sock);
    printf("Chat ended.\n");
    return 0;
}
