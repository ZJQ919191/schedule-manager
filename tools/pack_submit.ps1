# 生成比赛提交用的压缩包
#   03_源代码.zip     —— 可编译的完整工程（含 third_party，离线可构建）
#   04_可执行程序.zip —— 双击即运行的成品 + 演示数据 + 使用说明
#
# 用法：右键“使用 PowerShell 运行”，或在终端执行：
#   powershell -ExecutionPolicy Bypass -File tools\pack_submit.ps1

$ErrorActionPreference = 'Stop'

$root   = Split-Path -Parent $PSScriptRoot
$submit = Join-Path $root 'submit'
$stage  = Join-Path $submit '_stage'

Remove-Item $submit -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force -Path $stage | Out-Null

function Get-SizeMB($path) {
    if (-not (Test-Path $path)) { return 0 }
    return [math]::Round(((Get-ChildItem $path -Recurse -File -ErrorAction SilentlyContinue |
        Measure-Object Length -Sum).Sum) / 1MB, 2)
}

# ============================================================
# 1. 源代码包
# ============================================================
Write-Host '[1/2] 整理源代码...' -ForegroundColor Cyan
$srcStage = Join-Path $stage '源码'
New-Item -ItemType Directory -Force -Path $srcStage | Out-Null

foreach ($item in @('src', 'third_party', 'tools', 'CMakeLists.txt', 'build.ps1', 'README.md', '.gitignore')) {
    $p = Join-Path $root $item
    if (Test-Path $p) { Copy-Item $p $srcStage -Recurse -Force }
}

# 排除编译产物
Get-ChildItem $srcStage -Recurse -Directory -ErrorAction SilentlyContinue |
    Where-Object { $_.Name -in @('build', '.git', '__pycache__') } |
    ForEach-Object { Remove-Item $_.FullName -Recurse -Force -ErrorAction SilentlyContinue }

Get-ChildItem $srcStage -Recurse -File -ErrorAction SilentlyContinue |
    Where-Object { $_.Extension -in @('.obj', '.o', '.a', '.exe', '.dll', '.pdb', '.ini') } |
    ForEach-Object { Remove-Item $_.FullName -Force -ErrorAction SilentlyContinue }

# 排除个人数据与大截图，换成演示数据
Get-ChildItem $srcStage -File -ErrorAction SilentlyContinue |
    Where-Object { $_.Name -in @('schedule_data.json', 'focus_data.json', 'screenshot.png', 'screenshot-stats.png') } |
    ForEach-Object { Remove-Item $_.FullName -Force -ErrorAction SilentlyContinue }

Copy-Item (Join-Path $root 'tools\demo_data.json')  (Join-Path $srcStage 'demo_data.json')  -Force -ErrorAction SilentlyContinue
Copy-Item (Join-Path $root 'tools\demo_focus.json') (Join-Path $srcStage 'demo_focus.json') -Force -ErrorAction SilentlyContinue

Write-Host "    源码包内容大小: $(Get-SizeMB $srcStage) MB"
Compress-Archive -Path "$srcStage\*" -DestinationPath (Join-Path $submit '03_源代码.zip') -CompressionLevel Optimal -Force

# ============================================================
# 2. 可执行程序包
# ============================================================
Write-Host '[2/2] 整理可执行程序...' -ForegroundColor Cyan
$exeStage = Join-Path $stage '程序'
New-Item -ItemType Directory -Force -Path $exeStage | Out-Null

$exe = Join-Path $root 'build\ScheduleManager.exe'
if (-not (Test-Path $exe)) { throw '找不到 build\ScheduleManager.exe，请先运行 build.ps1' }
Copy-Item $exe (Join-Path $exeStage 'ScheduleManager.exe') -Force

Copy-Item (Join-Path $root 'tools\demo_data.json')  (Join-Path $exeStage 'schedule_data.json') -Force -ErrorAction SilentlyContinue
Copy-Item (Join-Path $root 'tools\demo_focus.json') (Join-Path $exeStage 'focus_data.json')    -Force -ErrorAction SilentlyContinue

$manual = Get-Content (Join-Path $root 'tools\manual.txt') -Raw -Encoding UTF8
Set-Content -Path (Join-Path $exeStage '使用说明.txt') -Value $manual -Encoding UTF8

Write-Host "    程序包内容大小: $(Get-SizeMB $exeStage) MB"
Compress-Archive -Path "$exeStage\*" -DestinationPath (Join-Path $submit '04_可执行程序.zip') -CompressionLevel Optimal -Force

# ============================================================
# 收尾
# ============================================================
Remove-Item $stage -Recurse -Force -ErrorAction SilentlyContinue

Write-Host ''
Write-Host '打包完成：' -ForegroundColor Green
Get-ChildItem $submit -File | ForEach-Object {
    Write-Host ("  {0,-24} {1,8} MB" -f $_.Name, [math]::Round($_.Length / 1MB, 2))
}
Write-Host ''
Write-Host "输出目录: $submit" -ForegroundColor Green
