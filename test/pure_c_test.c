// 纯C实现 - 完全避免 .rodata 段
// 所有字符直接通过赋值语句构造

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

// 主函数 - 所有字符串通过直接赋值构造
int shellcode_main(void) {
    char buffer[256];
    char *p;

    // === 分隔线: "=================================\n" ===
    p = buffer;
    p[0]=61; p[1]=61; p[2]=61; p[3]=61; p[4]=61; p[5]=61; p[6]=61; p[7]=61;
    p[8]=61; p[9]=61; p[10]=61; p[11]=61; p[12]=61; p[13]=61; p[14]=61; p[15]=61;
    p[16]=61; p[17]=61; p[18]=61; p[19]=61; p[20]=61; p[21]=61; p[22]=61; p[23]=61;
    p[24]=61; p[25]=61; p[26]=61; p[27]=61; p[28]=61; p[29]=61; p[30]=61; p[31]=61;
    p[32]=61; p[33]=10;
    my_write(1, buffer, 34);

    // === "Minimal Shellcode Test\n" ===
    p = buffer;
    p[0]=77; p[1]=105; p[2]=110; p[3]=105; p[4]=109; p[5]=97; p[6]=108; p[7]=32;
    p[8]=83; p[9]=104; p[10]=101; p[11]=108; p[12]=108; p[13]=99; p[14]=111; p[15]=100;
    p[16]=101; p[17]=32; p[18]=84; p[19]=101; p[20]=115; p[21]=116; p[22]=10;
    my_write(1, buffer, 23);

    // === 分隔线 ===
    p = buffer;
    p[0]=61; p[1]=61; p[2]=61; p[3]=61; p[4]=61; p[5]=61; p[6]=61; p[7]=61;
    p[8]=61; p[9]=61; p[10]=61; p[11]=61; p[12]=61; p[13]=61; p[14]=61; p[15]=61;
    p[16]=61; p[17]=61; p[18]=61; p[19]=61; p[20]=61; p[21]=61; p[22]=61; p[23]=61;
    p[24]=61; p[25]=61; p[26]=61; p[27]=61; p[28]=61; p[29]=61; p[30]=61; p[31]=61;
    p[32]=61; p[33]=10;
    my_write(1, buffer, 34);

    // === "Hello from Android shellcode!\n" ===
    p = buffer;
    p[0]=72; p[1]=101; p[2]=108; p[3]=108; p[4]=111; p[5]=32; p[6]=102; p[7]=114;
    p[8]=111; p[9]=109; p[10]=32; p[11]=65; p[12]=110; p[13]=100; p[14]=114; p[15]=111;
    p[16]=105; p[17]=100; p[18]=32; p[19]=115; p[20]=104; p[21]=101; p[22]=108; p[23]=108;
    p[24]=99; p[25]=111; p[26]=100; p[27]=101; p[28]=33; p[29]=10;
    my_write(1, buffer, 30);

    // === "Architecture: ARM64\n" ===
    p = buffer;
    p[0]=65; p[1]=114; p[2]=99; p[3]=104; p[4]=105; p[5]=116; p[6]=101; p[7]=99;
    p[8]=116; p[9]=117; p[10]=114; p[11]=101; p[12]=58; p[13]=32; p[14]=65; p[15]=82;
    p[16]=77; p[17]=54; p[18]=52; p[19]=10;
    my_write(1, buffer, 20);

    // === "Test completed successfully!\n" ===
    p = buffer;
    p[0]=84; p[1]=101; p[2]=115; p[3]=116; p[4]=32; p[5]=99; p[6]=111; p[7]=109;
    p[8]=112; p[9]=108; p[10]=101; p[11]=116; p[12]=101; p[13]=100; p[14]=32; p[15]=115;
    p[16]=117; p[17]=99; p[18]=99; p[19]=101; p[20]=115; p[21]=115; p[22]=102; p[23]=117;
    p[24]=108; p[25]=108; p[26]=121; p[27]=33; p[28]=10;
    my_write(1, buffer, 29);

    // === 分隔线 ===
    p = buffer;
    p[0]=61; p[1]=61; p[2]=61; p[3]=61; p[4]=61; p[5]=61; p[6]=61; p[7]=61;
    p[8]=61; p[9]=61; p[10]=61; p[11]=61; p[12]=61; p[13]=61; p[14]=61; p[15]=61;
    p[16]=61; p[17]=61; p[18]=61; p[19]=61; p[20]=61; p[21]=61; p[22]=61; p[23]=61;
    p[24]=61; p[25]=61; p[26]=61; p[27]=61; p[28]=61; p[29]=61; p[30]=61; p[31]=61;
    p[32]=61; p[33]=10;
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
