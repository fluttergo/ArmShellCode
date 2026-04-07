// shellcode_loader_example.c
// 演示如何使用自动生成的 shellcode_data.h 头文件

#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <string.h>
#include "shellcode_data.h"  // 自动生成的头文件

/**
 * 在可执行内存中加载并执行shellcode
 *
 * @return 0表示成功，-1表示失败
 */
int execute_shellcode() {
    printf("Shellcode大小: %u 字节\n", shellcode_data_size);

    // 分配可执行内存
    void *exec_mem = mmap(NULL, shellcode_data_size,
                         PROT_READ | PROT_WRITE | PROT_EXEC,
                         MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

    if (exec_mem == MAP_FAILED) {
        perror("mmap失败");
        return -1;
    }

    printf("已分配可执行内存: %p\n", exec_mem);

    // 复制shellcode到可执行内存
    memcpy(exec_mem, shellcode_data, shellcode_data_size);
    printf("已复制shellcode到内存\n");

    // 执行shellcode (从偏移0开始，即_start函数)
    printf("开始执行shellcode...\n");
    printf("========================================\n");

    void (*shellcode_func)(void) = (void (*)(void))exec_mem;
    shellcode_func();

    printf("========================================\n");
    printf("Shellcode执行完成\n");

    // 清理内存
    munmap(exec_mem, shellcode_data_size);

    return 0;
}

/**
 * 将shellcode保存到文件
 *
 * @param filename 输出文件名
 * @return 0表示成功，-1表示失败
 */
int save_shellcode_to_file(const char *filename) {
    FILE *file = fopen(filename, "wb");
    if (!file) {
        perror("无法创建文件");
        return -1;
    }

    size_t written = fwrite(shellcode_data, 1, shellcode_data_size, file);
    fclose(file);

    if (written != shellcode_data_size) {
        fprintf(stderr, "写入文件失败\n");
        return -1;
    }

    printf("已保存shellcode到文件: %s (%u 字节)\n", filename, shellcode_data_size);
    return 0;
}

/**
 * 显示shellcode的十六进制内容
 *
 * @param max_bytes 最多显示的字节数（0表示全部显示）
 */
void dump_shellcode(unsigned int max_bytes) {
    unsigned int bytes_to_show = (max_bytes > 0 && max_bytes < shellcode_data_size)
                                  ? max_bytes : shellcode_data_size;

    printf("Shellcode内容 (前%u字节):\n", bytes_to_show);

    for (unsigned int i = 0; i < bytes_to_show; i++) {
        if (i % 16 == 0) {
            printf("%04x: ", i);
        }

        printf("%02x ", shellcode_data[i]);

        if ((i + 1) % 16 == 0) {
            printf("\n");
        }
    }

    if (bytes_to_show % 16 != 0) {
        printf("\n");
    }

    if (bytes_to_show < shellcode_data_size) {
        printf("... (还有 %u 字节)\n", shellcode_data_size - bytes_to_show);
    }
}

int main(int argc, char *argv[]) {
    printf("===========================================\n");
    printf("Shellcode加载器示例\n");
    printf("===========================================\n\n");

    if (argc > 1) {
        if (strcmp(argv[1], "--dump") == 0) {
            // 显示shellcode内容
            dump_shellcode(128);
            return 0;
        } else if (strcmp(argv[1], "--save") == 0) {
            // 保存到文件
            const char *filename = (argc > 2) ? argv[2] : "shellcode_output.bin";
            return save_shellcode_to_file(filename);
        } else if (strcmp(argv[1], "--help") == 0) {
            printf("用法:\n");
            printf("  %s              执行shellcode\n", argv[0]);
            printf("  %s --dump       显示shellcode内容\n", argv[0]);
            printf("  %s --save [文件] 保存shellcode到文件\n", argv[0]);
            printf("  %s --help       显示此帮助信息\n", argv[0]);
            return 0;
        }
    }

    // 默认：执行shellcode
    return execute_shellcode();
}
