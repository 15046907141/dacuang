#!/bin/bash
echo "============================================"
echo "  WSL 残留进程清理"
echo "============================================"

echo ""
echo "=== 清理前：项目相关进程 ==="
ps -ef | grep -iE 'px4_sitl|MicroXRCE|airsim_bridge|sensor_frequency|hw_bzxt_v1|ros2-daemon|ros2 topic|ros2 node' | grep -v grep || echo "无残留"

echo ""
echo "=== 强制终止所有项目相关进程 ==="
pkill -9 -f 'px4_sitl' 2>/dev/null && echo "px4_sitl 已终止" || echo "px4_sitl 无残留"
pkill -9 -f 'MicroXRCE' 2>/dev/null && echo "MicroXRCE 已终止" || echo "MicroXRCE 无残留"
pkill -9 -f 'airsim_bridge' 2>/dev/null && echo "airsim_bridge 已终止" || echo "airsim_bridge 无残留"
pkill -9 -f 'sensor_frequency' 2>/dev/null && echo "sensor_frequency 已终止" || echo "sensor_frequency 无残留"
pkill -9 -f 'hw_bzxt_v1' 2>/dev/null && echo "hw_bzxt_v1 已终止" || echo "hw_bzxt_v1 无残留"
pkill -9 -f 'ros2-daemon' 2>/dev/null && echo "ros2-daemon 已终止" || echo "ros2-daemon 无残留"
pkill -9 -f 'ros2 topic' 2>/dev/null && echo "ros2 topic 已终止" || echo "ros2 topic 无残留"
pkill -9 -f 'ros2 node' 2>/dev/null && echo "ros2 node 已终止" || echo "ros2 node 无残留"
pkill -9 -f 'start_px4' 2>/dev/null && echo "start_px4 已终止" || echo "start_px4 无残留"

sleep 2

echo ""
echo "=== 清理后：项目相关进程（应为空）==="
ps -ef | grep -iE 'px4_sitl|MicroXRCE|airsim_bridge|sensor_frequency|hw_bzxt_v1|ros2-daemon' | grep -v grep || echo "✅ 所有项目进程已清理"

echo ""
echo "=== 端口占用检查 ==="
echo "端口 8888 (DDS Agent):"
ss -tlnp 2>/dev/null | grep ':8888' || echo "  已释放"
echo "端口 4560 (AirSim<->PX4):"
ss -tlnp 2>/dev/null | grep ':4560' || echo "  已释放"
echo "端口 14550 (QGC):"
ss -tlnp 2>/dev/null | grep ':14550' || echo "  已释放"

echo ""
echo "=== 内存使用 ==="
free -h | head -2
