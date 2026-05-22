/**
 * 任务参考实现：支持多客户端的 Ping-Pong 服务端
 * 
 * 功能：
 * 1. 监听 127.0.0.1:8888
 * 2. 使用 select() 同时处理多个客户端
 * 3. ping -> pong
 * 4. quit  -> 断开该客户端
 * 5. shutdown -> 服务端退出
 * 6. 其他 -> Echo: xxx
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
    #include <winsock2.h>
    #pragma comment(lib, "ws2_32.lib")
    #define CLOSE_SOCKET closesocket
    typedef int socklen_t;
#else
    #include <unistd.h>
    #include <arpa/inet.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <sys/select.h>
    #include <errno.h>
    #define CLOSE_SOCKET close
#endif

#define PORT 8888
#define BUFFER_SIZE 1024
#define MAX_CLIENTS 10

int main() {
    int server_fd, new_fd, max_fd, activity, i, valread;
    int client_sockets[MAX_CLIENTS];
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);
    char buffer[BUFFER_SIZE];
    fd_set readfds;
    int running = 1;

#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif

    // 1. 创建套接字
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }

    // 2. 端口复用
    int opt = 1;
#ifdef _WIN32
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt));
#else
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif

    // 3. 绑定地址
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    server_addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        CLOSE_SOCKET(server_fd);
        exit(EXIT_FAILURE);
    }

    // 4. 监听
    if (listen(server_fd, 5) < 0) {
        perror("listen failed");
        CLOSE_SOCKET(server_fd);
        exit(EXIT_FAILURE);
    }

    // 5. 初始化客户端数组
    for (i = 0; i < MAX_CLIENTS; i++) {
        client_sockets[i] = 0;
    }

    printf("[Server] Ping-Pong server started on 127.0.0.1:%d\n", PORT);
    printf("[Server] Waiting for connections...\n");

    while (running) {
        // 重新构建 fd_set
        FD_ZERO(&readfds);
        FD_SET(server_fd, &readfds);
        max_fd = server_fd;

        for (i = 0; i < MAX_CLIENTS; i++) {
            int sd = client_sockets[i];
            if (sd > 0) {
                FD_SET(sd, &readfds);
            }
            if (sd > max_fd) {
                max_fd = sd;
            }
        }

        // 等待事件
        activity = select(max_fd + 1, &readfds, NULL, NULL, NULL);
        if (activity < 0) {
            perror("select failed");
            break;
        }

        // 新连接
        if (FD_ISSET(server_fd, &readfds)) {
            new_fd = accept(server_fd, (struct sockaddr *)&client_addr, &addr_len);
            if (new_fd < 0) {
                perror("accept failed");
                continue;
            }

            // 寻找空闲槽位
            int added = 0;
            for (i = 0; i < MAX_CLIENTS; i++) {
                if (client_sockets[i] == 0) {
                    client_sockets[i] = new_fd;
                    printf("[Server] New connection, fd = %d\n", new_fd);
                    added = 1;
                    break;
                }
            }
            if (!added) {
                printf("[Server] Too many connections, rejecting fd = %d\n", new_fd);
                CLOSE_SOCKET(new_fd);
            }
        }

        // 检查客户端数据
        for (i = 0; i < MAX_CLIENTS; i++) {
            int sd = client_sockets[i];
            if (sd > 0 && FD_ISSET(sd, &readfds)) {
                valread = recv(sd, buffer, BUFFER_SIZE - 1, 0);
                if (valread <= 0) {
                    printf("[Server] Client fd = %d disconnected\n", sd);
                    CLOSE_SOCKET(sd);
                    client_sockets[i] = 0;
                } else {
                    buffer[valread] = '\0';

                    // 去掉可能的换行符
                    buffer[strcspn(buffer, "\r\n")] = '\0';

                    if (strcmp(buffer, "ping") == 0) {
                        send(sd, "pong", 4, 0);
                    } else if (strcmp(buffer, "quit") == 0) {
                        printf("[Server] Client fd = %d quit\n", sd);
                        CLOSE_SOCKET(sd);
                        client_sockets[i] = 0;
                    } else if (strcmp(buffer, "shutdown") == 0) {
                        printf("[Server] Shutting down...\n");
                        running = 0;
                        break;
                    } else {
                        char reply[BUFFER_SIZE + 10];
                        snprintf(reply, sizeof(reply), "Echo: %s", buffer);
                        send(sd, reply, strlen(reply), 0);
                    }
                }
            }
        }
    }

    // 清理
    for (i = 0; i < MAX_CLIENTS; i++) {
        if (client_sockets[i] > 0) {
            CLOSE_SOCKET(client_sockets[i]);
        }
    }
    CLOSE_SOCKET(server_fd);

#ifdef _WIN32
    WSACleanup();
#endif

    printf("[Server] Bye!\n");
    return 0;
}
