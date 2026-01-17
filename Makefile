# 定义编译器
CC = gcc
# 定义编译选项：-Wall 显示所有警告，-g 生成调试信息
CFLAGS = -Wall -g
# 定义链接选项：-lm 数学库
LDFLAGS = -lm

# 最终生成的目标程序名
TARGET = word_app
# 所有的源文件
SRCS = pblf.c

# 默认规则：输入 make 就会执行这里
all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

# 清理规则：输入 make clean 就会删除生成的文件
clean:
	rm -f $(TARGET)