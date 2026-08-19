import os
from launch import LaunchDescription
from launch_ros.actions import Node
from launch.substitutions import LaunchConfiguration
from launch.actions import DeclareLaunchArgument
from ament_index_python.packages import get_package_share_directory

def generate_launch_description():
    pkg_dir = get_package_share_directory('hw_bzxt_v1')
    params_file = os.path.join(pkg_dir, 'config', 'avoidance_params.yaml')

    return LaunchDescription([
        DeclareLaunchArgument('params_file', default_value=params_file),

        Node(
            package='hw_bzxt_v1',
            executable='hw_bzxt_v1_placeholder',
            name='hw_bzxt_v1',
            output='screen',
            parameters=[LaunchConfiguration('params_file')],
            remappings=[
                ('/airsim/PX4/lidar/LidarFront', '/airsim/PX4/lidar/LidarFront'),
                ('/airsim/PX4/lidar/LidarBack', '/airsim/PX4/lidar/LidarBack'),
                ('/airsim/PX4/lidar/LidarLeft', '/airsim/PX4/lidar/LidarLeft'),
                ('/airsim/PX4/lidar/LidarRight', '/airsim/PX4/lidar/LidarRight'),
                ('/airsim/PX4/lidar/LidarUp', '/airsim/PX4/lidar/LidarUp'),
                ('/airsim/PX4/lidar/LidarDown', '/airsim/PX4/lidar/LidarDown'),
            ],
        ),
    ])
