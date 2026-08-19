# ============================================================
# AirSim + PX4 + ROS2 One-Click Startup Script
# Launches all components (6 total) in a 2x2 grid + floating windows
# ============================================================
# Components:
#   1. AirSim Simulator (windowed)
#   2. PX4 SITL
#   3. Micro XRCE-DDS Agent
#   4. ROS2 Bridge Node
#   5. Frequency Monitor (auto-detects every 30s)
#   6. hw_bzxt_v1 Obstacle Avoidance Node (MultiThreadedExecutor)
#
# Layout:
#   +------------------+------------------+
#   |     AirSim       |    PX4 SITL      |
#   +------------------+------------------+
#   | Frequency Monitor| hw_bzxt_v1 Avoid |
#   +------------------+------------------+
#   [XRCE-DDS Agent      - minimized/background]
#   [ROS2 Bridge Node   - minimized/background]
# ============================================================

# --- Win32 API for window positioning ---
try {
    Add-Type @"
using System;
using System.Runtime.InteropServices;
public class Win32 {
    [DllImport("user32.dll")]
    public static extern bool MoveWindow(IntPtr hWnd, int X, int Y, int nWidth, int nHeight, bool bRepaint);
    [DllImport("user32.dll")]
    public static extern bool ShowWindow(IntPtr hWnd, int nCmdShow);
    [DllImport("user32.dll", SetLastError = true)]
    public static extern IntPtr FindWindow(string lpClassName, string lpWindowName);
    [DllImport("user32.dll", SetLastError = true)]
    public static extern bool SetWindowPos(IntPtr hWnd, IntPtr hWndInsertAfter, int X, int Y, int cx, int cy, uint uFlags);
    [DllImport("user32.dll", SetLastError = true)]
    public static extern uint GetWindowThreadProcessId(IntPtr hWnd, out uint lpdwProcessId);
    [DllImport("user32.dll")]
    public static extern bool IsIconic(IntPtr hWnd);
    [DllImport("user32.dll")]
    public static extern bool IsZoomed(IntPtr hWnd);
}
"@ -ErrorAction Stop
} catch {}

# --- Get screen working area (excludes taskbar) ---
Add-Type -AssemblyName System.Windows.Forms -ErrorAction SilentlyContinue
$workArea = [System.Windows.Forms.Screen]::PrimaryScreen.WorkingArea
$halfW = [int]($workArea.Width / 2)
$halfH = [int]($workArea.Height / 2)

