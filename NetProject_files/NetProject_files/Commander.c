#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

// 8080

#define SERVER_PORT 8080
#define SERVER_IP "127.0.0.1"
#define BUFFER_SIZE 1024

void send_query(int sockfd) {
    char message[] = "QUERY";
    send(sockfd, message, strlen(message), 0);
}

void send_configure(int sockfd, const char* config_type, int value) {
    char message[BUFFER_SIZE];
    snprintf(message, sizeof(message), "CONFIGURE %s %d", config_type, value);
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
    printf("Server response: %s\n", buffer);
}

int main() {
    int sockfd;
    struct sockaddr_in server_addr;
    char command[BUFFER_SIZE];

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

    // Main loop to accept user commands
    while (1) {
        printf("Enter command (QUERY / CONFIGURE UPPER_BOUND <value> / CONFIGURE LOWER_BOUND <value>): ");
        fgets(command, sizeof(command), stdin);

        // Remove trailing newline character
        command[strcspn(command, "\n")] = '\0';

        if (strncmp(command, "QUERY", 5) == 0) {
            send_query(sockfd);
            handle_response(sockfd);
        }
        else if (strncmp(command, "CONFIGURE UPPER_BOUND", 20) == 0) {
            int value = atoi(command + 21);  // Get the value after "CONFIGURE UPPER_BOUND "
            send_configure(sockfd, "UPPER_BOUND", value);
            handle_response(sockfd);
        }
        else if (strncmp(command, "CONFIGURE LOWER_BOUND", 20) == 0) {
            int value = atoi(command + 21);  // Get the value after "CONFIGURE LOWER_BOUND "
            send_configure(sockfd, "LOWER_BOUND", value);
            handle_response(sockfd);
        }
        else {
            printf("Invalid command.\n");
        }
    }

    // Close socket
    close(sockfd);
    return 0;
}
