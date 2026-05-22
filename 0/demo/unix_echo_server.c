/**
 * Unix Domain Socket (UDS) 回声服务端
 * 
 * UDS 与 TCP 的区别：
 * 1. 不使用 IP:端口，而是使用文件系统路径（如 /tmp/echo.sock）
 * 2. 通信只经过操作系统内核，不经过网卡，速度更快
 * 3. 可以用文件权限（chmod）控制谁能连接
 * 
 * 适用系统：Linux、macOS、Windows 10 版本 1803+
 * 编译：gcc unix_echo_server.c -o unix_echo_server
 * 运行：./unix_echo_server
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// Windows 10 1803+ 开始支持 AF_UNIX，但普及度不如 Linux/macOS
// 如果在 Windows 下编译失败，请改用 tcp_echo_server.c
#ifdef _WIN32
    #include <winsock2.h>
    #include <afunix.h>
    #pragma comment(lib, "ws2_32.lib")
    #define CLOSE_SOCKET closesocket
    #define UNLINK _unlink
#else
    #include <sys/socket.h>
    #include <sys/un.h>
    #define CLOSE_SOCKET close
    #define UNLINK unlink
#endif

#define SOCKET_PATH "/tmp/echo.sock"   // UDS 的"地址"是一个文件路径
#define BUFFER_SIZE 1024

int main() {
    int server_fd, client_fd;
    struct sockaddr_un server_addr;
    char buffer[BUFFER_SIZE];
    int recv_len;

#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif

    // 如果上次运行后 socket 文件没删掉，先删掉，否则 bind 会失败
    UNLINK(SOCKET_PATH);

    // 1. 创建 UDS 套接字
    // AF_UNIX（或 AF_LOCAL）表示本地进程间通信
    server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }

    // 2. 绑定到文件路径
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sun_family = AF_UNIX;
    strncpy(server_addr.sun_path, SOCKET_PATH, sizeof(server_addr.sun_path) - 1);

    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        CLOSE_SOCKET(server_fd);
        exit(EXIT_FAILURE);
    }
    printf("[UDS Server] Bound to %s\n", SOCKET_PATH);

    // 3. 监听
    if (listen(server_fd, 5) < 0) {
        perror("listen failed");
        CLOSE_SOCKET(server_fd);
        UNLINK(SOCKET_PATH);
        exit(EXIT_FAILURE);
    }
    printf("[UDS Server] Listening... Run ./unix_echo_client to connect.\n");

    // 4. 接受连接（和 TCP 完全一致）
    client_fd = accept(server_fd, NULL, NULL);
    if (client_fd < 0) {
        perror("accept failed");
        CLOSE_SOCKET(server_fd);
        UNLINK(SOCKET_PATH);
        exit(EXIT_FAILURE);
    }
    printf("[UDS Server] Client connected!\n");

    // 5. 回声循环
    while (1) {
        memset(buffer, 0, BUFFER_SIZE);
        recv_len = recv(client_fd, buffer, BUFFER_SIZE - 1, 0);
        if (recv_len <= 0) {
            printf("[UDS Server] Client disconnected.\n");
            break;
        }
        buffer[recv_len] = '\0';
        printf("[UDS Server] Received: %s\n", buffer);
        send(client_fd, buffer, recv_len, 0);
    }

    // 6. 清理
    CLOSE_SOCKET(client_fd);
    CLOSE_SOCKET(server_fd);
    UNLINK(SOCKET_PATH);  // 重要：删除 socket 文件

#ifdef _WIN32
    WSACleanup();
#endif

    printf("[UDS Server] Bye!\n");
    return 0;
}
