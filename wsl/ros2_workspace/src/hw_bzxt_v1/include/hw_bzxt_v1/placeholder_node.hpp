#ifndef HW_BZXT_V1__PLACEHOLDER_NODE_HPP_
#define HW_BZXT_V1__PLACEHOLDER_NODE_HPP_

#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/point_cloud2.hpp>
#include <sensor_msgs/msg/range.hpp>
#include <sensor_msgs/msg/imu.hpp>
#include <sensor_msgs/msg/nav_sat_fix.hpp>
#include <geometry_msgs/msg/pose_stamped.hpp>
#include <geometry_msgs/msg/vector3.hpp>
#include <nav_msgs/msg/path.hpp>
#include <visualization_msgs/msg/marker_array.hpp>
#include <std_msgs/msg/header.hpp>

#include "hw_bzxt_v1/msg/obstacle_info.hpp"
#include "hw_bzxt_v1/msg/avoidance_status.hpp"
#include "hw_bzxt_v1/msg/path_waypoint.hpp"
#include "hw_bzxt_v1/srv/plan_path.hpp"
#include "hw_bzxt_v1/srv/set_avoidance_mode.hpp"

#include <pcl/point_cloud.h>
#include <pcl/point_types.h>
#include <pcl/segmentation/extract_clusters.h>
#include <pcl/filters/voxel_grid.h>
#include <pcl/filters/extract_indices.h>
#include <pcl/sample_consensus/method_types.h>
#include <pcl/sample_consensus/model_types.h>
#include <pcl/segmentation/sac_segmentation.h>
#include <pcl/conversions.h>
#include <pcl_conversions/pcl_conversions.h>
#include <pcl/common/centroid.h>
#include <pcl/common/common.h>
#include <pcl/search/kdtree.h>

#include <tf2/LinearMath/Quaternion.h>
#include <tf2/LinearMath/Matrix3x3.h>
#include <tf2_geometry_msgs/tf2_geometry_msgs.hpp>

#include <mutex>
#include <vector>
#include <string>
#include <map>
#include <queue>
#include <unordered_map>
#include <cmath>
#include <algorithm>
#include <memory>
#include <limits>

