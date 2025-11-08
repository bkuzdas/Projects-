#include "robot_controller/differential_drive.hpp"
#include <cmath>

namespace robot_controller
{

DifferentialDrive::DifferentialDrive(double wheel_separation, double wheel_radius)
: wheel_separation_(wheel_separation),
  wheel_radius_(wheel_radius),
  x_(0.0),
  y_(0.0),
  theta_(0.0),
  linear_velocity_(0.0),
  angular_velocity_(0.0)
{
}

std::pair<double, double> DifferentialDrive::velocityToWheelSpeeds(
  double linear_velocity, 
  double angular_velocity) const
{
  // Differential drive kinematics:
  // v_left = linear_vel - (angular_vel * wheel_separation / 2)
  // v_right = linear_vel + (angular_vel * wheel_separation / 2)
  
  double left_velocity = linear_velocity - (angular_velocity * wheel_separation_ / 2.0);
  double right_velocity = linear_velocity + (angular_velocity * wheel_separation_ / 2.0);
  
  return std::make_pair(left_velocity, right_velocity);
}

std::pair<double, double> DifferentialDrive::wheelSpeedsToVelocity(
  double left_wheel_velocity,
  double right_wheel_velocity) const
{
  // Inverse kinematics:
  // linear_vel = (v_left + v_right) / 2
  // angular_vel = (v_right - v_left) / wheel_separation
  
  double linear_velocity = (left_wheel_velocity + right_wheel_velocity) / 2.0;
  double angular_velocity = (right_wheel_velocity - left_wheel_velocity) / wheel_separation_;
  
  return std::make_pair(linear_velocity, angular_velocity);
}

void DifferentialDrive::updateOdometry(
  double left_distance, 
  double right_distance, 
  double dt)
{
  // Calculate wheel velocities
  double left_velocity = left_distance / dt;
  double right_velocity = right_distance / dt;
  
  // Calculate robot velocities
  auto velocities = wheelSpeedsToVelocity(left_velocity, right_velocity);
  linear_velocity_ = velocities.first;
  angular_velocity_ = velocities.second;
  
  // Calculate average distance and orientation change
  double distance = (left_distance + right_distance) / 2.0;
  double delta_theta = (right_distance - left_distance) / wheel_separation_;
  
  // Update pose using dead reckoning
  // Use midpoint method for better accuracy
  double theta_mid = theta_ + delta_theta / 2.0;
  
  x_ += distance * std::cos(theta_mid);
  y_ += distance * std::sin(theta_mid);
  theta_ += delta_theta;
  
  // Normalize angle to [-pi, pi]
  theta_ = normalizeAngle(theta_);
}

void DifferentialDrive::resetOdometry()
{
  x_ = 0.0;
  y_ = 0.0;
  theta_ = 0.0;
  linear_velocity_ = 0.0;
  angular_velocity_ = 0.0;
}

void DifferentialDrive::setOdometry(double x, double y, double theta)
{
  x_ = x;
  y_ = y;
  theta_ = normalizeAngle(theta);
}

double DifferentialDrive::normalizeAngle(double angle) const
{
  // Normalize to [-pi, pi]
  while (angle > M_PI) {
    angle -= 2.0 * M_PI;
  }
  while (angle < -M_PI) {
    angle += 2.0 * M_PI;
  }
  return angle;
}

}  // namespace robot_controller

