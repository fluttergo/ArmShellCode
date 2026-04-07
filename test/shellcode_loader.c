// Android Shellcode 加载器
// 用于在 Android 设备上加载和执行 shellcode.bin 文件

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

/**
 * 从文件加载 shellcode 到内存
 *
 * @param filename shellcode 文件路径
 * @param size 输出参数，返回文件大小
 * @return 成功返回内存指针，失败返回 NULL
 */
void* load_shellcode_from_file(const char *filename, size_t *size) {
    int fd = open(filename, O_RDONLY);
    if (fd < 0) {
        fprintf(stderr, "错误: 无法打开文件 %s: %s\n", filename, strerror(errno));
        return NULL;
    }

    // 获取文件大小
    struct stat st;
    if (fstat(fd, &st) < 0) {
        fprintf(stderr, "错误: 无法获取文件大小: %s\n", strerror(errno));
        close(fd);
        return NULL;
    }

    *size = st.st_size;
    if (*size == 0) {
        fprintf(stderr, "错误: 文件为空\n");
        close(fd);
        return NULL;
    }

    printf("文件大小: %zu 字节\n", *size);

    // 分配可执行内存
    void *exec_mem = mmap(NULL, *size,
                         PROT_READ | PROT_WRITE | PROT_EXEC,
                         MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

    if (exec_mem == MAP_FAILED) {
        fprintf(stderr, "错误: 无法分配可执行内存: %s\n", strerror(errno));
        close(fd);
        return NULL;
    }

    printf("已分配可执行内存: %p\n", exec_mem);

    // 读取文件到内存
    ssize_t bytes_read = read(fd, exec_mem, *size);
    close(fd);

    if (bytes_read != (ssize_t)*size) {
        fprintf(stderr, "错误: 读取文件失败 (读取 %zd/%zu 字节)\n", bytes_read, *size);
        munmap(exec_mem, *size);
        return NULL;
    }

    printf("已加载 shellcode 到内存\n");
    return exec_mem;
}

/**
 * 显示 shellcode 的十六进制内容
 */
void dump_shellcode(const void *data, size_t size, size_t max_bytes) {
    const unsigned char *bytes = (const unsigned char *)data;
    size_t bytes_to_show = (max_bytes > 0 && max_bytes < size) ? max_bytes : size;

    printf("\nShellcode 内容 (前 %zu 字节):\n", bytes_to_show);

    for (size_t i = 0; i < bytes_to_show; i++) {
        if (i % 16 == 0) {
            printf("%04zx: ", i);
        }

        printf("%02x ", bytes[i]);

        if ((i + 1) % 16 == 0) {
            printf("\n");
        }
    }

    if (bytes_to_show % 16 != 0) {
        printf("\n");
    }

    if (bytes_to_show < size) {
        printf("... (还有 %zu 字节)\n", size - bytes_to_show);
    }
    printf("\n");
}

/**
 * 简单的日志回调函数示例
 */
void simple_log_callback(const char *tag, const char *message) {
    printf("[%s] %s\n", tag, message);
}

/**
 * 执行 shellcode（带回调函数）
 */
int execute_shellcode_with_callback(void *exec_mem, size_t size) {
    printf("========================================\n");
    printf("执行 shellcode (带回调函数)...\n");
    printf("========================================\n");

    // shellcode 期望接收一个回调函数指针作为参数
    typedef uintptr_t (*shellcode_func_t)(void* callback);
    shellcode_func_t func = (shellcode_func_t)exec_mem;

    // 调用 shellcode，传入回调函数
    uintptr_t result = func((void*)simple_log_callback);

    printf("========================================\n");
    printf("Shellcode 执行完成，返回值: 0x%lx\n", result);
    printf("========================================\n");

    return 0;
}

/**
 * 执行 shellcode（无参数，用于独立可执行的 shellcode）
 */
int execute_shellcode_standalone(void *exec_mem, size_t size) {
    printf("========================================\n");
    printf("执行 shellcode (独立模式)...\n");
    printf("========================================\n");

    // 独立 shellcode 不需要参数
    typedef void (*shellcode_func_t)(void);
    shellcode_func_t func = (shellcode_func_t)exec_mem;

    // 直接调用
    func();

    printf("========================================\n");
    printf("Shellcode 执行完成\n");
    printf("========================================\n");

    return 0;
}

/**
 * 显示使用帮助
 */
void print_usage(const char *prog_name) {
    printf("用法: %s [选项] <shellcode.bin>\n\n", prog_name);
    printf("选项:\n");
    printf("  --dump [N]      显示 shellcode 内容 (可选：显示前 N 字节)\n");
    printf("  --callback      使用回调函数模式执行 (默认)\n");
    printf("  --standalone    使用独立模式执行 (无参数)\n");
    printf("  --help          显示此帮助信息\n\n");
    printf("示例:\n");
    printf("  %s shellcode.bin                    # 使用回调模式执行\n", prog_name);
    printf("  %s --standalone shellcode.bin       # 使用独立模式执行\n", prog_name);
    printf("  %s --dump 128 shellcode.bin         # 显示前 128 字节\n", prog_name);
}

int main(int argc, char *argv[]) {
    printf("===========================================\n");
    printf("Android Shellcode 加载器\n");
    printf("===========================================\n\n");

    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    // 解析命令行参数
    int dump_mode = 0;
    int standalone_mode = 0;
    size_t dump_bytes = 128;
    const char *filename = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "--dump") == 0) {
            dump_mode = 1;
            // 检查是否指定了字节数
            if (i + 1 < argc && argv[i + 1][0] != '-') {
                dump_bytes = atoi(argv[++i]);
            }
        } else if (strcmp(argv[i], "--standalone") == 0) {
            standalone_mode = 1;
        } else if (strcmp(argv[i], "--callback") == 0) {
            standalone_mode = 0;
        } else if (argv[i][0] != '-') {
            filename = argv[i];
        } else {
            fprintf(stderr, "未知选项: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }

    if (!filename) {
        fprintf(stderr, "错误: 未指定 shellcode 文件\n\n");
        print_usage(argv[0]);
        return 1;
    }

    // 加载 shellcode
    size_t size;
    void *exec_mem = load_shellcode_from_file(filename, &size);
    if (!exec_mem) {
        return 1;
    }

    // 显示模式
    if (dump_mode) {
        dump_shellcode(exec_mem, size, dump_bytes);
    }

    // 执行模式
    int result;
    if (standalone_mode) {
        result = execute_shellcode_standalone(exec_mem, size);
    } else {
        result = execute_shellcode_with_callback(exec_mem, size);
    }

    // 清理内存
    munmap(exec_mem, size);
    printf("\n已释放内存\n");

    return result;
}
