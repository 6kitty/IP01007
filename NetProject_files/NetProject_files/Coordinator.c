#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/select.h>
#include <time.h>

#define COMMANDER_PORT 8080
#define MONITOR_PORT 8081
#define BUFFER_SIZE 1024

// 초기 보일러 설정
int current_temperature = 25;
int upper_bound = 30;
int lower_bound = -5;

// 보일러 온도 갱신 함수
int refresh_temp(int curr_temp) {
    return curr_temp + rand() % 3 - 1;  // -1, 0, +1 범위 내에서 온도 변화
}

// 소켓 생성 및 연결
int create_server_socket(int port) {
    int sockfd;
    struct sockaddr_in server_addr;

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("socket creation failed");
        exit(1);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        exit(1);
    }

    if (listen(sockfd, 1) < 0) {
        perror("listen failed");
        exit(1);
    }

    return sockfd;
}

// "QUERY" 명령어 처리
void handle_query(int sockfd) {
    char response[BUFFER_SIZE];
    snprintf(response, sizeof(response), "Current temperature: %d°C, Upper bound: %d°C, Lower bound: %d°C",
        current_temperature, upper_bound, lower_bound);
    send(sockfd, response, strlen(response), 0);
}

// "CONFIGURE" 명령어 처리
void handle_configure(int sockfd, const char* config_type, int value) {
    char response[BUFFER_SIZE];

    if (strcmp(config_type, "UPPER_BOUND") == 0) {
        upper_bound = value;
        snprintf(response, sizeof(response), "Upper bound set to: %d°C", upper_bound);
    }
    else if (strcmp(config_type, "LOWER_BOUND") == 0) {
        lower_bound = value;
        snprintf(response, sizeof(response), "Lower bound set to: %d°C", lower_bound);
    }
    else {
        snprintf(response, sizeof(response), "Invalid config type");
    }
    send(sockfd, response, strlen(response), 0);
}

// "POLLING" 명령어 처리
void handle_polling(int sockfd) {
    char response[BUFFER_SIZE];
    if (current_temperature >= lower_bound && current_temperature <= upper_bound) {
        snprintf(response, sizeof(response), "safe");
    }
    else {
        snprintf(response, sizeof(response), "warning");
    }
    send(sockfd, response, strlen(response), 0);
}

int main() {
    int commander_sockfd, monitor_sockfd, max_fd, activity;
    struct sockaddr_in commander_addr, monitor_addr;
    fd_set read_fds;
    char buffer[BUFFER_SIZE];

    // 서버 소켓 생성
    commander_sockfd = create_server_socket(COMMANDER_PORT);
    monitor_sockfd = create_server_socket(MONITOR_PORT);

    // 클라이언트 연결 대기
    printf("Waiting for Commander and Monitor to connect...\n");

    // accept()를 통해 클라이언트 소켓 연결
    int commander_client_sock = accept(commander_sockfd, (struct sockaddr*)&commander_addr, (socklen_t*)&commander_addr);
    if (commander_client_sock < 0) {
        perror("accept failed for commander");
        exit(1);
    }

    int monitor_client_sock = accept(monitor_sockfd, (struct sockaddr*)&monitor_addr, (socklen_t*)&monitor_addr);
    if (monitor_client_sock < 0) {
        perror("accept failed for monitor");
        exit(1);
    }

    printf("Commander and Monitor connected!\n");

    // select를 위한 fd_set 초기화
    FD_ZERO(&read_fds);
    FD_SET(commander_client_sock, &read_fds);
    FD_SET(monitor_client_sock, &read_fds);

    // 최대 fd 값 설정
    max_fd = (commander_client_sock > monitor_client_sock) ? commander_client_sock : monitor_client_sock;

    // 메인 루프
    while (1) {
        fd_set temp_fds = read_fds;
        activity = select(max_fd + 1, &temp_fds, NULL, NULL, NULL);

        if (activity < 0) {
            perror("select error");
            break;
        }

        // Commander로부터 데이터 수신
        if (FD_ISSET(commander_client_sock, &temp_fds)) {
            memset(buffer, 0, sizeof(buffer));
            int len = recv(commander_client_sock, buffer, sizeof(buffer), 0);
            if (len <= 0) {
                if (len == 0) {
                    printf("Commander disconnected\n");
                }
                else {
                    perror("recv error from commander");
                }
                close(commander_client_sock);
                FD_CLR(commander_client_sock, &read_fds);
            }
            else {
                // 명령어 처리
                if (strncmp(buffer, "QUERY", 5) == 0) {
                    handle_query(commander_client_sock);
                }
                else if (strncmp(buffer, "CONFIGURE", 9) == 0) {
                    char config_type[BUFFER_SIZE];
                    int value;
                    sscanf(buffer, "CONFIGURE %s %d", config_type, &value);
                    handle_configure(commander_client_sock, config_type, value);
                }
            }
        }

        // Monitor로부터 데이터 수신
        if (FD_ISSET(monitor_client_sock, &temp_fds)) {
            memset(buffer, 0, sizeof(buffer));
            int len = recv(monitor_client_sock, buffer, sizeof(buffer), 0);
            if (len <= 0) {
                if (len == 0) {
                    printf("Monitor disconnected\n");
                }
                else {
                    perror("recv error from monitor");
                }
                close(monitor_client_sock);
                FD_CLR(monitor_client_sock, &read_fds);
            }
            else {
                // "POLLING" 명령어 처리
                if (strncmp(buffer, "POLLING", 7) == 0) {
                    current_temperature = refresh_temp(current_temperature);  // 온도 갱신
                    handle_polling(monitor_client_sock);
                }
            }
        }

        // 보일러의 현재 온도 갱신
        current_temperature = refresh_temp(current_temperature);
        sleep(1);  // 1초 대기 후 반복
    }

    // 종료 시 소켓 닫기
    close(commander_sockfd);
    close(monitor_sockfd);
    return 0;
}
