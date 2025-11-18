
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

// 8081

#define PORT 8081
#define IP "127.0.0.1"
#define BUFFER 1024

void polling(int fd) {
    //client 3. send()
    char message[] = "POLLING";
    send(fd, message, strlen(message), 0);
}

void response(int fd) {
    char buffer[BUFFER];
    //client 4. recv() from server
    int len = recv(fd, buffer, sizeof(buffer) - 1, 0);
    if (len < 0) {
        perror("recv error");
        return;
    }
    buffer[len] = '\0';  // Null-terminate the received string
    printf("%s\n", buffer);
}

int main() {
    int fd;
    struct sockaddr_in server_addr;

    //client 1. socket()
    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket creation failed");
        exit(1);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    if (inet_pton(AF_INET, IP, &server_addr.sin_addr) <= 0) {
        perror("Invalid");
        exit(1);
    }

    //client 2. connect()
    if (connect(fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("connection failed");
        exit(1);
    }

    printf("%s:%d Connected\n", IP, PORT);

    while (1) {
        // POLLING �޼��� ����
        polling(fd);
        // Handle server's response (safe or warning)
        response(fd);
        // ��� ����
        sleep(3);
    }

    close(fd);
    return 0;
}

