# Shellcode 加载器使用指南

## 📋 概述

`shellcode_loader` 是一个用于在 Android 设备上加载和执行 shellcode 的工具程序。它支持两种执行模式：

1. **回调模式** - 传递回调函数给 shellcode（适用于项目的 shellcode）
2. **独立模式** - 直接执行 shellcode（适用于独立可执行的 shellcode）

## 🔨 编译

### 使用构建脚本
```bash
build_loader.bat
```

### 手动编译
```bash
# ARM64 版本
aarch64-linux-android21-clang.cmd -O2 -Wall -Wextra -o build_loader/shellcode_loader_arm64 shellcode_loader.c

# ARM32 版本
armv7a-linux-androideabi21-clang.cmd -O2 -Wall -Wextra -o build_loader/shellcode_loader_arm32 shellcode_loader.c
```

## 📱 使用方法

### 1. 推送文件到设备

```bash
# 推送加载器（根据设备架构选择）
adb push build_loader/shellcode_loader_arm64 /data/local/tmp/loader

# 推送 shellcode 二进制文件
adb push cmake-build-android-arm64/shellcode.bin /data/local/tmp/shellcode.bin

# 或者使用测试程序的 bin 文件
adb push build_minimal/simple_test.bin /data/local/tmp/test.bin
```

### 2. 在设备上执行

```bash
adb shell
cd /data/local/tmp
chmod +x loader
```

### 3. 执行 shellcode

#### 方式1：回调模式（默认）
适用于项目的 shellcode（期望接收回调函数）：
```bash
./loader shellcode.bin
# 或明确指定
./loader --callback shellcode.bin
```

#### 方式2：独立模式
适用于独立可执行的 shellcode（如 simple_test.bin）：
```bash
./loader --standalone test.bin
```

#### 方式3：查看 shellcode 内容
```bash
# 显示前 128 字节（默认）
./loader --dump shellcode.bin

# 显示前 256 字节
./loader --dump 256 shellcode.bin

# 显示全部内容
./loader --dump 0 shellcode.bin
```

## 📊 命令行选项

| 选项 | 说明 |
|------|------|
| `--callback` | 使用回调函数模式执行（默认） |
| `--standalone` | 使用独立模式执行（无参数） |
| `--dump [N]` | 显示 shellcode 内容（可选：显示前 N 字节） |
| `--help` | 显示帮助信息 |

## 🎯 使用场景

### 场景1：测试项目的 shellcode

```bash
# 1. 在 CLion 中构建项目（生成 shellcode.bin）
# 2. 推送到设备
adb push cmake-build-android-arm64/shellcode.bin /data/local/tmp/
adb push build_loader/shellcode_loader_arm64 /data/local/tmp/loader

# 3. 执行（使用回调模式）
adb shell "cd /data/local/tmp && chmod +x loader && ./loader --callback shellcode.bin"
```

### 场景2：测试独立的 shellcode

```bash
# 1. 使用 build_minimal.bat 构建测试程序
# 2. 推送到设备
adb push build_minimal/simple_test.bin /data/local/tmp/test.bin
adb push build_loader/shellcode_loader_arm64 /data/local/tmp/loader

# 3. 执行（使用独立模式）
adb shell "cd /data/local/tmp && chmod +x loader && ./loader --standalone test.bin"
```

### 场景3：调试 shellcode

```bash
# 查看 shellcode 的十六进制内容
adb shell "cd /data/local/tmp && ./loader --dump 256 shellcode.bin"
```

## 🔍 工作原理

### 回调模式
```c
// 加载器传递一个日志回调函数给 shellcode
typedef uintptr_t (*shellcode_func_t)(void* callback);
shellcode_func_t func = (shellcode_func_t)exec_mem;
uintptr_t result = func(simple_log_callback);
```

### 独立模式
```c
// 直接调用 shellcode，不传递任何参数
typedef void (*shellcode_func_t)(void);
shellcode_func_t func = (shellcode_func_t)exec_mem;
func();
```

## 📝 输出示例

### 成功执行
```
===========================================
Android Shellcode 加载器
===========================================

文件大小: 449 字节
已分配可执行内存: 0x7a12345000
已加载 shellcode 到内存
========================================
执行 shellcode (独立模式)...
========================================
Hello from shellcode!
========================================
Shellcode 执行完成
========================================

已释放内存
```

### 查看内容
```
===========================================
Android Shellcode 加载器
===========================================

文件大小: 449 字节
已分配可执行内存: 0x7a12345000
已加载 shellcode 到内存

Shellcode 内容 (前 128 字节):
0000: e0 03 00 91 00 ec 7c 92 1f 00 00 91 04 00 00 94
0010: 00 00 80 d2 a8 0b 80 d2 01 00 00 d4 ff c3 02 d1
...
```

## ⚠️ 注意事项

1. **架构匹配** - 确保加载器和 shellcode 的架构匹配（ARM64 或 ARM32）
2. **权限要求** - 需要在可执行目录（如 `/data/local/tmp/`）下运行
3. **内存权限** - 加载器会自动分配具有执行权限的内存（`PROT_EXEC`）
4. **模式选择** - 根据 shellcode 的设计选择正确的执行模式

## 🐛 故障排除

### 问题1：Segmentation fault

**可能原因**：
- 使用了错误的执行模式（回调模式 vs 独立模式）
- shellcode 的基地址设置不正确（应为 0x400000）
- 架构不匹配

**解决方法**：
```bash
# 尝试切换执行模式
./loader --standalone shellcode.bin  # 如果之前用的是回调模式
./loader --callback shellcode.bin    # 如果之前用的是独立模式
```

### 问题2：无法打开文件

**可能原因**：
- 文件路径不正确
- 文件不存在

**解决方法**：
```bash
# 检查文件是否存在
ls -la /data/local/tmp/shellcode.bin

# 使用绝对路径
./loader /data/local/tmp/shellcode.bin
```

### 问题3：Permission denied

**可能原因**：
- 加载器没有执行权限

**解决方法**：
```bash
chmod +x loader
```

## 📚 相关文件

| 文件 | 说明 |
|------|------|
| `shellcode_loader.c` | 加载器源代码 |
| `build_loader.bat` | Windows 构建脚本 |
| `build_loader/shellcode_loader_arm64` | ARM64 加载器 |
| `build_loader/shellcode_loader_arm32` | ARM32 加载器 |
| `cmake-build-android-arm64/shellcode.bin` | 项目生成的 shellcode |
| `build_minimal/simple_test.bin` | 独立测试 shellcode |

## 🔗 参考

- 项目 README: `README.md`
- CLion 配置: `Clion配置说明_(NDK_R25C).md`
- 构建脚本: `build_minimal.bat`
