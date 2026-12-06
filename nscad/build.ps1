<#
.SYNOPSIS
    NSCAD Kernel Windows Build & Test Script (PowerShell)
.DESCRIPTION
    Configures, builds, tests, and outputs into the sibling kernel-dist/lib/windows/.
#>

param(
    [string]$Config = "Release",
    [switch]$RunTests = $true,
    [switch]$Clean = $false
)

$ErrorActionPreference = "Stop"

$BuildDir = "build\$Config"
$DistDir = Join-Path (Split-Path -Parent $PSScriptRoot) "kernel-dist"
$Platform = "windows"

if ($Clean -and (Test-Path $BuildDir)) {
    Write-Host "[INFO] Cleaning build directory: $BuildDir" -ForegroundColor Yellow
    Remove-Item -Recurse -Force $BuildDir
}

Write-Host "=======================================================" -ForegroundColor Cyan
Write-Host "  NSCAD Kernel - Multi-Platform Build (windows - $Config)" -ForegroundColor Cyan
Write-Host "=======================================================" -ForegroundColor Cyan

Write-Host "`n[1/4] Configuring CMake project..." -ForegroundColor Green
cmake -B $BuildDir -S . -DCMAKE_BUILD_TYPE=$Config

Write-Host "`n[2/4] Building target 'kernel' and 'kernel_tests'..." -ForegroundColor Green
cmake --build $BuildDir --config $Config

if ($RunTests) {
    Write-Host "`n[3/4] Running tests with CTest..." -ForegroundColor Green
    ctest --test-dir $BuildDir -C $Config --output-on-failure
}

Write-Host "`n[4/4] Packaging Universal SDK into '$DistDir\'..." -ForegroundColor Green
New-Item -ItemType Directory -Force -Path "$DistDir\include" | Out-Null
foreach ($slot in @("macos", "linux", "windows", "wasm")) {
    New-Item -ItemType Directory -Force -Path "$DistDir\lib\$slot" | Out-Null
}

Copy-Item "include\kernel.h" "$DistDir\include\" -Force
if (Test-Path "$BuildDir\nscad_kernel.lib") {
    Copy-Item "$BuildDir\nscad_kernel.lib" "$DistDir\lib\$Platform\" -Force
}
if (Test-Path "$BuildDir\$Config\nscad_kernel.lib") {
    Copy-Item "$BuildDir\$Config\nscad_kernel.lib" "$DistDir\lib\$Platform\" -Force
}
if (Test-Path "$BuildDir\libnscad_kernel.a") {
    Copy-Item "$BuildDir\libnscad_kernel.a" "$DistDir\lib\$Platform\" -Force
}

Write-Host "`n=======================================================" -ForegroundColor Green
Write-Host "[SUCCESS] Universal SDK prepared:" -ForegroundColor Green
Write-Host "  -> $DistDir\include\kernel.h (common header)" -ForegroundColor Green
Write-Host "  -> $DistDir\lib\$Platform\nscad_kernel.lib (Windows library)" -ForegroundColor Green
Write-Host "=======================================================" -ForegroundColor Green
