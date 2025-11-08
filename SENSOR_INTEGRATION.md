# Sensor Integration Guide

This guide covers integrating sensors with your robot through USB and Serial interfaces on the x86_64 i7 Ubuntu 22.04 system.

## System Overview

**Onboard Computer**: Intel i7, 8GB RAM, Ubuntu 22.04, ROS 2 Humble
**Interfaces**: USB (multiple ports), Serial (RS-232/485)

## Pre-requisites

### 1. Install Serial Library
```bash
sudo apt install -y ros-humble-serial-driver python3-serial
```

### 2. Set Permissions
```bash
# Add user to dialout group for serial port access
sudo usermod -aG dialout $USER

# Log out and back in for changes to take effect
```

### 3. Install Sensor Utilities
```bash
sudo apt install -y \
    v4l-utils \
    setserial \
    minicom \
    screen
```

## 1. Motor Controller Integration (Primary Interface)

### Recommended Hardware
- **Roboclaw Motor Controllers** (Dual channel, Serial/USB)
- **Arduino Mega** with motor shield (Custom firmware, Serial/USB)
- **ODrive** (Advanced, CAN/UART)

### Example: Roboclaw Integration

Create `robot_ws/src/robot_controller/src/roboclaw_interface.cpp`:

```cpp
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float32.hpp>
#include <serial/serial.h>

class RoboclawInterface : public rclcpp::Node
{
public:
  RoboclawInterface() : Node("roboclaw_interface")
  {
    // Declare parameters
    this->declare_parameter("serial_port", "/dev/motor_controller");
    this->declare_parameter("baudrate", 115200);
    this->declare_parameter("address", 0x80);
    
    std::string port = this->get_parameter("serial_port").as_string();
    int baudrate = this->get_parameter("baudrate").as_int();
    address_ = this->get_parameter("address").as_int();
    
    // Open serial port
    try {
      serial_ = std::make_shared<serial::Serial>(
        port, baudrate, serial::Timeout::simpleTimeout(1000));
      
      if (serial_->isOpen()) {
        RCLCPP_INFO(this->get_logger(), "Connected to Roboclaw on %s", port.c_str());
      }
    } catch (serial::IOException &e) {
      RCLCPP_ERROR(this->get_logger(), "Unable to open port: %s", e.what());
    }
    
    // Subscribe to motor commands
    left_motor_sub_ = this->create_subscription<std_msgs::msg::Float32>(
      "motor/left/speed", 10,
      std::bind(&RoboclawInterface::leftMotorCallback, this, std::placeholders::_1));
    
    right_motor_sub_ = this->create_subscription<std_msgs::msg::Float32>(
      "motor/right/speed", 10,
      std::bind(&RoboclawInterface::rightMotorCallback, this, std::placeholders::_1));
    
    // Publisher for encoder feedback
    left_encoder_pub_ = this->create_publisher<std_msgs::msg::Int32>("encoder/left/ticks", 10);
    right_encoder_pub_ = this->create_publisher<std_msgs::msg::Int32>("encoder/right/ticks", 10);
    
    // Timer to read encoders
    timer_ = this->create_wall_timer(
      std::chrono::milliseconds(20),
      std::bind(&RoboclawInterface::readEncoders, this));
  }

private:
  void leftMotorCallback(const std_msgs::msg::Float32::SharedPtr msg)
  {
    // Convert m/s to motor command
    int32_t speed = velocityToMotorSpeed(msg->data);
    sendM1Speed(speed);
  }
  
  void rightMotorCallback(const std_msgs::msg::Float32::SharedPtr msg)
  {
    int32_t speed = velocityToMotorSpeed(msg->data);
    sendM2Speed(speed);
  }
  
  int32_t velocityToMotorSpeed(float velocity)
  {
    // Convert m/s to encoder counts per second
    // Adjust for your specific motor and encoder configuration
    const double wheel_circumference = 2.0 * M_PI * 0.2032;  // 8" wheel
    const int encoder_cpr = 1440;  // Counts per revolution
    
    double rps = velocity / wheel_circumference;  // Revolutions per second
    int32_t qpps = static_cast<int32_t>(rps * encoder_cpr);  // Quadrature pulses per second
    
    return qpps;
  }
  
  void sendM1Speed(int32_t speed)
  {
    // Roboclaw command: Drive M1 with signed speed
    uint8_t cmd[7];
    cmd[0] = address_;
    cmd[1] = 35;  // Command for M1 signed speed
    
    // Pack speed as 4 bytes
    cmd[2] = (speed >> 24) & 0xFF;
    cmd[3] = (speed >> 16) & 0xFF;
    cmd[4] = (speed >> 8) & 0xFF;
    cmd[5] = speed & 0xFF;
    
    // Calculate CRC
    cmd[6] = calculateCRC(cmd, 6);
    
    if (serial_ && serial_->isOpen()) {
      serial_->write(cmd, 7);
    }
  }
  
  void sendM2Speed(int32_t speed)
  {
    // Similar to sendM1Speed but for motor 2
    uint8_t cmd[7];
    cmd[0] = address_;
    cmd[1] = 36;  // Command for M2 signed speed
    
    cmd[2] = (speed >> 24) & 0xFF;
    cmd[3] = (speed >> 16) & 0xFF;
    cmd[4] = (speed >> 8) & 0xFF;
    cmd[5] = speed & 0xFF;
    
    cmd[6] = calculateCRC(cmd, 6);
    
    if (serial_ && serial_->isOpen()) {
      serial_->write(cmd, 7);
    }
  }
  
  void readEncoders()
  {
    // Read encoder 1
    uint8_t cmd1[2] = {static_cast<uint8_t>(address_), 16};  // Read M1 encoder
    // Implementation details...
    
    // Read encoder 2
    uint8_t cmd2[2] = {static_cast<uint8_t>(address_), 17};  // Read M2 encoder
    // Implementation details...
    
    // Publish encoder values
    // auto left_msg = std_msgs::msg::Int32();
    // left_msg.data = left_encoder_count;
    // left_encoder_pub_->publish(left_msg);
  }
  
  uint8_t calculateCRC(const uint8_t* data, size_t length)
  {
    uint16_t crc = 0;
    for (size_t i = 0; i < length; i++) {
      crc += data[i];
    }
    return crc & 0x7F;
  }
  
  std::shared_ptr<serial::Serial> serial_;
  int address_;
  
  rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr left_motor_sub_;
  rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr right_motor_sub_;
  rclcpp::Publisher<std_msgs::msg::Int32>::SharedPtr left_encoder_pub_;
  rclcpp::Publisher<std_msgs::msg::Int32>::SharedPtr right_encoder_pub_;
  rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<RoboclawInterface>());
  rclcpp::shutdown();
  return 0;
}
```

