// 超级简单的测试程序 - 只输出一个字符
// 避免所有复杂的字符串和地址问题

#ifdef ARCH_ARM64
#define SYS_write 64
#define SYS_exit 93
#else
#define SYS_write 4
#define SYS_exit 1
#endif

// 这是 GCC 扩展语法，声明了程序的入口函数 _start。逐部分解释：
//
// _start(void)
// Linux 程序的真正入口点（不是 main）。链接器默认寻找 _start 作为程序起始地址。不接受任何参数。
//
// __attribute__((...)) — GCC 函数属性
// 括号内有三个属性，用逗号分隔：
//
// 属性	作用
// naked	编译器不生成函数序言/尾声代码（不自动保存/恢复寄存器、不分配栈帧）。函数体完全由你自己的内联汇编控制。对 shellcode 至关重要，否则编译器插入的额外指令会破坏 shellcode 的布局。
// noreturn	告诉编译器这个函数永远不会返回（因为最后调了 sys_exit）。编译器可以据此优化，且不会警告"函数没有 return 语句"。
// section(".text._start")	将这个函数放入名为 .text._start 的段中，而不是默认的 .text 段。这样在链接时可以通过链接脚本精确控制这段代码的位置，确保 _start 被放在 shellcode 的最开头。
// void
// 返回类型为 void，配合 noreturn — 函数不返回任何值，也永远不会执行到返回。

// 入口点 -
void __attribute__((naked, noreturn, section(".text._start"))) _start(void) {
#ifdef ARCH_ARM64

    // position-independent shellcode：不依赖任何外部符号或固定地址，
    // 字符串直接用立即数在栈上构造，
    // 通过 svc #0 发起 Linux 系统调用完成输出和退出。
    // 整个流程：对齐栈 → 栈上拼字符串 → write(1, buf, 22) → exit(0)。

    __asm__ volatile (
        // 对齐栈
        "mov x0, sp\n"
        "and x0, x0, #0xFFFFFFFFFFFFFFF0\n"  // 低 4 位清零 → 16 字节对齐
        "mov sp, x0\n"

        // 在栈上构造字符串 "Hello from shellcode!\n"
        // 避免shellcode 中引用数据段地址（shellcode 通常无法依赖固定地址）。
        "sub sp, sp, #32\n" //分配 32 字节栈空间后

        // 写入字符串到栈 (使用立即数)
        // "Hello fr"
        "movz x8, #0x6548\n"           // "He"
        "movk x8, #0x6c6c, lsl #16\n"  // "ll"
        "movk x8, #0x206f, lsl #32\n"  // "o "
        "movk x8, #0x7266, lsl #48\n"  // "fr"
        "str x8, [sp]\n"

        // "om shell"
        "movz x8, #0x6d6f\n"           // "om"
        "movk x8, #0x7320, lsl #16\n"  // "s "
        "movk x8, #0x6568, lsl #32\n"  // "he"
        "movk x8, #0x6c6c, lsl #48\n"  // "ll"
        "str x8, [sp, #8]\n"
        // "code!\n"
        "movz x8, #0x6f63\n"           // "co"
        "movk x8, #0x6564, lsl #16\n"  // "de"
        "movk x8, #0x0a21, lsl #32\n"  // "!\n"
        "str x8, [sp, #16]\n" //再 str 写入栈

        // sys_write(1, sp, 22)
        "mov x0, #1\n"          // fd = 1 (stdout)
        "mov x1, sp\n"          // buf = 栈上的字符串
        "mov x2, #22\n"         // count = 22 字节
        "mov x8, #64\n"         // SYS_write syscall 号 64 = SYS_write (ARM64 Linux)
        "svc #0\n"              // 触发系统调用

        // sys_exit(0)
        "mov x0, #0\n"          // exit_code = 0
        "mov x8, #93\n"         // syscall 号 93 = SYS_exit (ARM64 Linux)
        "svc #0\n"              // 触发系统调用
        :                       // 输出操作数 — 这里为空，表示没有输出
        :                       // 输入操作数 — 这里为空，表示没有输入
        : "memory"              // clobber list（破坏列表） 充当一个编译器内存屏障
    );
#else
    __asm__ volatile (
        // ARM32版本
        "bic sp, sp, #7\n"

        // 在栈上构造字符串
        "sub sp, sp, #32\n"

        // 写入 "Hello from shellcode!\n"
        "movw r4, #0x6548\n"      // "He"
        "movt r4, #0x6c6c\n"      // "ll"
        "str r4, [sp]\n"

        "movw r4, #0x206f\n"      // "o "
        "movt r4, #0x7266\n"      // "fr"
        "str r4, [sp, #4]\n"

        "movw r4, #0x6d6f\n"      // "om"
        "movt r4, #0x7320\n"      // "s "
        "str r4, [sp, #8]\n"

        "movw r4, #0x6568\n"      // "he"
        "movt r4, #0x6c6c\n"      // "ll"
        "str r4, [sp, #12]\n"

        "movw r4, #0x6f63\n"      // "co"
        "movt r4, #0x6564\n"      // "de"
        "str r4, [sp, #16]\n"

        "movw r4, #0x0a21\n"      // "!\n"
        "str r4, [sp, #20]\n"

        // sys_write(1, sp, 22)
        "mov r0, #1\n"
        "mov r1, sp\n"
        "mov r2, #22\n"
        "mov r7, #4\n"            // SYS_write
        "svc #0\n"

        // sys_exit(0)
        "mov r0, #0\n"
        "mov r7, #1\n"            // SYS_exit
        "svc #0\n"
        :
        :
        : "memory"
    );
#endif
}
