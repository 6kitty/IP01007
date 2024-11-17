#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

// 8081

#define SERVER_PORT 8081
#define SERVER_IP "127.0.0.1"
#define BUFFER_SIZE 1024

void send_polling(int sockfd) {
    char message[] = "POLLING";
    send(sockfd, message, strlen(message), 0);
}

void handle_response(int sockfd) {
    char buffer[BUFFER_SIZE];
    int len = recv(sockfd, buffer, sizeof(buffer) - 1, 0);
    if (len < 0) {
        perror("recv error");
        return;
    }
    buffer[len] = '\0';  // Null-terminate the received string
    printf("Boiler status: %s\n", buffer);
}

int main() {
    int sockfd;
    struct sockaddr_in server_addr;

    // Create socket
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("socket creation failed");
        exit(1);
    }

    // Set server address
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    if (inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr) <= 0) {
        perror("Invalid address or address not supported");
        exit(1);
    }

    // Connect to the server
    if (connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("connection failed");
        exit(1);
    }

    printf("Connected to the server at %s:%d\n", SERVER_IP, SERVER_PORT);

    // Main loop to periodically send polling message
    while (1) {
        // Send POLLING message
        send_polling(sockfd);

        // Handle server's response (safe or warning)
        handle_response(sockfd);

        // Sleep for a certain interval before sending next polling request
        sleep(5);  // Poll every 5 seconds
    }

    // Close socket
    close(sockfd);
    return 0;
}
