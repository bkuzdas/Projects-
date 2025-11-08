# Quick Start Guide

## Prerequisites

This guide assumes you're running **Ubuntu 24.04** and will install **ROS 2 Jazzy**.

## 1. Install ROS 2 Jazzy

```bash
# Update system
sudo apt update && sudo apt upgrade -y

# Install software properties
sudo apt install software-properties-common curl -y
sudo add-apt-repository universe

# Add ROS 2 repository
sudo curl -sSL https://raw.githubusercontent.com/ros/rosdistro/master/ros.key -o /usr/share/keyrings/ros-archive-keyring.gpg

echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/ros-archive-keyring.gpg] http://packages.ros.org/ros2/ubuntu $(. /etc/os-release && echo $UBUNTU_CODENAME) main" | sudo tee /etc/apt/sources.list.d/ros2.list > /dev/null

# Install ROS 2 Jazzy Desktop
sudo apt update
sudo apt install ros-jazzy-desktop -y

# Install development tools
sudo apt install python3-colcon-common-extensions python3-rosdep -y

# Install additional ROS 2 packages
sudo apt install ros-jazzy-xacro ros-jazzy-joint-state-publisher-gui \
                 ros-jazzy-robot-state-publisher ros-jazzy-rviz2 -y
```

## 2. Configure Your Environment

```bash
# Add ROS 2 to your bashrc
echo "source /opt/ros/jazzy/setup.bash" >> ~/.bashrc
source ~/.bashrc

# Initialize rosdep (if first time)
sudo rosdep init
rosdep update
```

## 3. Build the Workspace

```bash
# Navigate to the workspace
cd robot_ws

# Install dependencies
rosdep install --from-paths src --ignore-src -r -y

# Build the workspace
colcon build --symlink-install

# Source the workspace
source install/setup.bash

# Add to bashrc for convenience (optional)
echo "source ~/path/to/robot_ws/install/setup.bash" >> ~/.bashrc
```

**Alternative:** Use the provided build script:
```bash
cd robot_ws
chmod +x .colcon_build.sh
./.colcon_build.sh
source install/setup.bash
```

## 4. Test the Installation

### Test 1: Visualize the Robot

Open a terminal and run:
```bash
source install/setup.bash
ros2 launch robot_description display.launch.py
```

You should see RViz open with the robot model displayed. Use the joint state publisher GUI to move the wheels.

### Test 2: Run Motor Controller

Open a new terminal:
```bash
source install/setup.bash
ros2 launch robot_controller robot_bringup.launch.py
```

### Test 3: Run Teleoperation

Open another terminal:
```bash
source install/setup.bash
ros2 run robot_teleop teleop_keyboard
```

Use the keyboard controls to send velocity commands:
- **W**: Forward
- **S**: Backward
- **A**: Turn left
- **D**: Turn right
- **Space**: Stop

### Test 4: Verify Topics

In a new terminal:
```bash
source install/setup.bash

# List all active topics
ros2 topic list

# Monitor velocity commands
ros2 topic echo /cmd_vel

# Monitor odometry
ros2 topic echo /odom

# Monitor motor speeds
ros2 topic echo /motor/left/speed
ros2 topic echo /motor/right/speed
```

## 5. Run Everything Together

Launch all components with one command:
```bash
source install/setup.bash
ros2 launch robot_controller robot_bringup.launch.py
```

In separate terminals, launch:
- Teleoperation: `ros2 run robot_teleop teleop_keyboard`
- Visualization: `ros2 launch robot_description display.launch.py`

## Common Issues

### Issue: "Package not found"
**Solution:** Make sure you've sourced the workspace:
```bash
source install/setup.bash
```

### Issue: "xacro command not found"
**Solution:** Install xacro:
```bash
sudo apt install ros-jazzy-xacro
```

### Issue: Keyboard teleop not responding
**Solution:** Make sure the terminal running teleop has focus and you're not in another input field.

### Issue: Build errors
**Solution:** Clean and rebuild:
```bash
rm -rf build/ install/ log/
colcon build --symlink-install
```

## Next Steps

1. **Hardware Integration**: Modify `robot_controller/src/motor_controller.cpp` to interface with your actual motor drivers
2. **Sensor Integration**: Add sensor nodes (cameras, IMU, GPS, etc.)
3. **Navigation**: Install and configure ROS 2 Nav2 for autonomous navigation
4. **Simulation**: Set up Gazebo for robot simulation before deploying to hardware

## Useful Commands

```bash
# List all ROS 2 nodes
ros2 node list

# Check node info
ros2 node info /motor_controller

# Visualize node graph
rqt_graph

# Record data
ros2 bag record -a

# Play back recorded data
ros2 bag play <bagfile>
```

## Documentation

See the main [README.md](README.md) for detailed information about the project structure and configuration.

