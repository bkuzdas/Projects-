# Robot Physical Specifications

## Dimensions (Imperial)

- **Length**: 3.5 feet (42 inches)
- **Width**: 2 feet (24 inches)
- **Height (Ground Clearance)**: 4 inches
- **Total Weight**: 25 lbs

## Wheel Specifications (Imperial)

- **Wheel Radius**: 8 inches
- **Wheel Width**: 2 inches
- **Wheel Mass**: 3 lbs each
- **Wheel Separation**: 2 feet 4 inches (28 inches, center-to-center)

## Dimensions (Metric - Used in ROS 2)

- **Length**: 1.0668 meters
- **Width**: 0.6096 meters
- **Height (Ground Clearance)**: 0.1016 meters
- **Total Weight**: 11.34 kg

## Wheel Specifications (Metric)

- **Wheel Radius**: 0.2032 meters (203.2 mm)
- **Wheel Width**: 0.0508 meters (50.8 mm)
- **Wheel Mass**: 1.36 kg each
- **Wheel Separation**: 0.7112 meters (711.2 mm, center-to-center)

## Calculated Parameters

### Wheel Circumference
- **Circumference** = 2 × π × radius
- **Circumference** = 2 × π × 0.2032 m
- **Circumference** ≈ 1.277 meters per revolution
- **Circumference** ≈ 50.27 inches per revolution

### Base Mass Distribution
- **Base Mass** (chassis without wheels): ~18.34 kg (~40.5 lbs)
- **Wheel Mass** (2 wheels): 2 × 1.36 kg = 2.72 kg (~6 lbs)
- **Caster Mass** (estimated): ~0.45 kg each (~1 lb each)

### Center of Mass
- **Approximate CoM Height**: ~0.15 meters above ground
- **CoM Location**: Centered (0, 0, 0.15) relative to base_footprint

## Drive Configuration

- **Type**: Differential Drive (skid steer)
- **Driven Wheels**: 2 (left and right)
- **Caster Wheels**: 2 (front and rear, passive)

## Turning Characteristics

### Minimum Turning Radius (in-place rotation)
- **In-place turn**: 0 meters (can rotate in place)
- **At max velocity**: Limited by wheel separation

### Turning Rate
- **Maximum angular velocity**: ~2.0 rad/s (configurable)
- **Time for 360° turn**: ~3.14 seconds at max angular velocity

## Velocity Calculations

### Linear Velocity from Wheel Speed
```
v_linear = (v_left + v_right) / 2
```

### Angular Velocity from Wheel Speed
```
v_angular = (v_right - v_left) / wheel_separation
v_angular = (v_right - v_left) / 0.7112
```

### Wheel Velocities from Robot Velocity
```
v_left = v_linear - (v_angular × 0.7112 / 2)
v_left = v_linear - (v_angular × 0.3556)

v_right = v_linear + (v_angular × 0.7112 / 2)
v_right = v_linear + (v_angular × 0.3556)
```

## Recommended Motor Specifications

Based on your robot's size and weight:

### Torque Requirements (Rough Estimates)

**For 25 lb robot on flat ground:**
- **Acceleration torque** (0.5 m/s² acceleration): ~2-3 Nm per wheel
- **Grade torque** (10° incline): ~4-5 Nm per wheel
- **Recommended continuous torque**: 5-7 Nm per wheel
- **Recommended peak torque**: 10-15 Nm per wheel

### Motor Speed Requirements

**For 1.5 m/s max speed:**
- **Wheel RPM** = (v_max / circumference) × 60
- **Wheel RPM** = (1.5 / 1.277) × 60 ≈ 70.5 RPM
- **Recommended motor RPM** (with gearing): 100-200 RPM at wheel

**Typical gearbox ratios**: 10:1 to 30:1 depending on motor

### Power Requirements

**Rough power estimate:**
- **Continuous power**: 50-100W per motor
- **Peak power**: 150-200W per motor
- **Battery**: 12V or 24V system recommended
- **Current draw**: 5-10A continuous, 15-20A peak per motor

## Encoder Requirements

For accurate odometry:

**Minimum encoder resolution:**
- **Desired position accuracy**: ±5 mm
- **Wheel circumference**: 1.277 meters
- **Required ticks**: 1277 mm / 5 mm = 255 ticks per revolution
- **Recommended**: 500-2000 ticks per revolution (quadrature)

**Common encoder types:**
- **Optical encoders**: 100-2000 PPR (Pulses Per Revolution)
- **Magnetic encoders**: 12-64 poles (with quadrature: 48-256 counts per rev)
- **Hall effect sensors**: 6-12 counts per rev (minimum, not recommended for odometry)

## Files Updated with These Specifications

1. **`robot_ws/src/robot_description/urdf/robot.urdf.xacro`**
   - Base dimensions
   - Wheel dimensions
   - Mass properties
   - Inertial properties

2. **`robot_ws/src/robot_controller/config/robot_params.yaml`**
   - Wheel separation: 0.7112 m
   - Wheel radius: 0.2032 m
   - Velocity limits

## Calibration Recommendations

### 1. Verify Wheel Radius
```bash
# Mark a point on the wheel
# Roll robot forward 10 revolutions
# Measure actual distance traveled
actual_radius = distance_traveled / (10 × 2 × π)
```

### 2. Verify Wheel Separation
```bash
# Command robot to rotate in place 360°
# Measure actual rotation angle
actual_separation = measured_angle × 2 × circumference / (2 × π)
```

### 3. Calibrate Velocity Limits
```bash
# Test max safe speed on your surface
# Update max_linear_velocity in robot_params.yaml
# Test turning radius at speed
# Update max_angular_velocity accordingly
```

## Safety Considerations

1. **Tip-Over Risk**: With 4" ground clearance and 24" width, tip-over angle ≈ 9.5°
   - **Recommendation**: Avoid slopes > 8°
   
2. **Weight Distribution**: Ensure batteries/payload near center for stability

3. **Emergency Stop**: Implement hardware e-stop in addition to software timeout

4. **Obstacle Height**: Can clear obstacles < 3" (allowing 1" margin)

5. **Braking Distance** (at 1.5 m/s with 0.5 m/s² deceleration): ~2.25 meters

## Performance Expectations

### Typical Operating Conditions:
- **Cruising speed**: 0.5 - 1.0 m/s
- **Max speed**: 1.5 m/s (can be adjusted based on motors)
- **Rotation speed**: 0.5 - 1.0 rad/s (180-360° in 3-6 seconds)
- **Runtime**: Depends on battery capacity and load
- **Terrain**: Flat indoor surfaces, low-pile carpet, smooth outdoor surfaces

### Odometry Drift:
- **Without encoder feedback**: 5-10% drift over distance
- **With encoders**: 1-2% drift over distance
- **With IMU fusion**: < 0.5% drift over distance

## Next Steps

1. **Verify dimensions**: Physically measure your robot to confirm these values
2. **Test in simulation**: Use updated URDF in RViz to visualize
3. **Calibrate**: Follow calibration procedures after hardware integration
4. **Tune velocity limits**: Adjust based on actual motor performance
5. **Add sensors**: Consider IMU for better odometry, LIDAR for navigation

