// 纯C实现 - 使用字符码避免 .rodata 段
// 所有字符串通过字符码数组在运行时构造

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

// 构造字符串的辅助函数 - 使用字符码数组
static void make_separator(char *buf) {
    // "=================================\n"
    const unsigned char codes[] = {61,61,61,61,61,61,61,61,61,61,61,61,61,61,61,61,61,61,61,61,61,61,61,61,61,61,61,61,61,61,61,61,61,10};
    for (int i = 0; i < 34; i++) {
        buf[i] = codes[i];
    }
}

static void make_title(char *buf) {
    // "Minimal Shellcode Test\n"
    const unsigned char codes[] = {77,105,110,105,109,97,108,32,83,104,101,108,108,99,111,100,101,32,84,101,115,116,10};
    for (int i = 0; i < 23; i++) {
        buf[i] = codes[i];
    }
}

static void make_hello(char *buf) {
    // "Hello from Android shellcode!\n"
    const unsigned char codes[] = {72,101,108,108,111,32,102,114,111,109,32,65,110,100,114,111,105,100,32,115,104,101,108,108,99,111,100,101,33,10};
    for (int i = 0; i < 30; i++) {
        buf[i] = codes[i];
    }
}

static void make_arch(char *buf) {
    // "Architecture: ARM64\n"
    const unsigned char codes[] = {65,114,99,104,105,116,101,99,116,117,114,101,58,32,65,82,77,54,52,10};
    for (int i = 0; i < 20; i++) {
        buf[i] = codes[i];
    }
}

static void make_success(char *buf) {
    // "Test completed successfully!\n"
    const unsigned char codes[] = {84,101,115,116,32,99,111,109,112,108,101,116,101,100,32,115,117,99,99,101,115,115,102,117,108,108,121,33,10};
    for (int i = 0; i < 29; i++) {
        buf[i] = codes[i];
    }
}

// 主函数
int shellcode_main(void) {
    char buffer[256];

    // 输出分隔线
    make_separator(buffer);
    my_write(1, buffer, 34);

    // 输出标题
    make_title(buffer);
    my_write(1, buffer, 23);

    // 输出分隔线
    make_separator(buffer);
    my_write(1, buffer, 34);

    // 输出问候语
    make_hello(buffer);
    my_write(1, buffer, 30);

    // 输出架构信息
    make_arch(buffer);
    my_write(1, buffer, 20);

    // 输出成功信息
    make_success(buffer);
    my_write(1, buffer, 29);

    // 输出分隔线
    make_separator(buffer);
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
