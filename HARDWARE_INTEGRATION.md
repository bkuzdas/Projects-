# Hardware Integration Guide

This guide explains how to integrate the ROS 2 software with actual robot hardware.

## Overview

The current implementation provides a software framework with simulated motor control. To use it with real hardware, you need to:

1. Implement hardware-specific motor driver interfaces
2. Add sensor drivers (encoders, IMU, etc.)
3. Configure hardware parameters
4. Set up communication interfaces (Serial, CAN, etc.)

## Motor Control Integration

### Step 1: Choose Your Motor Driver

Common motor drivers for differential drive robots:
- **Roboclaw Motor Controller** (Serial/USB)
- **Sabertooth Motor Controller** (Serial/RC)
- **ODrive** (CAN/UART)
- **Arduino with L298N/BTS7960** (Serial/USB)
- **Raspberry Pi GPIO** (Direct PWM control)

### Step 2: Implement Hardware Interface

Create a new file: `robot_ws/src/robot_controller/src/hardware_interface.cpp`

```cpp
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float32.hpp"
#include <serial/serial.h>  // You'll need to add this dependency

class HardwareInterface : public rclcpp::Node
{
public:
  HardwareInterface()
  : Node("hardware_interface")
  {
    // Initialize serial connection to motor controller
    serial_port_ = std::make_shared<serial::Serial>(
      "/dev/ttyUSB0",  // Adjust for your hardware
      115200,
      serial::Timeout::simpleTimeout(1000)
    );
    
    // Subscribe to motor speed commands
    left_motor_sub_ = this->create_subscription<std_msgs::msg::Float32>(
      "motor/left/speed", 10,
      std::bind(&HardwareInterface::leftMotorCallback, this, std::placeholders::_1));
    
    right_motor_sub_ = this->create_subscription<std_msgs::msg::Float32>(
      "motor/right/speed", 10,
      std::bind(&HardwareInterface::rightMotorCallback, this, std::placeholders::_1));
  }

private:
  void leftMotorCallback(const std_msgs::msg::Float32::SharedPtr msg)
  {
    // Convert velocity to motor command (implement for your hardware)
    sendMotorCommand(1, msg->data);
  }
  
  void rightMotorCallback(const std_msgs::msg::Float32::SharedPtr msg)
  {
    // Convert velocity to motor command
    sendMotorCommand(2, msg->data);
  }
  
  void sendMotorCommand(int motor_id, float velocity)
  {
    // Example: Send command to motor controller via serial
    // Format depends on your specific hardware
    std::string command = formatMotorCommand(motor_id, velocity);
    serial_port_->write(command);
  }
  
  std::shared_ptr<serial::Serial> serial_port_;
  rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr left_motor_sub_;
  rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr right_motor_sub_;
};
```

### Step 3: Add Dependencies

Update `robot_ws/src/robot_controller/package.xml`:
```xml
<depend>serial</depend>
```

Install the serial library:
```bash
sudo apt install ros-jazzy-serial-driver
```

### Step 4: Update CMakeLists.txt

Add to `robot_ws/src/robot_controller/CMakeLists.txt`:
```cmake
find_package(serial REQUIRED)

add_executable(hardware_interface src/hardware_interface.cpp)
ament_target_dependencies(hardware_interface
  rclcpp
  std_msgs
  serial
)

install(TARGETS hardware_interface
  DESTINATION lib/${PROJECT_NAME}
)
```

## Encoder Integration

For accurate odometry, you need encoder feedback from your motors.

### Example Encoder Node

Create `robot_ws/src/robot_controller/src/encoder_reader.cpp`:

```cpp
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/int32.hpp"

class EncoderReader : public rclcpp::Node
{
public:
  EncoderReader() : Node("encoder_reader")
  {
    // Publishers for encoder ticks
    left_encoder_pub_ = this->create_publisher<std_msgs::msg::Int32>("encoder/left/ticks", 10);
    right_encoder_pub_ = this->create_publisher<std_msgs::msg::Int32>("encoder/right/ticks", 10);
    
    // Timer to read encoders
    timer_ = this->create_wall_timer(
      std::chrono::milliseconds(10),
      std::bind(&EncoderReader::readEncoders, this));
  }

private:
  void readEncoders()
  {
    // Read encoder values from hardware
    int32_t left_ticks = readLeftEncoder();
    int32_t right_ticks = readRightEncoder();
    
    // Publish
    auto left_msg = std_msgs::msg::Int32();
    left_msg.data = left_ticks;
    left_encoder_pub_->publish(left_msg);
    
    auto right_msg = std_msgs::msg::Int32();
    right_msg.data = right_ticks;
    right_encoder_pub_->publish(right_msg);
  }
  
  int32_t readLeftEncoder()
  {
    // Implement based on your hardware
    // Example: Read from GPIO, Serial, or I2C
    return 0;
  }
  
  int32_t readRightEncoder()
  {
    // Implement based on your hardware
    return 0;
  }
  
  rclcpp::Publisher<std_msgs::msg::Int32>::SharedPtr left_encoder_pub_;
  rclcpp::Publisher<std_msgs::msg::Int32>::SharedPtr right_encoder_pub_;
  rclcpp::TimerBase::SharedPtr timer_;
};
```

## Common Hardware Examples

