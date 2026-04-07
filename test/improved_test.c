// 纯C实现的最小测试程序
// 通过手动构造字符串避免 .rodata 段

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

// 写入函数
static void my_write(int fd, const char *msg, int len) {
    syscall3(SYS_write, fd, (long)msg, len);
}

// 手动构造字符串到缓冲区（避免编译器优化到 .rodata）
static void build_string(char *buf, const char *template_str, int len) {
    // 这个函数强制编译器在运行时构造字符串
    for (int i = 0; i < len; i++) {
        buf[i] = template_str[i];
    }
}

// 主函数 - 使用宏来内联字符串构造
int __attribute__((noinline, optimize("O0"))) shellcode_main(void) {
    char buffer[256];

    // 分隔线: "=================================\n"
    char *p = buffer;
    for (int i = 0; i < 33; i++) *p++ = '=';
    *p++ = '\n';
    my_write(1, buffer, 34);

    // "Minimal Shellcode Test\n"
    p = buffer;
    *p++ = 'M'; *p++ = 'i'; *p++ = 'n'; *p++ = 'i'; *p++ = 'm'; *p++ = 'a'; *p++ = 'l';
    *p++ = ' ';
    *p++ = 'S'; *p++ = 'h'; *p++ = 'e'; *p++ = 'l'; *p++ = 'l'; *p++ = 'c'; *p++ = 'o'; *p++ = 'd'; *p++ = 'e';
    *p++ = ' ';
    *p++ = 'T'; *p++ = 'e'; *p++ = 's'; *p++ = 't';
    *p++ = '\n';
    my_write(1, buffer, 24);

    // 分隔线
    p = buffer;
    for (int i = 0; i < 33; i++) *p++ = '=';
    *p++ = '\n';
    my_write(1, buffer, 34);

    // "Hello from Android shellcode!\n"
    p = buffer;
    *p++ = 'H'; *p++ = 'e'; *p++ = 'l'; *p++ = 'l'; *p++ = 'o';
    *p++ = ' ';
    *p++ = 'f'; *p++ = 'r'; *p++ = 'o'; *p++ = 'm';
    *p++ = ' ';
    *p++ = 'A'; *p++ = 'n'; *p++ = 'd'; *p++ = 'r'; *p++ = 'o'; *p++ = 'i'; *p++ = 'd';
    *p++ = ' ';
    *p++ = 's'; *p++ = 'h'; *p++ = 'e'; *p++ = 'l'; *p++ = 'l'; *p++ = 'c'; *p++ = 'o'; *p++ = 'd'; *p++ = 'e';
    *p++ = '!';
    *p++ = '\n';
    my_write(1, buffer, 31);

    // "Architecture: ARM64\n"
    p = buffer;
    *p++ = 'A'; *p++ = 'r'; *p++ = 'c'; *p++ = 'h'; *p++ = 'i'; *p++ = 't'; *p++ = 'e'; *p++ = 'c'; *p++ = 't'; *p++ = 'u'; *p++ = 'r'; *p++ = 'e';
    *p++ = ':';
    *p++ = ' ';
    *p++ = 'A'; *p++ = 'R'; *p++ = 'M'; *p++ = '6'; *p++ = '4';
    *p++ = '\n';
    my_write(1, buffer, 21);

    // "Test completed successfully!\n"
    p = buffer;
    *p++ = 'T'; *p++ = 'e'; *p++ = 's'; *p++ = 't';
    *p++ = ' ';
    *p++ = 'c'; *p++ = 'o'; *p++ = 'm'; *p++ = 'p'; *p++ = 'l'; *p++ = 'e'; *p++ = 't'; *p++ = 'e'; *p++ = 'd';
    *p++ = ' ';
    *p++ = 's'; *p++ = 'u'; *p++ = 'c'; *p++ = 'c'; *p++ = 'e'; *p++ = 's'; *p++ = 's'; *p++ = 'f'; *p++ = 'u'; *p++ = 'l'; *p++ = 'l'; *p++ = 'y';
    *p++ = '!';
    *p++ = '\n';
    my_write(1, buffer, 30);

    // 分隔线
    p = buffer;
    for (int i = 0; i < 33; i++) *p++ = '=';
    *p++ = '\n';
    my_write(1, buffer, 34);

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
        "mov x8, #93\n"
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
        "mov r7, #1\n"
        "svc #0\n"
        :
        :
        : "memory"
    );
#endif
}
