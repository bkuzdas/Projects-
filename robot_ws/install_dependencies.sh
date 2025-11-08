#!/bin/bash
# Install script for robot dependencies on Ubuntu 24.04

set -e

echo "======================================"
echo "Robot Dependencies Installation Script"
echo "======================================"
echo ""

# Check if running Ubuntu 24.04
if [ -f /etc/os-release ]; then
    . /etc/os-release
    if [ "$VERSION_ID" != "24.04" ]; then
        echo "Warning: This script is designed for Ubuntu 24.04. You are running Ubuntu $VERSION_ID"
        read -p "Continue anyway? (y/n) " -n 1 -r
        echo
        if [[ ! $REPLY =~ ^[Yy]$ ]]; then
            exit 1
        fi
    fi
else
    echo "Warning: Cannot determine OS version"
fi

echo "Installing system dependencies..."
sudo apt update

# Install ROS 2 dependencies
echo ""
echo "Installing ROS 2 base dependencies..."
sudo apt install -y \
    ros-jazzy-xacro \
    ros-jazzy-joint-state-publisher \
    ros-jazzy-joint-state-publisher-gui \
    ros-jazzy-robot-state-publisher \
    ros-jazzy-rviz2 \
    ros-jazzy-tf2-ros \
    ros-jazzy-tf2-geometry-msgs

# Install Python dependencies
echo ""
echo "Installing Python dependencies..."
sudo apt install -y \
    python3-pip \
    python3-colcon-common-extensions

# Optional: Install joystick support
echo ""
read -p "Install joystick/gamepad support? (y/n) " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]; then
    sudo apt install -y ros-jazzy-joy
    echo "Joystick support installed"
fi

# Optional: Install visualization tools
echo ""
read -p "Install additional visualization tools (rqt, plotjuggler)? (y/n) " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]; then
    sudo apt install -y \
        ros-jazzy-rqt \
        ros-jazzy-rqt-common-plugins \
        ros-jazzy-plotjuggler-ros
    echo "Visualization tools installed"
fi

# Optional: Install Gazebo for simulation
echo ""
read -p "Install Gazebo Classic for simulation? (y/n) " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]; then
    sudo apt install -y \
        ros-jazzy-gazebo-ros-pkgs \
        ros-jazzy-gazebo-ros2-control
    echo "Gazebo installed"
fi

# Optional: Install Nav2 for autonomous navigation
echo ""
read -p "Install Nav2 for autonomous navigation? (y/n) " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]; then
    sudo apt install -y ros-jazzy-navigation2 ros-jazzy-nav2-bringup
    echo "Nav2 installed"
fi

# Use rosdep to install workspace dependencies
echo ""
echo "Installing workspace-specific dependencies..."
cd "$(dirname "$0")"
rosdep install --from-paths src --ignore-src -r -y

echo ""
echo "======================================"
echo "Installation complete!"
echo "======================================"
echo ""
echo "Next steps:"
echo "1. Build the workspace:"
echo "   colcon build --symlink-install"
echo "2. Source the workspace:"
echo "   source install/setup.bash"
echo "3. Run the robot:"
echo "   ros2 launch robot_controller robot_bringup.launch.py"
echo ""

