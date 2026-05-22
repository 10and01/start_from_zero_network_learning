"""
任务：实现一个支持多客户端的 Ping-Pong 服务端 (Python 版)

任务要求（请务必全部实现，否则测试无法通过）：

1. 服务端监听 127.0.0.1:8888
2. 使用 select.select() 同时处理多个客户端连接（不能用多线程/多进程）
3. 收到客户端消息 "ping"，必须回复 "pong"
4. 收到客户端消息 "quit"，断开与该客户端的连接
5. 收到客户端消息 "shutdown"，服务端打印 "[Server] Shutting down..." 后退出
6. 收到任何其他消息，回复 "Echo: " + 原消息

运行命令：python ping_pong_server.py
"""

import socket
import select

HOST = '127.0.0.1'
PORT = 8888

# TODO 1: 创建监听套接字（socket.socket）
# 提示：AF_INET, SOCK_STREAM
server = None  # 请替换为实际代码

# TODO 2: 设置端口复用（可选但建议）
# server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)

# TODO 3: 绑定地址到 127.0.0.1:8888（bind）
# Python 中 bind 的参数是元组 (HOST, PORT)

# TODO 4: 开始监听（listen），backlog 设为 5

# TODO 5: 将服务端设为**非阻塞模式**
# 否则 accept 会卡住，导致 select 失去意义
# server.setblocking(False)

# TODO 6: 创建一个列表 inputs，存放所有需要 select 监视的套接字
# 初始时只有 server 自己

print(f"[Server] Ping-Pong server started on {HOST}:{PORT}")
print("[Server] Waiting for connections...")

while True:
    # TODO 7: 调用 select.select(inputs, [], []) 等待可读事件
    # 返回三个列表：(readable, writable, exceptional)
    # 我们只关心 readable
    
    # TODO 8: 遍历 readable
    # 如果当前套接字是 server 本身：
    #   a) 调用 server.accept() 接收新连接
    #   b) 将新连接 conn 设为非阻塞：conn.setblocking(False)
    #   c) 把 conn 加入 inputs 列表
    #   d) 打印：[Server] New connection from {addr}
    #
    # 如果当前套接字是客户端 conn：
    #   a) 调用 conn.recv(1024) 读取数据
    #   b) 如果没收到数据（返回 b''）：客户端断开
    #        从 inputs 中移除该 conn，调用 conn.close()
    #        打印：[Server] Client disconnected
    #   c) 如果收到数据：
    #        msg = data.decode().strip()  # 去掉首尾空白和换行
    #        判断 msg：
    #        - "ping"     -> conn.sendall(b'pong')
    #        - "quit"     -> 从 inputs 移除，conn.close()
    #        - "shutdown" -> 打印 "[Server] Shutting down..."
    #                         关闭所有套接字（包括 server），break/exit
    #        - 其他       -> conn.sendall(f"Echo: {msg}".encode())
    
    pass  # 删除这行，替换为你的实现
