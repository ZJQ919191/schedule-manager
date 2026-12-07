# 一键构建脚本
# 用法：powershell -ExecutionPolicy Bypass -File build.ps1 [-Clean]
param([switch]$Clean)

$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
Set-Location $root

$mingw = 'C:\Mingw-w64\mingw64\bin'
if (Test-Path $mingw) { $env:Path = "$mingw;$env:Path" }

foreach ($tool in 'g++', 'cmake', 'ninja') {
    if (-not (Get-Command $tool -ErrorAction SilentlyContinue)) {
        throw "找不到 $tool，请确认 $mingw 已加入 PATH"
    }
}

if (-not (Test-Path (Join-Path $root 'third_party\imgui\imgui.cpp'))) {
    Write-Host '依赖缺失，开始下载...' -ForegroundColor Yellow
    & (Join-Path $root 'tools\fetch_deps.ps1')
}

if ($Clean -and (Test-Path 'build')) {
    Write-Host '清理 build/ ...' -ForegroundColor Yellow
    Remove-Item 'build' -Recurse -Force
}

Write-Host '配置中...' -ForegroundColor Cyan
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release

Write-Host '编译中...' -ForegroundColor Cyan
cmake --build build

$exe = Join-Path $root 'build\ScheduleManager.exe'
if (Test-Path $exe) {
    $size = [math]::Round((Get-Item $exe).Length / 1MB, 2)
    Write-Host ""
    Write-Host "构建成功：$exe ($size MB)" -ForegroundColor Green
    Write-Host "下一步可运行 tools\pack_submit.ps1 生成提交包" -ForegroundColor DarkGray
} else {
    throw '构建失败：未生成 exe'
}
