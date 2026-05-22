/**
 * TCP 回声客户端 - 与 tcp_echo_server.c 配套使用
 * 
 * 学习目标：
 * 1. socket() 创建套接字（和服务端一样）
 * 2. connect() 向服务端发起连接请求
 * 3. send() / recv() 收发数据
 * 4. 注意：客户端不需要 bind()，系统会自动分配一个临时端口
 * 
 * 编译：gcc tcp_echo_client.c -o tcp_echo_client
 * 运行：./tcp_echo_client
 * （注意：需要先启动服务端！）
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
    #define CLOSE_SOCKET closesocket
#else
    #include <unistd.h>
    #include <arpa/inet.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #define CLOSE_SOCKET close
#endif

#define PORT 8888
#define BUFFER_SIZE 1024

int main() {
    int sock_fd;
    struct sockaddr_in server_addr;
    char buffer[BUFFER_SIZE];
    int recv_len;

#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif

    // ============================================================
    // Step 1: 创建套接字
    // 客户端和服务端创建套接字的 API 完全一样
    // ============================================================
    sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }
    printf("[Client] Socket created, fd = %d\n", sock_fd);

    // ============================================================
    // Step 2: 设置服务端地址
    // 客户端不需要 bind()！只需要知道服务端在哪里
    // inet_addr() 将点分十进制字符串转为网络字节序的 32 位整数
    // ============================================================
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");  // 服务端在本机
    server_addr.sin_port = htons(PORT);                     // 服务端端口

    // ============================================================
    // Step 3: 发起连接（Connect）
    // 这是客户端最关键的一步：向服务端的三次握手从这里开始
    // connect() 是阻塞的，成功返回 0，失败返回 -1
    // 如果服务端没启动，这里会报错：Connection refused
    // ============================================================
    printf("[Client] Connecting to 127.0.0.1:%d ...\n", PORT);
    if (connect(sock_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect failed (Is the server running?)");
        CLOSE_SOCKET(sock_fd);
        exit(EXIT_FAILURE);
    }
    printf("[Client] Connected! Type messages and press Enter.\n");
    printf("[Client] Type 'quit' to exit.\n\n");

    // ============================================================
    // Step 4: 收发循环
    // 从标准输入读取用户输入 -> send 给服务端 -> recv 回显 -> 打印
    // ============================================================
    while (1) {
        printf("You> ");
        fflush(stdout);

        // 从键盘读取一行输入
        if (fgets(buffer, BUFFER_SIZE, stdin) == NULL) {
            break;
        }

        // 去掉末尾的换行符，方便判断 "quit"
        buffer[strcspn(buffer, "\n")] = '\0';

        // 输入 quit 则退出
        if (strcmp(buffer, "quit") == 0) {
            printf("[Client] Goodbye!\n");
            break;
        }

        // 发送给服务端
        // strlen(buffer) 只发送实际字符，不发送结尾的 '\0'（协议约定）
        int sent = send(sock_fd, buffer, strlen(buffer), 0);
        if (sent < 0) {
            perror("send failed");
            break;
        }
        printf("[Client] Sent (%d bytes): %s\n", sent, buffer);

        // 接收服务端回显
        memset(buffer, 0, BUFFER_SIZE);
        recv_len = recv(sock_fd, buffer, BUFFER_SIZE - 1, 0);
        if (recv_len < 0) {
            perror("recv failed");
            break;
        }
        if (recv_len == 0) {
            printf("[Client] Server closed the connection.\n");
            break;
        }

        buffer[recv_len] = '\0';
        printf("[Client] Echo from server (%d bytes): %s\n\n", recv_len, buffer);
    }

    // ============================================================
    // Step 5: 关闭套接字
    // 关闭后，TCP 会经历四次挥手，优雅断开连接
    // ============================================================
    CLOSE_SOCKET(sock_fd);

#ifdef _WIN32
    WSACleanup();
#endif

    return 0;
}
