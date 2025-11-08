#!/bin/bash
# Quick build script for ROS 2 workspace

set -e

# Source ROS 2
if [ -f "/opt/ros/jazzy/setup.bash" ]; then
    source /opt/ros/jazzy/setup.bash
    echo "Sourced ROS 2 Jazzy"
elif [ -f "/opt/ros/iron/setup.bash" ]; then
    source /opt/ros/iron/setup.bash
    echo "Sourced ROS 2 Iron"
elif [ -f "/opt/ros/humble/setup.bash" ]; then
    source /opt/ros/humble/setup.bash
    echo "Sourced ROS 2 Humble"
else
    echo "Error: No ROS 2 installation found!"
    exit 1
fi

# Navigate to workspace
cd "$(dirname "$0")"

# Build
echo "Building workspace..."
colcon build --symlink-install

# Source the workspace
echo ""
echo "Build complete! Source the workspace with:"
echo "source install/setup.bash"

