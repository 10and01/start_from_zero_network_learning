# 从 0 开始学网络：Socket 通信入门

> 目标：通过动手编程，理解两个程序如何在一台电脑上"对话"。

## 一、你会学到什么？

完成本项目后，你将真正理解以下概念：

| 概念 | 一句话解释 |
|------|-----------|
| **Socket（套接字）** | 程序与网络之间的"插座"，数据从这里进进出出 |
| **bind** | 服务端声明："我在这个 IP 和端口上营业" |
| **listen** | 服务端声明："我准备好接客了，最多排 5 个号" |
| **accept** | 服务端阻塞等待，直到有客户端敲门 |
| **connect** | 客户端说："我要连到那个 IP:端口" |
| **send / recv** | 发送和接收数据（就像 write / read） |
| **select** | 同时监视多个 Socket，看哪个有数据来了 |

---

## 二、前置准备

### 环境要求

本项目提供 **C 语言** 和 **Python** 两套代码，你可以任选一种完成：

| 语言 | 优点 | 环境要求 |
|------|------|---------|
| **Python** | 代码短、跨平台简单、无需编译 | Python 3 |
| **C** | 贴近操作系统底层、性能高 | `gcc`（Windows 需 MinGW） |

- **Python 3**：用于运行自动测试程序，以及编写 Python 版服务端
- **Windows**：如果用 C，需安装 [MinGW-w64](https://www.mingw-w64.org/) 或 MSYS2
- **Linux / macOS**：自带 `gcc`，无需额外安装

### 验证环境
```bash
python3 --version    # Python 用户必检
# gcc --version      # 选 C 的用户再检
```

---

## 三、Demo：最基础的 TCP 回声服务

在 `demo/` 目录下，我们准备了两套最简单的程序，API 几乎一一对应：

**C 语言版**：
- `tcp_echo_server.c` / `tcp_echo_client.c`

**Python 版**：
- `tcp_echo_server.py` / `tcp_echo_client.py`

---

### 3.1 运行（Python 版 —— 推荐新手）

无需编译，直接运行：

```bash
cd demo

# 终端 A
python tcp_echo_server.py

# 终端 B
python tcp_echo_client.py
```

### 3.2 编译运行（C 版）

```bash
cd demo

# Linux / macOS
gcc tcp_echo_server.c -o tcp_echo_server
gcc tcp_echo_client.c -o tcp_echo_client

# Windows (MinGW)
gcc tcp_echo_server.c -o tcp_echo_server.exe -lws2_32
gcc tcp_echo_client.c -o tcp_echo_client.exe -lws2_32

# 或直接用 Makefile
make
```

> **注意**：Windows 编译 C 需要加 `-lws2_32`，因为 Windows 的 Socket API 在 `winsock2.h` 中，需要链接这个库。Linux/macOS 不需要。

**终端 A：** `./tcp_echo_server`  
**终端 B：** `./tcp_echo_client`

### 3.3 预期输出

以 Python 版为例，服务端会显示：
```
[Server] Listening on 127.0.0.1:8888...
[Server] Run 'python tcp_echo_client.py' in another terminal.

[Server] Client connected from ('127.0.0.1', 54321)
[Server] Received (5 bytes): hello
[Server] Echoed back (5 bytes)
```

客户端会显示：
```
[Client] Connecting to 127.0.0.1:8888...
[Client] Connected! Type messages and press Enter.
You> hello
[Client] Sent (5 bytes): hello
[Client] Echo from server (5 bytes): hello
```

### 3.3 交互体验

在客户端终端输入：
```
You> hello
[Client] Sent (5 bytes): hello
[Client] Echo from server (5 bytes): hello

You> 从0开始学网络
[Client] Sent (15 bytes): 从0开始学网络
[Client] Echo from server (15 bytes): 从0开始学网络
```

同时在服务端终端会看到：
```
[Server] Client connected! fd = 4
[Server] Received (5 bytes): hello
[Server] Echoed back (5 bytes)
[Server] Received (15 bytes): 从0开始学网络
[Server] Echoed back (15 bytes)
```

### 3.4 核心代码流程图解

```
服务端 (Server)                          客户端 (Client)
    |                                         |
    |  socket()   创建套接字                   |  socket()
    |     |                                   |     |
    v     v                                   v     v
    |  bind()     绑定 127.0.0.1:8888         |  (系统自动bind临时端口)
    |     |                                   |     |
    v     v                                   v     v
    |  listen()   开始监听                     |  connect() ───────────┐
    |     |                                   |     |                  |
    v     v                                   v     v                  |
    |  accept() ◄─────────────────────────────┘  三次握手建立连接      |
    |     |                                                            |
    v     v                                   v     v                  |
    |  recv() ◄────────────────────────────────── send()               |
    |  (等待数据)                              |  (发送数据)            |
    |     |                                   |     |                  |
    v     v                                   v     v                  |
    |  send() ─────────────────────────────────► recv()                |
    |  (回显数据)                              |  (收到回显)            |
    |     |                                   |     |                  |
    v     v                                   v     v                  |
    |  close()  ◄──────────────────────────────── close()              |
    |  (四次挥手断开)                          |  (四次挥手断开)        |
```

### 3.5 关键问题思考

1. **为什么服务端需要 bind，客户端不需要？**
   - 服务端是"固定摊位"，必须让所有人知道它在哪里（IP + 端口）。
   - 客户端是"随机访客"，系统会自动分配一个临时端口（通常 > 1024）。

2. **127.0.0.1 是什么？**
   - 本地回环地址（Loopback）。数据不经过网卡，只在操作系统内核里转一圈，所以速度极快，非常适合本机调试。

3. **accept 返回的套接字和 server_fd 有什么区别？**
   - `server_fd` 是"门卫"，一直站在门口等新人。
   - `accept` 返回的 `client_fd` 是"专属客服"，只服务这一个客户。

---

## 四、实战任务：Ping-Pong 多客户端服务

光会回声还不够，我们来做一个稍微复杂的任务，逼你学会 **select 多路复用**。

### 4.1 任务要求

`task/` 目录下提供了两种语言的骨架代码，任选一种完成即可：

- **Python**：`ping_pong_server.py`
- **C**：`ping_pong_server.c`

任务要求（语言无关）：

| 要求 | 说明 |
|------|------|
| 监听地址 | `127.0.0.1:8888` |
| 多客户端 | 必须能同时处理 **至少 3 个客户端**，使用 `select()` 实现（**禁止**多线程/多进程） |
| ping | 收到 `"ping"`，回复 `"pong"` |
| echo | 收到其他任何消息（如 `"hello"`），回复 `"Echo: hello"` |
| quit | 收到 `"quit"`，断开该客户端的连接 |
| shutdown | 收到 `"shutdown"`，服务端打印 `"[Server] Shutting down..."` 后优雅退出 |

### 4.2 为什么必须用 select？

在 Demo 中，服务端一次只能服务一个客户端，因为 `accept` 之后就在 `recv` 里阻塞了，别的客户端连上来只能干等。

`select()` 的妙处在于：**一个线程同时监视多个套接字**，谁有数据来就处理谁，没数据的不会卡住你。

```python
# Python 伪代码思路
import select

inputs = [server_socket]  # 所有需要监视的套接字

readable, _, _ = select.select(inputs, [], [])
for s in readable:
    if s is server_socket:
        conn, addr = s.accept()      # 新客户端敲门了
        inputs.append(conn)          # 加入监视列表
    else:
        data = s.recv(1024)          # 客户端发消息了
        # 处理数据...
```

```c
// C 伪代码思路
fd_set readfds;
FD_ZERO(&readfds);
FD_SET(server_fd, &readfds);
FD_SET(client1_fd, &readfds);

select(max_fd + 1, &readfds, NULL, NULL, NULL);

if (FD_ISSET(server_fd, &readfds)) {
    // 有新客户端敲门了，accept 它
}
if (FD_ISSET(client1_fd, &readfds)) {
    // 客户1发消息了，recv 处理
}
```

### 4.3 提示与建议

**Python 特别提示：**
1. **服务端必须设为非阻塞**：`server.setblocking(False)`，否则 `accept` 会卡住，select 失去意义。
2. **用列表管理客户端**：`inputs = [server]`，新连接来了 `append(conn)`，断开时 `inputs.remove(conn)`。
3. **接收空数据表示断开**：`recv` 返回 `b''`（空字节），说明客户端关闭了连接。

**C 特别提示：**
1. **初始化客户端数组**：用 `int client_sockets[MAX_CLIENTS] = {0}`，`0` 表示空闲槽位。
2. **select 会修改 fd_set**：所以每次 `while` 循环都要重新 `FD_ZERO` + `FD_SET`。
3. **更新 max_fd**：`select` 的第一个参数是"最大文件描述符 + 1"，别忘了把新客户端也算进去。
4. **处理断开**：`recv` 返回 `0` 表示客户端正常关闭，你要 `close` 掉并清空数组槽位。
5. **去掉换行符**：手动测试时 `fgets` 会读入 `\n`，但测试程序发送的数据不含换行。建议用 `strcspn(buffer, "\r\n") = '\0'` 统一处理。

### 4.4 手动测试方法

如果你不想用自动测试脚本，也可以手动验证：

**Python 用户：**
```bash
cd task
python ping_pong_server.py
# 开 3 个终端，运行：
python -c "import socket;s=socket.socket();s.connect(('127.0.0.1',8888));s.sendall(b'ping');print(s.recv(1024))"
```

**C 用户：**
```bash
cd task
gcc ping_pong_server.c -o ping_pong_server -lws2_32
./ping_pong_server
# 开 3 个终端，运行：
nc 127.0.0.1 8888    # Linux/macOS
```

---

## 五、自动测试

我们提供了一个 Python 测试脚本 `task/test.py`，它会**自动检测你的语言**：

1. 如果检测到 `ping_pong_server.py`，直接用 Python 运行
2. 如果检测到 `ping_pong_server.c`，用 `gcc` 编译后再运行
3. 依次测试：基本回声、Ping-Pong、quit、多客户端并发、shutdown
4. 输出分数和评语

### 5.1 运行测试

```bash
cd task
python test.py
```

### 5.2 评分标准

| 测试项 | 分值 | 说明 |
|--------|------|------|
| 启动成功 | 10 分 | Python 直接运行，或 C 通过 gcc 编译 |
| 基本回声 | 20 分 | 发送 `hello`，收到 `Echo: hello` |
| Ping-Pong | 20 分 | 发送 `ping`，收到 `pong` |
| quit | 20 分 | 发送 `quit` 后连接被关闭 |
| 多客户端 | 20 分 | 3 个客户端同时连接并正常收发 |
| shutdown | 10 分 | 发送 `shutdown` 后服务端进程退出 |
| **总分** | **100 分** | |

### 5.3 预期输出示例

```
==================================================
Step 1: 编译服务端代码
==================================================
Running: gcc ping_pong_server.c -o ping_pong_server
编译成功！

  [PASS] 编译成功 (+10分)

==================================================
Step 2: 启动服务端
==================================================
服务端已启动并监听 8888 端口

==================================================
Step 3: 测试基本回声 (Echo)
==================================================
  [PASS] 发送 'hello'，收到 'Echo: hello' (+20分)
  [PASS] 发送 'network'，收到 'Echo: network'

==================================================
Step 4: 测试 Ping-Pong
==================================================
  [PASS] 发送 'ping'，收到 'pong' (+20分)

...（省略）...

==================================================
测试结果
==================================================
得分：100 / 100
评价：优秀！你对 Socket 通信模型已经理解得很到位了。
==================================================
```

---

## 六、常见问题排雷

### Q1: 测试程序说找不到源码
**原因**：`task/` 目录下既没有 `ping_pong_server.py` 也没有 `ping_pong_server.c`。  
**解决**：确认你在 `task/` 目录下运行 `python test.py`，且源码文件名正确。

### Q2: (C 语言) Windows 编译报错 `undefined reference to '__imp_socket'`
**原因**：忘记链接 `ws2_32` 库。  
**解决**：编译命令加上 `-lws2_32`

### Q3: 服务端启动报错 `bind failed: Address already in use`
**原因**：上次运行的服务端进程还没完全释放端口（TIME_WAIT 状态）。  
**解决**：
- 等 30~60 秒再试
- 或者在代码里加 `setsockopt(..., SO_REUSEADDR, ...)`（骨架代码已提示）
- 或者用别的端口

### Q4: 客户端报错 `connect failed: Connection refused`
**原因**：服务端没启动，或者绑定的端口不对。  
**解决**：先确认服务端在运行，且客户端连接的 IP:端口与服务端一致。

### Q5: (Python) select 报错 "ValueError: file descriptor cannot be a negative integer (-1)"
**原因**：你把一个已经 `close` 的 socket 还留在 `inputs` 列表里。  
**解决**：`close()` 之前或之后，务必 `inputs.remove(s)`。

### Q6: (C 语言) select 返回 -1，errno = 9 (EBADF)
**原因**：你把一个已经 `close` 的 fd 又放进了 `fd_set`。  
**解决**：`close` 后立刻把数组里的值置为 `0`，并且下次循环不要 `FD_SET(0, ...)`。

### Q7: 测试程序说我 "quit" 没通过，但手动测试正常
**原因**：测试程序发送的是纯 `quit`，不带换行。Python 的 `.strip()` 可以处理；C 代码里如果用 `fgets` 手动测试会带 `\n`，建议用 `strcspn(buffer, "\r\n") = '\0'` 统一处理。

---

## 七、进阶思考（选做）

1. **把 select 换成 poll / epoll**：在 Linux 上，`epoll` 比 `select` 效率更高，尤其当连接数达到几万时。
2. **实现一个极简的聊天室**：客户端发送的消息，服务端广播给所有其他客户端。
3. **用 Unix Domain Socket 重写**：把 `AF_INET` + `127.0.0.1` 换成 `AF_UNIX` + 文件路径（如 `/tmp/demo.sock`）。UDS 不经过 TCP/IP 协议栈，效率更高，且可以用文件权限控制访问。
4. **加上 TLV 协议**：现在的通信是"裸文本"，如果发二进制数据会出错。试着自己设计一个简单的协议：`[Type:1字节][Length:4字节][Value:变长]`。

---

## 八、附录：Unix Domain Socket 快速参考

如果你是在 Linux/macOS 上学习，UDS 是一个很好的替代方案：

```c
// 服务端
#include <sys/un.h>
struct sockaddr_un addr;
int fd = socket(AF_UNIX, SOCK_STREAM, 0);
addr.sun_family = AF_UNIX;
strcpy(addr.sun_path, "/tmp/echo.sock");
bind(fd, (struct sockaddr *)&addr, sizeof(addr));
listen(fd, 5);
// ... 后续与 TCP 完全相同

// 用完记得 unlink("/tmp/echo.sock");  删除文件
```

Windows 10 1803+ 也支持 AF_UNIX，但普及度不如 TCP，所以本教程以 **TCP 127.0.0.1** 为主。

---

## 九、总结

| 阶段 | 成果 |
|------|------|
| Demo | 理解了 Socket 的创建、bind、listen、accept、connect、send、recv、close 完整生命周期 |
| 任务 | 掌握了 select 多路复用，能写一个支持多客户端的服务端 |
| 测试 | 用自动化脚本验证了自己的实现，知道哪里对了哪里错了 |

> **网络编程没有魔法，只有对操作系统 API 的熟悉。**  
> 当你亲手写出第一个能同时处理 3 个客户端的服务端时，你已经跨过了最难的那道门槛。
