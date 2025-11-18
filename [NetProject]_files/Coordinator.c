
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/select.h>
#include <time.h>

#define COMMANDER_PORT 8080
#define MONITOR_PORT 8081
#define BUFFER 1024

// ¿¿ ¿¿
int curr_temp = 25;
int upper_bnd = 30;
int lower_bnd = -5;

// ¿¿¿ refresh_temp ¿¿
int refresh_temp(int curr_temp) {
    return curr_temp + rand() % 3 - 1;
}


int connect_socket(int port) {
    int listenfd, clientfd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len;

    //tcp server 1. socket()
    listenfd = socket(AF_INET, SOCK_STREAM, 0);
    if (listenfd < 0) {
        perror("socket connection failed");
        exit(1);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    //tcp server 2. bind()
    if (bind(listenfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        exit(1);
    }

    //tcp server 3. listen()
    if (listen(listenfd, 1) < 0) {
        perror("listen failed");
        exit(1);
    }

    //tcp server 4. accept()
    client_len = sizeof(client_addr);
    clientfd = accept(listenfd, (struct sockaddr*)&client_addr, &client_len);   
    if (clientfd < 0) {
        perror("accept filed");
        close(listenfd);
        exit(1);
    }

    close(listenfd);
    return clientfd;
}

// "QUERY"¿ ¿¿¿ ¿
void pkt_query(int fd) {
    char response[BUFFER];
    snprintf(response, sizeof(response), "Current temperature: %d\u00B0C, Upper bound: %d\u00B0C, Lower bound: %d\u00B0C", curr_temp, upper_bnd, lower_bnd);
    send(fd, response, strlen(response), 0);
}

// "CONFIGURE"¿ ¿¿¿ ¿
void pkt_configure(int fd, const char* config_type, int value) {
    char response[BUFFER];

    if (strcmp(config_type, "UPPER_BOUND") == 0) {
        upper_bnd = value;
        snprintf(response, sizeof(response), "Upper bound: %d\u00B0C", upper_bnd);
    }
    else if (strcmp(config_type, "LOWER_BOUND") == 0) {
        lower_bnd = value;
        snprintf(response, sizeof(response), "Lower bound: %d\u00B0C", lower_bnd);
    }
    else {
        snprintf(response, sizeof(response), "Invalid");
    }
    send(fd, response, strlen(response), 0);
}

// "POLLING"¿ ¿¿¿ ¿,
void handle_polling(int fd) {
    char response[BUFFER];
    if (curr_temp >= lower_bnd && curr_temp <= upper_bnd) {
        snprintf(response, sizeof(response), "safe");
    }
    else {
        snprintf(response, sizeof(response), "warning");
    }
    send(fd, response, strlen(response), 0);
}

int main() {
    int commanderfd, monitorfd, maxfd, activity;
    fd_set read_fds;
    char buffer[BUFFER];

    //1. ¿¿ ¿¿¿¿¿¿ return ¿¿
    commanderfd = connect_socket(COMMANDER_PORT);
    monitorfd = connect_socket(MONITOR_PORT);

    printf("connected\n");

    FD_ZERO(&read_fds);
    FD_SET(commanderfd, &read_fds);
    FD_SET(monitorfd, &read_fds);

    //maxfd ¿¿, select ¿¿¿ ¿¿¿ ¿¿¿..
    if (commanderfd > monitorfd) { maxfd = commanderfd; }
    else { maxfd = monitorfd; }

    while (1) {
        //2. while¿¿¿ fd¿ ¿¿ ¿¿ ¿¿(monitor, commander ¿¿)
        fd_set temp_fds = read_fds;
        activity = select(maxfd + 1, &temp_fds, NULL, NULL, NULL);

        if (activity < 0) {
            perror("select error");
            break;
        }

        // Commander ¿¿ ¿¿
        if (FD_ISSET(commanderfd, &temp_fds)) {
            memset(buffer, 0, sizeof(buffer));
            int len = recv(commanderfd, buffer, sizeof(buffer), 0);
            if (len <= 0) {
                if (len == 0) {
                    printf("Commander disconnected\n");
                }
                else {
                    perror("recv error from commander");
                }
                close(commanderfd);
                FD_CLR(commanderfd, &read_fds);
            }
            else {
                if (strncmp(buffer, "QUERY", 5) == 0) {
                    pkt_query(commanderfd);
                }
                else if (strncmp(buffer, "CONFIGURE", 9) == 0) {
                    char config_type[BUFFER];
                    int value;
                    sscanf(buffer, "CONFIGURE %s %d", config_type, &value);
                    pkt_configure(commanderfd, config_type, value);
                }
            }
        }

        // Monitor ¿¿ ¿¿
        if (FD_ISSET(monitorfd, &temp_fds)) {
            memset(buffer, 0, sizeof(buffer));
            int len = recv(monitorfd, buffer, sizeof(buffer), 0);
            if (len <= 0) {
                if (len == 0) {
                    printf("Monitor disconnected\n");
                }
                else {
                    perror("recv error from monitor");
                }
                close(monitorfd);
                FD_CLR(monitorfd, &read_fds);
            }
            else {
                // "POLLING" ¸í·É¾î Ã³¸®
                if (strncmp(buffer, "POLLING", 7) == 0) {
                    curr_temp = refresh_temp(curr_temp);  // ¿Âµµ °»½Å
                    handle_polling(monitorfd);
                }
            }
        }

        // while¿ ¿ ¿¿¿ rand¿ curr_temp ¿¿
        curr_temp = refresh_temp(curr_temp);
        sleep(1);
    }

    close(commanderfd);
    close(monitorfd);
    return 0;
}

