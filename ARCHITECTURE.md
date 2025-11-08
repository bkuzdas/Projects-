# System Architecture

This document describes the architecture and design of the differential drive robot system.

## System Overview

```
┌─────────────────────────────────────────────────────────────────┐
│                         Robot System                             │
├─────────────────────────────────────────────────────────────────┤
│                                                                   │
│  ┌──────────────┐         ┌──────────────┐                      │
│  │   Teleop     │────────▶│    Motor     │                      │
│  │  (Python)    │ cmd_vel │  Controller  │                      │
│  │              │         │    (C++)     │                      │
│  └──────────────┘         └──────┬───────┘                      │
│                                   │                              │
│                                   │ motor/*/speed                │
│                                   │                              │
│                           ┌───────▼────────┐                     │
│                           │   Odometry     │                     │
│                           │  Publisher     │                     │
│                           │    (C++)       │                     │
│                           └───────┬────────┘                     │
│                                   │                              │
│                                   │ /odom, /tf                   │
│                                   │                              │
│                           ┌───────▼────────┐                     │
│                           │ Robot State    │                     │
│                           │  Publisher     │                     │
│                           └────────────────┘                     │
│                                                                   │
└─────────────────────────────────────────────────────────────────┘
```

## Package Structure

### 1. robot_controller (C++)

**Purpose**: High-performance motor control and odometry computation.

**Components**:
- `motor_controller`: Subscribes to velocity commands, publishes motor speeds
- `odometry_publisher`: Computes odometry from wheel speeds, publishes pose and TF
- `differential_drive`: Kinematics library for velocity conversion

**Topics Published**:
- `/motor/left/speed` (std_msgs/Float32): Left motor speed command
- `/motor/right/speed` (std_msgs/Float32): Right motor speed command
- `/motor/left/current` (std_msgs/Float32): Left motor current (simulated)
- `/motor/right/current` (std_msgs/Float32): Right motor current (simulated)
- `/odom` (nav_msgs/Odometry): Robot odometry
- `/tf` (TF transform): odom → base_link transform

**Topics Subscribed**:
- `/cmd_vel` (geometry_msgs/Twist): Velocity commands

**Parameters**:
- `wheel_separation`: Distance between wheels (m)
- `wheel_radius`: Wheel radius (m)
- `max_linear_velocity`: Maximum forward/backward speed (m/s)
- `max_angular_velocity`: Maximum turning speed (rad/s)
- `publish_rate`: Control loop frequency (Hz)

### 2. robot_teleop (Python)

**Purpose**: Human interface for robot control.

**Components**:
- `teleop_keyboard`: Keyboard-based control with WASD or arrow keys
- `teleop_joy`: Joystick/gamepad control

**Topics Published**:
- `/cmd_vel` (geometry_msgs/Twist): Velocity commands

**Parameters**:
- `linear_speed`: Default linear velocity (m/s)
- `angular_speed`: Default angular velocity (rad/s)
- `axis_linear`: Joystick axis for forward/backward
- `axis_angular`: Joystick axis for turning

### 3. robot_description

**Purpose**: Robot model description and visualization.

**Components**:
- URDF/Xacro files: Robot geometry and kinematics
- RViz configuration: Visualization setup
- Launch files: Robot state publisher and visualization

**Frames**:
- `base_footprint`: Ground projection of robot
- `base_link`: Robot body center
- `left_wheel`, `right_wheel`: Wheel frames
- `laser_link`: Sensor mount point
- `odom`: Odometry frame (world-fixed)

## Data Flow

### 1. Teleoperation Flow

```
User Input → teleop_keyboard → /cmd_vel → motor_controller → motor/*/speed
```

1. User presses key (e.g., 'W')
2. `teleop_keyboard` converts to Twist message (linear.x = 0.5 m/s)
3. Published on `/cmd_vel`
4. `motor_controller` receives Twist
5. Converts to wheel velocities using differential drive kinematics
6. Publishes individual motor speeds

### 2. Odometry Flow

```
motor/*/speed → odometry_publisher → /odom + /tf
```

1. `odometry_publisher` subscribes to motor speeds
2. Integrates velocities over time using dead reckoning
3. Computes robot pose (x, y, θ)
4. Publishes odometry message with pose and velocity
5. Broadcasts TF transform from odom to base_link

### 3. Visualization Flow

```
/robot_description → robot_state_publisher → /tf
/joint_states → robot_state_publisher → /tf
/odom → RViz
```

1. `robot_state_publisher` loads URDF
2. Subscribes to joint states (wheel positions)
3. Computes forward kinematics
4. Publishes TF transforms for all robot links
5. RViz displays robot model using TF tree

## Coordinate Frames

### Frame Hierarchy

```
map (future, for SLAM/Navigation)
 └─ odom
     └─ base_footprint
         └─ base_link
             ├─ left_wheel
             ├─ right_wheel
             ├─ front_caster
             ├─ rear_caster
             └─ laser_link
```

### Frame Descriptions

- **map**: Static world frame (not used yet, for future navigation)
- **odom**: Odometry frame, drifts over time
- **base_footprint**: Robot projection on ground plane
- **base_link**: Robot body center, z-axis up
- **left_wheel/right_wheel**: Wheel centers
- **laser_link**: Sensor mounting point

