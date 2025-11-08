# Deployment Guide for i7 Onboard Computer

This guide covers deploying the robot software to your Intel i7 computer running Ubuntu 22.04.

## Hardware Setup

### Onboard Computer Specifications
- **CPU**: Intel Core i7 (x86_64)
- **RAM**: 8GB
- **OS**: Ubuntu 22.04 LTS
- **Storage**: Minimum 64GB SSD (128GB+ recommended)
- **Interfaces**:
  - Multiple USB 2.0/3.0 ports
  - Serial ports (RS-232/485)
  - Ethernet/WiFi

## Initial Setup on i7 Computer

### 1. Install Ubuntu 22.04

1. Download Ubuntu 22.04 LTS Desktop ISO
2. Create bootable USB drive
3. Install Ubuntu 22.04 on the i7 computer
4. Complete initial setup and updates

```bash
sudo apt update && sudo apt upgrade -y
```

### 2. Install ROS 2 Humble

```bash
# Add ROS 2 repository
sudo apt update && sudo apt install software-properties-common curl -y
sudo curl -sSL https://raw.githubusercontent.com/ros/rosdistro/master/ros.key -o /usr/share/keyrings/ros-archive-keyring.gpg

echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/ros-archive-keyring.gpg] http://packages.ros.org/ros2/ubuntu $(. /etc/os-release && echo $UBUNTU_CODENAME) main" | sudo tee /etc/apt/sources.list.d/ros2.list > /dev/null

# Install ROS 2 Humble Desktop
sudo apt update
sudo apt install ros-humble-desktop python3-colcon-common-extensions -y

# Install development tools
sudo apt install -y \
    python3-rosdep \
    python3-vcstool \
    git \
    build-essential \
    cmake

# Initialize rosdep
sudo rosdep init
rosdep update

# Set up environment
echo "source /opt/ros/humble/setup.bash" >> ~/.bashrc
source ~/.bashrc
```

### 3. Configure Serial Port Access

```bash
# Add user to dialout group for serial port access
sudo usermod -aG dialout $USER

# Verify group membership
groups $USER

# Note: You need to log out and back in for this to take effect
```

### 4. Install Additional Dependencies

```bash
# ROS 2 packages
sudo apt install -y \
    ros-humble-xacro \
    ros-humble-joint-state-publisher \
    ros-humble-joint-state-publisher-gui \
    ros-humble-robot-state-publisher \
    ros-humble-rviz2 \
    ros-humble-tf2-ros \
    ros-humble-tf2-geometry-msgs \
    ros-humble-serial-driver

# Sensor packages (install as needed)
sudo apt install -y \
    ros-humble-rplidar-ros \
    ros-humble-usb-cam \
    ros-humble-realsense2-camera \
    ros-humble-nmea-navsat-driver \
    ros-humble-robot-localization

# System utilities
sudo apt install -y \
    v4l-utils \
    setserial \
    minicom \
    screen \
    htop \
    net-tools
```

## Transfer Robot Software

### Method 1: Git Clone (Recommended)

```bash
# Create workspace directory
mkdir -p ~/robot_ws

# Clone your repository
cd ~/robot_ws
git clone <your-repository-url> .

# Or if already on GitHub
git clone https://github.com/yourusername/robot-project.git ~/robot_ws
```

### Method 2: USB Transfer

```bash
# On development machine, create archive
cd /path/to/Projects-/robot_ws
tar -czf robot_ws.tar.gz src/ README.md *.md

# Transfer to i7 computer via USB drive

# On i7 computer, extract
mkdir -p ~/robot_ws
cd ~/robot_ws
tar -xzf /media/usb/robot_ws.tar.gz
```

### Method 3: Network Transfer (SCP)

```bash
# From development machine
scp -r robot_ws user@robot-ip:~/

# Or using rsync
rsync -avz robot_ws/ user@robot-ip:~/robot_ws/
```

## Build Robot Software

```bash
cd ~/robot_ws

# Install workspace dependencies
rosdep install --from-paths src --ignore-src -r -y

# Build the workspace
colcon build --symlink-install

# Source the workspace
source install/setup.bash

# Add to bashrc for automatic sourcing
echo "source ~/robot_ws/install/setup.bash" >> ~/.bashrc
```

