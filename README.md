# 大创 - AirSim + PX4 + ROS2 无人机避障系统联合仿真开发环境

## 项目简介

基于 Windows + WSL 双环境的 AirSim 无人机避障系统联合仿真平台，包含：
- AirSim (UE 4.27) 仿真平台
- PX4 v1.15.2 飞控
- ROS2 Humble + Cyclone DDS
- LiDAR 点云避障节点 (hw_bzxt_v1)

## 仓库结构

```
dacuang/
├── windows/                    # Windows 系统环境
│   ├── AirSim/settings.json    # AirSim 传感器配置 (16传感器)
│   └── scripts/                # 一键启动/停止脚本
├── wsl/                        # WSL (Ubuntu 22.04) 环境
│   ├── ros2_workspace/src/     # ROS2 避障包源码
│   └── environment/           # DDS 配置
├── scripts/                   # 通用辅助脚本
└── docs/                      # 项目文档
```

## 关键技术

| 组件 | 版本 |
|------|------|
| UE 引擎 | 4.27 |
| AirSim | Cosys-AirSim |
| PX4 | v1.15.2 |
| ROS2 | Humble |
| DDS | Cyclone DDS (rmw_cyclonedds_cpp 1.3.4) |
| 避障算法 | PCL (VoxelGrid+RANSAC+EuclideanCluster) + A* |

## 验证状态 (2026-08-19)

- ✅ 避障节点正常接收 6 LiDAR 数据
- ✅ status 话题稳定 10Hz
- ✅ 障碍物检测正常 (obstacle_detected=true)
- ✅ 递归 mutex 死锁已修复

## 详细文档

见 `docs/PROJECT_STATUS_REPORT.md`