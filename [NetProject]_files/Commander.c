
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

// 8080

#define PORT 8080
#define IP "127.0.0.1"
#define BUFFER 1024

void query(int fd) {
    //client 3. send()
    char message[] = "QUERY";
    send(fd, message, strlen(message), 0);
}

void configure(int fd, const char* config, int value) {
    char message[BUFFER];
    snprintf(message, sizeof(message), "CONFIGURE %s %d", config, value);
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
    buffer[len] = '\0';
    printf("%s\n", buffer);
}

int main() {
    int fd;
    struct sockaddr_in server_addr;
    char command[BUFFER];

    //client 1. socket()
    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket creation failed");
        exit(1);
    }

    // Set server address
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
        printf("SWUmart Home >> ");
        fgets(command, sizeof(command), stdin);

        // ���๮�� ����
        for (int i = 0; command[i] != '\0'; i++) {
            if (command[i] == '\n') {
                command[i] = '\0';
                break;
            }
        }

        //��ūȭ
        int index = 0;
        char* token = strtok(command, " ");
        char* parcommand[3];
        int set = 0;
        while (token != NULL) {
            parcommand[index++] = token;
            token = strtok(NULL, " ");
        }
        // ���� ��ȯ
        if (parcommand[2] != NULL) { set = atoi(parcommand[2]); }

        if (strcmp(parcommand[0], "QUERY") == 0) {
            query(fd);
            response(fd);
        }
        else if (strcmp(parcommand[0], "CONFIGURE") == 0) {
            configure(fd, parcommand[1], set);
            response(fd);
        }
        else {
            printf("Invalid command.\n");
        }
    }

    close(fd);
    return 0;
}