## Control Architecture

### Differential Drive Kinematics

**Forward Kinematics** (wheel speeds → robot velocity):
```
v_linear = (v_left + v_right) / 2
v_angular = (v_right - v_left) / wheel_separation
```

**Inverse Kinematics** (robot velocity → wheel speeds):
```
v_left = v_linear - (v_angular × wheel_separation / 2)
v_right = v_linear + (v_angular × wheel_separation / 2)
```

### Odometry Integration

Uses **midpoint method** for improved accuracy:
```
distance = (left_distance + right_distance) / 2
delta_theta = (right_distance - left_distance) / wheel_separation
theta_mid = theta + delta_theta / 2

x += distance × cos(theta_mid)
y += distance × sin(theta_mid)
theta += delta_theta
```

## Performance Considerations

### C++ for Real-Time Control

Motor controller and odometry are in C++ for:
- Low latency (< 1ms response time)
- Deterministic timing
- High-frequency control loops (50-200 Hz)
- Direct hardware interfacing

### Python for User Interfaces

Teleoperation is in Python for:
- Rapid development
- Easy keyboard/input handling
- Cross-platform compatibility
- Simple to modify and extend

## Safety Features

### Velocity Limiting

```cpp
linear_vel = std::clamp(msg->linear.x, -max_linear_vel_, max_linear_vel_);
angular_vel = std::clamp(msg->angular.z, -max_angular_vel_, max_angular_vel_);
```

### Command Timeout

If no velocity command received for `cmd_vel_timeout` seconds (default 0.5s):
```cpp
if (time_since_last_cmd > cmd_vel_timeout_) {
    target_left_speed_ = 0.0;
    target_right_speed_ = 0.0;
}
```

This prevents runaway if teleoperation node crashes.

## Extensibility

### Adding Sensors

1. Create new node in `robot_controller` or separate package
2. Publish sensor data on appropriate topic
3. Add sensor link to URDF
4. Update robot state publisher launch file

Example sensor topics:
- `/scan` (sensor_msgs/LaserScan): LIDAR data
- `/imu` (sensor_msgs/Imu): IMU data
- `/camera/image` (sensor_msgs/Image): Camera images

### Adding Navigation

1. Install Nav2: `sudo apt install ros-jazzy-navigation2`
2. Create navigation parameter file
3. Update launch file to include Nav2
4. Configure costmaps and planners

### Hardware Integration

See [HARDWARE_INTEGRATION.md](HARDWARE_INTEGRATION.md) for details.

Key integration points:
- Subscribe to motor speed commands in hardware node
- Publish encoder feedback for closed-loop control
- Replace simulated odometry with encoder-based odometry

## Build System

### colcon Workspace Structure

```
robot_ws/
├── build/          # Build artifacts (generated)
├── install/        # Installed packages (generated)
├── log/            # Build logs (generated)
└── src/            # Source packages
    ├── robot_controller/
    ├── robot_teleop/
    └── robot_description/
```

### Build Process

1. **CMake Configuration** (C++ packages):
   - Find dependencies
   - Configure compiler flags
   - Generate build files

2. **Compilation**:
   - Compile C++ source files
   - Link libraries
   - Build executables

3. **Python Setup** (Python packages):
   - Install Python modules
   - Create entry points
   - Copy data files

4. **Installation**:
   - Copy binaries to install/lib
   - Copy headers to install/include
   - Copy launch/config files to install/share
   - Generate setup scripts

### Symlink Install

Using `--symlink-install` creates symbolic links instead of copying files:
- Python files can be edited without rebuilding
- Launch files update immediately
- C++ still requires rebuild after changes

## Testing Strategy

### Unit Tests

Located in `test/` directories of each package:
- `test_differential_drive.cpp`: Kinematics validation

Run tests:
```bash
colcon test
colcon test-result --verbose
```

### Integration Tests

Manual integration testing:
1. Launch robot system
2. Send velocity commands
3. Verify motor responses
4. Check odometry accuracy

### Hardware-in-the-Loop Testing

1. Connect to actual motors (no load)
2. Command specific velocities
3. Measure encoder feedback
4. Validate closed-loop performance

## Future Enhancements

### Short Term
- [ ] Add IMU integration for better odometry
- [ ] Implement PID velocity control
- [ ] Add emergency stop functionality
- [ ] Battery voltage monitoring

### Medium Term
- [ ] Gazebo simulation integration
- [ ] Nav2 integration for autonomous navigation
- [ ] SLAM for mapping (slam_toolbox)
- [ ] Implement ros2_control hardware interface

### Long Term
- [ ] Multi-robot coordination
- [ ] Advanced path planning
- [ ] Object detection and tracking
- [ ] Cloud telemetry and remote monitoring

## References

- [ROS 2 Documentation](https://docs.ros.org/en/jazzy/)
- [Nav2 Documentation](https://navigation.ros.org/)
- [ros2_control](https://control.ros.org/)
- [URDF Tutorial](http://wiki.ros.org/urdf/Tutorials)

