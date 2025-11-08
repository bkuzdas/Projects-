#ifndef ROBOT_CONTROLLER__DIFFERENTIAL_DRIVE_HPP_
#define ROBOT_CONTROLLER__DIFFERENTIAL_DRIVE_HPP_

#include <cmath>
#include <utility>

namespace robot_controller
{

/**
 * @brief Differential drive kinematics for a two-wheeled robot
 * 
 * This class handles the conversion between robot velocities (linear and angular)
 * and individual wheel velocities for a differential drive robot.
 */
class DifferentialDrive
{
public:
  /**
   * @brief Construct a new Differential Drive object
   * 
   * @param wheel_separation Distance between left and right wheels (meters)
   * @param wheel_radius Radius of the wheels (meters)
   */
  DifferentialDrive(double wheel_separation, double wheel_radius);

  /**
   * @brief Convert robot velocities to wheel velocities
   * 
   * @param linear_velocity Linear velocity of the robot (m/s)
   * @param angular_velocity Angular velocity of the robot (rad/s)
   * @return std::pair<double, double> Left and right wheel velocities (m/s)
   */
  std::pair<double, double> velocityToWheelSpeeds(
    double linear_velocity, 
    double angular_velocity) const;

  /**
   * @brief Convert wheel velocities to robot velocities
   * 
   * @param left_wheel_velocity Left wheel velocity (m/s)
   * @param right_wheel_velocity Right wheel velocity (m/s)
   * @return std::pair<double, double> Linear and angular velocities
   */
  std::pair<double, double> wheelSpeedsToVelocity(
    double left_wheel_velocity,
    double right_wheel_velocity) const;

  /**
   * @brief Update odometry based on wheel encoder readings
   * 
   * @param left_distance Distance traveled by left wheel (meters)
   * @param right_distance Distance traveled by right wheel (meters)
   * @param dt Time elapsed since last update (seconds)
   */
  void updateOdometry(double left_distance, double right_distance, double dt);

  /**
   * @brief Get current X position
   * @return double X position in meters
   */
  double getX() const { return x_; }

  /**
   * @brief Get current Y position
   * @return double Y position in meters
   */
  double getY() const { return y_; }

  /**
   * @brief Get current orientation (yaw)
   * @return double Orientation in radians
   */
  double getTheta() const { return theta_; }

  /**
   * @brief Get current linear velocity
   * @return double Linear velocity in m/s
   */
  double getLinearVelocity() const { return linear_velocity_; }

  /**
   * @brief Get current angular velocity
   * @return double Angular velocity in rad/s
   */
  double getAngularVelocity() const { return angular_velocity_; }

  /**
   * @brief Reset odometry to origin
   */
  void resetOdometry();

  /**
   * @brief Set odometry pose
   */
  void setOdometry(double x, double y, double theta);

private:
  // Robot parameters
  double wheel_separation_;  ///< Distance between wheels (m)
  double wheel_radius_;      ///< Wheel radius (m)

  // Odometry state
  double x_;                 ///< X position (m)
  double y_;                 ///< Y position (m)
  double theta_;             ///< Orientation (rad)
  double linear_velocity_;   ///< Current linear velocity (m/s)
  double angular_velocity_;  ///< Current angular velocity (rad/s)

  /**
   * @brief Normalize angle to [-pi, pi]
   */
  double normalizeAngle(double angle) const;
};

}  // namespace robot_controller

#endif  // ROBOT_CONTROLLER__DIFFERENTIAL_DRIVE_HPP_

