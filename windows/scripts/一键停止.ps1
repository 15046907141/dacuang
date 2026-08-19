# ============================================================
# AirSim + PX4 + ROS2 Stop Script
# ============================================================
# This script stops all simulation components (6 total)
#   1. Frequency Monitor
#   2. hw_bzxt_v1 Avoidance Node
#   3. ROS2 Bridge Node
#   4. Micro XRCE-DDS Agent
#   5. PX4 SITL
#   6. AirSim Simulator
# ============================================================

Write-Host "============================================" -ForegroundColor Cyan
Write-Host "  AirSim + PX4 + ROS2 Stop Script" -ForegroundColor Cyan
Write-Host "============================================" -ForegroundColor Cyan
Write-Host ""

# ========== Stop Frequency Monitor ==========
Write-Host "[1/6] Stopping Frequency Monitor..." -ForegroundColor Yellow
wsl bash -c "pkill -f sensor_frequency_monitor" 2>$null
Write-Host "  Stopped" -ForegroundColor Green

# ========== Stop hw_bzxt_v1 Avoidance Node ==========
Write-Host "[2/6] Stopping hw_bzxt_v1 Avoidance Node..." -ForegroundColor Yellow
wsl bash -c "pkill -f hw_bzxt_v1_placeholder" 2>$null
Write-Host "  Stopped" -ForegroundColor Green

# ========== Stop ROS2 Bridge Node ==========
Write-Host "[3/6] Stopping ROS2 Bridge Node..." -ForegroundColor Yellow
wsl bash -c "pkill -f airsim_bridge_node" 2>$null
Write-Host "  Stopped" -ForegroundColor Green

# ========== Stop XRCE-DDS Agent ==========
Write-Host "[4/6] Stopping Micro XRCE-DDS Agent..." -ForegroundColor Yellow
wsl bash -c "pkill -f MicroXRCEAgent" 2>$null
Write-Host "  Stopped" -ForegroundColor Green

# ========== Stop PX4 SITL ==========
Write-Host "[5/6] Stopping PX4 SITL..." -ForegroundColor Yellow
wsl bash -c "pkill -f px4_sitl" 2>$null
Write-Host "  Stopped" -ForegroundColor Green

# ========== Stop AirSim ==========
Write-Host "[6/6] Stopping AirSim simulator..." -ForegroundColor Yellow
Stop-Process -Name Blocks -Force -ErrorAction SilentlyContinue
Write-Host "  Stopped" -ForegroundColor Green

# ========== Clean up temp files ==========
Write-Host ""
Write-Host "Cleaning up temporary files..." -ForegroundColor Gray
wsl bash -c "rm -rf /tmp/airsim_startup" 2>$null
Remove-Item "$env:TEMP\start_px4.sh" -ErrorAction SilentlyContinue
Remove-Item "$env:TEMP\start_xrce.sh" -ErrorAction SilentlyContinue
Remove-Item "$env:TEMP\start_bridge.sh" -ErrorAction SilentlyContinue
Remove-Item "$env:TEMP\start_freqmon.sh" -ErrorAction SilentlyContinue
Remove-Item "$env:TEMP\start_bzxt.sh" -ErrorAction SilentlyContinue

# ========== Done ==========
Write-Host ""
Write-Host "============================================" -ForegroundColor Green
Write-Host "  All components stopped!" -ForegroundColor Green
Write-Host "============================================" -ForegroundColor Green
Write-Host ""

Read-Host "Press Enter to exit"