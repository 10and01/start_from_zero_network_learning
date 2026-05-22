#!/usr/bin/env python3
"""
测试程序：自动验证你的 Ping-Pong 服务端是否正确实现

支持两种语言：
    - Python：自动检测 ping_pong_server.py，直接运行
    - C：自动检测 ping_pong_server.c，用 gcc 编译后运行

用法：
    python test.py
    
评分标准（共 100 分）：
    - 编译/启动成功                  10 分
    - 基本回声（Echo: hello）         20 分
    - Ping-Pong（ping -> pong）       20 分
    - quit 命令断开连接               20 分
    - shutdown 命令关闭服务端          10 分
    - 多客户端并发支持（select）       20 分
"""

import subprocess
import sys
import socket
import time
import os
import signal
import platform

# ========================= 配置 =========================
HOST = "127.0.0.1"
PORT = 8888

# 自动检测源码语言
PY_SOURCE = "ping_pong_server.py"
C_SOURCE = "ping_pong_server.c"
C_BINARY = "ping_pong_server.exe" if platform.system() == "Windows" else "ping_pong_server"

server_proc = None
language = None  # 'python' or 'c'
# ========================================================

SCORE = 0
TOTAL = 100


def log_pass(msg):
    print(f"  [PASS] {msg}")


def log_fail(msg):
    print(f"  [FAIL] {msg}")


def detect_language():
    """检测用户使用的是 Python 还是 C"""
    global language
    if os.path.exists(PY_SOURCE):
        language = 'python'
        print(f"[Info] 检测到 Python 源码: {PY_SOURCE}")
    elif os.path.exists(C_SOURCE):
        language = 'c'
        print(f"[Info] 检测到 C 源码: {C_SOURCE}")
    else:
        print(f"错误：找不到服务端源码。")
        print(f"请确保你在 task/ 目录下，且源码命名为 {PY_SOURCE} 或 {C_SOURCE}")
        sys.exit(1)


def prepare_server():
    """准备服务端：Python 直接运行，C 需要编译"""
    global SCORE
    print("=" * 50)
    print("Step 1: 准备服务端")
    print("=" * 50)

    if language == 'python':
        print(f"Python 源码已就绪，无需编译。\n")
        SCORE += 10
        log_pass("Python 源码检测成功 (+10分)")
        return

    # C 语言：编译
    compile_cmd = ["gcc", C_SOURCE, "-o", C_BINARY]
    if platform.system() == "Windows":
        compile_cmd.append("-lws2_32")

    print(f"Running: {' '.join(compile_cmd)}")
    result = subprocess.run(compile_cmd, capture_output=True, text=True)
    if result.returncode != 0:
        print("编译失败！")
        print("stdout:", result.stdout)
        print("stderr:", result.stderr)
        print("\n得分：0 / 100")
        sys.exit(1)

    print("编译成功！\n")
    SCORE += 10
    log_pass("编译成功 (+10分)")


def get_server_command():
    """获取启动服务端的命令"""
    if language == 'python':
        return [sys.executable, PY_SOURCE]
    else:
        return [f"./{C_BINARY}"]


def start_server():
    """启动服务端子进程"""
    global server_proc
    print("=" * 50)
    print("Step 2: 启动服务端")
    print("=" * 50)

    cmd = get_server_command()
    print(f"Running: {' '.join(cmd)}")

    kwargs = {}
    if platform.system() == "Windows":
        kwargs["creationflags"] = subprocess.CREATE_NEW_PROCESS_GROUP
    else:
        kwargs["preexec_fn"] = os.setsid

    server_proc = subprocess.Popen(
        cmd,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
        **kwargs
    )

    time.sleep(0.5)
    for _ in range(10):
        try:
            s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            s.connect((HOST, PORT))
            s.close()
            print("服务端已启动并监听 8888 端口\n")
            return
        except ConnectionRefusedError:
            time.sleep(0.2)

    print("服务端启动失败或未能监听端口")
    kill_server()
    sys.exit(1)


def kill_server():
    """强制终止服务端进程"""
    global server_proc
    if server_proc is None:
        return
    try:
        if platform.system() == "Windows":
            server_proc.send_signal(signal.CTRL_BREAK_EVENT)
        else:
            os.killpg(os.getpgid(server_proc.pid), signal.SIGTERM)
        server_proc.wait(timeout=1)
    except Exception:
        server_proc.kill()
        server_proc.wait()
    finally:
        server_proc = None


def send_and_receive(sock, msg, timeout=2):
    """通过 socket 发送消息并接收回复"""
    sock.settimeout(timeout)
    sock.sendall(msg.encode())
    data = sock.recv(1024).decode()
    return data


