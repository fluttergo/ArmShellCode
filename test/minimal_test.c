// 最小测试程序 - 直接输出到stdout
// 编译后可在 /data/local/tmp/ 下执行

// 系统调用号定义
#ifdef ARCH_ARM64
#define SYS_write 64
#define SYS_exit 93
#else
#define SYS_write 4
#define SYS_exit 1
#endif

// 系统调用包装器
static inline long syscall3(long n, long a1, long a2, long a3) {
    long ret;
#ifdef ARCH_ARM64
    register long x8 __asm__("x8") = n;
    register long x0 __asm__("x0") = a1;
    register long x1 __asm__("x1") = a2;
    register long x2 __asm__("x2") = a3;
    __asm__ volatile (
        "svc #0"
        : "=r"(x0)
        : "r"(x8), "r"(x0), "r"(x1), "r"(x2)
        : "memory"
    );
    ret = x0;
#else
    register long r7 __asm__("r7") = n;
    register long r0 __asm__("r0") = a1;
    register long r1 __asm__("r1") = a2;
    register long r2 __asm__("r2") = a3;
    __asm__ volatile (
        "svc #0"
        : "=r"(r0)
        : "r"(r7), "r"(r0), "r"(r1), "r"(r2)
        : "memory"
    );
    ret = r0;
#endif
    return ret;
}

static inline long syscall1(long n, long a1) {
    long ret;
#ifdef ARCH_ARM64
    register long x8 __asm__("x8") = n;
    register long x0 __asm__("x0") = a1;
    __asm__ volatile (
        "svc #0"
        : "=r"(x0)
        : "r"(x8), "r"(x0)
        : "memory"
    );
    ret = x0;
#else
    register long r7 __asm__("r7") = n;
    register long r0 __asm__("r0") = a1;
    __asm__ volatile (
        "svc #0"
        : "=r"(r0)
        : "r"(r7), "r"(r0)
        : "memory"
    );
    ret = r0;
#endif
    return ret;
}

// 字符串长度计算
static int my_strlen(const char *s) {
    int len = 0;
    while (s[len]) len++;
    return len;
}

// memcpy实现（编译器可能需要）
void *memcpy(void *dest, const void *src, unsigned long n) {
    char *d = (char*)dest;
    const char *s = (const char*)src;
    while (n--) *d++ = *s++;
    return dest;
}

// 写入函数
static void my_write(int fd, const char *msg, int len) {
    syscall3(SYS_write, fd, (long)msg, len);
}

// 主函数
int __attribute__((noinline)) shellcode_main(void) {
    // 使用栈上的字符串，避免地址重定位问题
    // 使用 volatile 防止编译器优化到 .rodata
    volatile char msg1[] = "=================================\n";
    volatile char msg2[] = "Minimal Shellcode Test\n";
    volatile char msg3[] = "Hello from Android shellcode!\n";
    volatile char msg4[] = "Architecture: ARM64\n";
    volatile char msg5[] = "Test completed successfully!\n";

    my_write(1, (const char*)msg1, sizeof(msg1) - 1);
    my_write(1, (const char*)msg2, sizeof(msg2) - 1);
    my_write(1, (const char*)msg1, sizeof(msg1) - 1);
    my_write(1, (const char*)msg3, sizeof(msg3) - 1);
    my_write(1, (const char*)msg4, sizeof(msg4) - 1);
    my_write(1, (const char*)msg5, sizeof(msg5) - 1);
    my_write(1, (const char*)msg1, sizeof(msg1) - 1);

    return 0;
}

// 入口点
void __attribute__((naked, noreturn, section(".text._start"))) _start(void) {
#ifdef ARCH_ARM64
    __asm__ volatile (
        "mov x0, sp\n"
        "and x0, x0, #0xFFFFFFFFFFFFFFF0\n"
        "mov sp, x0\n"
        "bl shellcode_main\n"
        "mov x0, #0\n"
        "mov x8, #93\n"  // SYS_exit
        "svc #0\n"
        :
        :
        : "memory"
    );
#else
    __asm__ volatile (
        "bic sp, sp, #7\n"
        "bl shellcode_main\n"
        "mov r0, #0\n"
        "mov r7, #1\n"  // SYS_exit
        "svc #0\n"
        :
        :
        : "memory"
    );
#endif
}
