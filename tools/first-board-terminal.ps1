# first-board terminal
# Finds the board by its USB ID (VID 0483 / PID 5740), opens its COM port
# and shows everything it prints. Keys you type are sent to the board.
#   i = info report, s = rescan I2C, h = help, q = quit this window

$VidPid = 'VID_0483&PID_5740'
$Host.UI.RawUI.WindowTitle = 'first-board terminal'

function Find-BoardPort {
    $devs = Get-CimInstance Win32_PnPEntity -Filter "PNPDeviceID LIKE '%$VidPid%'" -ErrorAction SilentlyContinue
    foreach ($d in $devs) {
        if ($d.Name -match '\((COM\d+)\)') { return $Matches[1] }
    }
    return $null
}

function Test-Quit {
    if ([Console]::KeyAvailable) {
        $k = [Console]::ReadKey($true)
        if ($k.KeyChar -eq 'q' -or $k.KeyChar -eq 'Q') { exit 0 }
    }
}

Write-Host ''
Write-Host '  first-board v1.0 terminal' -ForegroundColor Cyan
Write-Host '  keys: i = info, s = rescan I2C, h = help, q = quit' -ForegroundColor DarkCyan
Write-Host ''

while ($true) {
    $port = Find-BoardPort
    if (-not $port) {
        Write-Host 'Waiting for first-board... plug it in (q = quit)' -ForegroundColor Yellow
        while (-not $port) {
            Test-Quit
            Start-Sleep -Milliseconds 500
            $port = Find-BoardPort
        }
    }

    $sp = New-Object System.IO.Ports.SerialPort $port, 115200
    $sp.DtrEnable = $true      # the board prints its report when DTR goes high
    $sp.RtsEnable = $true

    try {
        $sp.Open()
    } catch {
        Write-Host "$port is busy. Close any other terminal using it (for example an old PowerShell window)." -ForegroundColor Red
        $sp.Dispose()
        for ($i = 0; $i -lt 6; $i++) { Test-Quit; Start-Sleep -Milliseconds 500 }
        continue
    }

    Write-Host "Connected to first-board on $port" -ForegroundColor Green
    try {
        while ($true) {
            if ($sp.BytesToRead -gt 0) { Write-Host -NoNewline $sp.ReadExisting() }
            if ([Console]::KeyAvailable) {
                $k = [Console]::ReadKey($true)
                if ($k.KeyChar -eq 'q' -or $k.KeyChar -eq 'Q') { $sp.Close(); exit 0 }
                $sp.Write([string]$k.KeyChar)
            }
            Start-Sleep -Milliseconds 20
        }
    } catch {
        Write-Host ''
        Write-Host 'Board disconnected.' -ForegroundColor Yellow
    } finally {
        try { if ($sp.IsOpen) { $sp.Close() } } catch { }
        $sp.Dispose()
    }
    Start-Sleep -Milliseconds 500
}