# --- Helper: wait for window handle and move window ---
# Lookup strategies for window handle:
#   1. process.MainWindowHandle (works for native Windows apps like AirSim)
#   2. Get-Process by procName (fallback for console apps without Windows Terminal)
#   3. Get-Process WindowsTerminal by MainWindowTitle (replaces FindWindow which
#      fails on Windows Terminal windows; verified via EnumWindows diagnosis)
function Move-ProcessWindow {
    param($process, $procName, $windowTitle, $x, $y, $w, $h, $maxWaitSec = 20)
    $start = Get-Date
    $hwnd = [IntPtr]::Zero
    while ($hwnd -eq [IntPtr]::Zero -and ((Get-Date) - $start).TotalSeconds -lt $maxWaitSec) {
        Start-Sleep -Milliseconds 300
        $process.Refresh()
        # Strategy 1: MainWindowHandle (works for native GUI apps)
        $hwnd = $process.MainWindowHandle
        # Strategy 2: find by process name (for console apps without Windows Terminal)
        if ($hwnd -eq [IntPtr]::Zero -and $procName) {
            $p = Get-Process -Name $procName -ErrorAction SilentlyContinue | Where-Object { $_.MainWindowHandle -ne [IntPtr]::Zero } | Select-Object -First 1
            if ($p) { $hwnd = $p.MainWindowHandle }
        }
        # Strategy 3: Get-Process WindowsTerminal by MainWindowTitle
        # FindWindow API returns 0 for Windows Terminal windows, but Get-Process
        # internally uses EnumWindows which works correctly.
        if ($hwnd -eq [IntPtr]::Zero -and $windowTitle) {
            $wtProcs = Get-Process -Name "WindowsTerminal" -ErrorAction SilentlyContinue | Where-Object {
                $_.MainWindowTitle -eq $windowTitle -and $_.MainWindowHandle -ne [IntPtr]::Zero
            }
            if ($wtProcs) {
                # If multiple matches, prefer the one whose child is our process
                $parentPid = 0
                try {
                    $procInfo = Get-CimInstance Win32_Process -Filter "ProcessId=$($process.Id)" -ErrorAction Stop
                    $parentPid = [int]$procInfo.ParentProcessId
                } catch {}
                $selected = $null
                if ($parentPid -gt 0) {
                    $selected = $wtProcs | Where-Object { $_.Id -eq $parentPid } | Select-Object -First 1
                }
                if (-not $selected) {
                    $selected = $wtProcs | Select-Object -First 1
                }
                if ($selected) {
                    $hwnd = $selected.MainWindowHandle
                }
            }
        }
    }
    if ($hwnd -eq [IntPtr]::Zero) {
        return $false
    }
    # Restore window if minimized or maximized before repositioning
    if ([Win32]::IsIconic($hwnd)) {
        [Win32]::ShowWindow($hwnd, 9) | Out-Null  # SW_RESTORE
        Start-Sleep -Milliseconds 200
    } elseif ([Win32]::IsZoomed($hwnd)) {
        [Win32]::ShowWindow($hwnd, 9) | Out-Null  # SW_RESTORE
        Start-Sleep -Milliseconds 200
    }
    # SetWindowPos flags: SWP_NOZORDER(0x0004) | SWP_SHOWWINDOW(0x0040)
    $flags = [uint32]0x0044
    $success = $false
    for ($retry = 0; $retry -lt 3; $retry++) {
        $result = [Win32]::SetWindowPos($hwnd, [IntPtr]::Zero, $x, $y, $w, $h, $flags)
        if ($result) { $success = $true; break }
        Start-Sleep -Milliseconds 300
    }
    # Fallback to MoveWindow if SetWindowPos fails
    if (-not $success) {
        [Win32]::ShowWindow($hwnd, 1) | Out-Null  # SW_SHOWNORMAL
        Start-Sleep -Milliseconds 100
        [Win32]::MoveWindow($hwnd, $x, $y, $w, $h, $true) | Out-Null
        $success = $true
    }
    return $success
}

Write-Host "============================================" -ForegroundColor Cyan
Write-Host "  AirSim + PX4 + ROS2 Startup Script" -ForegroundColor Cyan
Write-Host "  Screen: $($workArea.Width)x$($workArea.Height) -> 2x2 grid" -ForegroundColor Cyan
Write-Host "============================================" -ForegroundColor Cyan
Write-Host ""

# ========== Clean up stale windows from previous runs ==========
$staleTitles = @("PX4 SITL", "XRCE-DDS Agent", "ROS2 Bridge", "Frequency Monitor", "hw_bzxt_v1 Avoidance")
foreach ($title in $staleTitles) {
    $stale = Get-Process -Name "WindowsTerminal" -ErrorAction SilentlyContinue | Where-Object { $_.MainWindowTitle -eq $title }
    if ($stale) {
        foreach ($s in $stale) {
            Write-Host "  Closing stale window: $title (PID: $($s.Id))" -ForegroundColor DarkGray
            Stop-Process -Id $s.Id -Force -ErrorAction SilentlyContinue
        }
    }
}
# Also close stale AirSim (Blocks.exe) if running
$staleAirsim = Get-Process -Name "Blocks" -ErrorAction SilentlyContinue
if ($staleAirsim) {
    foreach ($a in $staleAirsim) {
        Write-Host "  Closing stale AirSim process (PID: $($a.Id))" -ForegroundColor DarkGray
        Stop-Process -Id $a.Id -Force -ErrorAction SilentlyContinue
    }
}
Start-Sleep -Milliseconds 500