## Configure Hardware Interfaces

### Set Up udev Rules for Sensors

Create `/etc/udev/rules.d/99-robot-sensors.rules`:

```bash
sudo nano /etc/udev/rules.d/99-robot-sensors.rules
```

Add rules for your specific sensors:

```
# RPLIDAR
KERNEL=="ttyUSB*", ATTRS{idVendor}=="10c4", ATTRS{idProduct}=="ea60", SYMLINK+="lidar", MODE="0666"

# Motor Controller (Roboclaw)
KERNEL=="ttyACM*", ATTRS{idVendor}=="03eb", ATTRS{idProduct}=="2404", SYMLINK+="motor_controller", MODE="0666"

# IMU (BNO055 via USB-Serial)
KERNEL=="ttyUSB*", ATTRS{idVendor}=="0403", ATTRS{idProduct}=="6001", SYMLINK+="imu", MODE="0666"

# GPS
KERNEL=="ttyUSB*", ATTRS{idVendor}=="1546", ATTRS{idProduct}=="01a7", SYMLINK+="gps", MODE="0666"

# Camera
KERNEL=="video*", ATTRS{idVendor}=="046d", ATTRS{idProduct}=="0825", SYMLINK+="camera_front"
```

To find your device IDs:
```bash
# Plug in device and check dmesg
dmesg | tail -20

# List USB devices
lsusb

# Get detailed device info
udevadm info -a -n /dev/ttyUSB0
```

Reload udev rules:
```bash
sudo udevadm control --reload-rules
sudo udevadm trigger
```

### Update Configuration Files

Edit `~/robot_ws/src/robot_controller/config/robot_params.yaml` to match your hardware:

```yaml
/**:
  ros__parameters:
    wheel_separation: 0.7112   # 2'4" measured
    wheel_radius: 0.2032       # 8" measured
    max_linear_velocity: 1.5
    max_angular_velocity: 2.0
    publish_rate: 50.0
    cmd_vel_timeout: 0.5
```

## Testing the Deployment

### 1. Test Basic System

```bash
# Check ROS 2 installation
ros2 --version

# List available packages
ros2 pkg list | grep robot

# Check topics
ros2 topic list
```

### 2. Test Motor Controller

```bash
# Terminal 1: Launch motor controller
cd ~/robot_ws
source install/setup.bash
ros2 launch robot_controller robot_bringup.launch.py
```

Expected output:
```
[motor_controller]: Motor Controller Node Started
[motor_controller]: Wheel separation: 0.711 m
[motor_controller]: Wheel radius: 0.203 m
[odometry_publisher]: Odometry Publisher Node Started
```

### 3. Test Teleoperation

```bash
# Terminal 2: Launch teleop
source install/setup.bash
ros2 run robot_teleop teleop_keyboard
```

Test keyboard control (W/A/S/D).

### 4. Test Sensor Connectivity

```bash
# Check if devices are recognized
ls -l /dev/lidar /dev/motor_controller /dev/imu /dev/camera_front

# Test serial connection
sudo minicom -D /dev/motor_controller -b 115200
# Press Ctrl+A then X to exit

# List video devices
v4l2-ctl --list-devices
```

## Auto-Start on Boot (Optional)

### Create Systemd Service

Create `/etc/systemd/system/robot.service`:

```bash
sudo nano /etc/systemd/system/robot.service
```

```ini
[Unit]
Description=Robot Control System
After=network.target

[Service]
Type=simple
User=your_username
Environment="ROS_DOMAIN_ID=42"
WorkingDirectory=/home/your_username/robot_ws
ExecStart=/bin/bash -c "source /opt/ros/humble/setup.bash && source /home/your_username/robot_ws/install/setup.bash && ros2 launch robot_controller robot_bringup.launch.py"
Restart=on-failure
RestartSec=5

[Install]
WantedBy=multi-user.target
```

Enable and start:
```bash
sudo systemctl daemon-reload
sudo systemctl enable robot.service
sudo systemctl start robot.service

# Check status
sudo systemctl status robot.service

# View logs
journalctl -u robot.service -f
```

