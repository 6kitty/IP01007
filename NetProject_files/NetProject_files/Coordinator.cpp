#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <random>

#define COMMANDER_PORT 8080
#define MONITOR_PORT 8081
#define BUFFER_SIZE 1024
int upperbnd=30;
int lowerbnd=-5;
int currenttem=25;

int refresh_temp(int curr_temp) {
    return curr_temp + rand() % 3 - 1;
}

//내부 온도 측정 func
int measurement() {

}


int create_bound_socket(int port) {
    int sockfd;
    struct sockaddr_in address;

    // 소켓 생성
    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = inet_addr("127.0.0.1"); // 로컬 IP로 제한
    address.sin_port = htons(port);

    // 소켓 바인딩
    if (bind(sockfd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    // 리슨 상태로 변경
    if (listen(sockfd, 1) < 0) { // 각 포트에 1명만 연결 허용
        perror("Listen failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("포트 %d에서 대기 중...\n", port);
    return sockfd;
}

int main() {
    int commander_socket, monitor_socket, new_socket, max_sd, activity, valread;
    int commander_fd = 0, monitor_fd = 0;
    struct sockaddr_in address;
    int addrlen = sizeof(address);
    fd_set readfds;
    char buffer[BUFFER_SIZE];

    // 각 포트에 대해 소켓 생성 및 바인딩
    commander_socket = create_bound_socket(COMMANDER_PORT);
    monitor_socket = create_bound_socket(MONITOR_PORT);

    while (1) {
        // FD 설정 초기화
        FD_ZERO(&readfds);

        // Commander 및 Monitor 소켓 추가
        FD_SET(commander_socket, &readfds);
        FD_SET(monitor_socket, &readfds);
        max_sd = commander_socket > monitor_socket ? commander_socket : monitor_socket;
        if(commander_socket>monitor_socket)
        // Commander 클라이언트 연결 확인
        if (commander_fd > 0) FD_SET(commander_fd, &readfds);
        if (commander_fd > max_sd) max_sd = commander_fd;

        // Monitor 클라이언트 연결 확인
        if (monitor_fd > 0) FD_SET(monitor_fd, &readfds);
        if (monitor_fd > max_sd) max_sd = monitor_fd;

        // I/O 멀티플렉싱
        activity = select(max_sd + 1, &readfds, NULL, NULL, NULL);

        if ((activity < 0) && (errno != EINTR)) {
            printf("select error");
        }

        // 새로운 Commander 연결 요청 수락
        if (FD_ISSET(commander_socket, &readfds)) {
            if ((new_socket = accept(commander_socket, (struct sockaddr*)&address, (socklen_t*)&addrlen)) < 0) {
                perror("Accept failed");
                exit(EXIT_FAILURE);
            }
            printf("Commander 클라이언트가 연결되었습니다.\n");
            commander_fd = new_socket;
        }

        // 새로운 Monitor 연결 요청 수락
        if (FD_ISSET(monitor_socket, &readfds)) {
            if ((new_socket = accept(monitor_socket, (struct sockaddr*)&address, (socklen_t*)&addrlen)) < 0) {
                perror("Accept failed");
                exit(EXIT_FAILURE);
            }
            printf("Monitor 클라이언트가 연결되었습니다.\n");
            monitor_fd = new_socket;
        }

        // Commander 클라이언트에서 데이터 읽기
        if (commander_fd > 0 && FD_ISSET(commander_fd, &readfds)) {
            if ((valread = read(commander_fd, buffer, BUFFER_SIZE)) == 0) {
                printf("Commander 클라이언트가 연결을 종료했습니다.\n");
                close(commander_fd);
                commander_fd = 0;
            }
            else {
                buffer[valread] = '\0';
                printf("Commander: %s\n", buffer);
                send(commander_fd, "Received", strlen("Received"), 0);
            }
        }

        // Monitor 클라이언트에서 데이터 읽기
        if (monitor_fd > 0 && FD_ISSET(monitor_fd, &readfds)) {
            if ((valread = read(monitor_fd, buffer, BUFFER_SIZE)) == 0) {
                printf("Monitor 클라이언트가 연결을 종료했습니다.\n");
                close(monitor_fd);
                monitor_fd = 0;
            }
            else {
                buffer[valread] = '\0';
                printf("Monitor: %s\n", buffer);
                send(monitor_fd, "Received", strlen("Received"), 0);
            }
        }
    }

    close(commander_socket);
    close(monitor_socket);
    return 0;
}