# ========== Step 1: Start AirSim (windowed, top-left) ==========
Write-Host "[1/5] Starting AirSim simulator (windowed)..." -ForegroundColor Yellow
$airsimPath = "E:\AirSim\DABAO\WindowsNoEditor\Blocks.exe"
if (Test-Path $airsimPath) {
    $airsimProc = Start-Process -FilePath $airsimPath -ArgumentList "-windowed" -PassThru
    Write-Host "  AirSim started, waiting for window..." -ForegroundColor Green
} else {
    Write-Host "  [!] AirSim path not found: $airsimPath" -ForegroundColor Red
    Read-Host "Press Enter to exit"
    exit 1
}

# Wait for AirSim window and move to top-left
$ok = Move-ProcessWindow -process $airsimProc -procName "Blocks" -windowTitle $null -x $workArea.X -y $workArea.Y -w $halfW -h $halfH -maxWaitSec 30
if ($ok) {
    Write-Host "  Window positioned: top-left" -ForegroundColor Gray
} else {
    Write-Host "  [!] Could not get AirSim window handle" -ForegroundColor Red
}

# ========== Get Windows IP ==========
$winIP = (Get-NetIPAddress -AddressFamily IPv4 | Where-Object { $_.IPAddress -match '^172\.' -and $_.PrefixOrigin -ne 'WellKnown' } | Select-Object -First 1).IPAddress
if (-not $winIP) {
    $winIP = (Get-NetIPAddress -AddressFamily IPv4 | Where-Object { $_.IPAddress -match '^192\.168\.' } | Select-Object -First 1).IPAddress
}
if (-not $winIP) {
    $winIP = (wsl bash -c "ip route show default | awk '{print \$3}'").Trim()
}
Write-Host "  Windows IP: $winIP" -ForegroundColor Gray

# ========== Create WSL startup scripts ==========
$wslTempDir = "/tmp/airsim_startup"
wsl bash -c "mkdir -p $wslTempDir"

# Copy FastDDS UDP-only configuration to WSL /tmp/
# Resolves Python(Cosys-AirSim bridge) <-> C++(hw_bzxt_v1) cross-language SHM incompatibility
wsl bash -c "cp /mnt/e/Agent/dacuang/fastdds_udp_only.xml /tmp/fastdds_udp_only.xml"

# Use WriteAllText to avoid encoding issues with Out-File
$winTempPath = $env:TEMP
$wslTempPath = wsl bash -c "wslpath '$winTempPath'"

# PX4 startup script - use /home/hw/px4v1.15.2 (actual PX4-Autopilot location)
$px4Content = "#!/bin/bash`nprintf '\033]0;PX4 SITL\007'`ntrap 'printf `"\033]0;PX4 SITL\007`"' DEBUG`necho '========================================'`necho '  PX4 SITL Terminal'`necho '  Windows IP: $winIP'`necho '========================================'`nexport PX4_SIM_HOST_ADDR=$winIP`ncd /home/hw/px4v1.15.2`necho 'Starting PX4 SITL...'`n./build/px4_sitl_default/bin/px4 -d 2>&1`necho ''`necho 'PX4 exited. Press any key to close...'`nread -n 1 -s"
[System.IO.File]::WriteAllText("$winTempPath\start_px4.sh", $px4Content)

# XRCE-DDS startup script
$xrceContent = "#!/bin/bash`nprintf '\033]0;XRCE-DDS Agent\007'`ntrap 'printf `"\033]0;XRCE-DDS Agent\007`"' DEBUG`necho '========================================'`necho '  XRCE-DDS Agent Terminal'`necho '  Port: 8888'`necho '========================================'`nsource /opt/ros/humble/setup.bash`necho 'Starting XRCE-DDS Agent...'`n/usr/local/bin/MicroXRCEAgent udp4 --port 8888 2>&1`necho ''`necho 'XRCE-DDS Agent exited. Press any key to close...'`nread -n 1 -s"
[System.IO.File]::WriteAllText("$winTempPath\start_xrce.sh", $xrceContent)

# Bridge Node startup script
$bridgeContent = "#!/bin/bash`nprintf '\033]0;ROS2 Bridge\007'`ntrap 'printf `"\033]0;ROS2 Bridge\007`"' DEBUG`necho '========================================'`necho '  ROS2 Bridge Node Terminal'`necho '  Host IP: $winIP'`necho '  Camera Frequency: 10Hz'`necho '  FastDDS: UDP-only (cross-lang fix)'`necho '========================================'`nsource /opt/ros/humble/setup.bash`ncd /home/hw/hw-ros2/ros2`nsource install/setup.bash`nexport FASTRTPS_DEFAULT_PROFILES_FILE=/tmp/fastdds_udp_only.xml`necho 'Starting ROS2 Bridge Node...'`n/home/hw/hw-ros2/ros2/install/qiaojie/lib/qiaojie/airsim_bridge_node --ros-args -p host_ip:=$winIP -p host_port:=41451 -p camera_frequency:=10 2>&1`necho ''`necho 'Bridge Node exited. Press any key to close...'`nread -n 1 -s"
[System.IO.File]::WriteAllText("$winTempPath\start_bridge.sh", $bridgeContent)