### Configuration File

`robot_ws/src/robot_controller/config/roboclaw_params.yaml`:
```yaml
roboclaw_interface:
  ros__parameters:
    serial_port: "/dev/motor_controller"  # Use udev symlink
    baudrate: 115200
    address: 0x80
    encoder_cpr: 1440  # Counts per revolution
    max_current: 10.0  # Amps
```

## 2. LIDAR Integration (USB)

### Recommended: RPLIDAR A2

```bash
# Install RPLIDAR driver
sudo apt install ros-humble-rplidar-ros

# Create launch file
```

Create `robot_ws/src/robot_sensors/launch/lidar.launch.py`:
```python
from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    return LaunchDescription([
        Node(
            package='rplidar_ros',
            executable='rplidar_composition',
            name='rplidar',
            parameters=[{
                'serial_port': '/dev/lidar',
                'serial_baudrate': 115200,
                'frame_id': 'laser_link',
                'angle_compensate': True,
                'scan_mode': 'Standard'
            }],
            output='screen'
        )
    ])
```

### udev Rule for LIDAR
```bash
# /etc/udev/rules.d/99-robot-sensors.rules
KERNEL=="ttyUSB*", ATTRS{idVendor}=="10c4", ATTRS{idProduct}=="ea60", SYMLINK+="lidar", MODE="0666"
```

## 3. IMU Integration (Serial/USB)

### Example: BNO055 IMU

Install IMU driver:
```bash
sudo apt install ros-humble-bno055
```

Launch file `robot_ws/src/robot_sensors/launch/imu.launch.py`:
```python
from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    return LaunchDescription([
        Node(
            package='bno055',
            executable='bno055',
            name='bno055',
            parameters=[{
                'port': '/dev/imu',
                'baud': 115200,
                'frame_id': 'imu_link'
            }],
            output='screen'
        )
    ])
```

## 4. Camera Integration (USB)

### USB Webcam

```bash
# Install usb_cam package
sudo apt install ros-humble-usb-cam
```

Launch file `robot_ws/src/robot_sensors/launch/camera.launch.py`:
```python
from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    return LaunchDescription([
        Node(
            package='usb_cam',
            executable='usb_cam_node_exe',
            name='usb_cam',
            parameters=[{
                'video_device': '/dev/video0',
                'image_width': 640,
                'image_height': 480,
                'framerate': 30.0,
                'pixel_format': 'yuyv',
                'camera_frame_id': 'camera_link'
            }],
            output='screen'
        )
    ])
```

### Intel RealSense (Depth Camera)

```bash
# Install RealSense SDK
sudo apt install ros-humble-realsense2-camera
```