namespace hw_bzxt_v1
{

struct Obstacle
{
  float x;
  float y;
  float z;
  float radius;
  float confidence;
  int32_t type;
  geometry_msgs::msg::Vector3 velocity;
};

class PlaceholderNode : public rclcpp::Node
{
public:
  explicit PlaceholderNode(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  ~PlaceholderNode() override = default;

  // Return manually-created callback groups for inspection/logging.
  // Per official rclcpp docs, create_callback_group() defaults
  // automatically_add_to_executor_with_node=true, so Executor::add_node()
  // auto-registers the default group AND all such custom groups.
  std::vector<rclcpp::CallbackGroup::SharedPtr> get_custom_callback_groups() const
  {
    return {sensor_cb_group_, detection_cb_group_, status_cb_group_, service_cb_group_};
  }

private:
  // Parameters
  std::string vehicle_name_;
  float safety_distance_;
  float obstacle_detection_range_;
  float voxel_leaf_size_;
  float ground_removal_threshold_;
  float cluster_tolerance_;
  int min_cluster_size_;
  float grid_resolution_;
  int grid_width_;
  int grid_height_;
  int avoidance_mode_;
  float update_rate_;

  // Callback groups (for MultiThreadedExecutor to avoid blocking)
  rclcpp::CallbackGroup::SharedPtr sensor_cb_group_;      // sensor subscriptions (Reentrant)
  rclcpp::CallbackGroup::SharedPtr detection_cb_group_;   // detection timer (heavy PCL)
  rclcpp::CallbackGroup::SharedPtr status_cb_group_;      // status timer (fast publish)
  rclcpp::CallbackGroup::SharedPtr service_cb_group_;      // service callbacks

  // Sensor buffers
  std::mutex lidar_mutex_;
  pcl::PointCloud<pcl::PointXYZ>::Ptr merged_cloud_;
  std::map<std::string, pcl::PointCloud<pcl::PointXYZ>::Ptr> lidar_buffers_;

  std::mutex distance_mutex_;
  std::map<std::string, sensor_msgs::msg::Range::SharedPtr> distance_buffers_;

  std::mutex imu_mutex_;
  sensor_msgs::msg::Imu::SharedPtr latest_imu_;

  std::mutex gps_mutex_;
  sensor_msgs::msg::NavSatFix::SharedPtr latest_gps_;

  // Obstacles
  std::mutex obstacle_mutex_;
  std::vector<Obstacle> current_obstacles_;
  std::vector<msg::ObstacleInfo> obstacle_msgs_;

  // Occupancy grid for A*
  struct CellHash {
    size_t operator()(const std::pair<int,int>& p) const {
      return std::hash<int>()(p.first) ^ (std::hash<int>()(p.second) << 16);
    }
  };
  std::unordered_map<std::pair<int,int>, bool, CellHash> occupancy_grid_;

  // Path
  nav_msgs::msg::Path current_path_;
  nav_msgs::msg::Path modified_path_;
  float vehicle_x_;
  float vehicle_y_;
  float vehicle_theta_;

  // Timers
  rclcpp::TimerBase::SharedPtr detection_timer_;
  rclcpp::TimerBase::SharedPtr status_timer_;

  // Subscribers
  rclcpp::Subscription<sensor_msgs::msg::PointCloud2>::SharedPtr sub_lidar_front_;
  rclcpp::Subscription<sensor_msgs::msg::PointCloud2>::SharedPtr sub_lidar_back_;
  rclcpp::Subscription<sensor_msgs::msg::PointCloud2>::SharedPtr sub_lidar_left_;
  rclcpp::Subscription<sensor_msgs::msg::PointCloud2>::SharedPtr sub_lidar_right_;
  rclcpp::Subscription<sensor_msgs::msg::PointCloud2>::SharedPtr sub_lidar_up_;
  rclcpp::Subscription<sensor_msgs::msg::PointCloud2>::SharedPtr sub_lidar_down_;
  rclcpp::Subscription<sensor_msgs::msg::Range>::SharedPtr sub_dist_front_;
  rclcpp::Subscription<sensor_msgs::msg::Range>::SharedPtr sub_dist_back_;
  rclcpp::Subscription<sensor_msgs::msg::Range>::SharedPtr sub_dist_left_;
  rclcpp::Subscription<sensor_msgs::msg::Range>::SharedPtr sub_dist_right_;
  rclcpp::Subscription<sensor_msgs::msg::Range>::SharedPtr sub_dist_up_;
  rclcpp::Subscription<sensor_msgs::msg::Range>::SharedPtr sub_dist_down_;
  rclcpp::Subscription<sensor_msgs::msg::Imu>::SharedPtr sub_imu_;
  rclcpp::Subscription<sensor_msgs::msg::NavSatFix>::SharedPtr sub_gps_;

  // Publishers
  rclcpp::Publisher<msg::AvoidanceStatus>::SharedPtr pub_status_;
  rclcpp::Publisher<msg::ObstacleInfo>::SharedPtr pub_obstacle_;
  rclcpp::Publisher<visualization_msgs::msg::MarkerArray>::SharedPtr pub_markers_;
  rclcpp::Publisher<nav_msgs::msg::Path>::SharedPtr pub_path_;

  // Services
  rclcpp::Service<srv::PlanPath>::SharedPtr srv_plan_path_;
  rclcpp::Service<srv::SetAvoidanceMode>::SharedPtr srv_set_mode_;

  // Callbacks
  void lidarCallback(const sensor_msgs::msg::PointCloud2::SharedPtr msg, const std::string & name);
  void distanceCallback(const sensor_msgs::msg::Range::SharedPtr msg, const std::string & name);
  void imuCallback(const sensor_msgs::msg::Imu::SharedPtr msg);
  void gpsCallback(const sensor_msgs::msg::NavSatFix::SharedPtr msg);
  void detectionTimerCallback();
  void statusTimerCallback();
  void planPathCallback(const srv::PlanPath::Request::SharedPtr req, srv::PlanPath::Response::SharedPtr res);
  void setModeCallback(const srv::SetAvoidanceMode::Request::SharedPtr req, srv::SetAvoidanceMode::Response::SharedPtr res);

  // Core
  void detectObstacles();
  void processLidarPointCloud();
  void processDistanceSensors();
  std::vector<Obstacle> clusterObstacles(const pcl::PointCloud<pcl::PointXYZ>::Ptr & cloud);
  nav_msgs::msg::Path planAStarPath(float sx, float sy, float gx, float gy);
  std::vector<std::pair<int,int>> aStarSearch(int sgx, int sgy, int ggx, int ggy);
  void buildOccupancyGrid(std::vector<std::pair<int,int>>& cells);
  bool isCellOccupied(int gx, int gy);
  float heuristic(int x1, int y1, int x2, int y2);

  // Utility
  pcl::PointCloud<pcl::PointXYZ>::Ptr rosToPcl(const sensor_msgs::msg::PointCloud2::SharedPtr& msg);
  geometry_msgs::msg::Vector3 computeVelocity(float x1,float y1,float z1,float x2,float y2,float z2,double dt);
  void publishObstacleMarkers();
  void publishAvoidanceStatus();
  void updateVehiclePoseFromIMU();
};

}  // namespace hw_bzxt_v1

#endif  // HW_BZXT_V1__PLACEHOLDER_NODE_HPP_