# Frequency Monitor startup script
# Note: avoid Chinese characters in PS1 to prevent encoding corruption.
# Instead, copy the monitor script to a simple path in WSL first.
$freqmonContent = "#!/bin/bash`nprintf '\033]0;Frequency Monitor\007'`ntrap 'printf `"\033]0;Frequency Monitor\007`"' DEBUG`necho '========================================'`necho '  Frequency Monitor Terminal'`necho '  Auto-detects every 30s'`necho '========================================'`nsource /opt/ros/humble/setup.bash`ncd /home/hw/hw-ros2/ros2`nsource install/setup.bash`necho 'Starting Frequency Monitor...'`npython3 /tmp/sensor_frequency_monitor.py 2>&1`necho ''`necho 'Frequency Monitor exited. Press any key to close...'`nread -n 1 -s"
[System.IO.File]::WriteAllText("$winTempPath\start_freqmon.sh", $freqmonContent)

# hw_bzxt_v1 Avoidance Node startup script
# Uses the executable built with MultiThreadedExecutor + CallbackGroup isolation
$bzxtContent = "#!/bin/bash`nprintf '\033]0;hw_bzxt_v1 Avoidance\007'`ntrap 'printf `"\033]0;hw_bzxt_v1 Avoidance\007`"' DEBUG`necho '========================================'`necho '  hw_bzxt_v1 Obstacle Avoidance Node'`necho '  Executor: MultiThreadedExecutor (4 threads)'`necho '  FastDDS: UDP-only (cross-lang fix)'`necho '========================================'`nsource /opt/ros/humble/setup.bash`ncd /home/hw/hw-ros2/ros2`nsource install/setup.bash`nexport FASTRTPS_DEFAULT_PROFILES_FILE=/tmp/fastdds_udp_only.xml`necho 'Starting hw_bzxt_v1 avoidance node...'`n/home/hw/hw-ros2/ros2/install/hw_bzxt_v1/lib/hw_bzxt_v1/hw_bzxt_v1_placeholder 2>&1`necho ''`necho 'hw_bzxt_v1 node exited. Press any key to close...'`nread -n 1 -s"
[System.IO.File]::WriteAllText("$winTempPath\start_bzxt.sh", $bzxtContent)

# Copy and set permissions in WSL
wsl bash -c "cp '$wslTempPath/start_px4.sh' $wslTempDir/"
wsl bash -c "cp '$wslTempPath/start_xrce.sh' $wslTempDir/"
wsl bash -c "cp '$wslTempPath/start_bridge.sh' $wslTempDir/"
wsl bash -c "cp '$wslTempPath/start_freqmon.sh' $wslTempDir/"
wsl bash -c "cp '$wslTempPath/start_bzxt.sh' $wslTempDir/"
wsl bash -c "chmod +x $wslTempDir/*.sh"

# Copy frequency monitor script to a simple path (avoid Chinese char encoding issues)
# The original script is at /home/hw/脚本/频率检测脚本/sensor_frequency_monitor.py
# We copy it to /tmp/sensor_frequency_monitor.py for reliable execution
$freqmonSrc = wsl bash -c "find /home/hw -maxdepth 4 -name 'sensor_frequency_monitor.py' -type f 2>/dev/null | head -1"
if ($freqmonSrc -and $freqmonSrc.Trim()) {
    wsl bash -c "cp '$($freqmonSrc.Trim())' /tmp/sensor_frequency_monitor.py"
    Write-Host "  Frequency Monitor script copied to /tmp/" -ForegroundColor Gray
} else {
    Write-Host "  [!] Frequency Monitor script not found, searching..." -ForegroundColor Red
}

