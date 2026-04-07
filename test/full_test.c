// 改进的测试程序 - 使用汇编输出完整的测试信息
// 完全避免 .rodata 段

#ifdef ARCH_ARM64
#define SYS_write 64
#define SYS_exit 93
#else
#define SYS_write 4
#define SYS_exit 1
#endif

void __attribute__((naked, noreturn, section(".text._start"))) _start(void) {
#ifdef ARCH_ARM64
    __asm__ volatile (
        // 对齐栈
        "mov x0, sp\n"
        "and x0, x0, #0xFFFFFFFFFFFFFFF0\n"
        "mov sp, x0\n"
        "sub sp, sp, #256\n"  // 分配更大的栈空间

        // === 第1行: "=================================\n" (34字节) ===
        "movz x8, #0x3D3D\n"           // "=="
        "movk x8, #0x3D3D, lsl #16\n"  // "=="
        "movk x8, #0x3D3D, lsl #32\n"  // "=="
        "movk x8, #0x3D3D, lsl #48\n"  // "=="
        "str x8, [sp]\n"

        "movz x8, #0x3D3D\n"           // "=="
        "movk x8, #0x3D3D, lsl #16\n"  // "=="
        "movk x8, #0x3D3D, lsl #32\n"  // "=="
        "movk x8, #0x3D3D, lsl #48\n"  // "=="
        "str x8, [sp, #8]\n"

        "movz x8, #0x3D3D\n"           // "=="
        "movk x8, #0x3D3D, lsl #16\n"  // "=="
        "movk x8, #0x3D3D, lsl #32\n"  // "=="
        "movk x8, #0x3D3D, lsl #48\n"  // "=="
        "str x8, [sp, #16]\n"

        "movz x8, #0x3D3D\n"           // "=="
        "movk x8, #0x3D3D, lsl #16\n"  // "=="
        "movk x8, #0x3D3D, lsl #32\n"  // "=="
        "movk x8, #0x3D3D, lsl #48\n"  // "=="
        "str x8, [sp, #24]\n"

        "movz x8, #0x0A3D\n"           // "=\n"
        "str x8, [sp, #32]\n"

        // 输出第1行
        "mov x0, #1\n"
        "mov x1, sp\n"
        "mov x2, #34\n"
        "mov x8, #64\n"
        "svc #0\n"

        // === 第2行: "Minimal Shellcode Test\n" (24字节) ===
        "movz x8, #0x694D\n"           // "Mi"
        "movk x8, #0x696E, lsl #16\n"  // "ni"
        "movk x8, #0x616D, lsl #32\n"  // "ma"
        "movk x8, #0x206C, lsl #48\n"  // "l "
        "str x8, [sp, #64]\n"

        "movz x8, #0x6853\n"           // "Sh"
        "movk x8, #0x6C65, lsl #16\n"  // "el"
        "movk x8, #0x636C, lsl #32\n"  // "lc"
        "movk x8, #0x646F, lsl #48\n"  // "od"
        "str x8, [sp, #72]\n"

        "movz x8, #0x2065\n"           // "e "
        "movk x8, #0x6554, lsl #16\n"  // "Te"
        "movk x8, #0x7473, lsl #32\n"  // "st"
        "movk x8, #0x0A, lsl #48\n"    // "\n"
        "str x8, [sp, #80]\n"

        // 输出第2行
        "mov x0, #1\n"
        "add x1, sp, #64\n"
        "mov x2, #24\n"
        "mov x8, #64\n"
        "svc #0\n"

        // === 第3行: 再次输出分隔线 ===
        "mov x0, #1\n"
        "mov x1, sp\n"
        "mov x2, #34\n"
        "mov x8, #64\n"
        "svc #0\n"

        // === 第4行: "Hello from Android shellcode!\n" (31字节) ===
        "movz x8, #0x6548\n"           // "He"
        "movk x8, #0x6C6C, lsl #16\n"  // "ll"
        "movk x8, #0x206F, lsl #32\n"  // "o "
        "movk x8, #0x7266, lsl #48\n"  // "fr"
        "str x8, [sp, #96]\n"

        "movz x8, #0x6D6F\n"           // "om"
        "movk x8, #0x4120, lsl #16\n"  // " A"
        "movk x8, #0x646E, lsl #32\n"  // "nd"
        "movk x8, #0x6F72, lsl #48\n"  // "ro"
        "str x8, [sp, #104]\n"

        "movz x8, #0x6469\n"           // "id"
        "movk x8, #0x7320, lsl #16\n"  // " s"
        "movk x8, #0x6568, lsl #32\n"  // "he"
        "movk x8, #0x6C6C, lsl #48\n"  // "ll"
        "str x8, [sp, #112]\n"

        "movz x8, #0x6F63\n"           // "co"
        "movk x8, #0x6564, lsl #16\n"  // "de"
        "movk x8, #0x0A21, lsl #32\n"  // "!\n"
        "str x8, [sp, #120]\n"

        // 输出第4行
        "mov x0, #1\n"
        "add x1, sp, #96\n"
        "mov x2, #31\n"
        "mov x8, #64\n"
        "svc #0\n"

        // === 第5行: "Architecture: ARM64\n" (21字节) ===
        "movz x8, #0x7241\n"           // "Ar"
        "movk x8, #0x6863, lsl #16\n"  // "ch"
        "movk x8, #0x7469, lsl #32\n"  // "it"
        "movk x8, #0x6365, lsl #48\n"  // "ec"
        "str x8, [sp, #128]\n"

        "movz x8, #0x7574\n"           // "tu"
        "movk x8, #0x6572, lsl #16\n"  // "re"
        "movk x8, #0x203A, lsl #32\n"  // ": "
        "movk x8, #0x5241, lsl #48\n"  // "AR"
        "str x8, [sp, #136]\n"

        "movz x8, #0x364D\n"           // "M6"
        "movk x8, #0x0A34, lsl #16\n"  // "4\n"
        "str x8, [sp, #144]\n"

        // 输出第5行
        "mov x0, #1\n"
        "add x1, sp, #128\n"
        "mov x2, #21\n"
        "mov x8, #64\n"
        "svc #0\n"

        // === 第6行: "Test completed successfully!\n" (30字节) ===
        "movz x8, #0x6554\n"           // "Te"
        "movk x8, #0x7473, lsl #16\n"  // "st"
        "movk x8, #0x6320, lsl #32\n"  // " c"
        "movk x8, #0x6D6F, lsl #48\n"  // "om"
        "str x8, [sp, #160]\n"

        "movz x8, #0x6C70\n"           // "pl"
        "movk x8, #0x7465, lsl #16\n"  // "et"
        "movk x8, #0x6465, lsl #32\n"  // "ed"
        "movk x8, #0x7320, lsl #48\n"  // " s"
        "str x8, [sp, #168]\n"

        "movz x8, #0x6375\n"           // "uc"
        "movk x8, #0x6563, lsl #16\n"  // "ce"
        "movk x8, #0x7373, lsl #32\n"  // "ss"
        "movk x8, #0x7566, lsl #48\n"  // "fu"
        "str x8, [sp, #176]\n"

        "movz x8, #0x6C6C\n"           // "ll"
        "movk x8, #0x2179, lsl #16\n"  // "y!"
        "movk x8, #0x0A, lsl #32\n"    // "\n"
        "str x8, [sp, #184]\n"

        // 输出第6行
        "mov x0, #1\n"
        "add x1, sp, #160\n"
        "mov x2, #30\n"
        "mov x8, #64\n"
        "svc #0\n"

        // === 第7行: 再次输出分隔线 ===
        "mov x0, #1\n"
        "mov x1, sp\n"
        "mov x2, #34\n"
        "mov x8, #64\n"
        "svc #0\n"

        // sys_exit(0)
        "mov x0, #0\n"
        "mov x8, #93\n"
        "svc #0\n"
        :
        :
        : "memory"
    );
#else
    #error "ARM32 not implemented yet"
#endif
}
