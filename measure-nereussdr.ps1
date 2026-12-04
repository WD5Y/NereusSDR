# Measure the running NereusSDR process while the radio is connected and the
# panadapter/waterfall is visible.
#
#   powershell -ExecutionPolicy Bypass -File measure-nereussdr.ps1
#
# Run it once with the installed safe build, then with the GPU-instruments
# test build. Compare the CPU and GPU percentages.

param([int]$Seconds = 10)

$proc = Get-Process NereusSDR -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $proc) {
    Write-Host "NereusSDR is not running." -ForegroundColor Yellow
    exit 1
}

$pidApp = $proc.Id
$cores = (Get-CimInstance Win32_ComputerSystem).NumberOfLogicalProcessors
$cpu1 = $proc.TotalProcessorTime.TotalSeconds
$start = Get-Date
$gpu = @()
$samples = [Math]::Max(1, $Seconds * 2)

for ($i = 0; $i -lt $samples; ++$i) {
    $s = (Get-Counter '\GPU Engine(*)\Utilization Percentage' -ErrorAction SilentlyContinue).CounterSamples |
         Where-Object { $_.InstanceName -match "pid_$pidApp" }
    if ($s) {
        $gpu += ($s | Measure-Object CookedValue -Sum).Sum
    }
    Start-Sleep -Milliseconds 500
}

$proc2 = Get-Process -Id $pidApp -ErrorAction SilentlyContinue
if (-not $proc2) {
    Write-Host "NereusSDR exited during the measurement." -ForegroundColor Yellow
    exit 1
}
$cpu2 = $proc2.TotalProcessorTime.TotalSeconds
$dt = ((Get-Date) - $start).TotalSeconds
$cpuPct = (($cpu2 - $cpu1) / $dt / $cores) * 100
$gpuAvg = if ($gpu.Count) { ($gpu | Measure-Object -Average).Average } else { 0 }

Write-Host ("NereusSDR pid {0}: CPU {1:N1}% of {2} logical cores, GPU {3:N1}%" -f `
    $pidApp, $cpuPct, $cores, $gpuAvg) -ForegroundColor Green