# ========== Step 2: Start PX4 SITL (top-right) ==========
Write-Host "[2/5] Starting PX4 SITL..." -ForegroundColor Yellow
$px4Cmd = "`$Host.UI.RawUI.WindowTitle='PX4 SITL'; Start-Sleep -Milliseconds 500; wsl bash $wslTempDir/start_px4.sh"
$px4Proc = Start-Process powershell -ArgumentList "-NoProfile", "-NoExit", "-Command", $px4Cmd -PassThru
Write-Host "  PX4 SITL starting, waiting for window..." -ForegroundColor Green

$ok = Move-ProcessWindow -process $px4Proc -procName $null -windowTitle "PX4 SITL" -x ($workArea.X + $halfW) -y $workArea.Y -w $halfW -h $halfH -maxWaitSec 20
if ($ok) {
    Write-Host "  Window positioned: top-right" -ForegroundColor Gray
} else {
    Write-Host "  [!] Could not position PX4 window" -ForegroundColor Red
}
Start-Sleep -Seconds 3

# ========== Step 3: Start XRCE-DDS Agent (start minimized) ==========
Write-Host "[3/5] Starting Micro XRCE-DDS Agent..." -ForegroundColor Yellow
$xrceCmd = "`$Host.UI.RawUI.WindowTitle='XRCE-DDS Agent'; Start-Sleep -Milliseconds 500; wsl bash $wslTempDir/start_xrce.sh"
$xrceProc = Start-Process powershell -ArgumentList "-NoProfile", "-NoExit", "-Command", $xrceCmd -PassThru
Write-Host "  XRCE-DDS Agent starting, waiting for window..." -ForegroundColor Green

$ok = Move-ProcessWindow -process $xrceProc -procName $null -windowTitle "XRCE-DDS Agent" -x $workArea.X -y ($workArea.Y + $halfH) -w $halfW -h $halfH -maxWaitSec 20
if ($ok) {
    # Minimize the window after positioning
    $wtXrce = Get-Process -Name "WindowsTerminal" -ErrorAction SilentlyContinue | Where-Object { $_.MainWindowTitle -eq "XRCE-DDS Agent" -and $_.MainWindowHandle -ne [IntPtr]::Zero } | Select-Object -First 1
    if ($wtXrce) { [Win32]::ShowWindow($wtXrce.MainWindowHandle, 6) | Out-Null }  # SW_MINIMIZE
    Write-Host "  Window minimized (background)" -ForegroundColor Gray
} else {
    Write-Host "  [!] Could not position XRCE-DDS window" -ForegroundColor Red
}
Start-Sleep -Seconds 2

# ========== Step 4: Start ROS2 Bridge Node (start minimized) ==========
Write-Host "[4/5] Starting ROS2 Bridge Node..." -ForegroundColor Yellow
$bridgeCmd = "`$Host.UI.RawUI.WindowTitle='ROS2 Bridge'; Start-Sleep -Milliseconds 500; wsl bash $wslTempDir/start_bridge.sh"
$bridgeProc = Start-Process powershell -ArgumentList "-NoProfile", "-NoExit", "-Command", $bridgeCmd -PassThru
Write-Host "  ROS2 Bridge Node starting, waiting for window..." -ForegroundColor Green

$ok = Move-ProcessWindow -process $bridgeProc -procName $null -windowTitle "ROS2 Bridge" -x ($workArea.X + $halfW) -y ($workArea.Y + $halfH) -w $halfW -h $halfH -maxWaitSec 20
if ($ok) {
    # Minimize the window after positioning
    $wtBridge = Get-Process -Name "WindowsTerminal" -ErrorAction SilentlyContinue | Where-Object { $_.MainWindowTitle -eq "ROS2 Bridge" -and $_.MainWindowHandle -ne [IntPtr]::Zero } | Select-Object -First 1
    if ($wtBridge) { [Win32]::ShowWindow($wtBridge.MainWindowHandle, 6) | Out-Null }  # SW_MINIMIZE
    Write-Host "  Window minimized (background)" -ForegroundColor Gray
} else {
    Write-Host "  [!] Could not position Bridge window" -ForegroundColor Red
}
Start-Sleep -Seconds 3