### Example 1: Roboclaw Motor Controller

```cpp
// Using roboclaw library
#include "roboclaw.hpp"

RoboClaw roboclaw("/dev/ttyACM0", 115200);

void setMotorSpeeds(float left_speed, float right_speed)
{
  // Convert m/s to encoder ticks per second
  int32_t left_qpps = velocityToQPPS(left_speed);
  int32_t right_qpps = velocityToQPPS(right_speed);
  
  // Address 0x80 is default
  roboclaw.SpeedM1M2(0x80, left_qpps, right_qpps);
}
```

### Example 2: Arduino with L298N

Arduino sketch to control motors and read encoders:

```cpp
// Arduino code
const int LEFT_PWM = 5;
const int LEFT_DIR = 4;
const int RIGHT_PWM = 6;
const int RIGHT_DIR = 7;

void setup() {
  Serial.begin(115200);
  pinMode(LEFT_PWM, OUTPUT);
  pinMode(LEFT_DIR, OUTPUT);
  pinMode(RIGHT_PWM, OUTPUT);
  pinMode(RIGHT_DIR, OUTPUT);
}

void loop() {
  if (Serial.available() > 0) {
    // Parse command from ROS
    // Format: "L<speed>,R<speed>\n"
    String cmd = Serial.readStringUntil('\n');
    parseAndSetMotors(cmd);
  }
  
  // Send encoder values
  sendEncoderData();
  delay(10);
}
```

ROS 2 node to communicate with Arduino:

```cpp
#include "rclcpp/rclcpp.hpp"
#include <serial/serial.h>

class ArduinoInterface : public rclcpp::Node
{
public:
  ArduinoInterface() : Node("arduino_interface")
  {
    serial_ = std::make_shared<serial::Serial>(
      "/dev/ttyUSB0", 115200,
      serial::Timeout::simpleTimeout(100)
    );
    
    left_motor_sub_ = this->create_subscription<std_msgs::msg::Float32>(
      "motor/left/speed", 10,
      [this](const std_msgs::msg::Float32::SharedPtr msg) {
        left_speed_ = msg->data;
        sendCommand();
      });
    
    right_motor_sub_ = this->create_subscription<std_msgs::msg::Float32>(
      "motor/right/speed", 10,
      [this](const std_msgs::msg::Float32::SharedPtr msg) {
        right_speed_ = msg->data;
        sendCommand();
      });
  }

private:
  void sendCommand()
  {
    std::string cmd = "L" + std::to_string(left_speed_) + 
                      ",R" + std::to_string(right_speed_) + "\n";
    serial_->write(cmd);
  }
  
  std::shared_ptr<serial::Serial> serial_;
  float left_speed_{0.0};
  float right_speed_{0.0};
  // ... subscribers
};
```

## Parameter Configuration

Update `robot_ws/src/robot_controller/config/robot_params.yaml` with your robot's actual dimensions:

```yaml
/**:
  ros__parameters:
    # Measure the distance between wheel centers
    wheel_separation: 0.54  # meters
    
    # Measure wheel radius
    wheel_radius: 0.085  # meters
    
    # Determine maximum speeds (test and measure)
    max_linear_velocity: 0.8  # m/s
    max_angular_velocity: 1.5  # rad/s
    
    # Encoder parameters
    encoder_ticks_per_revolution: 1440
    encoder_to_meters: 0.000436  # (2 * pi * radius) / ticks_per_rev
```

## Testing Hardware

### 1. Test Motor Control

```bash
# Launch motor controller
ros2 run robot_controller motor_controller

# In another terminal, manually publish motor commands
ros2 topic pub /motor/left/speed std_msgs/msg/Float32 "data: 0.5"
ros2 topic pub /motor/right/speed std_msgs/msg/Float32 "data: 0.5"
```

### 2. Test Encoders

```bash
# Monitor encoder output
ros2 topic echo /encoder/left/ticks
ros2 topic echo /encoder/right/ticks
```

### 3. Test Closed-Loop Control

Drive the robot and verify odometry matches actual movement:

```bash
# Launch everything
ros2 launch robot_controller robot_bringup.launch.py

# In another terminal
ros2 topic echo /odom
```

## Troubleshooting

### Serial Port Permissions

```bash
# Add your user to dialout group
sudo usermod -aG dialout $USER

# Log out and log back in, then verify
ls -l /dev/ttyUSB0  # Should show dialout group
```

### Motor Direction Issues

If motors spin in wrong direction:
- Swap motor wires physically, or
- Invert velocity in software: `velocity * -1`

### Encoder Drift

If odometry drifts over time:
- Verify encoder ticks per revolution
- Check wheel radius measurement
- Ensure encoders are reading correctly (no skipped pulses)
- Consider adding IMU for sensor fusion

## Next Steps

1. Add IMU for improved odometry (sensor fusion)
2. Integrate additional sensors (LIDAR, cameras)
3. Implement safety features (emergency stop, obstacle detection)
4. Add battery monitoring
5. Set up wireless communication (WiFi/radio)

## Resources

- [ROS 2 Hardware Interface](https://control.ros.org/master/doc/ros2_control/hardware_interface/doc/hardware_components_userdoc.html)
- [ros2_control](https://control.ros.org/master/index.html)
- [Serial Library Documentation](http://wjwwood.io/serial/)

