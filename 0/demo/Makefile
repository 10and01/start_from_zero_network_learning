# 简易 Makefile：一键编译 demo 程序
# 用法：
#   make          编译所有程序
#   make server   只编译服务端
#   make client   只编译客户端
#   make clean    删除编译产物

CC = gcc
CFLAGS = -Wall -g

# Windows (MinGW) 需要链接 ws2_32 库；Linux/macOS 不需要
ifeq ($(OS),Windows_NT)
    LDFLAGS = -lws2_32
    EXE = .exe
else
    LDFLAGS =
    EXE =
endif

TARGETS = tcp_echo_server$(EXE) tcp_echo_client$(EXE) unix_echo_server$(EXE) unix_echo_client$(EXE)

all: $(TARGETS)

tcp_echo_server$(EXE): tcp_echo_server.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

tcp_echo_client$(EXE): tcp_echo_client.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

unix_echo_server$(EXE): unix_echo_server.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

unix_echo_client$(EXE): unix_echo_client.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

clean:
	rm -f $(TARGETS)

.PHONY: all clean
