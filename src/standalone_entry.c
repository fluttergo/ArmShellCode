#include "logger.h"

// 前向声明新的模块化主函数
uintptr_t shellcode_main_refactored();

/**
 * @brief 独立可执行版本的入口点
 *
 * 这个版本可以直接在 Android shell 中执行，不需要外部回调函数
 */
void __attribute__((naked, noreturn, section(".text._start"))) _start(void) {
#ifdef ARCH_ARM64
    __asm__ volatile (
        // 对齐栈
        "mov x0, sp\n"
        "and x0, x0, #0xFFFFFFFFFFFFFFF0\n"
        "mov sp, x0\n"

        // 设置 x0 为 NULL（没有回调函数）
        "mov x0, #0\n"

        // 调用主函数
        "bl shellcode_main_refactored\n"

        // 退出程序
        "mov x8, #93\n"  // SYS_exit
        "svc #0\n"
        :
        :
        : "memory"
    );
#elif defined(ARCH_ARM32)
    __asm__ volatile (
        // 对齐栈
        "bic sp, sp, #7\n"

        // 设置 r0 为 NULL（没有回调函数）
        "mov r0, #0\n"

        // 调用主函数
        "bl shellcode_main_refactored\n"

        // 退出程序
        "mov r7, #1\n"   // SYS_exit
        "svc #0\n"
        :
        :
        : "memory"
    );
#endif
}
