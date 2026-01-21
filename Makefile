# 增强版Makefile
CC = gcc
CFLAGS = -I./include -Wall -Wextra -MMD -MP -O2
LDFLAGS = -lm

SRC_DIR = src
BUILD_DIR = build
OBJ_DIR = $(BUILD_DIR)/src
TARGET = $(BUILD_DIR)/myapp

# 递归查找所有子目录中的.c文件
SRCS = $(shell find $(SRC_DIR) -name '*.c')
OBJS = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRCS))
DEPS = $(OBJS:.o=.d)

# 根据源文件目录结构创建对应的目标目录
DIRS = $(sort $(dir $(OBJS)))

all: $(TARGET)

# 创建所有需要的目录
$(shell mkdir -p $(DIRS) $(BUILD_DIR))

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

-include $(DEPS)

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean