cmake_minimum_required(VERSION 3.8)
project(hw_bzxt_v1)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_components REQUIRED)
find_package(std_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(nav_msgs REQUIRED)
find_package(visualization_msgs REQUIRED)
find_package(tf2 REQUIRED)
find_package(tf2_ros REQUIRED)
find_package(tf2_geometry_msgs REQUIRED)
find_package(pcl_conversions REQUIRED)
find_package(pcl_ros REQUIRED)
find_package(px4_msgs REQUIRED)
find_package(mavros_msgs REQUIRED)
find_package(rosidl_default_generators REQUIRED)

find_package(PCL REQUIRED COMPONENTS common filters segmentation search)
find_package(Eigen3 REQUIRED)

include_directories(include)
include_directories(${PCL_INCLUDE_DIRS})
add_definitions(${PCL_DEFINITIONS})

rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/ObstacleInfo.msg"
  "msg/PathWaypoint.msg"
  "msg/AvoidanceStatus.msg"
  "srv/PlanPath.srv"
  "srv/SetAvoidanceMode.srv"
  DEPENDENCIES sensor_msgs geometry_msgs nav_msgs std_msgs
)

# Build as executable with its own main().
add_executable(hw_bzxt_v1_placeholder src/placeholder_node.cpp)
target_include_directories(hw_bzxt_v1_placeholder PRIVATE ${PCL_INCLUDE_DIRS})
target_link_libraries(hw_bzxt_v1_placeholder ${PCL_LIBRARIES})
ament_target_dependencies(hw_bzxt_v1_placeholder
  rclcpp rclcpp_components std_msgs sensor_msgs geometry_msgs nav_msgs
  visualization_msgs tf2 tf2_ros tf2_geometry_msgs
  pcl_conversions pcl_ros px4_msgs mavros_msgs)
rosidl_get_typesupport_target(cpp_typesupport_target
  ${PROJECT_NAME} rosidl_typesupport_cpp)
target_link_libraries(hw_bzxt_v1_placeholder "${cpp_typesupport_target}")

install(TARGETS hw_bzxt_v1_placeholder DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY include/ DESTINATION include)
install(DIRECTORY config launch rviz DESTINATION share/${PROJECT_NAME} OPTIONAL)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  set(ament_cmake_copyright_FOUND TRUE)
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
