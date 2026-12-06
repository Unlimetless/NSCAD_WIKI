@echo off
setlocal enabledelayedexpansion

set CONFIG=Release
set BUILD_DIR=build\%CONFIG%
set DIST_DIR=%~dp0..\kernel-dist
set PLATFORM=windows

if "%1"=="clean" (
    echo [INFO] Cleaning build directory...
    if exist %BUILD_DIR% rmdir /s /q %BUILD_DIR%
)

if "%1"=="Debug" set CONFIG=Debug
if "%1"=="Release" set CONFIG=Release

echo =======================================================
echo   NSCAD Kernel - Multi-Platform Build (windows - %CONFIG%)
echo =======================================================

echo [1/4] Configuring CMake...
cmake -B %BUILD_DIR% -S . -DCMAKE_BUILD_TYPE=%CONFIG%
if %errorlevel% neq 0 exit /b %errorlevel%

echo [2/4] Building project...
cmake --build %BUILD_DIR% --config %CONFIG%
if %errorlevel% neq 0 exit /b %errorlevel%

echo [3/4] Running tests...
ctest --test-dir %BUILD_DIR% -C %CONFIG% --output-on-failure
if %errorlevel% neq 0 exit /b %errorlevel%

echo [4/4] Packaging Universal SDK into %DIST_DIR%\...
if not exist "%DIST_DIR%\include" mkdir "%DIST_DIR%\include"
if not exist "%DIST_DIR%\lib\macos" mkdir "%DIST_DIR%\lib\macos"
if not exist "%DIST_DIR%\lib\linux" mkdir "%DIST_DIR%\lib\linux"
if not exist "%DIST_DIR%\lib\windows" mkdir "%DIST_DIR%\lib\windows"
if not exist "%DIST_DIR%\lib\wasm" mkdir "%DIST_DIR%\lib\wasm"

copy /Y "include\kernel.h" "%DIST_DIR%\include\" >nul
if not exist "%DIST_DIR%\include\nscad" mkdir "%DIST_DIR%\include\nscad"
xcopy /E /I /Y "include\nscad" "%DIST_DIR%\include\nscad" >nul
if exist "%BUILD_DIR%\nscad_kernel.lib" copy /Y "%BUILD_DIR%\nscad_kernel.lib" "%DIST_DIR%\lib\%PLATFORM%\" >nul
if exist "%BUILD_DIR%\%CONFIG%\nscad_kernel.lib" copy /Y "%BUILD_DIR%\%CONFIG%\nscad_kernel.lib" "%DIST_DIR%\lib\%PLATFORM%\" >nul
if exist "%BUILD_DIR%\libnscad_kernel.a" copy /Y "%BUILD_DIR%\libnscad_kernel.a" "%DIST_DIR%\lib\%PLATFORM%\" >nul

echo.
echo =======================================================
echo [SUCCESS] Universal SDK is ready:
echo   -^> %DIST_DIR%\include\kernel.h (shared C++20 header)
echo   -^> %DIST_DIR%\lib\%PLATFORM%\nscad_kernel.lib (Windows native library)
echo =======================================================
