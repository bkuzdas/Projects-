"""
Launch file for complete robot system
Launches motor controller, odometry publisher, and robot state publisher
"""

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare
from ament_index_python.packages import get_package_share_directory
import os


def generate_launch_description():
    # Get package directories
    robot_controller_dir = get_package_share_directory('robot_controller')
    
    # Paths to config files
    config_file = os.path.join(robot_controller_dir, 'config', 'robot_params.yaml')
    
    # Declare launch arguments
    use_sim_time = LaunchConfiguration('use_sim_time', default='false')
    
    declare_use_sim_time_cmd = DeclareLaunchArgument(
        'use_sim_time',
        default_value='false',
        description='Use simulation time if true')
    
    # Motor Controller Node
    motor_controller_node = Node(
        package='robot_controller',
        executable='motor_controller',
        name='motor_controller',
        output='screen',
        parameters=[
            config_file,
            {'use_sim_time': use_sim_time}
        ],
        remappings=[
            ('/cmd_vel', '/cmd_vel'),
        ]
    )
    
    # Odometry Publisher Node
    odometry_publisher_node = Node(
        package='robot_controller',
        executable='odometry_publisher',
        name='odometry_publisher',
        output='screen',
        parameters=[
            config_file,
            {'use_sim_time': use_sim_time}
        ]
    )
    
    # Create and return launch description
    ld = LaunchDescription()
    
    # Add launch arguments
    ld.add_action(declare_use_sim_time_cmd)
    
    # Add nodes
    ld.add_action(motor_controller_node)
    ld.add_action(odometry_publisher_node)
    
    return ld

