@echo off
setlocal enabledelayedexpansion

if /I "%~1"=="/?" goto :usage
if /I "%~1"=="-h" goto :usage
if /I "%~1"=="--help" goto :usage

set "ABI=%~1"
if "%ABI%"=="" set "ABI=arm64-v8a"
if /I "%ABI%"=="arm64" set "ABI=arm64-v8a"
if /I "%ABI%"=="arm32" set "ABI=armeabi-v7a"

if /I not "%ABI%"=="arm64-v8a" if /I not "%ABI%"=="armeabi-v7a" (
  echo Invalid ABI: %ABI%
  goto :usage
)

set "BUILD_TYPE=%~2"
if "%BUILD_TYPE%"=="" set "BUILD_TYPE=Release"

set "ANDROID_PLATFORM=%~3"
if "%ANDROID_PLATFORM%"=="" set "ANDROID_PLATFORM=android-21"

set "NDK=%ANDROID_NDK%"
for %%I in ("%NDK%") do set "NDK=%%~I"
:trim_ndk
if "%NDK:~-1%"==" " (
  set "NDK=%NDK:~0,-1%"
  goto :trim_ndk
)

if "%NDK%"=="" (
  echo ANDROID_NDK not found.
  echo Set ANDROID_NDK explicitly, e.g.:
  echo set ANDROID_NDK=D:\App\Android\NDK\android-ndk-r25c
  exit /b 1
)

set "SCRIPT_DIR=%~dp0"
if "%SCRIPT_DIR:~-1%"=="\" set "SCRIPT_DIR=%SCRIPT_DIR:~0,-1%"

set "TOOLCHAIN=%NDK%\build\cmake\android.toolchain.cmake"
if not exist "%TOOLCHAIN%" (
  echo Toolchain file not found: %TOOLCHAIN%
  exit /b 1
)

set "BUILD_DIR=%SCRIPT_DIR%\cmake-build-android-%ABI%"

set "CMAKE_GENERATOR="
where ninja >nul 2>nul && set "CMAKE_GENERATOR=Ninja"
if not defined CMAKE_GENERATOR (
  where nmake >nul 2>nul && set "CMAKE_GENERATOR=NMake Makefiles"
)
if not defined CMAKE_GENERATOR (
  where mingw32-make >nul 2>nul && set "CMAKE_GENERATOR=MinGW Makefiles"
)

echo ABI=%ABI%
echo BUILD_TYPE=%BUILD_TYPE%
echo ANDROID_PLATFORM=%ANDROID_PLATFORM%
echo ANDROID_NDK=%NDK%
if defined CMAKE_GENERATOR echo CMAKE_GENERATOR=%CMAKE_GENERATOR%

if defined CMAKE_GENERATOR (
  cmake -S "%SCRIPT_DIR%" -B "%BUILD_DIR%" ^
    -G "%CMAKE_GENERATOR%" ^
    -DCMAKE_TOOLCHAIN_FILE="%TOOLCHAIN%" ^
    -DANDROID_ABI=%ABI% ^
    -DANDROID_PLATFORM=%ANDROID_PLATFORM% ^
    -DCMAKE_BUILD_TYPE=%BUILD_TYPE%
) else (
  cmake -S "%SCRIPT_DIR%" -B "%BUILD_DIR%" ^
    -DCMAKE_TOOLCHAIN_FILE="%TOOLCHAIN%" ^
    -DANDROID_ABI=%ABI% ^
    -DANDROID_PLATFORM=%ANDROID_PLATFORM% ^
    -DCMAKE_BUILD_TYPE=%BUILD_TYPE%
)

if errorlevel 1 exit /b 1

cmake --build "%BUILD_DIR%"
exit /b %errorlevel%

:usage
echo Usage: build.bat [arm64-v8a^|armeabi-v7a] [Release^|Debug] [android-21]
echo Example: build.bat arm64-v8a Release android-21
exit /b 1
