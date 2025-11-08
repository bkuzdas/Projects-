# System Requirements and Hardware Specifications

## Onboard Computer Specifications

### Hardware
- **CPU**: Intel Core i7 (x86_64 architecture)
- **RAM**: 8GB
- **Operating System**: Ubuntu 22.04 LTS
- **ROS 2 Distribution**: Humble Hawksbill (recommended for Ubuntu 22.04)

### I/O Interfaces
- **USB Ports**: Multiple USB 2.0/3.0 ports for sensor connectivity
- **Serial Ports**: RS-232/RS-485 serial interfaces
- **Network**: Ethernet and/or WiFi for remote connectivity

## ROS 2 Version Update

**Important**: Ubuntu 22.04 uses **ROS 2 Humble**, not Jazzy.

### Installation for Ubuntu 22.04

```bash
# Add ROS 2 repository
sudo apt update && sudo apt install software-properties-common curl -y
sudo curl -sSL https://raw.githubusercontent.com/ros/rosdistro/master/ros.key -o /usr/share/keyrings/ros-archive-keyring.gpg

echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/ros-archive-keyring.gpg] http://packages.ros.org/ros2/ubuntu $(. /etc/os-release && echo $UBUNTU_CODENAME) main" | sudo tee /etc/apt/sources.list.d/ros2.list > /dev/null

# Install ROS 2 Humble
sudo apt update
sudo apt install ros-humble-desktop python3-colcon-common-extensions -y

# Install additional dependencies
sudo apt install -y \
    ros-humble-xacro \
    ros-humble-joint-state-publisher \
    ros-humble-joint-state-publisher-gui \
    ros-humble-robot-state-publisher \
    ros-humble-rviz2 \
    ros-humble-tf2-ros \
    ros-humble-tf2-geometry-msgs \
    python3-rosdep

# Setup environment
echo "source /opt/ros/humble/setup.bash" >> ~/.bashrc
source ~/.bashrc
```

## Performance Capabilities

### CPU Performance (i7)
- **Multi-threading**: 4-8 cores with hyperthreading
- **Suitable for**: 
  - Real-time sensor processing
  - Computer vision (OpenCV, image processing)
  - SLAM algorithms
  - Multiple ROS 2 nodes simultaneously
  - Machine learning inference (CPU-based)

### Memory (8GB RAM)
- **Adequate for**:
  - Multiple sensor data streams
  - ROS 2 navigation stack (Nav2)
  - SLAM mapping (moderate map sizes)
  - Computer vision pipelines
  - Data logging and recording

### Recommended Memory Allocation
- **ROS 2 Core + Robot Control**: ~500MB
- **Navigation (Nav2)**: ~1-2GB
- **SLAM (slam_toolbox)**: ~1-2GB
- **Computer Vision**: ~1-2GB
- **System + Buffers**: ~1-2GB
- **Available for applications**: ~2-3GB

## Sensor Interface Planning

### USB-Connected Sensors

#### Recommended USB Configuration
```
USB Hub (if needed)
├── USB Camera(s) - /dev/video0, /dev/video1
├── LIDAR (USB) - /dev/ttyUSB0 or /dev/ttyACM0
├── GPS Module - /dev/ttyUSB1
├── IMU/9-DOF Sensor - /dev/ttyUSB2
└── Additional sensors - /dev/ttyUSB3+
```

#### Common USB Sensors
- **Cameras**: Logitech C920, Intel RealSense, USB webcams
- **LIDAR**: RPLIDAR A1/A2/A3, YDLIDAR, Hokuyo USB
- **GPS**: u-blox USB modules
- **IMU**: BNO055, MPU9250 via USB-Serial adapters

### Serial Port Sensors

#### Typical Serial Configuration
```
Serial Ports
├── /dev/ttyS0 or /dev/ttyTHS0 - Motor Controller (primary)
├── /dev/ttyS1 - Secondary motor controller or encoders
├── /dev/ttyS2 - IMU or other serial sensor
└── /dev/ttyS3 - Additional serial devices
```

#### Serial Port Types
- **Native Serial**: RS-232 onboard ports
- **USB-Serial Adapters**: FTDI, CP2102, CH340 (appear as /dev/ttyUSB*)
- **Industrial Serial**: RS-485 for long-distance or multi-drop

## Sensor Package Recommendations

### Essential Sensors
1. **Motor Encoders** (Serial/USB)
   - Quadrature encoders on each wheel
   - Interface via motor controller or Arduino
   
2. **IMU (Inertial Measurement Unit)** (Serial/USB)
   - 9-DOF (accelerometer, gyroscope, magnetometer)
   - For sensor fusion with odometry
   - Recommended: BNO055, MPU9250, Xsens MTi

3. **LIDAR** (USB/Serial)
   - 2D scanning for obstacle detection and SLAM
   - Recommended: RPLIDAR A2/A3, YDLIDAR X4
   - Range: 6-12 meters typical

### Recommended Additional Sensors
4. **Camera(s)** (USB)
   - RGB camera for vision
   - Depth camera (Intel RealSense) for 3D perception
   
5. **GPS/GNSS** (USB/Serial)
   - For outdoor navigation
   - RTK GPS for high precision
   
6. **Ultrasonic/Sonar** (Serial/GPIO)
   - Close-range obstacle detection
   - Typically interfaced via Arduino

7. **Bumper/Contact Sensors** (GPIO/Serial)
   - Physical collision detection
   - Emergency stop triggers

## USB Device Management

### Persistent USB Device Names

