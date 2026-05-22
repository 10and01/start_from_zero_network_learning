/**
 * Unix Domain Socket (UDS) 回声客户端
 * 配套 unix_echo_server.c 使用
 * 
 * 编译：gcc unix_echo_client.c -o unix_echo_client
 * 运行：./unix_echo_client
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
    #include <winsock2.h>
    #include <afunix.h>
    #pragma comment(lib, "ws2_32.lib")
    #define CLOSE_SOCKET closesocket
#else
    #include <sys/socket.h>
    #include <sys/un.h>
    #define CLOSE_SOCKET close
#endif

#define SOCKET_PATH "/tmp/echo.sock"
#define BUFFER_SIZE 1024

int main() {
    int sock_fd;
    struct sockaddr_un server_addr;
    char buffer[BUFFER_SIZE];
    int recv_len;

#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif

    // 1. 创建 UDS 套接字
    sock_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sock_fd < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }

    // 2. 设置服务端地址（文件路径）
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sun_family = AF_UNIX;
    strncpy(server_addr.sun_path, SOCKET_PATH, sizeof(server_addr.sun_path) - 1);

    // 3. 连接
    printf("[UDS Client] Connecting to %s ...\n", SOCKET_PATH);
    if (connect(sock_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect failed (Is the server running?)");
        CLOSE_SOCKET(sock_fd);
        exit(EXIT_FAILURE);
    }
    printf("[UDS Client] Connected! Type messages and press Enter.\n");
    printf("[UDS Client] Type 'quit' to exit.\n\n");

    // 4. 收发循环
    while (1) {
        printf("You> ");
        fflush(stdout);

        if (fgets(buffer, BUFFER_SIZE, stdin) == NULL) {
            break;
        }
        buffer[strcspn(buffer, "\n")] = '\0';

        if (strcmp(buffer, "quit") == 0) {
            printf("[UDS Client] Goodbye!\n");
            break;
        }

        send(sock_fd, buffer, strlen(buffer), 0);

        memset(buffer, 0, BUFFER_SIZE);
        recv_len = recv(sock_fd, buffer, BUFFER_SIZE - 1, 0);
        if (recv_len <= 0) {
            printf("[UDS Client] Server closed.\n");
            break;
        }
        buffer[recv_len] = '\0';
        printf("[UDS Client] Echo: %s\n\n", buffer);
    }

    CLOSE_SOCKET(sock_fd);

#ifdef _WIN32
    WSACleanup();
#endif

    return 0;
}
