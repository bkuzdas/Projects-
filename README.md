# Ground Robot ROS 2 Project

A ROS 2 (Humble/Iron/Jazzy compatible) differential drive ground robot system for Ubuntu 24.04.

## Overview

This project provides a complete ROS 2 software stack for a ground-based robot with differential drive (left/right side drive system). The system includes:

- **C++ Motor Controller Node**: High-performance motor control and odometry
- **Python Teleoperation Node**: Keyboard-based remote control
- **Robot Description**: URDF model for visualization and simulation
- **Launch System**: Automated startup of all robot components

## System Requirements

### Onboard Computer (Robot)
- **CPU**: Intel Core i7 (x86_64)
- **RAM**: 8GB
- **OS**: Ubuntu 22.04 LTS
- **ROS 2**: Humble Hawksbill (recommended for Ubuntu 22.04)
- **Interfaces**: USB (multiple ports), Serial (RS-232/485)
- **Build System**: colcon
- **Languages**: C++17, Python 3.10+

### Development Machine (Optional)
- **OS**: Ubuntu 22.04/24.04 or Windows with WSL2
- **ROS 2**: Humble (22.04) or Jazzy (24.04)

## Project Structure

```
robot_ws/                          # ROS 2 workspace
├── src/
│   ├── robot_controller/          # C++ motor controller package
│   │   ├── include/
│   │   ├── src/
│   │   ├── launch/
│   │   └── CMakeLists.txt
│   ├── robot_teleop/              # Python teleoperation package
│   │   ├── robot_teleop/
│   │   ├── launch/
│   │   ├── setup.py
│   │   └── package.xml
│   └── robot_description/         # Robot URDF and visualization
│       ├── urdf/
│       ├── meshes/
│       ├── launch/
│       └── CMakeLists.txt
└── README.md
```

## Installation

### 1. Install ROS 2 Humble (Ubuntu 22.04)

**For your i7 onboard computer running Ubuntu 22.04:**

```bash
# Add ROS 2 repository
sudo apt update && sudo apt install software-properties-common curl -y
sudo curl -sSL https://raw.githubusercontent.com/ros/rosdistro/master/ros.key -o /usr/share/keyrings/ros-archive-keyring.gpg

echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/ros-archive-keyring.gpg] http://packages.ros.org/ros2/ubuntu $(. /etc/os-release && echo $UBUNTU_CODENAME) main" | sudo tee /etc/apt/sources.list.d/ros2.list > /dev/null

# Install ROS 2 Humble (for Ubuntu 22.04)
sudo apt update
sudo apt upgrade
sudo apt install ros-humble-desktop python3-colcon-common-extensions -y

# Install additional dependencies
sudo apt install ros-humble-xacro ros-humble-joint-state-publisher-gui \
                 ros-humble-robot-state-publisher ros-humble-serial-driver \
                 python3-rosdep -y

# Initialize rosdep
sudo rosdep init
rosdep update
```

### 2. Set up ROS 2 environment

```bash
# Set up ROS 2 Humble
echo "source /opt/ros/humble/setup.bash" >> ~/.bashrc
source ~/.bashrc

# Set up serial port permissions (required for sensors)
sudo usermod -aG dialout $USER
# Log out and back in for this to take effect
```

### 3. Clone and Build

```bash
# Navigate to the workspace
cd robot_ws

# Install dependencies
rosdep install --from-paths src --ignore-src -r -y

# Build the workspace
colcon build --symlink-install

# Source the workspace
source install/setup.bash
```

## Usage

### Launch the Complete Robot System

```bash
# Source the workspace
source install/setup.bash

# Launch all robot nodes
ros2 launch robot_controller robot_bringup.launch.py
```

### Launch Individual Components

**Motor Controller (C++):**
```bash
ros2 run robot_controller motor_controller
```

**Teleoperation (Python):**
```bash
ros2 run robot_teleop teleop_keyboard
```

**Robot Visualization:**
```bash
ros2 launch robot_description display.launch.py
```

### Teleoperation Controls

- **W/↑**: Move forward
- **S/↓**: Move backward
- **A/←**: Turn left
- **D/→**: Turn right
- **Space**: Stop
- **Q/Esc**: Quit

## ROS 2 Topics

| Topic | Type | Description |
|-------|------|-------------|
| `/cmd_vel` | `geometry_msgs/Twist` | Velocity commands |
| `/odom` | `nav_msgs/Odometry` | Odometry data |
| `/motor/left/speed` | `std_msgs/Float32` | Left motor speed |
| `/motor/right/speed` | `std_msgs/Float32` | Right motor speed |
| `/motor/left/current` | `std_msgs/Float32` | Left motor current |
| `/motor/right/current` | `std_msgs/Float32` | Right motor current |

## Configuration

Edit parameters in `robot_controller/config/robot_params.yaml`:

- **wheel_separation**: Distance between left and right wheels (m)
- **wheel_radius**: Radius of the wheels (m)
- **max_linear_velocity**: Maximum forward/backward speed (m/s)
- **max_angular_velocity**: Maximum turning speed (rad/s)

## Development

### Building After Changes

```bash
colcon build --packages-select <package_name>
source install/setup.bash
```

### Running Tests

```bash
colcon test
colcon test-result --verbose
```

## Hardware Integration

The C++ motor controller node provides abstract interfaces for motor control. To integrate with actual hardware:

1. Implement the hardware-specific driver in `robot_controller/src/hardware_interface.cpp`
2. Add necessary dependencies to `package.xml` and `CMakeLists.txt`
3. Update configuration files with hardware-specific parameters

## Troubleshooting

**Issue**: Cannot find ROS 2 packages
```bash
source /opt/ros/jazzy/setup.bash
source install/setup.bash
```

**Issue**: Build errors
```bash
# Clean and rebuild
rm -rf build/ install/ log/
colcon build --symlink-install
```

**Issue**: Permission denied on serial ports (for hardware)
```bash
sudo usermod -aG dialout $USER
# Log out and log back in
```

## License

MIT License - Feel free to modify and use for your projects.

## Contributing

Contributions are welcome! Please feel free to submit issues and pull requests.

## Author

Created for ground robot development on Ubuntu 24.04 with ROS 2 integration.