Create udev rules to assign consistent device names:

```bash
# Create udev rules file
sudo nano /etc/udev/rules.d/99-robot-sensors.rules
```

Example rules:
```
# RPLIDAR
KERNEL=="ttyUSB*", ATTRS{idVendor}=="10c4", ATTRS{idProduct}=="ea60", SYMLINK+="lidar"

# Motor Controller (Roboclaw)
KERNEL=="ttyACM*", ATTRS{idVendor}=="03eb", ATTRS{idProduct}=="2404", SYMLINK+="motor_controller"

# IMU
KERNEL=="ttyUSB*", ATTRS{idVendor}=="0403", ATTRS{idProduct}=="6001", SYMLINK+="imu"

# GPS
KERNEL=="ttyUSB*", ATTRS{idVendor}=="1546", ATTRS{idProduct}=="01a7", SYMLINK+="gps"

# Camera (specific camera)
KERNEL=="video*", ATTRS{idVendor}=="046d", ATTRS{idProduct}=="0825", SYMLINK+="camera_front"
```

Reload udev rules:
```bash
sudo udevadm control --reload-rules
sudo udevadm trigger
```

### Check Device Information
```bash
# List USB devices
lsusb

# Get device attributes for udev rules
udevadm info -a -n /dev/ttyUSB0

# List video devices
v4l2-ctl --list-devices
```

## Serial Port Configuration

### Set Serial Port Permissions
```bash
# Add user to dialout group (required for serial access)
sudo usermod -aG dialout $USER

# Log out and log back in for changes to take effect

# Verify
groups $USER
```

### Serial Port Settings
```bash
# Example: Configure serial port
stty -F /dev/ttyUSB0 115200 cs8 -cstopb -parenb

# Or use in your ROS 2 node configuration
```

## Network Configuration

### WiFi for Remote Control
- **Access Point Mode**: Robot creates WiFi network
- **Client Mode**: Robot connects to existing network
- **Recommended**: Dual WiFi adapters (one for AP, one for internet)

### Ethernet
- **Wired connection**: More reliable for development
- **Can be used**: For sensor networks (PoE cameras, industrial sensors)

### Remote Access
```bash
# SSH access
ssh username@robot_ip

# ROS 2 remote visualization
export ROS_DOMAIN_ID=42  # Set on both machines
ros2 run rviz2 rviz2  # On remote machine
```

## Power Requirements

### Computer Power
- **i7 Power Draw**: 35-65W TDP (depending on model)
- **Peak consumption**: 65-100W with USB devices
- **Recommended PSU**: 12V 10A or 24V 5A DC-DC converter
- **Battery**: 12V or 24V LiPo/Li-ion, minimum 10Ah for runtime

### USB Power Budget
- **USB 2.0 Port**: 500mA (2.5W) per port
- **USB 3.0 Port**: 900mA (4.5W) per port
- **High-power devices**: Use powered USB hub
- **Total USB power**: Consider in battery sizing

## Storage Recommendations

### Onboard Storage
- **Minimum**: 64GB SSD
- **Recommended**: 128GB+ SSD
- **For data logging**: Additional storage or network storage

### Data Management
```bash
# ROS 2 bag recording
ros2 bag record -a  # Record all topics

# Automatic cleanup of old logs
# Add to crontab
find ~/.ros/log/ -type f -mtime +7 -delete
```

## Performance Optimization

### CPU Governor
```bash
# Set performance mode
echo performance | sudo tee /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor

# Or install cpufrequtils
sudo apt install cpufrequtils
sudo cpufreq-set -g performance
```

### Real-time Considerations
```bash
# For better real-time performance (optional)
sudo apt install linux-lowlatency

# Adjust process priorities
nice -n -10 ros2 run robot_controller motor_controller
```

### Memory Management
```bash
# Monitor memory usage
htop

# Check ROS 2 node resource usage
ros2 run ros2_monitor resource_monitor
```

## Cooling and Thermal Management

### i7 Cooling Requirements
- **Active cooling**: Fan required (30-40mm case fan minimum)
- **Thermal monitoring**: 
  ```bash
  # Check CPU temperature
  sensors
  watch -n 1 sensors
  ```
- **Thermal limits**: Keep CPU below 80°C under load

## Testing Your System

### Hardware Test
```bash
# CPU info
lscpu

# Memory info
free -h

# USB devices
lsusb -t

# Serial ports
ls -l /dev/tty*

# Storage
df -h
```

### ROS 2 Performance Test
```bash
# Test publisher/subscriber throughput
ros2 run demo_nodes_cpp talker
ros2 run demo_nodes_cpp listener

# Check system resources
ros2 run rqt_top rqt_top
```

## Compatibility Notes

### Ubuntu 22.04 + ROS 2 Humble
- **Officially supported** combination
- **Long-term support**: Ubuntu 22.04 LTS until 2027
- **ROS 2 Humble**: Supported until May 2027
- **Python version**: 3.10
- **CMake**: 3.22+

### Package Compatibility
All packages in this project are compatible with ROS 2 Humble. Just replace `jazzy` with `humble` in all apt install commands.

## Next Steps

1. **Install Ubuntu 22.04** on the i7 computer
2. **Install ROS 2 Humble** (not Jazzy)
3. **Configure USB/Serial permissions**
4. **Set up persistent device names**
5. **Test sensor connectivity**
6. **Deploy robot software**
7. **Add sensor-specific ROS 2 packages**

See `SENSOR_INTEGRATION.md` for detailed sensor setup instructions.

