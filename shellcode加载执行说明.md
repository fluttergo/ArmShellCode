# Shellcode 加载执行说明

本文档详细解释 `improved_loader.cpp` —— 一个 Android 平台的 Shellcode 加载器，运行在宿主进程中，负责从文件读取编译好的 shellcode 二进制，加载到可执行内存中并执行。

## 1. 头文件与日志宏

```cpp
#include <android/log.h>   // Android logcat 日志
#include <sys/mman.h>      // mmap/munmap 内存映射
#include <unistd.h>        // read/close/access/lseek
#include <fcntl.h>         // open 文件操作
#include <errno.h>         // 错误码
#include <string.h>        // strerror
#include <signal.h>        // 信号处理
#include <setjmp.h>        // setjmp/longjmp 非本地跳转
```

- `LOGI` / `LOGE`：封装 Android logcat 日志输出，tag 为 `"LOADER"`，方便在 `adb logcat` 中过滤查看。

## 2. 崩溃恢复机制

```cpp
static jmp_buf crash_jmp;
static volatile bool crashed = false;

void crash_handler(int sig) {
    LOGE("Shellcode crashed with signal %d (%s)", sig, strerror(errno));
    crashed = true;
    longjmp(crash_jmp, 1);
}
```

这是整个加载器的**安全网**：

| 组件 | 作用 |
|------|------|
| `jmp_buf crash_jmp` | 保存 `setjmp` 时的 CPU 上下文（寄存器、栈指针等） |
| `crashed` | 标记是否发生了崩溃（`volatile` 防止编译器优化掉） |
| `crash_handler()` | 信号处理函数 — 当 shellcode 触发 SIGSEGV/SIGBUS/SIGILL 时被调用，通过 `longjmp` 跳回 `setjmp` 处，**避免整个宿主进程崩溃** |

## 3. 十六进制转储工具 `hexDump()`

调试用工具函数，每行打印 16 字节的十六进制值，用于在 logcat 中查看 shellcode 的原始机器码是否正确加载。

## 4. 核心函数 `LoadShellCode()` 分步解析

### 4.1 打开并验证文件

```
shellcode.bin 路径 → 检查文件存在 → 检查读权限 → open → lseek 获取大小 → 验证大小合理(≤1MB)
```

- 路径硬编码为 `/data/data/com.gxooxzk.nyhakg/shellcode.bin`，这是 Android 应用的私有数据目录
- 文件大小限制 1MB，防止异常文件耗尽内存

### 4.2 分配可执行内存（关键步骤）

```cpp
void* shellcode_memory = mmap(NULL, file_size,
                              PROT_READ | PROT_WRITE | PROT_EXEC,
                              MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
```

| 参数 | 含义 |
|------|------|
| `NULL` | 让内核自动选择映射地址 |
| `PROT_READ \| PROT_WRITE \| PROT_EXEC` | **可读、可写、可执行** — 三权合一，才能先写入数据再当代码执行 |
| `MAP_PRIVATE \| MAP_ANONYMOUS` | 私有匿名映射，不关联任何文件，纯内存分配 |

普通的 `malloc` 分配的内存**没有执行权限**，直接跳转过去会触发 SIGSEGV。必须用 `mmap` 显式申请带 `PROT_EXEC` 的内存。

### 4.3 读取 shellcode 到内存

将 `shellcode.bin` 的内容读入刚刚 mmap 的可执行内存区域，然后关闭文件描述符。读完后用 `hexDump` 打印前 64 字节供调试确认。

### 4.4 刷新指令缓存（ARM 架构关键步骤）

```cpp
__builtin___clear_cache((char*)shellcode_memory, (char*)shellcode_memory + file_size);
```

ARM 架构使用**哈佛架构**，数据缓存 (D-Cache) 和指令缓存 (I-Cache) 是分离的：

- `read()` 写入的数据进入 D-Cache
- CPU 取指令时从 I-Cache 读取
- 如果不刷新，I-Cache 中可能还是旧数据（或空），执行时会出错

`__builtin___clear_cache` 确保 D-Cache 的数据同步到 I-Cache。

### 4.5 安装信号处理器

```cpp
sigaction(SIGSEGV, &sa, &old_sigsegv);  // 段错误
sigaction(SIGBUS, &sa, &old_sigbus);    // 总线错误
sigaction(SIGILL, &sa, &old_sigill);    // 非法指令
```

注册 `crash_handler` 捕获三种常见的 shellcode 崩溃信号，同时**保存旧的信号处理器**（`old_xxx`），执行完毕后恢复，不影响宿主进程的正常信号处理。

### 4.6 执行 shellcode（setjmp/longjmp 异常处理）

```cpp
if (setjmp(crash_jmp) == 0) {
    // 正常路径：执行 shellcode
    typedef void (*shellcode_func_t)(void);
    auto shellcode_func = (shellcode_func_t)shellcode_memory;
    shellcode_func();
    LOGI("*** SHELLCODE RETURNED SUCCESSFULLY ***");
} else {
    // 崩溃恢复路径：从 longjmp 跳回
    LOGE("*** SHELLCODE CRASHED - RECOVERED ***");
}
```

经典的 **setjmp/longjmp 异常处理模式**：

1. `setjmp` 保存当前上下文，首次返回 0 → 进入正常路径
2. 将 mmap 内存地址强转为函数指针并调用
3. 如果 shellcode 正常返回 → 打印成功
4. 如果 shellcode 崩溃 → 触发信号 → `crash_handler` → `longjmp` 跳回 `setjmp` 处，返回非 0 → 进入崩溃恢复路径

执行前还用内联汇编读取当前栈指针 `sp` 并打印，便于调试时对比 shellcode 执行前后的栈状态。

### 4.7 清理工作

1. **恢复信号处理器** — 还原为之前保存的 `old_xxx`
2. **释放内存** — `munmap` 释放 mmap 分配的可执行内存
3. **打印完成日志**

## 5. 整体执行流程

```
检查 shellcode.bin 文件存在性和权限
        ↓
open() 打开文件
        ↓
lseek() 获取文件大小，验证 ≤ 1MB
        ↓
mmap() 分配 RWX 内存
        ↓
read() 读取 shellcode 到内存
        ↓
hexDump() 打印前 64 字节
        ↓
__builtin___clear_cache() 刷新指令缓存
        ↓
sigaction() 安装崩溃信号处理器 (SIGSEGV / SIGBUS / SIGILL)
        ↓
setjmp() 保存上下文
        ↓
将内存强转为函数指针并调用
       / \
正常返回    崩溃 → crash_handler → longjmp 跳回 setjmp
   ↓              ↓
打印成功      打印崩溃恢复
       \ /
恢复原信号处理器
        ↓
munmap() 释放内存
        ↓
      完成
```

## 6. 关键设计要点

| 要点 | 说明 |
|------|------|
| **RWX 内存** | `mmap` 同时申请读/写/执行权限，先写入再执行 |
| **指令缓存同步** | ARM 的 D-Cache 和 I-Cache 分离，写入后必须 `clear_cache` |
| **崩溃安全** | `setjmp/longjmp` + 信号处理器，shellcode 崩溃不会导致宿主进程死掉 |
| **信号处理器恢复** | 执行完毕后恢复原始信号处理器，不影响宿主进程 |
| **内存释放** | 无论成功还是崩溃，最终都会 `munmap` 释放内存，避免泄漏 |

这个加载器本质上就是：**读文件 → 放到可执行内存 → 当函数调用 → 安全恢复**，是 Android 上动态加载和执行 shellcode 的典型实现。
