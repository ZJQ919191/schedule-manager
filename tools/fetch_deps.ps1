# 下载本项目依赖到 third_party/（GitHub git 协议不稳定时用 tarball）
# 用法：powershell -ExecutionPolicy Bypass -File tools\fetch_deps.ps1
$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
$tp   = Join-Path $root 'third_party'
$dl   = Join-Path $tp '_dl'

New-Item -ItemType Directory -Force -Path (Join-Path $tp 'nlohmann'), $dl | Out-Null

function Get-WithRetry {
    param([string]$Url, [string]$Out, [int]$Tries = 6)
    for ($i = 1; $i -le $Tries; $i++) {
        Write-Host "  下载 ($i/$Tries) $Url"
        & curl.exe -s -S -L --retry 3 --retry-delay 2 -m 180 -o $Out $Url 2>&1 | Out-Null
        if ((Test-Path $Out) -and ((Get-Item $Out).Length -gt 1024)) { return }
        Start-Sleep -Seconds 3
    }
    throw "下载失败：$Url"
}

Get-WithRetry 'https://raw.githubusercontent.com/nlohmann/json/v3.11.3/single_include/nlohmann/json.hpp' (Join-Path $tp 'nlohmann\json.hpp')
Get-WithRetry 'https://codeload.github.com/glfw/glfw/tar.gz/refs/tags/3.4' (Join-Path $dl 'glfw.tar.gz')
Get-WithRetry 'https://codeload.github.com/ocornut/imgui/tar.gz/refs/tags/v1.91.5' (Join-Path $dl 'imgui.tar.gz')

Remove-Item (Join-Path $tp 'glfw'), (Join-Path $tp 'imgui') -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force -Path (Join-Path $tp 'glfw'), (Join-Path $tp 'imgui') | Out-Null

tar -xzf (Join-Path $dl 'glfw.tar.gz')  -C (Join-Path $tp 'glfw')  --strip-components=1
tar -xzf (Join-Path $dl 'imgui.tar.gz') -C (Join-Path $tp 'imgui') --strip-components=1

Remove-Item $dl -Recurse -Force -ErrorAction SilentlyContinue
Write-Host "依赖已就绪：$tp"
