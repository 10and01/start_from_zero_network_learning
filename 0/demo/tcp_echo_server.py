"""
TCP 回声服务端 - Python 版

学习目标（与 C 版完全对应）：
1. socket()  创建通信端点
2. bind()    绑定到 IP:端口
3. listen()  开始监听
4. accept()  接受客户端连接
5. recv()    接收数据
6. sendall() 发送数据（确保全部发完）

Python 的 socket API 和 C 几乎同名同义，
但用 with 语句可以自动管理资源，不用手动 close。
"""

import socket

HOST = '127.0.0.1'   # 本地回环地址，和 C 版一致
PORT = 8888          # 监听的端口

# socket.socket(地址族, 套接字类型)
# AF_INET     = IPv4
# SOCK_STREAM = TCP（面向连接的流）
with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as server:
    # bind() 绑定地址。Python 里传元组 (host, port)
    server.bind((HOST, PORT))
    
    # listen(backlog) 开始监听连接请求
    server.listen(1)
    print(f"[Server] Listening on {HOST}:{PORT}...")
    print("[Server] Run 'python tcp_echo_client.py' in another terminal.\n")
    
    # accept() 阻塞等待客户端连接
    # 返回 (新套接字, 客户端地址)
    conn, addr = server.accept()
    
    # with conn: 确保这个客户端连接用完自动关闭
    with conn:
        print(f"[Server] Client connected from {addr}")
        
        while True:
            # recv(bufsize) 接收数据，返回 bytes 对象
            # 返回 b''（空字节）表示客户端已关闭连接
            data = conn.recv(1024)
            if not data:
                print("[Server] Client disconnected.")
                break
            
            text = data.decode('utf-8')
            print(f"[Server] Received ({len(data)} bytes): {text}")
            
            # sendall(data) 发送数据，会自动循环直到全部发送完毕
            # 比 send() 更省心，不用担心一次没发完
            conn.sendall(data)
            print(f"[Server] Echoed back ({len(data)} bytes)\n")

print("[Server] Bye!")