Launch:
```bash
ros2 launch realsense2_camera rs_launch.py
```

## 5. GPS Integration (Serial/USB)

```bash
# Install GPS driver
sudo apt install ros-humble-nmea-navsat-driver
```

Launch file:
```python
from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    return LaunchDescription([
        Node(
            package='nmea_navsat_driver',
            executable='nmea_serial_driver',
            name='gps',
            parameters=[{
                'port': '/dev/gps',
                'baud': 9600,
                'frame_id': 'gps_link'
            }],
            output='screen'
        )
    ])
```

## 6. Complete Sensor Launch File

Create `robot_ws/src/robot_sensors/launch/all_sensors.launch.py`:

```python
from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch_ros.substitutions import FindPackageShare
import os

def generate_launch_description():
    pkg_share = FindPackageShare('robot_sensors').find('robot_sensors')
    
    return LaunchDescription([
        # Motor controller with encoders
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource(
                os.path.join(pkg_share, 'launch', 'roboclaw.launch.py')
            )
        ),
        
        # LIDAR
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource(
                os.path.join(pkg_share, 'launch', 'lidar.launch.py')
            )
        ),
        
        # IMU
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource(
                os.path.join(pkg_share, 'launch', 'imu.launch.py')
            )
        ),
        
        # Camera
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource(
                os.path.join(pkg_share, 'launch', 'camera.launch.py')
            )
        ),
        
        # GPS (optional, for outdoor)
        # IncludeLaunchDescription(
        #     PythonLaunchDescriptionSource(
        #         os.path.join(pkg_share, 'launch', 'gps.launch.py')
        #     )
        # ),
    ])
```

## Sensor Data Fusion

### Robot Localization (Sensor Fusion)

```bash
# Install robot_localization
sudo apt install ros-humble-robot-localization
```

Configure EKF (Extended Kalman Filter) in `robot_sensors/config/ekf.yaml`:
```yaml
ekf_filter_node:
  ros__parameters:
    frequency: 30.0
    sensor_timeout: 0.1
    two_d_mode: true
    
    # Odometry from wheel encoders
    odom0: /odom
    odom0_config: [false, false, false,
                   false, false, false,
                   true,  true,  false,
                   false, false, true,
                   false, false, false]
    
    # IMU
    imu0: /imu/data
    imu0_config: [false, false, false,
                  true,  true,  true,
                  false, false, false,
                  true,  true,  true,
                  true,  true,  true]
    
    # Output
    odom_frame: odom
    base_link_frame: base_link
    world_frame: odom
```

## Testing Sensors

### Test Individual Sensors

```bash
# List topics
ros2 topic list

# View LIDAR data
ros2 topic echo /scan

# View IMU data
ros2 topic echo /imu/data

# View camera image
ros2 run rqt_image_view rqt_image_view

# View GPS
ros2 topic echo /fix

# Monitor all sensor data
rqt
```

### Visualize in RViz

```bash
ros2 run rviz2 rviz2
```

Add displays:
- **LaserScan**: For LIDAR
- **Image**: For camera
- **TF**: For coordinate frames
- **Odometry**: For position
- **Map**: For SLAM

## Troubleshooting

### Serial Port Not Found
```bash
# List all serial devices
ls -l /dev/tty*

# Check USB devices
lsusb

# Test serial port
sudo minicom -D /dev/ttyUSB0 -b 115200
```

### Permission Denied
```bash
# Check groups
groups

# Add to dialout (if not already)
sudo usermod -aG dialout $USER
# Log out and back in
```

### Device Not Appearing
```bash
# Check dmesg for device connection
dmesg | tail -20

# Check kernel modules
lsmod | grep usb

# Reload udev rules
sudo udevadm control --reload-rules
sudo udevadm trigger
```

### High CPU Usage
```bash
# Monitor CPU
htop

# Check ROS node resource usage
ros2 run rqt_top rqt_top

# Reduce sensor rates if needed
```

## Performance Optimization

### Sensor Rate Configuration

Balance sensor rates based on your i7's capabilities:

- **Motor encoders**: 50-100 Hz (high priority)
- **IMU**: 50-100 Hz
- **LIDAR**: 10-20 Hz
- **Camera**: 15-30 FPS
- **GPS**: 1-10 Hz

### Multi-threading

Use ROS 2 executors for parallel processing:
```cpp
rclcpp::executors::MultiThreadedExecutor executor;
```

## Next Steps

1. Install sensors physically on robot
2. Connect to USB/Serial ports
3. Set up udev rules for persistent names
4. Test each sensor individually
5. Configure sensor fusion (robot_localization)
6. Integrate with navigation stack

See `NAVIGATION_SETUP.md` for autonomous navigation configuration.

