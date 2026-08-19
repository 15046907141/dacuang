#!/bin/bash
# === Cyclone DDS 启动脚本 ===
# 所有 ROS2 节点统一使用 Cyclone DDS (rmw_cyclonedds_cpp)
# 解决 FastDDS rmw_fastrtps#650 死锁 + 跨语言 SHM 通信问题

source /opt/ros/humble/setup.bash
cd /home/hw/hw-ros2/ros2
source install/setup.bash

export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp
export CYCLONEDDS_URI=file:///tmp/cyclonedds.xml
# 移除 FastDDS 配置（不再使用）
unset FASTRTPS_DEFAULT_PROFILES_FILE

echo "=== RMW 验证 ==="
echo "RMW_IMPLEMENTATION=$RMW_IMPLEMENTATION"
echo "CYCLONEDDS_URI=$CYCLONEDDS_URI"
ros2 doctor --report 2>/dev/null | grep -A3 'middleware' | head -5 || true

echo ""
echo "=== 启动桥接节点 ==="
nohup /home/hw/hw-ros2/ros2/install/qiaojie/lib/qiaojie/airsim_bridge_node \
  --ros-args -p host_ip:=172.22.112.1 -p host_port:=41451 -p camera_frequency:=10 \
  > /tmp/bridge_node.log 2>&1 &
BRIDGE_PID=$!
echo "桥接节点 PID: $BRIDGE_PID"

echo "等待桥接节点初始化 (8s)..."
sleep 8
echo ""
echo "=== 桥接节点日志 (前30行) ==="
head -30 /tmp/bridge_node.log

echo ""
echo "=== 启动频率检测节点 ==="
nohup python3 /tmp/sensor_frequency_monitor.py > /tmp/freq_monitor.log 2>&1 &
FREQ_PID=$!
echo "频率检测节点 PID: $FREQ_PID"

echo "等待频率检测节点初始化 (3s)..."
sleep 3

echo ""
echo "=== 启动避障节点 ==="
nohup /home/hw/hw-ros2/ros2/install/hw_bzxt_v1/lib/hw_bzxt_v1/hw_bzxt_v1_placeholder \
  > /tmp/bzxt_node.log 2>&1 &
BZXT_PID=$!
echo "避障节点 PID: $BZXT_PID"

echo "等待避障节点初始化 (6s)..."
sleep 6

echo ""
echo "========================================="
echo "=== 所有节点启动完成，状态汇总 ==="
echo "========================================="
echo "桥接节点 PID: $BRIDGE_PID (运行: $(kill -0 $BRIDGE_PID 2>/dev/null && echo YES || echo NO))"
echo "频率检测 PID: $FREQ_PID (运行: $(kill -0 $FREQ_PID 2>/dev/null && echo YES || echo NO))"
echo "避障节点 PID: $BZXT_PID (运行: $(kill -0 $BZXT_PID 2>/dev/null && echo YES || echo NO))"

echo ""
echo "=== ROS2 节点列表 ==="
timeout 5 ros2 node list 2>&1

echo ""
echo "=== 避障节点日志 (前30行) ==="
head -30 /tmp/bzxt_node.log
