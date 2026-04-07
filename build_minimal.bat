@echo off
REM 最小测试程序构建脚本
REM 需要先设置 ANDROID_NDK 环境变量

if "%ANDROID_NDK%"=="" (
    echo Error: ANDROID_NDK environment variable not set
    echo Please set it to your NDK path, e.g.:
    echo set ANDROID_NDK=C:\Users\YourName\AppData\Local\Android\Sdk\ndk\25.1.8937393
    exit /b 1
)

set NDK=%ANDROID_NDK%
set TOOLCHAIN=%NDK%\toolchains\llvm\prebuilt\windows-x86_64
set CC=%TOOLCHAIN%\bin\aarch64-linux-android21-clang.cmd
set OBJCOPY=%TOOLCHAIN%\bin\llvm-objcopy.exe
set OBJDUMP=%TOOLCHAIN%\bin\llvm-objdump.exe

echo ========================================
echo Building Minimal Shellcode Test (ARM64)
echo ========================================

REM 创建输出目录
if not exist build_minimal mkdir build_minimal

REM 编译
echo [1/4] Compiling...
%CC% ^
    -DARCH_ARM64 ^
    -fPIC ^
    -fno-stack-protector ^
    -fomit-frame-pointer ^
    -fno-builtin ^
    -ffreestanding ^
    -nostdlib ^
    -nostartfiles ^
    -static ^
    -Os ^
    -Wall ^
    -Wextra ^
    -Wl,--gc-sections ^
    -Wl,--strip-all ^
    -Wl,--build-id=none ^
    -Wl,-T,shellcode_minimal.ld ^
    -o build_minimal\minimal_test ^
    minimal_test.c

if errorlevel 1 (
    echo Build failed!
    exit /b 1
)

REM 生成纯二进制
echo [2/4] Generating binary...
%OBJCOPY% -O binary -j .text -j .rodata -j .data ^
    build_minimal\minimal_test ^
    build_minimal\minimal_test.bin

REM 生成反汇编
echo [3/4] Generating disassembly...
%OBJDUMP% -d build_minimal\minimal_test > build_minimal\minimal_test.asm

REM 显示文件大小
echo [4/4] Build complete!
echo.
echo Output files:
dir /b build_minimal\minimal_test*
echo.
for %%f in (build_minimal\minimal_test.bin) do echo Binary size: %%~zf bytes
echo.
echo ========================================
echo To test on Android device:
echo 1. adb push build_minimal\minimal_test.bin /data/local/tmp/
echo 2. adb shell
echo 3. cd /data/local/tmp
echo 4. chmod +x minimal_test.bin
echo 5. ./minimal_test.bin
echo ========================================