def test_basic_echo():
    """测试基本回声功能"""
    global SCORE
    print("=" * 50)
    print("Step 3: 测试基本回声 (Echo)")
    print("=" * 50)

    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.connect((HOST, PORT))

        reply = send_and_receive(s, "hello")
        if reply == "Echo: hello":
            SCORE += 20
            log_pass("发送 'hello'，收到 'Echo: hello' (+20分)")
        else:
            log_fail(f"发送 'hello'，期望 'Echo: hello'，实际收到 '{reply}'")

        reply = send_and_receive(s, "network")
        if reply == "Echo: network":
            log_pass("发送 'network'，收到 'Echo: network'")
        else:
            log_fail(f"发送 'network'，期望 'Echo: network'，实际收到 '{reply}'")

        s.close()
    except Exception as e:
        log_fail(f"测试异常: {e}")

    print()


def test_ping_pong():
    """测试 ping -> pong"""
    global SCORE
    print("=" * 50)
    print("Step 4: 测试 Ping-Pong")
    print("=" * 50)

    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.connect((HOST, PORT))

        reply = send_and_receive(s, "ping")
        if reply == "pong":
            SCORE += 20
            log_pass("发送 'ping'，收到 'pong' (+20分)")
        else:
            log_fail(f"发送 'ping'，期望 'pong'，实际收到 '{reply}'")

        s.close()
    except Exception as e:
        log_fail(f"测试异常: {e}")

    print()


def test_quit():
    """测试 quit 命令断开连接"""
    global SCORE
    print("=" * 50)
    print("Step 5: 测试 quit 命令")
    print("=" * 50)

    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.connect((HOST, PORT))

        s.sendall(b"quit")
        s.settimeout(2)
        data = s.recv(1024)

        try:
            data2 = s.recv(1024)
            if len(data2) == 0:
                SCORE += 20
                log_pass("发送 'quit' 后连接被服务端正确关闭 (+20分)")
            else:
                log_fail(f"发送 'quit' 后连接未关闭，收到: {data2}")
        except socket.timeout:
            log_fail("发送 'quit' 后连接未在预期时间内关闭")

        s.close()
    except Exception as e:
        log_fail(f"测试异常: {e}")

    print()


def test_multi_client():
    """测试多客户端并发"""
    global SCORE
    print("=" * 50)
    print("Step 6: 测试多客户端并发")
    print("=" * 50)

    clients = []
    try:
        for i in range(3):
            c = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            c.connect((HOST, PORT))
            clients.append(c)

        messages = ["aaa", "bbb", "ccc"]
        expected = ["Echo: aaa", "Echo: bbb", "Echo: ccc"]
        all_pass = True

        for i, c in enumerate(clients):
            c.settimeout(2)
            c.sendall(messages[i].encode())
            reply = c.recv(1024).decode()
            if reply == expected[i]:
                log_pass(f"客户端 {i+1}: {messages[i]} -> {reply}")
            else:
                log_fail(f"客户端 {i+1}: 期望 {expected[i]}，实际 {reply}")
                all_pass = False

        if all_pass:
            SCORE += 20
            log_pass("3 个客户端同时连接并正常收发 (+20分)")

        for c in clients:
            c.close()
    except Exception as e:
        log_fail(f"测试异常: {e}")
        for c in clients:
            try:
                c.close()
            except Exception:
                pass

    print()


def test_shutdown():
    """测试 shutdown 命令关闭服务端"""
    global SCORE
    print("=" * 50)
    print("Step 7: 测试 shutdown 命令")
    print("=" * 50)

    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.connect((HOST, PORT))
        s.sendall(b"shutdown")
        s.close()

        time.sleep(0.5)
        try:
            ret = server_proc.wait(timeout=2)
            if ret is not None:
                SCORE += 10
                log_pass("发送 'shutdown' 后服务端进程正常退出 (+10分)")
            else:
                log_fail("服务端未退出")
                kill_server()
        except subprocess.TimeoutExpired:
            log_fail("服务端未在预期时间内退出")
            kill_server()
    except Exception as e:
        log_fail(f"测试异常: {e}")
        kill_server()

    print()


def show_result():
    """显示最终成绩"""
    print("=" * 50)
    print("测试结果")
    print("=" * 50)
    print(f"得分：{SCORE} / {TOTAL}")
    if SCORE >= 90:
        print("评价：优秀！你对 Socket 通信模型已经理解得很到位了。")
    elif SCORE >= 70:
        print("评价：良好！大部分功能已实现，再检查一下边界情况。")
    elif SCORE >= 50:
        print("评价：及格！核心功能有了，但还有明显的问题需要修复。")
    else:
        print("评价：继续加油！建议再仔细阅读 demo 中的注释，理解 bind/listen/accept/select 的用法。")
    print("=" * 50)


def main():
    detect_language()
    prepare_server()
    start_server()

    test_basic_echo()
    test_ping_pong()
    test_quit()
    test_multi_client()
    test_shutdown()

    show_result()


if __name__ == "__main__":
    main()
