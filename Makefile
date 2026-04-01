# Makefile for Snake Game

# 编译器和标志
CC = gcc
CFLAGS = -std=c17 -Wall -Wextra
TARGET = test
SRC = test.c

# 默认目标
all: $(TARGET)

# 编译目标
$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

# 清理目标
clean:
	rm -f $(TARGET)

# 重新编译
rebuild: clean all

# 运行游戏
run: $(TARGET)
	./$(TARGET)

.PHONY: all clean rebuild run