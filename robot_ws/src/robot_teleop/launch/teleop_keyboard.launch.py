"""Launch file for keyboard teleoperation."""

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node
from ament_index_python.packages import get_package_share_directory
import os


def generate_launch_description():
    # Get package directory
    robot_teleop_dir = get_package_share_directory('robot_teleop')
    
    # Path to config file
    config_file = os.path.join(robot_teleop_dir, 'config', 'teleop_params.yaml')
    
    # Launch configuration
    use_sim_time = LaunchConfiguration('use_sim_time', default='false')
    
    # Declare arguments
    declare_use_sim_time = DeclareLaunchArgument(
        'use_sim_time',
        default_value='false',
        description='Use simulation time if true'
    )
    
    # Teleoperation node
    teleop_node = Node(
        package='robot_teleop',
        executable='teleop_keyboard',
        name='teleop_keyboard',
        output='screen',
        prefix='xterm -e',  # Run in separate terminal (Linux)
        parameters=[
            config_file,
            {'use_sim_time': use_sim_time}
        ],
        remappings=[
            ('/cmd_vel', '/cmd_vel'),
        ]
    )
    
    return LaunchDescription([
        declare_use_sim_time,
        teleop_node,
    ])

