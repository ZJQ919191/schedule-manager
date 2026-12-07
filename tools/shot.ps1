Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms

$base = 'C:\Users\24683\Documents\deepseek-harness\default-workspace\schedule-manager'
$dir  = Join-Path $base 'build'
$exe  = Join-Path $dir 'ScheduleManager.exe'

Copy-Item (Join-Path $base 'tools\demo_data.json')  (Join-Path $dir 'schedule_data.json') -Force
Copy-Item (Join-Path $base 'tools\demo_focus.json') (Join-Path $dir 'focus_data.json')    -Force

$shots = @{ 0 = 'screenshot.png'; 3 = 'screenshot-stats.png' }

foreach ($tab in @(0, 3)) {
    $env:SM_TAB = "$tab"
    $psi = [System.Diagnostics.ProcessStartInfo]::new($exe)
    $psi.WorkingDirectory = $dir
    $psi.UseShellExecute  = $false
    $proc = [System.Diagnostics.Process]::Start($psi)
    Start-Sleep -Seconds 5

    $bounds = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    $bmp = New-Object System.Drawing.Bitmap $bounds.Width, $bounds.Height
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.CopyFromScreen($bounds.X, $bounds.Y, 0, 0, $bmp.Size)
    $bmp.Save((Join-Path $base $shots[$tab]), [System.Drawing.Imaging.ImageFormat]::Png)
    $g.Dispose(); $bmp.Dispose()

    if (-not $proc.HasExited) { $proc.Kill(); $proc.WaitForExit(3000) }
    Write-Host "captured tab $tab -> $($shots[$tab])"
    Start-Sleep -Milliseconds 500
}

Remove-Item Env:\SM_TAB -ErrorAction SilentlyContinue
