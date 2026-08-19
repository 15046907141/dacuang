#!/usr/bin/env python3
# 修复 placeholder_node.cpp 中的递归死锁
# 问题: imuCallback 持有 imu_mutex_ 后调用 updateVehiclePoseFromIMU()
#       该函数又尝试获取 imu_mutex_ (std::mutex 不支持递归锁定) -> 死锁
# 修复: 移除 updateVehiclePoseFromIMU() 内部的锁, 调用者负责锁

import re

src_path = '/home/hw/hw-ros2/ros2/src/hw_bzxt_v1/src/placeholder_node.cpp'

with open(src_path, 'r', encoding='utf-8') as f:
    content = f.read()

# 备份
with open(src_path + '.bak_recursive_deadlock', 'w', encoding='utf-8') as f:
    f.write(content)

# 修复: 移除 updateVehiclePoseFromIMU 内部的 lock_guard
old = '''void PlaceholderNode::updateVehiclePoseFromIMU()
{
  std::lock_guard<std::mutex> lock(imu_mutex_);
  if (!latest_imu_) return;'''

new = '''void PlaceholderNode::updateVehiclePoseFromIMU()
{
  // NOTE: 调用者 imuCallback 必须已持有 imu_mutex_ (避免递归死锁, std::mutex 不支持递归锁定)
  if (!latest_imu_) return;'''

if old in content:
    content = content.replace(old, new)
    with open(src_path, 'w', encoding='utf-8') as f:
        f.write(content)
    print("✅ 修复成功: 移除 updateVehiclePoseFromIMU() 内部的递归锁")
else:
    print("❌ 未找到目标代码, 请检查文件内容")
    # 尝试查找
    import sys
    for i, line in enumerate(content.split('\n'), 1):
        if 'updateVehiclePoseFromIMU' in line or (i >= 631 and i <= 640):
            print(f"{i}: {line}")
