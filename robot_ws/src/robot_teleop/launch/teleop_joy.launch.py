"""Launch file for joystick teleoperation."""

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
    joy_dev = LaunchConfiguration('joy_dev', default='/dev/input/js0')
    
    # Declare arguments
    declare_use_sim_time = DeclareLaunchArgument(
        'use_sim_time',
        default_value='false',
        description='Use simulation time if true'
    )
    
    declare_joy_dev = DeclareLaunchArgument(
        'joy_dev',
        default_value='/dev/input/js0',
        description='Joystick device'
    )
    
    # Joy node (from ROS 2 joy package)
    joy_node = Node(
        package='joy',
        executable='joy_node',
        name='joy_node',
        parameters=[{
            'dev': joy_dev,
            'deadzone': 0.1,
            'autorepeat_rate': 20.0,
        }]
    )
    
    # Teleoperation node
    teleop_node = Node(
        package='robot_teleop',
        executable='teleop_joy',
        name='teleop_joy',
        output='screen',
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
        declare_joy_dev,
        joy_node,
        teleop_node,
    ])

