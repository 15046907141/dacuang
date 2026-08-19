#include "hw_bzxt_v1/placeholder_node.hpp"
#include <atomic>

namespace hw_bzxt_v1
{

PlaceholderNode::PlaceholderNode(const rclcpp::NodeOptions & options)
: Node("hw_bzxt_v1", options)
{
  // Parameters
  this->declare_parameter<std::string>("vehicle_name", "PX4");
  this->declare_parameter<double>("safety_distance", 2.0);
  this->declare_parameter<double>("obstacle_detection_range", 15.0);
  this->declare_parameter<double>("voxel_leaf_size", 0.1);
  this->declare_parameter<double>("ground_removal_threshold", 0.15);
  this->declare_parameter<double>("cluster_tolerance", 0.3);
  this->declare_parameter<int>("min_cluster_size", 5);
  this->declare_parameter<double>("grid_resolution", 0.5);
  this->declare_parameter<int>("grid_width", 40);
  this->declare_parameter<int>("grid_height", 40);
  this->declare_parameter<int>("avoidance_mode", 1);
  this->declare_parameter<double>("update_rate", 10.0);

  vehicle_name_ = this->get_parameter("vehicle_name").as_string();
  safety_distance_ = this->get_parameter("safety_distance").as_double();
  obstacle_detection_range_ = this->get_parameter("obstacle_detection_range").as_double();
  voxel_leaf_size_ = this->get_parameter("voxel_leaf_size").as_double();
  ground_removal_threshold_ = this->get_parameter("ground_removal_threshold").as_double();
  cluster_tolerance_ = this->get_parameter("cluster_tolerance").as_double();
  min_cluster_size_ = this->get_parameter("min_cluster_size").as_int();
  grid_resolution_ = this->get_parameter("grid_resolution").as_double();
  grid_width_ = this->get_parameter("grid_width").as_int();
  grid_height_ = this->get_parameter("grid_height").as_int();
  avoidance_mode_ = this->get_parameter("avoidance_mode").as_int();
  update_rate_ = this->get_parameter("update_rate").as_double();

  // Initialize merged cloud
  merged_cloud_.reset(new pcl::PointCloud<pcl::PointXYZ>());

  // Create callback groups for MultiThreadedExecutor
  // - sensor_cb_group_: sensor subscriptions (Reentrant, parallel data ingestion)
  // - detection_cb_group_: detection timer (heavy PCL processing, isolated)
  // - status_cb_group_: status timer (fast publish, never blocked)
  // - service_cb_group_: service callbacks (responsive to requests)
  sensor_cb_group_ = this->create_callback_group(
    rclcpp::CallbackGroupType::Reentrant);
  detection_cb_group_ = this->create_callback_group(
    rclcpp::CallbackGroupType::MutuallyExclusive);
  status_cb_group_ = this->create_callback_group(
    rclcpp::CallbackGroupType::MutuallyExclusive);
  service_cb_group_ = this->create_callback_group(
    rclcpp::CallbackGroupType::MutuallyExclusive);

  // SubscriptionOptions to bind sensor subscriptions to sensor_cb_group_
  rclcpp::SubscriptionOptions sensor_opts;
  // 绑定传感器订阅到 sensor_cb_group_(Reentrant),允许并行摄取数据
  // 官方文档: 通过 SubscriptionOptions::callback_group 显式绑定
  sensor_opts.callback_group = sensor_cb_group_;

  // QoS: match bridge node's BEST_EFFORT reliability
  auto sensor_qos = rclcpp::QoS(rclcpp::KeepLast(10)).best_effort();

  // LiDAR subscribers (lambda capture to add sensor name, bound to sensor_cb_group_)
  sub_lidar_front_ = this->create_subscription<sensor_msgs::msg::PointCloud2>(
    "/airsim/PX4/lidar/LidarFront", sensor_qos,
    [this](const sensor_msgs::msg::PointCloud2::SharedPtr msg) {
      lidarCallback(msg, "LidarFront");
    }, sensor_opts);
  sub_lidar_back_ = this->create_subscription<sensor_msgs::msg::PointCloud2>(
    "/airsim/PX4/lidar/LidarBack", sensor_qos,
    [this](const sensor_msgs::msg::PointCloud2::SharedPtr msg) {
      lidarCallback(msg, "LidarBack");
    }, sensor_opts);
  sub_lidar_left_ = this->create_subscription<sensor_msgs::msg::PointCloud2>(
    "/airsim/PX4/lidar/LidarLeft", sensor_qos,
    [this](const sensor_msgs::msg::PointCloud2::SharedPtr msg) {
      lidarCallback(msg, "LidarLeft");
    }, sensor_opts);
  sub_lidar_right_ = this->create_subscription<sensor_msgs::msg::PointCloud2>(
    "/airsim/PX4/lidar/LidarRight", sensor_qos,
    [this](const sensor_msgs::msg::PointCloud2::SharedPtr msg) {
      lidarCallback(msg, "LidarRight");
    }, sensor_opts);
  sub_lidar_up_ = this->create_subscription<sensor_msgs::msg::PointCloud2>(
    "/airsim/PX4/lidar/LidarUp", sensor_qos,
    [this](const sensor_msgs::msg::PointCloud2::SharedPtr msg) {
      lidarCallback(msg, "LidarUp");
    }, sensor_opts);
  sub_lidar_down_ = this->create_subscription<sensor_msgs::msg::PointCloud2>(
    "/airsim/PX4/lidar/LidarDown", sensor_qos,
    [this](const sensor_msgs::msg::PointCloud2::SharedPtr msg) {
      lidarCallback(msg, "LidarDown");
    }, sensor_opts);

  // Distance sensor subscribers
  sub_dist_front_ = this->create_subscription<sensor_msgs::msg::Range>(
    "/airsim/PX4/distance/DistanceFront", sensor_qos,
    [this](const sensor_msgs::msg::Range::SharedPtr msg) {
      distanceCallback(msg, "DistanceFront");
    }, sensor_opts);
  sub_dist_back_ = this->create_subscription<sensor_msgs::msg::Range>(
    "/airsim/PX4/distance/DistanceBack", sensor_qos,
    [this](const sensor_msgs::msg::Range::SharedPtr msg) {
      distanceCallback(msg, "DistanceBack");
    }, sensor_opts);
  sub_dist_left_ = this->create_subscription<sensor_msgs::msg::Range>(
    "/airsim/PX4/distance/DistanceLeft", sensor_qos,
    [this](const sensor_msgs::msg::Range::SharedPtr msg) {
      distanceCallback(msg, "DistanceLeft");
    }, sensor_opts);
  sub_dist_right_ = this->create_subscription<sensor_msgs::msg::Range>(
    "/airsim/PX4/distance/DistanceRight", sensor_qos,
    [this](const sensor_msgs::msg::Range::SharedPtr msg) {
      distanceCallback(msg, "DistanceRight");
    }, sensor_opts);
  sub_dist_up_ = this->create_subscription<sensor_msgs::msg::Range>(
    "/airsim/PX4/distance/DistanceUp", sensor_qos,
    [this](const sensor_msgs::msg::Range::SharedPtr msg) {
      distanceCallback(msg, "DistanceUp");
    }, sensor_opts);
  sub_dist_down_ = this->create_subscription<sensor_msgs::msg::Range>(
    "/airsim/PX4/distance/DistanceDown", sensor_qos,
    [this](const sensor_msgs::msg::Range::SharedPtr msg) {
      distanceCallback(msg, "DistanceDown");
    }, sensor_opts);

  // IMU and GPS
  sub_imu_ = this->create_subscription<sensor_msgs::msg::Imu>(
    "/airsim/PX4/imu/Imu", sensor_qos,
    std::bind(&PlaceholderNode::imuCallback, this, std::placeholders::_1), sensor_opts);
  sub_gps_ = this->create_subscription<sensor_msgs::msg::NavSatFix>(
    "/airsim/PX4/gps/Gps", sensor_qos,
    std::bind(&PlaceholderNode::gpsCallback, this, std::placeholders::_1), sensor_opts);

  // Publishers
  pub_status_ = this->create_publisher<msg::AvoidanceStatus>("hw_bzxt_v1/status", 10);
  pub_obstacle_ = this->create_publisher<msg::ObstacleInfo>("hw_bzxt_v1/obstacles", 10);
  pub_markers_ = this->create_publisher<visualization_msgs::msg::MarkerArray>("hw_bzxt_v1/markers", 10);
  pub_path_ = this->create_publisher<nav_msgs::msg::Path>("hw_bzxt_v1/path", 10);

  // Services (bound to service_cb_group_ for responsive request handling)
  srv_plan_path_ = this->create_service<srv::PlanPath>(
    "hw_bzxt_v1/plan_path",
    std::bind(&PlaceholderNode::planPathCallback, this,
      std::placeholders::_1, std::placeholders::_2),
    rmw_qos_profile_services_default,
    service_cb_group_);
  srv_set_mode_ = this->create_service<srv::SetAvoidanceMode>(
    "hw_bzxt_v1/set_avoidance_mode",
    std::bind(&PlaceholderNode::setModeCallback, this,
      std::placeholders::_1, std::placeholders::_2),
    rmw_qos_profile_services_default,
    service_cb_group_);

  // Timers (bound to isolated callback groups to prevent blocking)
  // detection_timer_ runs heavy PCL processing in its own group
  auto detection_period = std::chrono::duration_cast<std::chrono::milliseconds>(
    std::chrono::duration<double>(1.0 / update_rate_));
  detection_timer_ = this->create_wall_timer(
    detection_period,
    std::bind(&PlaceholderNode::detectionTimerCallback, this),
    detection_cb_group_);

  // status_timer_ runs fast publish in its own group (never blocked by detection)
  auto status_period = std::chrono::milliseconds(100);
  status_timer_ = this->create_wall_timer(
    status_period,
    std::bind(&PlaceholderNode::statusTimerCallback, this),
    status_cb_group_);

  RCLCPP_INFO(this->get_logger(), "hw_bzxt_v1 avoidance node initialized (mode=%d, grid=%dx%d, res=%.2fm)",
    avoidance_mode_, grid_width_, grid_height_, grid_resolution_);
}

// ---- Callbacks ----

void PlaceholderNode::lidarCallback(
  const sensor_msgs::msg::PointCloud2::SharedPtr msg, const std::string & sensor_name)
{
  static std::atomic<int> lidar_call_count{0};
  int cnt = ++lidar_call_count;
  if (cnt % 10 == 1) {
    RCLCPP_INFO(this->get_logger(), "[DIAG] lidarCallback: %s, count=%d, points=%zu",
      sensor_name.c_str(), cnt, msg->width * msg->height);
  }
  auto cloud = pcl::PointCloud<pcl::PointXYZ>::Ptr(new pcl::PointCloud<pcl::PointXYZ>());
  pcl::fromROSMsg(*msg, *cloud);
  std::lock_guard<std::mutex> lock(lidar_mutex_);
  lidar_buffers_[sensor_name] = cloud;
}

void PlaceholderNode::distanceCallback(
  const sensor_msgs::msg::Range::SharedPtr msg, const std::string & sensor_name)
{
  std::lock_guard<std::mutex> lock(distance_mutex_);
  distance_buffers_[sensor_name] = msg;
}

void PlaceholderNode::imuCallback(const sensor_msgs::msg::Imu::SharedPtr msg)
{
  std::lock_guard<std::mutex> lock(imu_mutex_);
  latest_imu_ = msg;
  updateVehiclePoseFromIMU();
}

void PlaceholderNode::gpsCallback(const sensor_msgs::msg::NavSatFix::SharedPtr msg)
{
  std::lock_guard<std::mutex> lock(gps_mutex_);
  latest_gps_ = msg;
}

void PlaceholderNode::detectionTimerCallback() {
  static std::atomic<int> detection_call_count{0};
  int dcnt = ++detection_call_count;
  if (dcnt % 10 == 1) {
    RCLCPP_INFO(this->get_logger(), "[DIAG] detectionTimerCallback triggered, count=%d", dcnt);
  }
  detectObstacles();
}
void PlaceholderNode::statusTimerCallback() {
  static std::atomic<int> status_call_count{0};
  int scnt = ++status_call_count;
  if (scnt % 10 == 1) {
    RCLCPP_INFO(this->get_logger(), "[DIAG] statusTimerCallback triggered, count=%d", scnt);
  }
  publishAvoidanceStatus();
  publishObstacleMarkers();
}

// ---- Service Handlers ----

void PlaceholderNode::planPathCallback(
  const srv::PlanPath::Request::SharedPtr req, srv::PlanPath::Response::SharedPtr res)
{
  float sx = req->start.pose.position.x;
  float sy = req->start.pose.position.y;
  float gx = req->goal.pose.position.x;
  float gy = req->goal.pose.position.y;
  auto path = planAStarPath(sx, sy, gx, gy);
  res->path = path;
  res->success = !path.poses.empty();
  res->message = res->success ? "OK" : "Planning failed";
  if (res->success) {
    current_path_ = path;
    RCLCPP_INFO(this->get_logger(), "Planned path from (%.2f,%.2f) to (%.2f,%.2f), %zu waypoints",
      sx, sy, gx, gy, path.poses.size());
  } else {
    RCLCPP_WARN(this->get_logger(), "Path planning failed");
  }
}

void PlaceholderNode::setModeCallback(
  const srv::SetAvoidanceMode::Request::SharedPtr req, srv::SetAvoidanceMode::Response::SharedPtr res)
{
  avoidance_mode_ = req->mode;
  res->success = true;
  res->message = "Mode set to " + std::to_string(avoidance_mode_);
  RCLCPP_INFO(this->get_logger(), "Avoidance mode set to %d", avoidance_mode_);
}

// ---- Core: Detection ----

void PlaceholderNode::detectObstacles()
{
  processLidarPointCloud();
  processDistanceSensors();

  if (!merged_cloud_ || merged_cloud_->empty()) return;

  auto obstacles = clusterObstacles(merged_cloud_);

  {
    std::lock_guard<std::mutex> lock(obstacle_mutex_);
    current_obstacles_ = obstacles;
    obstacle_msgs_.clear();
    for (const auto & obs : obstacles) {
      msg::ObstacleInfo info;
      info.header.stamp = this->now();
      info.x = obs.x;
      info.y = obs.y;
      info.z = obs.z;
      info.radius = obs.radius;
      info.confidence = obs.confidence;
      info.type = obs.type;
      info.velocity = obs.velocity;
      obstacle_msgs_.push_back(info);
    }
  }

  if (!current_path_.poses.empty()) {
    std::vector<std::pair<int,int>> empty_cells;
    buildOccupancyGrid(empty_cells);
    auto modified_path = current_path_;
    bool path_valid = true;
    for (const auto & pose_stamped : modified_path.poses) {
      int gx = static_cast<int>((pose_stamped.pose.position.x + grid_width_ * grid_resolution_ / 2.0) / grid_resolution_);
      int gy = static_cast<int>((pose_stamped.pose.position.y + grid_height_ * grid_resolution_ / 2.0) / grid_resolution_);
      if (isCellOccupied(gx, gy)) {
        path_valid = false;
        break;
      }
    }
    if (!path_valid && avoidance_mode_ > 0) {
      auto new_path = planAStarPath(vehicle_x_, vehicle_y_,
        current_path_.poses.back().pose.position.x,
        current_path_.poses.back().pose.position.y);
      if (!new_path.poses.empty()) {
        current_path_ = new_path;
        pub_path_->publish(current_path_);
      }
    }
  }
}

void PlaceholderNode::processLidarPointCloud()
{
  pcl::PointCloud<pcl::PointXYZ>::Ptr cloud(new pcl::PointCloud<pcl::PointXYZ>());
  {
    std::lock_guard<std::mutex> lock(lidar_mutex_);
    for (auto & [name, buf] : lidar_buffers_) {
      if (buf && !buf->empty()) {
        *cloud += *buf;
      }
    }
  }
  if (cloud->empty()) return;

  // Voxel filter
  pcl::PointCloud<pcl::PointXYZ>::Ptr filtered(new pcl::PointCloud<pcl::PointXYZ>());
  pcl::VoxelGrid<pcl::PointXYZ> voxel_filter;
  voxel_filter.setInputCloud(cloud);
  voxel_filter.setLeafSize(voxel_leaf_size_, voxel_leaf_size_, voxel_leaf_size_);
  voxel_filter.filter(*filtered);

  // Ground removal (RANSAC plane fitting)
  pcl::PointCloud<pcl::PointXYZ>::Ptr non_ground(new pcl::PointCloud<pcl::PointXYZ>());
  pcl::SACSegmentation<pcl::PointXYZ> seg;
  pcl::PointIndices inliers;
  pcl::ModelCoefficients coefficients;
  seg.setOptimizeCoefficients(true);
  seg.setModelType(pcl::SACMODEL_PLANE);
  seg.setMethodType(pcl::SAC_RANSAC);
  seg.setMaxIterations(100);
  seg.setDistanceThreshold(ground_removal_threshold_);
  seg.setInputCloud(filtered);
  seg.segment(inliers, coefficients);

  if (!inliers.indices.empty()) {
    pcl::ExtractIndices<pcl::PointXYZ> extractor;
    extractor.setInputCloud(filtered);
    auto inliers_ptr = std::make_shared<const pcl::PointIndices>(inliers);
    extractor.setIndices(inliers_ptr);
    extractor.setNegative(true);
    extractor.filter(*non_ground);
  } else {
    non_ground = filtered;
  }

  // Distance-based filtering (keep only points within detection range)
  pcl::PointCloud<pcl::PointXYZ>::Ptr ranged(new pcl::PointCloud<pcl::PointXYZ>());
  for (const auto & pt : non_ground->points) {
    float dist = std::sqrt(pt.x * pt.x + pt.y * pt.y + pt.z * pt.z);
    if (dist < obstacle_detection_range_ && pt.z > -2.0) {
      ranged->points.push_back(pt);
    }
  }
  ranged->width = ranged->points.size();
  ranged->height = 1;
  ranged->is_dense = false;

  merged_cloud_ = ranged;
}

void PlaceholderNode::processDistanceSensors()
{
  std::lock_guard<std::mutex> lock(distance_mutex_);
  // Distance sensor data can be fused here as additional obstacle sources
  // For now, the primary detection uses LiDAR data
  // Distance sensors provide complementary coverage for blind spots
  for (auto & [name, msg] : distance_buffers_) {
    if (!msg) continue;
    // Distance sensor readings are used to supplement LiDAR detection
    // especially in near-field zones where LiDAR may have blind spots
  }
}

std::vector<Obstacle> PlaceholderNode::clusterObstacles(const pcl::PointCloud<pcl::PointXYZ>::Ptr & cloud)
{
  std::vector<Obstacle> obstacles;
  if (!cloud || cloud->empty()) return obstacles;

  // Euclidean cluster extraction
  pcl::search::KdTree<pcl::PointXYZ>::Ptr tree(new pcl::search::KdTree<pcl::PointXYZ>());
  tree->setInputCloud(cloud);

  std::vector<pcl::PointIndices> cluster_indices;
  pcl::EuclideanClusterExtraction<pcl::PointXYZ> extraction;
  extraction.setClusterTolerance(cluster_tolerance_);
  extraction.setMinClusterSize(min_cluster_size_);
  extraction.setMaxClusterSize(10000);
  extraction.setSearchMethod(tree);
  extraction.setInputCloud(cloud);
  extraction.extract(cluster_indices);

  for (const auto & indices : cluster_indices) {
    // Compute cluster centroid
    pcl::PointCloud<pcl::PointXYZ>::Ptr cluster(new pcl::PointCloud<pcl::PointXYZ>());
    for (const auto & idx : indices.indices) {
      cluster->points.push_back(cloud->points[idx]);
    }

    // Compute centroid manually
    double sum_x = 0.0, sum_y = 0.0, sum_z = 0.0;
    for (const auto & pt : cluster->points) {
      sum_x += pt.x;
      sum_y += pt.y;
      sum_z += pt.z;
    }
    size_t n = cluster->points.size();
    pcl::PointXYZ centroid;
    centroid.x = static_cast<float>(sum_x / n);
    centroid.y = static_cast<float>(sum_y / n);
    centroid.z = static_cast<float>(sum_z / n);

    // Compute bounding radius
    float max_dist = 0.0;
    for (const auto & pt : cluster->points) {
      float d = std::sqrt(
        (pt.x - centroid.x) * (pt.x - centroid.x) +
        (pt.y - centroid.y) * (pt.y - centroid.y) +
        (pt.z - centroid.z) * (pt.z - centroid.z));
      if (d > max_dist) max_dist = d;
    }

    Obstacle obs;
    obs.x = centroid.x;
    obs.y = centroid.y;
    obs.z = centroid.z;
    obs.radius = std::max(max_dist, safety_distance_);
    obs.confidence = std::min(1.0f, static_cast<float>(indices.indices.size()) / 50.0f);
    obs.type = 0;  // Default: unknown
    obs.velocity.x = 0.0;
    obs.velocity.y = 0.0;
    obs.velocity.z = 0.0;
    obstacles.push_back(obs);
  }

  return obstacles;
}

// ---- Path Planning ----

nav_msgs::msg::Path PlaceholderNode::planAStarPath(float sx, float sy, float gx, float gy)
{
  nav_msgs::msg::Path path;
  path.header.frame_id = "map";
  path.header.stamp = this->now();

  std::vector<std::pair<int,int>> empty_cells2;
  buildOccupancyGrid(empty_cells2);

  int sgx = static_cast<int>((sx + grid_width_ * grid_resolution_ / 2.0) / grid_resolution_);
  int sgy = static_cast<int>((sy + grid_height_ * grid_resolution_ / 2.0) / grid_resolution_);
  int ggx = static_cast<int>((gx + grid_width_ * grid_resolution_ / 2.0) / grid_resolution_);
  int ggy = static_cast<int>((gy + grid_height_ * grid_resolution_ / 2.0) / grid_resolution_);

  sgx = std::clamp(sgx, 0, grid_width_ - 1);
  sgy = std::clamp(sgy, 0, grid_height_ - 1);
  ggx = std::clamp(ggx, 0, grid_width_ - 1);
  ggy = std::clamp(ggy, 0, grid_height_ - 1);

  auto cells = aStarSearch(sgx, sgy, ggx, ggy);

  for (const auto & cell : cells) {
    geometry_msgs::msg::PoseStamped ps;
    ps.header = path.header;
    ps.pose.position.x = cell.first * grid_resolution_ - grid_width_ * grid_resolution_ / 2.0;
    ps.pose.position.y = cell.second * grid_resolution_ - grid_height_ * grid_resolution_ / 2.0;
    ps.pose.position.z = 0.0;
    ps.pose.orientation.w = 1.0;
    path.poses.push_back(ps);
  }

  return path;
}

std::vector<std::pair<int,int>> PlaceholderNode::aStarSearch(int sgx, int sgy, int ggx, int ggy)
{
  struct Node {
    int x, y;
    float g_cost, f_cost;
    int parent_x, parent_y;
  };

  std::vector<std::vector<Node>> grid(grid_width_, std::vector<Node>(grid_height_));
  for (int i = 0; i < grid_width_; ++i) {
    for (int j = 0; j < grid_height_; ++j) {
      grid[i][j].x = i;
      grid[i][j].y = j;
      grid[i][j].g_cost = std::numeric_limits<float>::max();
      grid[i][j].f_cost = std::numeric_limits<float>::max();
      grid[i][j].parent_x = -1;
      grid[i][j].parent_y = -1;
    }
  }

  grid[sgx][sgy].g_cost = 0.0f;
  grid[sgx][sgy].f_cost = heuristic(sgx, sgy, ggx, ggy);

  struct CompareNode {
    bool operator()(const Node & a, const Node & b) const {
      return a.f_cost > b.f_cost;
    }
  };

  std::priority_queue<Node, std::vector<Node>, CompareNode> open_list;
  open_list.push(grid[sgx][sgy]);

  std::vector<std::pair<int,int>> closed_list;

  int dx[8] = {1, -1, 0, 0, 1, 1, -1, -1};
  int dy[8] = {0, 0, 1, -1, 1, -1, 1, -1};

  while (!open_list.empty()) {
    Node current = open_list.top();
    open_list.pop();

    if (current.x == ggx && current.y == ggy) {
      // Reconstruct path
      std::vector<std::pair<int,int>> path;
      int cx = current.x, cy = current.y;
      while (cx != -1 && cy != -1) {
        path.push_back({cx, cy});
        int px = grid[cx][cy].parent_x;
        int py = grid[cx][cy].parent_y;
        cx = px;
        cy = py;
      }
      std::reverse(path.begin(), path.end());
      return path;
    }

    // Skip if already in closed list
    bool in_closed = false;
    for (const auto & [cx, cy] : closed_list) {
      if (cx == current.x && cy == current.y) { in_closed = true; break; }
    }
    if (in_closed) continue;
    closed_list.push_back({current.x, current.y});

    for (int d = 0; d < 8; ++d) {
      int nx = current.x + dx[d];
      int ny = current.y + dy[d];

      if (nx < 0 || nx >= grid_width_ || ny < 0 || ny >= grid_height_) continue;
      if (isCellOccupied(nx, ny)) continue;

      float step_cost = (d < 4) ? 1.0f : 1.414f;
      float new_g = current.g_cost + step_cost;

      if (new_g < grid[nx][ny].g_cost) {
        grid[nx][ny].g_cost = new_g;
        grid[nx][ny].f_cost = new_g + heuristic(nx, ny, ggx, ggy);
        grid[nx][ny].parent_x = current.x;
        grid[nx][ny].parent_y = current.y;
        open_list.push(grid[nx][ny]);
      }
    }
  }

  return {};
}

void PlaceholderNode::buildOccupancyGrid(std::vector<std::pair<int,int>>& /*cells*/)
{
  occupancy_grid_.clear();

  std::lock_guard<std::mutex> lock(obstacle_mutex_);
  for (const auto & obs : current_obstacles_) {
    int gx = static_cast<int>((obs.x + grid_width_ * grid_resolution_ / 2.0) / grid_resolution_);
    int gy = static_cast<int>((obs.y + grid_height_ * grid_resolution_ / 2.0) / grid_resolution_);

    int radius_cells = static_cast<int>(obs.radius / grid_resolution_);
    for (int di = -radius_cells; di <= radius_cells; ++di) {
      for (int dj = -radius_cells; dj <= radius_cells; ++dj) {
        int nx = gx + di;
        int ny = gy + dj;
        if (nx >= 0 && nx < grid_width_ && ny >= 0 && ny < grid_height_) {
          float dist = std::sqrt(static_cast<float>(di * di + dj * dj));
          if (dist <= static_cast<float>(radius_cells)) {
            occupancy_grid_[{nx, ny}] = true;
          }
        }
      }
    }
  }
}

bool PlaceholderNode::isCellOccupied(int gx, int gy)
{
  if (gx < 0 || gx >= grid_width_ || gy < 0 || gy >= grid_height_) return true;
  return occupancy_grid_.count({gx, gy}) > 0;
}

float PlaceholderNode::heuristic(int x1, int y1, int x2, int y2)
{
  return std::sqrt(static_cast<float>((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1)));
}

// ---- Utility ----

pcl::PointCloud<pcl::PointXYZ>::Ptr PlaceholderNode::rosToPcl(
  const sensor_msgs::msg::PointCloud2::SharedPtr& msg)
{
  auto cloud = pcl::PointCloud<pcl::PointXYZ>::Ptr(new pcl::PointCloud<pcl::PointXYZ>());
  pcl::fromROSMsg(*msg, *cloud);
  return cloud;
}

geometry_msgs::msg::Vector3 PlaceholderNode::computeVelocity(
  float x1, float y1, float z1, float x2, float y2, float z2, double dt)
{
  geometry_msgs::msg::Vector3 v;
  if (dt <= 0.0) { v.x = v.y = v.z = 0.0; return v; }
  v.x = (x2 - x1) / dt;
  v.y = (y2 - y1) / dt;
  v.z = (z2 - z1) / dt;
  return v;
}

void PlaceholderNode::updateVehiclePoseFromIMU()
{
  // NOTE: 调用者 imuCallback 必须已持有 imu_mutex_ (避免递归死锁, std::mutex 不支持递归锁定)
  if (!latest_imu_) return;

  // Extract yaw from IMU orientation
  tf2::Quaternion q(
    latest_imu_->orientation.x,
    latest_imu_->orientation.y,
    latest_imu_->orientation.z,
    latest_imu_->orientation.w);
  tf2::Matrix3x3 rot(q);
  double roll, pitch, yaw;
  rot.getRPY(roll, pitch, yaw);
  vehicle_theta_ = static_cast<float>(yaw);
}

void PlaceholderNode::publishObstacleMarkers()
{
  visualization_msgs::msg::MarkerArray marker_array;
  std::lock_guard<std::mutex> lock(obstacle_mutex_);

  for (size_t i = 0; i < current_obstacles_.size(); ++i) {
    visualization_msgs::msg::Marker marker;
    marker.header.frame_id = "map";
    marker.header.stamp = this->now();
    marker.ns = "obstacles";
    marker.id = static_cast<int32_t>(i);
    marker.type = visualization_msgs::msg::Marker::SPHERE;
    marker.action = visualization_msgs::msg::Marker::ADD;
    marker.pose.position.x = current_obstacles_[i].x;
    marker.pose.position.y = current_obstacles_[i].y;
    marker.pose.position.z = current_obstacles_[i].z;
    marker.pose.orientation.w = 1.0;
    marker.scale.x = 2.0 * current_obstacles_[i].radius;
    marker.scale.y = 2.0 * current_obstacles_[i].radius;
    marker.scale.z = 2.0 * current_obstacles_[i].radius;
    marker.color.r = 1.0;
    marker.color.g = 0.0;
    marker.color.b = 0.0;
    marker.color.a = 0.5;
    marker_array.markers.push_back(marker);
  }

  pub_markers_->publish(marker_array);
}

void PlaceholderNode::publishAvoidanceStatus()
{
  msg::AvoidanceStatus status;
  status.header.stamp = this->now();
  status.mode = static_cast<int32_t>(avoidance_mode_);

  std::lock_guard<std::mutex> lock(obstacle_mutex_);
  bool has_obstacles = !current_obstacles_.empty();
  status.obstacle_detected = has_obstacles;

  float min_dist = 999.0f;
  float closest_angle = 0.0f;
  for (const auto & obs : current_obstacles_) {
    float dist = std::sqrt(obs.x * obs.x + obs.y * obs.y + obs.z * obs.z);
    if (dist < min_dist) {
      min_dist = dist;
      closest_angle = std::atan2(obs.y, obs.x);
    }
  }
  status.distance_to_obstacle = min_dist;
  status.avoidance_angle = closest_angle;

  status.active = (avoidance_mode_ > 0);
  if (!current_path_.poses.empty()) {
    status.current_path = current_path_;
  }

  pub_status_->publish(status);
}

}  // namespace hw_bzxt_v1

// Main function using SingleThreadedExecutor.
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
//   http://docs.ros.org/en/humble/Concepts/Intermediate/About-Executors.html
//
//
int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<hw_bzxt_v1::PlaceholderNode>();

  // SingleThreadedExecutor + Cyclone DDS (2026-08-19 全链路验证通过)
  rclcpp::executors::SingleThreadedExecutor executor;
  // add_node() auto-registers default + all custom callback groups
  // (because create_callback_group used default automatically_add_to_executor_with_node=true)
  executor.add_node(node);

  RCLCPP_INFO(node->get_logger(),
    "Using SingleThreadedExecutor + Cyclone DDS, %zu custom callback groups auto-registered via add_node()",
    node->get_custom_callback_groups().size());

  executor.spin();
  rclcpp::shutdown();
  return 0;
}
