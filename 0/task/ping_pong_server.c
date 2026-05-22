/**
 * 任务：实现一个支持多客户端的 Ping-Pong 服务端
 * 
 * 任务要求（请务必全部实现，否则测试无法通过）：
 * 
 * 1. 服务端监听 127.0.0.1:8888
 * 2. 使用 select() 同时处理多个客户端连接（不能使用多线程/多进程）
 * 3. 收到客户端消息 "ping"，必须回复 "pong"（不含引号，不含换行）
 * 4. 收到客户端消息 "quit"，断开与该客户端的连接
 * 5. 收到客户端消息 "shutdown"，服务端打印 "[Server] Shutting down..." 后退出
 * 6. 收到任何其他消息，回复 "Echo: " + 原消息（例如收到 "hello" 回复 "Echo: hello"）
 * 
 * 编译命令：gcc ping_pong_server.c -o ping_pong_server
 * （Windows MinGW 用户请加上 -lws2_32）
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

#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif

    // TODO 1: 创建监听套接字（socket）
    // 提示：AF_INET, SOCK_STREAM, 0
    // 创建失败时打印 "socket creation failed" 并退出
    server_fd = -1;  // 请替换为实际代码

    // TODO 2: 设置端口复用（可选但建议）
    // int opt = 1;
    // setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, ...)

    // TODO 3: 绑定地址到 127.0.0.1:8888（bind）
    // 绑定失败时打印 "bind failed" 并退出

    // TODO 4: 开始监听（listen），backlog 设为 5
    // 监听失败时打印 "listen failed" 并退出

    // TODO 5: 初始化客户端套接字数组，全部置为 0（表示空闲）
    // 这是一个技巧：用 0 表示该槽位没有客户端

    printf("[Server] Ping-Pong server started on 127.0.0.1:%d\n", PORT);
    printf("[Server] Waiting for connections...\n");

    while (1) {
        // TODO 6: 每次循环都要重新构建 fd_set
        // select() 会修改 fd_set，所以必须在循环内用 FD_ZERO 清空，
        // 然后用 FD_SET 把 server_fd 和所有有效的 client_sockets[] 加进去
        // 同时更新 max_fd 为当前最大的文件描述符 + 1

        // TODO 7: 调用 select() 等待可读事件
        // select(max_fd, &readfds, NULL, NULL, NULL)
        // 返回值 < 0 表示出错，可以 break 退出

        // TODO 8: 如果 server_fd 在 readfds 中，说明有新连接
        // 调用 accept() 接收新连接
        // 将新连接的 fd 存入 client_sockets[] 的第一个空闲槽位
        // 如果满了，直接 CLOSE_SOCKET(new_fd)
        // 打印：[Server] New connection, fd = X

        // TODO 9: 遍历所有 client_sockets[]
        // 如果某个客户端在 readfds 中，说明有数据到达：
        //   a) recv() 读取数据到 buffer
        //   b) 如果 recv <= 0：客户端断开或出错
        //        打印：[Server] Client fd = X disconnected
        //        CLOSE_SOCKET 该 fd，client_sockets[i] = 0
        //   c) 如果 recv > 0：buffer[valread] = '\0'
        //        判断消息内容：
        //        - "ping" -> send "pong"
        //        - "quit" -> CLOSE_SOCKET, client_sockets[i] = 0, 打印 disconnected
        //        - "shutdown" -> 打印 "[Server] Shutting down..."，跳到清理逻辑
        //        - 其他   -> send "Echo: " + buffer
        //
        // 注意：strcmp 比较前建议去掉换行符，但测试程序发送的数据不含 '\n'
    }

    // TODO 10: 清理资源
    // 关闭所有 client_sockets[] 中非 0 的 fd
    // 关闭 server_fd
    // Windows 下 WSACleanup()
    // printf("[Server] Bye!\n")

    return 0;
}
