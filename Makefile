# 项目名称
TARGET = reading_machine

# -------------------------- 核心修改：ARM交叉编译工具链 --------------------------
# 1. 指定ARM交叉编译器前缀（根据你的工具链实际名称调整！）
#    常见的前缀：arm-linux-gnueabihf- / arm-none-linux-gnueabi- / aarch64-linux-gnu-
CROSS_COMPILE = arm-buildroot-linux-gnueabihf-
#CROSS_COMPILE = arm-linux-gnueabihf-
# 2. 拼接完整的编译器命令
CC = $(CROSS_COMPILE)gcc
AR = $(CROSS_COMPILE)ar
LD = $(CROSS_COMPILE)ld

# -------------------------- 编译选项 --------------------------
# 编译选项：开启警告、调试信息，指定ARM架构（根据目标板调整，如armv7-a）
CFLAGS = -Wall -g -O0   # 按需调整架构参数
# 链接选项（若需要链接动态库/静态库，可加在这里）
LDFLAGS = -lm -lts -lpthread -lfreetype

# 头文件搜索路径：包含所有子文件夹
INCLUDE_DIRS = -I./disp_device -I./disp_manager -I./user_lib -I./font_manager -I./font_type -I./app -I./unencode_manager -I./unencode_type -I./page -I./input_manager -I./input_device
# 自动搜索所有子文件夹下的.c文件
SRC_DIRS = disp_device disp_manager user_lib font_manager font_type app unencode_manager unencode_type page input_manager input_device
SRCS = $(foreach dir,$(SRC_DIRS),$(wildcard $(dir)/*.c))

# 将.c文件转换为对应的.o文件
OBJS = $(SRCS:.c=.o)

# 默认目标：生成ARM平台可执行文件
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) $(OBJS) -o $@

# 编译规则：用ARM编译器编译每个.c文件
%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDE_DIRS) -c $< -o $@

# 清理编译生成的文件
clean:
	rm -f $(TARGET) $(OBJS)

# 可选：验证编译产物的架构（确认是ARM格式）
check:
	file $(TARGET)
