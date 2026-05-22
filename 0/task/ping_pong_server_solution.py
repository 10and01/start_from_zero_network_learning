"""
任务参考实现：支持多客户端的 Ping-Pong 服务端 (Python 版)

功能：
1. 监听 127.0.0.1:8888
2. 使用 select.select() 同时处理多个客户端
3. ping -> pong
4. quit  -> 断开该客户端
5. shutdown -> 服务端退出
6. 其他 -> Echo: xxx
"""

import socket
import select

HOST = '127.0.0.1'
PORT = 8888

server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
server.bind((HOST, PORT))
server.listen(5)
server.setblocking(False)

inputs = [server]

print(f"[Server] Ping-Pong server started on {HOST}:{PORT}")
print("[Server] Waiting for connections...")

running = True
while running:
    readable, _, _ = select.select(inputs, [], [])
    
    for s in readable:
        if s is server:
            # 新连接
            conn, addr = s.accept()
            conn.setblocking(False)
            inputs.append(conn)
            print(f"[Server] New connection from {addr}")
        else:
            # 客户端数据
            try:
                data = s.recv(1024)
            except Exception:
                # 异常断开
                print(f"[Server] Client {s.getpeername()} disconnected")
                inputs.remove(s)
                s.close()
                continue
            
            if not data:
                # 正常断开
                print(f"[Server] Client disconnected")
                inputs.remove(s)
                s.close()
                continue
            
            msg = data.decode().strip()
            
            if msg == 'ping':
                s.sendall(b'pong')
            elif msg == 'quit':
                print(f"[Server] Client quit")
                inputs.remove(s)
                s.close()
            elif msg == 'shutdown':
                print("[Server] Shutting down...")
                running = False
                break
            else:
                reply = f"Echo: {msg}".encode()
                s.sendall(reply)

# 清理所有套接字
for s in inputs:
    s.close()

print("[Server] Bye!")
