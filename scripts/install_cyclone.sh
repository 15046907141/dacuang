#!/bin/bash
echo '070909' | sudo -S apt-get update 2>&1 | tail -5
echo ""
echo "=== 安装 Cyclone DDS RMW ==="
echo '070909' | sudo -S apt-get install -y ros-humble-rmw-cyclonedds-cpp 2>&1 | tail -20
echo ""
echo "=== 验证安装 ==="
dpkg -l | grep -iE 'cyclone' 2>&1
echo ""
echo "=== 检查 librmw_cyclonedds ==="
ls -la /opt/ros/humble/lib/librmw_cyclonedds_cpp.so 2>&1