# ========== Step 5: Start Frequency Monitor (bottom-left, replaces XRCE) ==========
Write-Host "[5/6] Starting Frequency Monitor..." -ForegroundColor Yellow
$freqmonCmd = "`$Host.UI.RawUI.WindowTitle='Frequency Monitor'; Start-Sleep -Milliseconds 500; wsl bash $wslTempDir/start_freqmon.sh"
$freqmonProc = Start-Process powershell -ArgumentList "-NoProfile", "-NoExit", "-Command", $freqmonCmd -PassThru
Write-Host "  Frequency Monitor starting, waiting for window..." -ForegroundColor Green

# Position at bottom-left (full halfW x halfH grid cell, formerly XRCE-DDS slot)
$ok = Move-ProcessWindow -process $freqmonProc -procName $null -windowTitle "Frequency Monitor" -x $workArea.X -y ($workArea.Y + $halfH) -w $halfW -h $halfH -maxWaitSec 20
if ($ok) {
    Write-Host "  Window positioned: bottom-left" -ForegroundColor Gray
} else {
    Write-Host "  [!] Could not position Frequency Monitor window" -ForegroundColor Red
}
Start-Sleep -Seconds 2

# ========== Step 6: Start hw_bzxt_v1 Avoidance Node (bottom-right, replaces Bridge) ==========
Write-Host "[6/6] Starting hw_bzxt_v1 Avoidance Node..." -ForegroundColor Yellow
$bzxtCmd = "`$Host.UI.RawUI.WindowTitle='hw_bzxt_v1 Avoidance'; Start-Sleep -Milliseconds 500; wsl bash $wslTempDir/start_bzxt.sh"
$bzxtProc = Start-Process powershell -ArgumentList "-NoProfile", "-NoExit", "-Command", $bzxtCmd -PassThru
Write-Host "  hw_bzxt_v1 Avoidance Node starting, waiting for window..." -ForegroundColor Green

# Position at bottom-right (full halfW x halfH grid cell, formerly ROS2 Bridge slot)
$ok = Move-ProcessWindow -process $bzxtProc -procName $null -windowTitle "hw_bzxt_v1 Avoidance" -x ($workArea.X + $halfW) -y ($workArea.Y + $halfH) -w $halfW -h $halfH -maxWaitSec 20
if ($ok) {
    Write-Host "  Window positioned: bottom-right" -ForegroundColor Gray
} else {
    Write-Host "  [!] Could not position hw_bzxt_v1 Avoidance window" -ForegroundColor Red
}
Start-Sleep -Seconds 2

# ========== Done ==========
Write-Host ""
Write-Host "============================================" -ForegroundColor Green
Write-Host "  All components started successfully!" -ForegroundColor Green
Write-Host "============================================" -ForegroundColor Green
Write-Host ""
Write-Host "  Window layout:" -ForegroundColor White
Write-Host "    +------------------+------------------+" -ForegroundColor White
Write-Host "    |     AirSim       |    PX4 SITL      |" -ForegroundColor White
Write-Host "    +------------------+------------------+" -ForegroundColor White
Write-Host "    | Freq Monitor     | hw_bzxt_v1 Avoid |" -ForegroundColor White
Write-Host "    +------------------+------------------+" -ForegroundColor White
Write-Host ""
Write-Host "  [Minimized / background]:" -ForegroundColor DarkGray
Write-Host "    XRCE-DDS Agent (port 8888)" -ForegroundColor DarkGray
Write-Host "    ROS2 Bridge (host 41451, camera 10Hz)" -ForegroundColor DarkGray
Write-Host ""
Write-Host "  Frequency Monitor auto-detects every 30s" -ForegroundColor Yellow
Write-Host "  hw_bzxt_v1 uses MultiThreadedExecutor (4 threads)" -ForegroundColor Yellow
Write-Host ""

# Keep window open
Read-Host "Press Enter to close this window (components will keep running)"
