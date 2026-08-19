#!/usr/bin/env python3
# 更新 placeholder_node.cpp 中的注释，反映实际状态：
# 1. DDS 已从 FastRTPS 切换到 Cyclone DDS
# 2. 真实根因是递归 mutex 死锁（不是 FastDDS #650）
# 3. SingleThreadedExecutor 仍保留（Cyclone DDS 下可考虑切回 MultiThreadedExecutor）

src_path = '/home/hw/hw-ros2/ros2/src/hw_bzxt_v1/src/placeholder_node.cpp'

with open(src_path, 'r', encoding='utf-8') as f:
    content = f.read()

# 修改1: main 函数前的注释块（第710行附近）
old_comment = '''// Main function using SingleThreadedExecutor (FastDDS deadlock workaround).
//
// IMPORTANT: Switched from MultiThreadedExecutor to SingleThreadedExecutor due to
// FastDDS + rmw_fastrtps deadlock bug (rmw_fastrtps #650, not fixed in 6.2.10).
//   - Symptom: lidarCallback triggers once, then all callbacks stop;
//     all threads stuck in futex_/skb_wa state; CPU ~0.9%
//   - GitHub: https://github.com/ros2/rmw_fastrtps/issues/650
//   - Cause: PR #633 "Use Fast-DDS Waitsets instead of listeners" (6.2.2)
// SingleThreadedExecutor is starvation-free and deadlock-free by design.
// Callback groups are still bound (code unchanged) for future migration
// to MultiThreadedExecutor once the bug is fixed or when using Cyclone DDS.
//
// Official docs:
//   http://docs.ros.org/en/humble/How-To-Guides/Using-callback-groups.html
//   http://docs.ros.org/en/humble/Concepts/Intermediate/About-Executors.html'''

new_comment = '''// Main function using SingleThreadedExecutor.
//
// 历史: 曾误判为 FastDDS rmw_fastrtps#650 死锁, 实际根因是 imuCallback 递归
//       mutex 死锁 (updateVehiclePoseFromIMU 重复获取 imu_mutex_), 已于
//       2026-08-19 修复 (移除内部锁, 调用者负责锁).
// DDS:  2026-08-19 从 FastRTPS 切换到 Cyclone DDS (rmw_cyclonedds_cpp 1.3.4),
//       更稳定, 避免 FastRTPS 跨语言 SHM 通信问题.
// 现状: SingleThreadedExecutor + Cyclone DDS, 全链路验证通过 (2026-08-19):
//        - lidarCallback 6 LiDAR 持续触发
//        - detectionTimerCallback / statusTimerCallback 10Hz 稳定
//        - status 话题 10Hz, obstacle_detected=true
// 后续: Cyclone DDS 下可考虑切回 MultiThreadedExecutor 提升并发性能.
//
// Official docs:
//   http://docs.ros.org/en/humble/How-To-Guides/Using-callback-groups.html
//   http://docs.ros.org/en/humble/Concepts/Intermediate/About-Executors.html'''

if old_comment in content:
    content = content.replace(old_comment, new_comment)
    print("✅ 修改1: main 函数注释块已更新")
else:
    print("❌ 修改1: 未找到 main 函数注释块")

# 修改2: executor 创建处的注释 + RCLCPP_INFO 日志
old_code = '''  // SingleThreadedExecutor: deadlock-free with FastDDS (avoids rmw_fastrtps #650)
  rclcpp::executors::SingleThreadedExecutor executor;
  // add_node() auto-registers default + all custom callback groups
  // (because create_callback_group used default automatically_add_to_executor_with_node=true)
  executor.add_node(node);

  RCLCPP_INFO(node->get_logger(),
    "Using SingleThreadedExecutor (FastDDS deadlock workaround rmw_fastrtps#650), %zu custom callback groups auto-registered via add_node()",
    node->get_custom_callback_groups().size());'''

new_code = '''  // SingleThreadedExecutor + Cyclone DDS (2026-08-19 全链路验证通过)
  rclcpp::executors::SingleThreadedExecutor executor;
  // add_node() auto-registers default + all custom callback groups
  // (because create_callback_group used default automatically_add_to_executor_with_node=true)
  executor.add_node(node);

  RCLCPP_INFO(node->get_logger(),
    "Using SingleThreadedExecutor + Cyclone DDS, %zu custom callback groups auto-registered via add_node()",
    node->get_custom_callback_groups().size());'''

if old_code in content:
    content = content.replace(old_code, new_code)
    print("✅ 修改2: executor 创建注释 + RCLCPP_INFO 日志已更新")
else:
    print("❌ 修改2: 未找到 executor 创建代码块")

with open(src_path, 'w', encoding='utf-8') as f:
    f.write(content)
print("\n✅ 文件已保存")
