$dir = 'C:\Users\24683\Documents\deepseek-harness\default-workspace\schedule-manager\build'
$exe = Join-Path $dir 'ScheduleManager.exe'
$names = @('week', 'day', 'review', 'stats')
$results = @()

foreach ($i in 0..3) {
    $env:SM_TAB = "$i"
    $p = Start-Process -FilePath $exe -WorkingDirectory $dir -PassThru
    Start-Sleep -Seconds 4
    $alive = -not $p.HasExited
    if ($alive) { Stop-Process -Id $p.Id -Force }
    $results += "tab $i ($($names[$i])) -> alive=$alive"
    Start-Sleep -Milliseconds 700
}

Remove-Item Env:\SM_TAB -ErrorAction SilentlyContinue
$results | ForEach-Object { Write-Host $_ }
