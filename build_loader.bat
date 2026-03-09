@echo off
REM Android Shellcode 加载器构建脚本
REM 编译 shellcode_loader.c 为 Android 可执行文件

if "%ANDROID_NDK%"=="" (
    echo Error: ANDROID_NDK environment variable not set
    echo Please set it to your NDK path, e.g.:
    echo set ANDROID_NDK=D:\App\Android\NDK\android-ndk-r25c
    exit /b 1
)

set NDK=%ANDROID_NDK%
set TOOLCHAIN=%NDK%\toolchains\llvm\prebuilt\windows-x86_64
set CC_ARM64=%TOOLCHAIN%\bin\aarch64-linux-android21-clang.cmd
set CC_ARM32=%TOOLCHAIN%\bin\armv7a-linux-androideabi21-clang.cmd

echo ========================================
echo Building Shellcode Loader
echo ========================================

REM 创建输出目录
if not exist build_loader mkdir build_loader

REM 编译 ARM64 版本
echo [1/2] Compiling ARM64 version...
%CC_ARM64% ^
    -O2 ^
    -Wall ^
    -Wextra ^
    -o build_loader\shellcode_loader_arm64 ^
    shellcode_loader.c

if errorlevel 1 (
    echo ARM64 build failed!
    exit /b 1
)

REM 编译 ARM32 版本
echo [2/2] Compiling ARM32 version...
%CC_ARM32% ^
    -O2 ^
    -Wall ^
    -Wextra ^
    -o build_loader\shellcode_loader_arm32 ^
    shellcode_loader.c

if errorlevel 1 (
    echo ARM32 build failed!
    exit /b 1
)

echo.
echo ========================================
echo Build complete!
echo ========================================
echo.
echo Output files:
dir /b build_loader\shellcode_loader_*
echo.
echo ========================================
echo Usage:
echo 1. Push loader to device:
echo    adb push build_loader\shellcode_loader_arm64 /data/local/tmp/loader
echo.
echo 2. Push shellcode to device:
echo    adb push cmake-build-android-arm64\shellcode.bin /data/local/tmp/shellcode.bin
echo.
echo 3. Execute on device:
echo    adb shell
echo    cd /data/local/tmp
echo    chmod +x loader
echo    ./loader --callback shellcode.bin
echo    或
echo    ./loader --standalone shellcode.bin
echo ========================================
