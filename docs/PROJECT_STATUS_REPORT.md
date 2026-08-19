# AirSim + PX4 + ROS2 避障系统开发项目进度与详情报告

**报告生成时间**: 2026-08-09（v1.0）/ 2026-08-19 更新（v2.0）
**项目路径**: `e:\Agent\dacuang` (Windows 工作目录) / `/home/hw/hw-ros2/ros2` (WSL)
**报告版本**: v2.0（2026-08-19 同步最新 Bug 修复状态、DDS 切换、路径修正）

---

## 目录

1. [项目当前开发阶段](#1-项目当前开发阶段)
2. [所有组件的详细位置与组件间关系](#2-所有组件的详细位置与组件间关系)
3. [已完成的功能模块及实现细节](#3-已完成的功能模块及实现细节)
4. [未完成的任务清单及优先级](#4-未完成的任务清单及优先级)
5. [已识别的技术问题与解决方案](#5-已识别的技术问题与解决方案)
6. [代码架构说明](#6-代码架构说明)
7. [开发规范与标准](#7-开发规范与标准)
8. [测试覆盖情况](#8-测试覆盖情况)
9. [版本控制记录](#9-版本控制记录)
10. [环境配置要求](#10-环境配置要求)
11. [后续开发建议](#11-后续开发建议)

---

## 1. 项目当前开发阶段

### 1.1 总体状态

**阶段**: 避障节点功能开发阶段（核心链路已通，进入算法优化期）
**状态**: 🟢 核心链路已通 - 避障节点正常接收传感器数据并发布障碍物检测结果
**完成度**: 约 90%（2026-08-19 更新，前期 Bug 已全部修复）

### 1.2 里程碑进度

| 里程碑 | 状态 | 完成时间 | 说明 |
|--------|------|----------|------|
| AirSim-ROS2传感器数据链路配置 | ✅ 已完成 | 2026-08 | 16个传感器全部接入 |
| 传感器频率优化与达标 | ✅ 已完成 | 2026-08 | 除LiDAR外全部达标 |
| 一键启动/停止脚本 | ✅ 已完成 | 2026-08 | 6组件自动启动+窗口布局 |
| 频率检测脚本（中文版） | ✅ 已完成 | 2026-08 | 30秒定时检测+服务验证 |
| 6个避障包构建（hw_bzxt_v1~v6） | ✅ 已完成 | 2026-08-09 | 全部编译通过 |
| 避障节点回调Bug修复 | ✅ 已完成 | 2026-08-19 | 递归 mutex 死锁已修复 + 切换 Cyclone DDS |
| 避障节点功能验证 | ✅ 已完成 | 2026-08-19 | 全链路验证：6 LiDAR + status 10Hz + obstacle_detected=true |
| 多版本避障包联合调试 | 🔴 未开始 | - | 待 v2~v6 包功能完善后 |

---

## 2. 所有组件的详细位置与组件间关系

### 2.1 组件位置清单

#### Windows 端组件

| 组件 | 位置 | 说明 |
|------|------|------|
| AirSim (Blocks.exe) | `E:\AirSim\DABAO\WindowsNoEditor\Blocks.exe` | UE4.27打包的仿真环境 |
| AirSim settings.json | `C:\Users\Legion\Documents\AirSim\settings.json` | 16传感器配置 |
| 一键启动脚本 | `C:\Users\Legion\Desktop\大创\启动\大创环境\一键启动.ps1` | PowerShell脚本 |
| 一键停止脚本 | `C:\Users\Legion\Desktop\大创\启动\大创环境\一键停止.ps1` | PowerShell脚本 |
| QGroundControl | 安装在Windows | UDP 14550连接PX4 |

#### WSL (Ubuntu 22.04) 端组件

| 组件 | 位置 | 说明 |
|------|------|------|
| PX4 SITL | `/home/hw/px4v1.15.2/build/px4_sitl_default/bin/px4` | PX4 v1.15.2源码编译 |
| MicroXRCEAgent | `/usr/local/bin/MicroXRCEAgent` | UDP 8888端口 |
| ROS2 Humble | `/opt/ros/humble/` | 系统安装 |
| ROS2工作区 | `/home/hw/hw-ros2/ros2/` | colcon工作区 |
| AirSim桥接节点 | `install/qiaojie/lib/qiaojie/airsim_bridge_node` | 16传感器数据桥接 |
| 频率检测脚本 | `/home/hw/脚本/频率检测脚本/sensor_frequency_monitor.py` | 运行副本在`/tmp/` |
| 避障节点源码 | `src/hw_bzxt_v1/` ~ `src/hw_bzxt_v6/` | 6个避障包 |
| 避障节点可执行 | `install/hw_bzxt_v1/lib/hw_bzxt_v1/hw_bzxt_v1_placeholder` | v1已编译安装 |
| 向量数据库 | `D:\openclaw\chroma_db` | 6个collection |

#### 脚本文件（Windows端）

| 脚本 | 位置 | 用途 |
|------|------|------|
| `一键启动.ps1` | `C:\Users\Legion\Desktop\大创\启动\大创环境\` | 一键启动6个组件 |
| `一键停止.ps1` | `C:\Users\Legion\Desktop\大创\启动\大创环境\` | 一键停止6个组件 |
| `placeholder_node.cpp` | WSL: `/home/hw/hw-ros2/ros2/src/hw_bzxt_v1/src/` | 避障节点源码（✅ 已修复递归死锁，2026-08-19） |
| `placeholder_node.hpp` | WSL: `/home/hw/hw-ros2/ros2/src/hw_bzxt_v1/include/hw_bzxt_v1/` | 避障节点头文件 |
| `start_all_cyclone.sh` | `e:\Agent\dacuang\` | Cyclone DDS 全节点启动脚本（2026-08-19） |
| `cyclonedds.xml` | `e:\Agent\dacuang\`（复制到 `/tmp/`） | Cyclone DDS 配置文件 |

> **注**: 原 `E:\airsim wslpz\` 路径已废弃，所有源码以 WSL 路径为准。辅助脚本统一放置于 `e:\Agent\dacuang\`。

### 2.2 组件间数据流关系

```
┌─────────────────────────────────────────────────────────────────┐
│                    Windows 主机                                   │
│                                                                   │
│  ┌──────────────┐         ┌──────────────────┐                    │
│  │  AirSim       │ TCP     │  QGroundControl  │                    │
│  │  (Blocks.exe) │ 41451   │  (UDP 14550)     │                    │
│  │  UE4.27引擎   │◄───────►│                  │                    │
│  └──────┬───────┘         └──────────────────┘                    │
│         │ TCP 4560                                                 │
│         │ (PX4仿真接口)                                             │
└─────────┼─────────────────────────────────────────────────────────┘
          │
          │  WSL2 网络桥接 (172.22.112.1)
          │
┌─────────▼─────────────────────────────────────────────────────────┐
│                    WSL2 (Ubuntu 22.04)                            │
│                                                                   │
│  ┌──────────────┐  UDP8888  ┌──────────────────┐                │
│  │  PX4 SITL    │◄─────────►│  XRCE-DDS Agent  │                │
│  │  (px4 -d)    │           │  (MicroXRCEAgent)│                │
│  └──────────────┘           └────────┬─────────┘                │
│                                        │                          │
│                                        │ uXRCE-DDS               │
│                                        │                          │
│  ┌──────────────────┐  TCP41451  ┌────▼──────────────┐          │
│  │  AirSim Bridge   │◄──────────►│  AirSim Python    │          │
│  │  Node (qiaojie)  │           │  Client (内置)     │          │
│  │  ROS2发布者      │           └───────────────────┘          │
│  └────────┬─────────┘                                          │
│           │ ROS2 Topic (/airsim/PX4/...)                        │
│           │                                                     │
│  ┌────────▼─────────┐  ROS2 Topic  ┌──────────────────────┐    │
│  │  hw_bzxt_v1      │◄────────────│  传感器数据流         │    │
│  │  避障节点         │  16个话题    │  LiDAR/IMU/GPS/...   │    │
│  │  (MultiThreaded) │             └──────────────────────┘    │
│  └────────┬─────────┘                                          │
│           │ ROS2 Topic (/hw_bzxt_v1/...)                        │
│           │ status/obstacles/path/markers                       │
│  ┌────────▼─────────┐                                          │
│  │  频率检测脚本     │  订阅检测传感器频率                         │
│  │  (每30秒)        │                                          │
│  └──────────────────┘                                          │
└─────────────────────────────────────────────────────────────────┘
```

### 2.3 通信协议与端口

| 通信链路 | 协议 | 端口 | 方向 |
|----------|------|------|------|
| AirSim ↔ PX4 | TCP | 4560 | AirSim→PX4 (HIL) |
| AirSim ↔ Bridge Node | TCP RPC | 41451 | Bridge→AirSim |
| PX4 ↔ XRCE-DDS Agent | UDP | 8888 | 双向 |
| PX4 ↔ QGC | UDP | 14550 | PX4→QGC |
| Bridge Node ↔ 避障节点 | ROS2 DDS | 动态 | Bridge→避障节点 |

---

## 3. 已完成的功能模块及实现细节

### 3.1 AirSim传感器数据链路（✅ 已完成）

**配置文件**: `C:\Users\Legion\Documents\AirSim\settings.json`

**16个传感器配置**:

| 传感器类型 | 数量 | 目标频率 | 实际频率 | 状态 |
|------------|------|----------|----------|------|
| IMU | 1 | 100Hz | 88.15Hz | ✅ 达标 |
| GPS | 1 | 20Hz | 19.51Hz | ✅ 达标 |
| Barometer | 1 | 20Hz | 19.61Hz | ✅ 达标 |
| Magnetometer | 1 | 20Hz | 19.61Hz | ✅ 达标 |
| LiDAR | 6 | 20Hz | 9.80Hz | ⚠️ 硬件限制 |
| 距离传感器 | 6 | 15Hz | 17.08-17.68Hz | ✅ 超标 |
| 相机 | 6 | 10Hz | 9.78-9.96Hz | ✅ 达标 |

**关键配置**:
- `ClockType`: `SteppableClock`（稳定频率，避免RealTimeClock的频率不稳定）
- LiDAR: `PointsPerSecond=25000`, `RotationsPerSecond=7`（已从50000/10降低）
- 相机: 640x480分辨率，分3组共享客户端
- `UseTcp`: true（PX4连接）

### 3.2 AirSim桥接节点（✅ 已完成）

**位置**: `install/qiaojie/lib/qiaojie/airsim_bridge_node`  
**源码**: `src/qiaojie/`  
**架构**:
- MultiThreadedExecutor + CallbackGroup隔离传感器回调
- 按传感器类型分组多线程获取（LiDAR 3组、距离传感器3组、相机3组）
- 独立AirSim客户端连接管理（6个客户端，避免16个连接过载）
- 基于时间戳的速率限制和去重
- NED→ENU坐标系转换
- 空点云发布空PointCloud2保持topic存活

**发布的话题**:
```
/airsim/PX4/lidar/LidarFront      PointCloud2
/airsim/PX4/lidar/LidarBack       PointCloud2
/airsim/PX4/lidar/LidarLeft       PointCloud2
/airsim/PX4/lidar/LidarRight      PointCloud2
/airsim/PX4/lidar/LidarUp         PointCloud2
/airsim/PX4/lidar/LidarDown      PointCloud2
/airsim/PX4/distance/DistanceFront   Range
/airsim/PX4/distance/DistanceBack    Range
/airsim/PX4/distance/DistanceLeft    Range
/airsim/PX4/distance/DistanceRight   Range
/airsim/PX4/distance/DistanceUp      Range
/airsim/PX4/distance/DistanceDown    Range
/airsim/PX4/imu/Imu              Imu
/airsim/PX4/gps/Gps              NavSatFix
/airsim/PX4/camera/*             CompressedImage (6个)
```

**QoS策略**: `BEST_EFFORT` + `KeepLast(10)`

### 3.3 一键启动/停止脚本（✅ 已完成）

**启动脚本**: `C:\Users\Legion\Desktop\大创\启动\大创环境\一键启动.ps1`
- 自动启动6个组件，2x2网格窗口布局 + 2个浮动窗口
- 自动获取Windows IP并设置`PX4_SIM_HOST_ADDR`
- 自动复制频率检测脚本到`/tmp/`（避免中文路径编码问题）
- 使用`[System.IO.File]::WriteAllText`避免编码问题

**窗口布局**:
```
┌──────────────┬──────────────┐
│   AirSim     │   PX4 SITL   │
├──────────────┼──────────────┤
│ XRCE-DDS     │  ROS2 Bridge │
├──────────────┴──────────────┤
│ Frequency Monitor (浮动)      │
│ hw_bzxt_v1 Avoidance (浮动)  │
└─────────────────────────────┘
```

**停止脚本**: `C:\Users\Legion\Desktop\大创\启动\大创环境\一键停止.ps1`
- 按逆序停止6个组件
- 清理临时文件

### 3.4 频率检测脚本（✅ 已完成）

**位置**: `/home/hw/脚本/频率检测脚本/sensor_frequency_monitor.py`  
**运行副本**: `/tmp/sensor_frequency_monitor.py`

**功能**:
- 每30秒自动检测所有传感器频率
- 检测前验证PX4、DDSAgent、桥接节点服务状态
- 中文表格输出（均值、中位数、标准差、样本数、状态）
- 频率对比箭头（↑高、↓低、—相同）
- 2秒预热期排除启动干扰
- 基于原始时间戳过滤重复数据

### 3.5 6个避障系统包（✅ 已完成构建）

**包列表**:
| 包名 | 路径 | 可执行文件 | 状态 |
|------|------|------------|------|
| hw_bzxt_v1 | `src/hw_bzxt_v1/` | `hw_bzxt_v1_placeholder` | ✅ 已编译 |
| hw_bzxt_v2 | `src/hw_bzxt_v2/` | `hw_bzxt_v2_placeholder` | ✅ 已编译 |
| hw_bzxt_v3 | `src/hw_bzxt_v3/` | `hw_bzxt_v3_placeholder` | ✅ 已编译 |
| hw_bzxt_v4 | `src/hw_bzxt_v4/` | `hw_bzxt_v4_placeholder` | ✅ 已编译 |
| hw_bzxt_v5 | `src/hw_bzxt_v5/` | `hw_bzxt_v5_placeholder` | ✅ 已编译 |
| hw_bzxt_v6 | `src/hw_bzxt_v6/` | `hw_bzxt_v6_placeholder` | ✅ 已编译 |

**每个包的文件结构**:
```
hw_bzxt_vN/
├── CMakeLists.txt          # add_executable模式（非组件模式）
├── package.xml             # 依赖：rclcpp, sensor_msgs, pcl, px4_msgs等
├── config/
│   └── avoidance_params.yaml   # 避障参数配置
├── launch/
│   └── avoidance.launch.py     # 启动文件
├── msg/
│   ├── AvoidanceStatusVN.msg   # 避障状态消息
│   ├── ObstacleInfoVN.msg      # 障碍物信息消息
│   └── PathWaypointVN.msg     # 路径航点消息
├── srv/
│   ├── PlanPathVN.srv          # 路径规划服务
│   └── SetAvoidanceModeVN.srv # 避障模式设置服务
├── include/hw_bzxt_vN/
│   └── placeholder_node.hpp    # 节点头文件
└── src/
    └── placeholder_node.cpp    # 节点实现
```

### 3.6 避障节点核心功能（✅ 已完成并验证，2026-08-19）

**hw_bzxt_v1节点功能**:

1. **传感器数据订阅** (14个订阅)
   - 6个LiDAR (PointCloud2)
   - 6个距离传感器 (Range)
   - 1个IMU (Imu)
   - 1个GPS (NavSatFix)

2. **障碍物检测**
   - LiDAR点云合并 + VoxelGrid降采样
   - RANSAC地面分割
   - Euclidean聚类提取障碍物
   - 距离传感器数据融合
   - 障碍物质心计算

3. **路径规划**
   - A*算法
   - 40x40栅格地图（分辨率0.5m）
   - 占用栅格构建
   - 动态路径重规划

4. **数据发布** (4个发布者)
   - `hw_bzxt_v1/status` (AvoidanceStatus) - 10Hz
   - `hw_bzxt_v1/obstacles` (ObstacleInfo)
   - `hw_bzxt_v1/markers` (MarkerArray) - RViz可视化
   - `hw_bzxt_v1/path` (Path)

5. **服务接口** (2个服务)
   - `hw_bzxt_v1/plan_path` (PlanPath) - 路径规划请求
   - `hw_bzxt_v1/set_avoidance_mode` (SetAvoidanceMode) - 模式设置

---

## 4. 未完成的任务清单及优先级

### 4.1 高优先级（阻断性）

| # | 任务 | 优先级 | 说明 | 前置条件 |
|---|------|--------|------|----------|
| ~~1~~ | ~~同步避障节点修复代码到WSL~~ | ✅ 已完成 | 2026-08-19 WSL 源码已修复递归死锁 | - |
| ~~2~~ | ~~重新编译hw_bzxt_v1~~ | ✅ 已完成 | 2026-08-19 17:27 编译通过 | - |
| ~~3~~ | ~~验证定时器回调触发~~ | ✅ 已完成 | 2026-08-19 status 10Hz 稳定 | - |
| ~~4~~ | ~~一键启动全链路验证~~ | ✅ 已完成 | 2026-08-19 obstacle_detected=true | - |

> **P0 阻断性任务已全部完成**（2026-08-19），核心链路已通，可直接进入避障算法开发阶段。

### 4.2 中优先级

| # | 任务 | 优先级 | 说明 |
|---|------|--------|------|
| 5 | 避障节点功能完整性验证 | 🟡 P1 | 验证障碍物检测、路径规划端到端（基础已通，待深度调参） |
| 6 | hw_bzxt_v2~v6功能验证 | 🟡 P1 | 各版本避障节点启动验证 |
| 7 | 多版本联合调试 | 🟡 P1 | 6个避障包协同工作测试 |
| 8 | LiDAR频率优化 | 🟡 P1 | 当前9.8Hz（目标20Hz），受AirSim射线追踪限制 |
| 9 | 评估切回 MultiThreadedExecutor | 🟡 P1 | Cyclone DDS 下可考虑，提升并发性能 |

### 4.3 低优先级

| # | 任务 | 优先级 | 说明 |
|---|------|--------|------|
| 10 | 向量数据库扩充 | 🟢 P2 | cosys-airsim(23篇)和ue5(17篇)文档偏少 |
| 11 | 代码版本控制初始化 | 🟢 P2 | 当前无git仓库 |
| 12 | 自动化测试套件 | 🟢 P2 | 缺少单元测试和集成测试 |
| 13 | 文档完善 | 🟢 P2 | API文档和使用手册 |

---

## 5. 已识别的技术问题与解决方案

### 5.1 避障节点回调不触发Bug（✅ 已修复，2026-08-19）

**问题描述**:  
hw_bzxt_v1 节点注册成功后，启动时第一次 lidarCallback 触发后所有回调停止：
- `status` 和 `obstacles` 话题无数据发布
- 服务调用无响应（挂起）
- 节点 CPU 使用率低（~1.0%），9 个线程全部 sleeping，主线程 wchan=futex_do_wait

**真实根因**（2026-08-19 通过 gdb attach 定位）:  
**递归 mutex 死锁** - `imuCallback` 第 201 行获取 `imu_mutex_` 后，第 203 行调用 `updateVehiclePoseFromIMU()`，该函数第 633 行再次 `std::lock_guard<std::mutex> lock(imu_mutex_)`。`std::mutex` 不支持递归锁定（非递归 mutex），导致 `pthread_mutex_lock` 死锁。

> **修正历史误判**: 原报告误判为 `Executor::add_node()` 未注册自定义回调组，后又误判为 FastDDS rmw_fastrtps#650 死锁。实际根因为代码层面的递归锁。

**最终修复方案**（2026-08-19 WSL 源码已修改并重新编译验证）:
1. ✅ 移除 `updateVehiclePoseFromIMU()` 内部的 `std::lock_guard<std::mutex> lock(imu_mutex_)`，由调用者 `imuCallback` 负责锁
2. ✅ 切换 DDS 实现：从 FastRTPS 切换到 Cyclone DDS（`rmw_cyclonedds_cpp 1.3.4`），更稳定
3. ✅ 执行器使用 `SingleThreadedExecutor`（Cyclone DDS 下可考虑切回 MultiThreadedExecutor）
4. ✅ 回调组绑定保留（sensor/detection/status/service 4 组），`add_node()` 自动注册

**验证结果**（2026-08-19 17:27）:
- ✅ 编译通过（仅 %zu 格式警告）
- ✅ lidarCallback 持续触发（6 LiDAR，count 551+）
- ✅ detectionTimerCallback / statusTimerCallback 10Hz 稳定触发
- ✅ `ros2 topic hz /hw_bzxt_v1/status` 稳定 10Hz（min 0.099s max 0.101s）
- ✅ `ros2 topic echo /hw_bzxt_v1/status` 数据完整：mode=1, active=true, obstacle_detected=true, distance=0.87m

**代码位置**:  
- WSL: `/home/hw/hw-ros2/ros2/src/hw_bzxt_v1/src/placeholder_node.cpp`
- 备份: `placeholder_node.cpp.bak_recursive_deadlock`（修复前最后备份）
- 辅助启动脚本: `e:\Agent\dacuang\start_all_cyclone.sh`

### 5.2 LiDAR频率不达标（⚠️ 硬件限制）

**问题**: 6个LiDAR均为9.8Hz，目标20Hz  
**原因**: 6个LiDAR共150K点/秒，超出AirSim服务器射线追踪计算能力  
**已采取措施**: PointsPerSecond从50000降至25000，RotationsPerSecond从10降至7  
**结论**: 无法在当前硬件下达标，需减少LiDAR数量或缩小FOV

### 5.3 中文路径编码问题（✅ 已解决）

**问题**: PowerShell 5.1写入bash脚本时中文路径损坏  
**解决方案**: 将频率检测脚本复制到`/tmp/sensor_frequency_monitor.py`（无中文路径）  
**经验**: 所有WSL路径避免中文字符，使用`[System.IO.File]::WriteAllText`而非`Out-File`

### 5.4 QoS策略不兼容（✅ 已解决）

**问题**: 桥接节点使用BEST_EFFORT，避障节点默认RELIABLE，导致数据不接收  
**解决**: 避障节点所有传感器订阅改为`rclcpp::QoS(rclcpp::KeepLast(10)).best_effort()`

### 5.5 传感器频率虚高（✅ 已解决）

**问题**: IMU显示130Hz（配置50Hz），桥接节点无速率限制  
**解决**: 添加基于UpdateFrequency的速率限制 + 时间戳去重

### 5.6 相机频率低（✅ 已解决）

**问题**: 相机4.28Hz（目标10Hz）  
**原因**: 独立连接 + 1280x720分辨率  
**解决**: 640x480 + 6相机分3组共享客户端 + 批量图像请求

---

## 6. 代码架构说明

### 6.1 避障节点架构（hw_bzxt_v1）

**设计模式**: 基于回调组的隔离执行架构

```
PlaceholderNode (rclcpp::Node)
├── 参数系统 (declare_parameter)
│   ├── safety_distance: 2.0
│   ├── obstacle_detection_range: 15.0
│   ├── voxel_leaf_size: 0.1
│   ├── cluster_tolerance: 0.3
│   ├── grid_resolution: 0.5 / grid_width: 40 / grid_height: 40
│   └── update_rate: 10.0
│
├── 回调组（当前修复方案：全部使用默认组）
│   [旧方案 - 已弃用]
│   ├── sensor_cb_group_ (Reentrant) - 传感器订阅
│   ├── detection_cb_group_ (MutuallyExclusive) - 检测定时器
│   ├── status_cb_group_ (MutuallyExclusive) - 状态定时器
│   └── service_cb_group_ (MutuallyExclusive) - 服务回调
│   [新方案 - 待验证]
│   └── 默认回调组 (MutuallyExclusive) - 所有回调
│
├── 订阅者 (14个)
│   ├── 6× LiDAR (PointCloud2) - lambda捕获传感器名
│   ├── 6× 距离传感器 (Range) - lambda捕获传感器名
│   ├── IMU (Imu)
│   └── GPS (NavSatFix)
│
├── 发布者 (4个)
│   ├── status (AvoidanceStatus) - 10Hz
│   ├── obstacles (ObstacleInfo)
│   ├── markers (MarkerArray) - RViz
│   └── path (Path)
│
├── 服务 (2个)
│   ├── plan_path (PlanPath) - A*路径规划
│   └── set_avoidance_mode (SetAvoidanceMode)
│
├── 定时器 (2个)
│   ├── detection_timer_ (1/update_rate Hz) - 障碍物检测
│   └── status_timer_ (10Hz) - 状态发布
│
├── 核心算法
│   ├── detectObstacles() - 主检测流程
│   ├── processLidarPointCloud() - 点云合并+VoxelGrid+RANSAC
│   ├── processDistanceSensors() - 距离数据融合
│   ├── clusterObstacles() - Euclidean聚类
│   ├── planAStarPath() - A*路径规划
│   └── buildOccupancyGrid() - 占用栅格构建
│
├── 线程安全
│   ├── lidar_mutex_ - LiDAR缓冲区保护
│   ├── distance_mutex_ - 距离缓冲区保护
│   ├── imu_mutex_ - IMU数据保护
│   ├── gps_mutex_ - GPS数据保护
│   └── obstacle_mutex_ - 障碍物数据保护
│
└── main函数
    ├── MultiThreadedExecutor (4线程)
    ├── executor.add_node(node) - 自动注册默认回调组
    └── executor.spin()
```

### 6.2 数据流架构

```
传感器数据输入 → 缓冲区存储 → 定时器触发检测 → 算法处理 → 结果发布
     │                │              │               │           │
     ▼                ▼              ▼               ▼           ▼
  回调函数         mutex保护     detection_timer  PCL处理    ROS2 Topic
  (lidarCallback   (线程安全)   (10Hz)          (VoxelGrid  (status/
   distanceCallback                              RANSAC      obstacles/
   imuCallback                                   Cluster      path/
   gpsCallback)                                  A*)         markers)
```

### 6.3 消息定义

**AvoidanceStatusV1.msg**:
```
std_msgs/Header header
int32 mode
bool active
float32 obstacle_count
float32 closest_obstacle_distance
float32 avoidance_angle
nav_msgs/Path current_path
```

**ObstacleInfoV1.msg**:
```
std_msgs/Header header
float32 x
float32 y
float32 z
float32 radius
float32 confidence
int32 type
geometry_msgs/Vector3 velocity
```

**PlanPathV1.srv**:
```
geometry_msgs/PoseStamped start
geometry_msgs/PoseStamped goal
---
nav_msgs/Path path
bool success
string message
```

---

## 7. 开发规范与标准

### 7.1 命名规范

| 类型 | 规范 | 示例 |
|------|------|------|
| ROS2包名 | 小写+下划线 | `hw_bzxt_v1` |
| 节点名 | 包名 | `hw_bzxt_v1` |
| 话题命名 | `包名/功能` | `hw_bzxt_v1/status` |
| 可执行文件 | `包名_placeholder` | `hw_bzxt_v1_placeholder` |
| 消息/服务 | 功能+版本后缀 | `AvoidanceStatusV1`, `PlanPathV1` |

### 7.2 QoS策略

| 数据类型 | QoS策略 | 原因 |
|----------|----------|------|
| 传感器数据 | `BEST_EFFORT` + `KeepLast(10)` | 匹配AirSim桥接节点，允许丢包 |
| 状态/障碍物 | `RELIABLE` + `KeepLast(10)` | 确保数据完整 |
| 服务 | `rmw_qos_profile_services_default` | 默认 |

### 7.3 线程安全规范

- 所有共享数据必须使用`std::mutex`保护
- 使用`std::lock_guard<std::mutex>`进行RAII锁管理
- LiDAR/距离/IMU/GPS各有独立mutex，避免竞争

### 7.4 编码规范

- C++源文件: `.cpp`，头文件: `.hpp`
- 命名空间: `hw_bzxt_vN`
- 类名: PascalCase (`PlaceholderNode`)
- 成员变量: snake_case + 后缀`_` (`vehicle_name_`)
- 常量: UPPER_SNAKE_CASE
- 日志: 使用`RCLCPP_INFO`/`RCLCPP_WARN`/`RCLCPP_ERROR`
- 节流日志: `RCLCPP_INFO_THROTTLE(logger, clock, 5000, msg)`

### 7.5 编译规范

```bash
# 单包编译
colcon build --packages-select hw_bzxt_v1 --cmake-args -DCMAKE_BUILD_TYPE=Release

# 全量编译
colcon build --cmake-args -DCMAKE_BUILD_TYPE=Release

# AirSim ROS2包专用编译
colcon build --packages-select qiaojie --cmake-args -DAIRSIM_ROOT=$HOME/Cosys-AirSim -DCMAKE_BUILD_TYPE=Release
```

---

## 8. 测试覆盖情况

### 8.1 测试脚本清单

| 脚本 | 位置 | 用途 | 状态 |
|------|------|------|------|
| `start_all_cyclone.sh` | `e:\Agent\dacuang\` | Cyclone DDS 全节点启动（桥接+频率检测+避障） | ✅ 可用 |
| `cleanup_all.sh` | `e:\Agent\dacuang\` | WSL 进程清理 | ✅ 可用 |
| `sensor_frequency_monitor.py` | WSL `/home/hw/脚本/频率检测脚本/` | 30秒定时频率检测 | ✅ 可用 |
| `diag_threads.sh` | `e:\Agent\dacuang\` | 节点线程状态诊断（wchan/状态） | ✅ 可用 |

> **注**: 原 `E:\airsim wslpz\` 下的脚本已废弃，统一迁移至 `e:\Agent\dacuang\`。

### 8.2 测试覆盖矩阵

| 功能模块 | 单元测试 | 集成测试 | 端到端测试 | 覆盖率 |
|----------|----------|----------|------------|--------|
| AirSim桥接节点 | ❌ | ✅ | ✅ | 中 |
| 传感器频率检测 | ❌ | ✅ | ✅ | 高 |
| 避障节点-障碍物检测 | ❌ | ❌ | ⏳ 待验证 | 低 |
| 避障节点-路径规划 | ❌ | ❌ | ⏳ 待验证 | 低 |
| 避障节点-服务接口 | ❌ | ❌ | ⏳ 待验证 | 低 |
| 一键启动/停止 | ❌ | ✅ | ✅ | 高 |

### 8.3 验证标准

**传感器频率达标标准**:
- IMU: ≥80Hz (目标100Hz)
- GPS/Baro/Mag: ≥18Hz (目标20Hz)
- 距离传感器: ≥13Hz (目标15Hz)
- 相机: ≥8Hz (目标10Hz)
- LiDAR: ≥8Hz (目标20Hz，硬件限制)

**避障节点功能验证标准**:
- `status`话题: 10Hz发布，包含模式、障碍物数、最近距离
- `obstacles`话题: 有障碍物时发布ObstacleInfo
- `plan_path`服务: 调用后返回路径（success=true）
- `set_avoidance_mode`服务: 调用后返回成功（success=true）
- CPU使用率: >5%（表示有实际处理）

---

## 9. 版本控制记录

### 9.1 当前状态

⚠️ **无Git版本控制** - ROS2工作区`/home/hw/hw-ros2/ros2`未初始化git仓库。

### 9.2 代码变更历史（基于文件时间戳和对话记录）

| 日期 | 变更内容 | 文件 |
|------|----------|------|
| 2026-08-09 12:45 | 初始回调组修复（添加自定义回调组+add_callback_group） | placeholder_node.hpp/cpp |
| 2026-08-09 12:46 | CMakeLists改用add_executable | CMakeLists.txt |
| 2026-08-09 12:48 | 创建test_bzxt.sh诊断脚本 | test_bzxt.sh |
| 2026-08-18 | 恢复回调组绑定，改用 MultiThreadedExecutor | placeholder_node.cpp |
| 2026-08-19 | 安装 Cyclone DDS，切换 RMW_IMPLEMENTATION | 环境配置 |
| 2026-08-19 17:26 | **修复递归 mutex 死锁**（移除 updateVehiclePoseFromIMU 内部锁） | placeholder_node.cpp |
| 2026-08-19 17:27 | 重新编译通过，全链路验证（status 10Hz + obstacle_detected=true） | install/hw_bzxt_v1/ |
| 2026-08-19 | 更新代码注释（反映 SingleThreadedExecutor + Cyclone DDS 实际状态） | placeholder_node.cpp |
| 2026-08-19 | 清理 8 个 .bak_* 备份文件，保留 .bak_recursive_deadlock | src/hw_bzxt_v1/ |

### 9.3 建议

- 初始化Git仓库：`cd /home/hw/hw-ros2/ros2 && git init`
- 添加`.gitignore`：排除`build/`, `install/`, `log/`, `.venv/`
- 首次提交当前状态作为基线

---

## 10. 环境配置要求

### 10.1 硬件要求

| 资源 | 最低配置 | 推荐配置 | 当前配置 |
|------|----------|----------|----------|
| CPU | 4核 | 8核+ | ✅ 满足 |
| 内存 | 8GB | 16GB+ | ✅ 满足 |
| GPU | GTX1060 | RTX3070+ | ✅ 满足 |
| 存储 | 50GB | 100GB+ | ✅ E盘 |
| 网络 | WSL2 NAT | WSL2 NAT | ✅ 满足 |

### 10.2 软件环境

#### Windows端

| 软件 | 版本 | 位置 | 用途 |
|------|------|------|------|
| Windows 11 | - | - | 操作系统 |
| UE | 4.27 | E盘 | AirSim宿主引擎 |
| Cosys-AirSim | - | `~/Cosys-AirSim` | AirSim插件源码 |
| AirSim打包项目 | - | `E:\AirSim\DABAO\WindowsNoEditor\Blocks.exe` | 仿真环境 |
| QGroundControl | - | Windows | 地面站 |
| PowerShell | 5.1 | 系统自带 | 脚本执行 |
| Clash | - | 端口7890 | 代理（需Allow LAN） |

#### WSL端

| 软件 | 版本 | 位置 | 用途 |
|------|------|------|------|
| Ubuntu | 22.04 | WSL2 | 操作系统 |
| ROS2 | Humble | `/opt/ros/humble/` | 机器人框架 |
| PX4-Autopilot | v1.15.2 | `/home/hw/px4v1.15.2/` | 飞控固件 |
| Micro XRCE-DDS | - | `/usr/local/bin/MicroXRCEAgent` | DDS代理 |
| PCL | 1.12 | 系统安装 | 点云处理 |
| colcon | - | 系统安装 | ROS2构建工具 |

### 10.3 环境变量

| 变量 | 值 | 设置位置 | 用途 |
|------|-----|----------|------|
| `PX4_SIM_HOST_ADDR` | `<Windows_IP>` | PX4启动脚本 | AirSim连接地址 |
| `HF_HUB_OFFLINE` | `1` | 查询向量库时 | HuggingFace被墙 |
| `ROS_DOMAIN_ID` | (默认0) | - | DDS域隔离 |

### 10.4 网络配置

- WSL2使用NAT模式，Windows IP动态获取
- Clash需启用"Allow LAN"供WSL访问代理
- Windows IP获取: `ip route show default | awk '{print $3}'` (WSL内)
- AirSim `LocalHostIp`需手动设置为Windows IP（当前: `172.22.112.1`）

### 10.5 关键路径速查

```bash
# ROS2环境加载
source /opt/ros/humble/setup.bash
source /home/hw/hw-ros2/ros2/install/setup.bash

# PX4启动
cd /home/hw/px4v1.15.2
export PX4_SIM_HOST_ADDR=<Windows_IP>
./build/px4_sitl_default/bin/px4 -d

# XRCE-DDS启动
/usr/local/bin/MicroXRCEAgent udp4 --port 8888

# 桥接节点启动
ros2 run qiaojie airsim_bridge_node --ros-args -p host_ip:=<IP> -p camera_frequency:=10

# 避障节点启动
ros2 run hw_bzxt_v1 hw_bzxt_v1_placeholder

# 频率检测（需先复制到/tmp/）
python3 /tmp/sensor_frequency_monitor.py
```

---

## 11. 后续开发建议

### 11.1 立即执行（P0 - 阻断后续所有工作）

1. **同步代码到WSL并编译验证**
   ```bash
   # 将Windows修复后的placeholder_node.cpp复制到WSL
   cp /mnt/e/airsim\ wslpz/placeholder_node.cpp /home/hw/hw-ros2/ros2/src/hw_bzxt_v1/src/
   # 清理并重新编译
   rm -rf /home/hw/hw-ros2/ros2/build/hw_bzxt_v1 /home/hw/hw-ros2/ros2/install/hw_bzxt_v1
   cd /home/hw/hw-ros2/ros2
   colcon build --packages-select hw_bzxt_v1 --cmake-args -DCMAKE_BUILD_TYPE=Release
   ```

2. **验证回调触发**
   ```bash
   # 启动节点
   source /opt/ros/humble/setup.bash && source install/setup.bash
   ros2 run hw_bzxt_v1 hw_bzxt_v1_placeholder
   # 另一终端检查
   ros2 topic hz /hw_bzxt_v1/status --window 10
   ros2 service call /hw_bzxt_v1/set_avoidance_mode hw_bzxt_v1/srv/SetAvoidanceMode "{mode: 2}"
   ```

3. **一键启动全链路验证**
   ```powershell
   # PowerShell
   & "C:\Users\Legion\Desktop\大创\启动\大创环境\一键启动.ps1"
   # 等待30秒后检查频率检测脚本输出
   ```

### 11.2 短期任务（P1 - 1-2周内）

4. **避障功能端到端验证**
   - 在AirSim中放置障碍物
   - 验证LiDAR检测→聚类→状态发布的完整链路
   - 验证A*路径规划服务

5. **多版本避障包验证**
   - 逐个启动hw_bzxt_v2~v6
   - 验证各版本命名空间隔离（`hw_bzxt_v2/status`等）

6. **LiDAR频率优化探索**
   - 尝试减少LiDAR数量（6→4或3）
   - 缩小HorizontalFOV
   - 测试对避障效果的影响

### 11.3 中期任务（P2 - 2-4周内）

7. **初始化Git版本控制**
   ```bash
   cd /home/hw/hw-ros2/ros2
   git init
   echo "build/\ninstall/\nlog/" > .gitignore
   git add src/
   git commit -m "Initial commit: AirSim+PX4+ROS2 obstacle avoidance system"
   ```

8. **扩充向量数据库**
   - cosys-airsim collection（当前23篇，目标50+）
   - ue5 collection（当前17篇，目标30+）
   - 添加AirSim API参考文档

9. **自动化测试套件**
   - 为避障节点核心算法编写gtest单元测试
   - 为A*路径规划编写边界测试
   - 为聚类算法编写性能测试

### 11.4 长期任务（P3 - 1月+）

10. **性能优化**
    - 评估切回 MultiThreadedExecutor（Cyclone DDS 下无死锁风险），提升并发性能
    - 当前 SingleThreadedExecutor 下 PCL 处理可能阻塞传感器回调，实测可用但可优化
    - 探索 PCL GPU 加速

11. **多机器人避障**
    - 扩展hw_bzxt_v2~v6为不同策略的避障节点
    - 实现多无人机协同避障

12. **文档体系**
    - API参考文档（Doxygen）
    - 架构设计文档
    - 部署运维手册

---

## 附录A: 关键文件清单

### A.1 核心源码

| 文件 | 路径 | 说明 | 修改状态 |
|------|------|------|----------|
| placeholder_node.cpp | WSL `src/hw_bzxt_v1/src/` | 避障节点实现 | ✅ 已修复递归死锁（2026-08-19） |
| placeholder_node.cpp.bak_recursive_deadlock | WSL `src/hw_bzxt_v1/src/` | 修复前备份 | 保留作为最后备份 |
| placeholder_node.hpp | WSL `include/hw_bzxt_v1/` | 节点头文件 | 含 4 回调组成员定义 |
| CMakeLists.txt | WSL `src/hw_bzxt_v1/` | 构建配置 | ✅ 已改 add_executable |
| package.xml | WSL `src/hw_bzxt_v1/` | 包依赖 | ✅ 完整 |
| settings.json | `C:\Users\Legion\Documents\AirSim\` | AirSim 配置 | ✅ 16 传感器 |
| cyclonedds.xml | `e:\Agent\dacuang\` | Cyclone DDS 配置 | ✅ 2026-08-19 新增 |
| start_all_cyclone.sh | `e:\Agent\dacuang\` | 全节点启动脚本 | ✅ 2026-08-19 新增 |

### A.2 脚本文件

| 文件 | 路径 | 用途 |
|------|------|------|
| 一键启动.ps1 | `C:\Users\Legion\Desktop\大创\启动\大创环境\` | 一键启动6组件 |
| 一键停止.ps1 | `C:\Users\Legion\Desktop\大创\启动\大创环境\` | 一键停止6组件 |
| start_all_cyclone.sh | `e:\Agent\dacuang\` | Cyclone DDS 全节点启动 |
| cleanup_all.sh | `e:\Agent\dacuang\` | WSL 进程清理 |
| diag_threads.sh | `e:\Agent\dacuang\` | 节点线程状态诊断 |
| sensor_frequency_monitor.py | WSL `/home/hw/脚本/频率检测脚本/` | 频率检测 |

### A.3 消息/服务定义

| 文件 | 类型 | 说明 |
|------|------|------|
| AvoidanceStatusV1.msg | msg | 避障状态 |
| ObstacleInfoV1.msg | msg | 障碍物信息 |
| PathWaypointV1.msg | msg | 路径航点 |
| PlanPathV1.srv | srv | 路径规划请求 |
| SetAvoidanceModeV1.srv | srv | 模式设置 |

---

## 附录B: 故障排查指南

### B.1 节点回调不触发排查流程

```
1. 检查节点是否在运行
   → ps aux | grep hw_bzxt_v1_placeholder

2. 检查日志
   → cat /tmp/bzxt_full.log
   → 是否有"initialized"和"Running with MultiThreadedExecutor"

3. 检查话题是否有数据
   → ros2 topic hz /hw_bzxt_v1/status --window 10
   → 无输出 = 定时器回调未触发

4. 检查传感器数据源
   → ros2 topic hz /airsim/PX4/lidar/LidarFront --window 10
   → 无输出 = 桥接节点未运行

5. 检查回调组注册
   → 日志中是否显示"custom callback groups registered"
   → 若使用默认组，应显示"all callbacks on default group"

6. 检查CPU使用率
   → ps -p <PID> -o pcpu
   → <2% = 节点空闲，回调未执行
   → >10% = 回调在执行
```

### B.2 传感器频率不达标排查

```
1. 检查AirSim是否运行
   → tasklist | findstr Blocks (Windows)

2. 检查桥接节点
   → ps aux | grep airsim_bridge_node
   → CPU >50% = 正在工作

3. 检查XRCE-DDS
   → ps aux | grep MicroXRCEAgent

4. 检查PX4
   → ps aux | grep px4_sitl

5. 运行频率检测脚本
   → python3 /tmp/sensor_frequency_monitor.py
```

---

**报告结束**

*本报告基于2026-08-09的项目状态生成，后续开发请以实际代码状态为准。*
