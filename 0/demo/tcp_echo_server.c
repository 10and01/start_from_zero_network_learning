/**
 * TCP 回声服务端 - 最基础的 Socket 通信示例
 * 
 * 学习目标：
 * 1. socket() 创建一个通信端点（套接字）
 * 2. bind() 将套接字绑定到 IP:端口，让客户端能找到我们
 * 3. listen() 告诉操作系统：我开始监听连接请求了
 * 4. accept() 阻塞等待，直到有客户端连上来
 * 5. recv()/send() 收发数据
 * 6. closesocket()/close() 关闭连接
 * 
 * 编译：gcc tcp_echo_server.c -o tcp_echo_server
 * 运行：./tcp_echo_server
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Windows 和 Linux 的 socket API 略有不同，这里做跨平台兼容
#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")  // Windows 需要链接 ws2_32 库
    #define CLOSE_SOCKET closesocket
#else
    #include <unistd.h>
    #include <arpa/inet.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #define CLOSE_SOCKET close
#endif

#define PORT 8888           // 服务端监听的端口，客户端需要连接这个端口
#define BUFFER_SIZE 1024    // 收发数据的缓冲区大小

int main() {
    int server_fd, client_fd;           // server_fd: 监听用的套接字；client_fd: 与具体客户端通信的套接字
    struct sockaddr_in server_addr;     // 服务端地址结构体（IPv4）
    struct sockaddr_in client_addr;     // 客户端地址结构体，accept 时会填充
    socklen_t client_addr_len = sizeof(client_addr);
    char buffer[BUFFER_SIZE];
    int recv_len;

#ifdef _WIN32
    // Windows 特有的初始化：启动 Winsock 库
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif

    // ============================================================
    // Step 1: 创建套接字（Socket）
    // socket(协议族, 套接字类型, 协议)
    // AF_INET     = IPv4 地址族
    // SOCK_STREAM = 面向连接的流式套接字（TCP）
    // 0           = 让系统根据类型自动选择协议（这里就是 TCP）
    // 返回值：文件描述符（Linux）或句柄（Windows），后续操作都用它
    // ============================================================
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket creation failed");   // perror 会自动打印错误原因
        exit(EXIT_FAILURE);
    }
    printf("[Server] Socket created, fd = %d\n", server_fd);

    // ============================================================
    // 可选：设置地址复用，防止服务端重启时提示 "Address already in use"
    // ============================================================
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt));

    // ============================================================
    // Step 2: 绑定地址（Bind）
    // 将套接字与本机的 IP 和端口关联起来
    // INADDR_ANY 表示绑定到所有本机网卡（0.0.0.0），这里用 127.0.0.1 仅限本机
    // htons() = Host TO Network Short，将本地字节序转网络字节序（大端）
    // ============================================================
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;           // IPv4
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");  // 仅监听本地回环地址
    server_addr.sin_port = htons(PORT);         // 端口号转网络字节序

    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        CLOSE_SOCKET(server_fd);
        exit(EXIT_FAILURE);
    }
    printf("[Server] Bound to 127.0.0.1:%d\n", PORT);

    // ============================================================
    // Step 3: 开始监听（Listen）
    // 将套接字从"主动"转为"被动"，开始接收连接请求
    // 参数 5 是 "backlog"，表示操作系统内核中允许排队等待 accept 的最大连接数
    // ============================================================
    if (listen(server_fd, 5) < 0) {
        perror("listen failed");
        CLOSE_SOCKET(server_fd);
        exit(EXIT_FAILURE);
    }
    printf("[Server] Listening... Waiting for client to connect.\n");
    printf("[Server] You can now run: ./tcp_echo_client\n\n");

    // ============================================================
    // Step 4: 接受连接（Accept）
    // 阻塞等待！直到有客户端发起 connect()
    // 返回一个新的套接字 client_fd，专门用于和该客户端通信
    // server_fd 继续留在原地，等待下一个客户端
    // ============================================================
    client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_addr_len);
    if (client_fd < 0) {
        perror("accept failed");
        CLOSE_SOCKET(server_fd);
        exit(EXIT_FAILURE);
    }
    printf("[Server] Client connected! fd = %d\n", client_fd);

    // ============================================================
    // Step 5: 收发数据（Recv / Send）
    // 这是一个简单的回声循环：收到什么，就发回去什么
    // recv() 返回 0 表示客户端正常关闭了连接
    // recv() 返回 < 0 表示出错
    // ============================================================
    while (1) {
        memset(buffer, 0, BUFFER_SIZE);
        
        // recv(套接字, 缓冲区, 缓冲区大小, 标志位)
        // 默认阻塞：如果没有数据，会在这里等着
        recv_len = recv(client_fd, buffer, BUFFER_SIZE - 1, 0);
        
        if (recv_len < 0) {
            perror("recv failed");
            break;
        }
        if (recv_len == 0) {
            printf("[Server] Client disconnected.\n");
            break;
        }

        buffer[recv_len] = '\0';  // 确保字符串以 null 结尾
        printf("[Server] Received (%d bytes): %s\n", recv_len, buffer);

        // send(套接字, 数据, 数据长度, 标志位)
        // 返回实际发送的字节数
        int sent = send(client_fd, buffer, recv_len, 0);
        if (sent < 0) {
            perror("send failed");
            break;
        }
        printf("[Server] Echoed back (%d bytes)\n", sent);
    }

    // ============================================================
    // Step 6: 关闭连接（Close）
    // 先关闭与客户端的通信套接字，再关闭监听套接字
    // 忘记 close 会导致资源泄漏（文件描述符耗尽）
    // ============================================================
    printf("[Server] Closing connection...\n");
    CLOSE_SOCKET(client_fd);
    CLOSE_SOCKET(server_fd);

#ifdef _WIN32
    WSACleanup();  // Windows 清理 Winsock
#endif

    printf("[Server] Bye!\n");
    return 0;
}
