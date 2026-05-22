"""
TCP 回声客户端 - Python 版
配套 tcp_echo_server.py 使用
"""

import socket

HOST = '127.0.0.1'
PORT = 8888

with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as sock:
    print(f"[Client] Connecting to {HOST}:{PORT}...")
    
    # connect(address) 发起连接
    sock.connect((HOST, PORT))
    print("[Client] Connected! Type messages and press Enter.")
    print("[Client] Type 'quit' to exit.\n")
    
    while True:
        msg = input("You> ")
        
        if msg == 'quit':
            print("[Client] Goodbye!")
            break
        
        # str.encode() 把字符串转成 bytes 才能发送
        sock.sendall(msg.encode('utf-8'))
        print(f"[Client] Sent ({len(msg)} bytes): {msg}")
        
        # 接收回显
        data = sock.recv(1024)
        if not data:
            print("[Client] Server closed the connection.")
            break
        
        print(f"[Client] Echo from server ({len(data)} bytes): {data.decode('utf-8')}\n")
