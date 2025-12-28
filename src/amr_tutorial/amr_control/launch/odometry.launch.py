import os
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    return LaunchDescription([
        DeclareLaunchArgument(
            'use_sim_time',
            default_value='false',
            description='Use simulation time'
        ),
        
        DeclareLaunchArgument(
            'wheel_separation',
            default_value='0.26',
            description='Distance between wheels in meters'
        ),
        
        Node(
            package='amr_control',
            executable='odometry_node',
            name='odometry_node',
            output='screen',
            parameters=[{
                'use_sim_time': LaunchConfiguration('use_sim_time'),
                'wheel_separation': LaunchConfiguration('wheel_separation'),
                'odom_frame': 'odom',
                'base_frame': 'base_footprint',
                'publish_tf': True
            }]
        ),
    ])