## Network Configuration

### WiFi Access Point (Optional)

Create a WiFi hotspot so you can connect to the robot remotely:

```bash
# Install network manager
sudo apt install network-manager -y

# Create hotspot
nmcli dev wifi hotspot ssid "Robot-WiFi" password "your_password"

# Or configure via GUI
nm-connection-editor
```

### SSH Access

```bash
# Install SSH server
sudo apt install openssh-server -y

# Enable SSH
sudo systemctl enable ssh
sudo systemctl start ssh

# Get IP address
ip addr show

# From remote machine
ssh username@robot-ip
```

### Remote ROS 2 Visualization

On your remote development machine:

```bash
# Set same ROS_DOMAIN_ID
export ROS_DOMAIN_ID=42

# Connect to same network as robot

# List topics from robot
ros2 topic list

# Visualize in RViz
ros2 run rviz2 rviz2
```

## Performance Tuning

### CPU Governor

Set CPU to performance mode:

```bash
# Install cpufrequtils
sudo apt install cpufrequtils -y

# Set to performance mode
echo "GOVERNOR=\"performance\"" | sudo tee /etc/default/cpufrequtils
sudo systemctl restart cpufrequtils

# Verify
cpufreq-info
```

### Thermal Monitoring

```bash
# Install sensors
sudo apt install lm-sensors -y
sudo sensors-detect

# Monitor temperature
watch -n 1 sensors
```

### Memory Management

```bash
# Check memory usage
free -h

# Monitor processes
htop

# Clear cache if needed
sudo sync && sudo sh -c 'echo 3 > /proc/sys/vm/drop_caches'
```

## Backup and Recovery

### Create Backup

```bash
# Backup workspace
cd ~
tar -czf robot_ws_backup_$(date +%Y%m%d).tar.gz robot_ws/

# Backup configuration
sudo tar -czf robot_config_backup_$(date +%Y%m%d).tar.gz \
    /etc/udev/rules.d/99-robot-sensors.rules \
    /etc/systemd/system/robot.service
```

### Restore from Backup

```bash
# Restore workspace
cd ~
tar -xzf robot_ws_backup_YYYYMMDD.tar.gz

# Rebuild
cd robot_ws
colcon build --symlink-install
```

## Troubleshooting

### Check System Resources

```bash
# CPU usage
top

# Memory usage
free -h

# Disk usage
df -h

# Process list
ps aux | grep ros
```

### Check ROS 2 Nodes

```bash
# List running nodes
ros2 node list

# Check node info
ros2 node info /motor_controller

# Monitor topics
ros2 topic hz /cmd_vel
ros2 topic bw /scan
```

### Check Logs

```bash
# ROS 2 logs
cd ~/.ros/log/
tail -f latest/motor_controller/stdout.log

# System logs
journalctl -xe
dmesg | tail -50
```

### Network Issues

```bash
# Check network
ip addr show
ping google.com

# Check ROS 2 communication
ros2 doctor --report

# Set ROS_DOMAIN_ID if needed
export ROS_DOMAIN_ID=42
```

## Security Considerations

### Firewall Setup

```bash
# Install UFW
sudo apt install ufw -y

# Allow SSH
sudo ufw allow 22/tcp

# Allow ROS 2 DDS (UDP ports)
sudo ufw allow 7400:7500/udp

# Enable firewall
sudo ufw enable
```

### Update System Regularly

```bash
# Update packages
sudo apt update && sudo apt upgrade -y

# Update ROS 2 packages
sudo apt update && sudo apt upgrade ros-humble-*
```

## Next Steps

1. ✅ Deploy software to i7 computer
2. ✅ Test basic functionality
3. 🔄 Connect sensors (see `SENSOR_INTEGRATION.md`)
4. 🔄 Calibrate robot parameters
5. 🔄 Configure autonomous navigation (see `NAVIGATION_SETUP.md`)
6. 🔄 Set up remote monitoring
7. 🔄 Implement safety features

Your robot is now deployed and ready for sensor integration and field testing!

