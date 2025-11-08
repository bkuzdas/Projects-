#include <gtest/gtest.h>
#include "robot_controller/differential_drive.hpp"
#include <cmath>

using robot_controller::DifferentialDrive;

class DifferentialDriveTest : public ::testing::Test
{
protected:
  void SetUp() override
  {
    // Standard robot parameters
    wheel_separation_ = 0.5;  // 0.5 meters
    wheel_radius_ = 0.1;      // 0.1 meters
    drive_ = std::make_unique<DifferentialDrive>(wheel_separation_, wheel_radius_);
  }

  double wheel_separation_;
  double wheel_radius_;
  std::unique_ptr<DifferentialDrive> drive_;
  
  const double EPSILON = 1e-6;
};

TEST_F(DifferentialDriveTest, InitialState)
{
  EXPECT_DOUBLE_EQ(drive_->getX(), 0.0);
  EXPECT_DOUBLE_EQ(drive_->getY(), 0.0);
  EXPECT_DOUBLE_EQ(drive_->getTheta(), 0.0);
  EXPECT_DOUBLE_EQ(drive_->getLinearVelocity(), 0.0);
  EXPECT_DOUBLE_EQ(drive_->getAngularVelocity(), 0.0);
}

TEST_F(DifferentialDriveTest, ForwardMotion)
{
  // Moving forward at 1 m/s, no rotation
  double linear_vel = 1.0;
  double angular_vel = 0.0;
  
  auto wheel_speeds = drive_->velocityToWheelSpeeds(linear_vel, angular_vel);
  
  EXPECT_NEAR(wheel_speeds.first, 1.0, EPSILON);   // Left wheel
  EXPECT_NEAR(wheel_speeds.second, 1.0, EPSILON);  // Right wheel
}

TEST_F(DifferentialDriveTest, RotationInPlace)
{
  // Rotating in place at 1 rad/s
  double linear_vel = 0.0;
  double angular_vel = 1.0;
  
  auto wheel_speeds = drive_->velocityToWheelSpeeds(linear_vel, angular_vel);
  
  // Left wheel should go backward, right forward
  double expected_speed = angular_vel * wheel_separation_ / 2.0;
  EXPECT_NEAR(wheel_speeds.first, -expected_speed, EPSILON);
  EXPECT_NEAR(wheel_speeds.second, expected_speed, EPSILON);
}

TEST_F(DifferentialDriveTest, ForwardAndRotation)
{
  // Moving forward at 1 m/s and rotating at 0.5 rad/s
  double linear_vel = 1.0;
  double angular_vel = 0.5;
  
  auto wheel_speeds = drive_->velocityToWheelSpeeds(linear_vel, angular_vel);
  
  double expected_left = linear_vel - (angular_vel * wheel_separation_ / 2.0);
  double expected_right = linear_vel + (angular_vel * wheel_separation_ / 2.0);
  
  EXPECT_NEAR(wheel_speeds.first, expected_left, EPSILON);
  EXPECT_NEAR(wheel_speeds.second, expected_right, EPSILON);
}

TEST_F(DifferentialDriveTest, InverseKinematics)
{
  // Test that inverse kinematics works correctly
  double left_vel = 0.5;
  double right_vel = 1.5;
  
  auto velocities = drive_->wheelSpeedsToVelocity(left_vel, right_vel);
  
  double expected_linear = (left_vel + right_vel) / 2.0;
  double expected_angular = (right_vel - left_vel) / wheel_separation_;
  
  EXPECT_NEAR(velocities.first, expected_linear, EPSILON);
  EXPECT_NEAR(velocities.second, expected_angular, EPSILON);
}

TEST_F(DifferentialDriveTest, KinematicsRoundTrip)
{
  // Test that forward and inverse kinematics are consistent
  double linear_vel = 1.5;
  double angular_vel = 0.8;
  
  auto wheel_speeds = drive_->velocityToWheelSpeeds(linear_vel, angular_vel);
  auto velocities = drive_->wheelSpeedsToVelocity(wheel_speeds.first, wheel_speeds.second);
  
  EXPECT_NEAR(velocities.first, linear_vel, EPSILON);
  EXPECT_NEAR(velocities.second, angular_vel, EPSILON);
}

TEST_F(DifferentialDriveTest, OdometryForwardMotion)
{
  // Move forward for 1 second at 1 m/s
  double dt = 1.0;
  double velocity = 1.0;
  double left_distance = velocity * dt;
  double right_distance = velocity * dt;
  
  drive_->updateOdometry(left_distance, right_distance, dt);
  
  EXPECT_NEAR(drive_->getX(), 1.0, EPSILON);
  EXPECT_NEAR(drive_->getY(), 0.0, EPSILON);
  EXPECT_NEAR(drive_->getTheta(), 0.0, EPSILON);
}

TEST_F(DifferentialDriveTest, OdometryRotation)
{
  // Rotate in place
  double dt = 1.0;
  double angular_vel = M_PI / 2.0;  // 90 degrees per second
  
  auto wheel_speeds = drive_->velocityToWheelSpeeds(0.0, angular_vel);
  double left_distance = wheel_speeds.first * dt;
  double right_distance = wheel_speeds.second * dt;
  
  drive_->updateOdometry(left_distance, right_distance, dt);
  
  EXPECT_NEAR(drive_->getX(), 0.0, EPSILON);
  EXPECT_NEAR(drive_->getY(), 0.0, EPSILON);
  EXPECT_NEAR(drive_->getTheta(), M_PI / 2.0, 1e-5);
}

TEST_F(DifferentialDriveTest, ResetOdometry)
{
  // Move the robot
  drive_->updateOdometry(1.0, 1.0, 1.0);
  
  EXPECT_NE(drive_->getX(), 0.0);
  
  // Reset
  drive_->resetOdometry();
  
  EXPECT_DOUBLE_EQ(drive_->getX(), 0.0);
  EXPECT_DOUBLE_EQ(drive_->getY(), 0.0);
  EXPECT_DOUBLE_EQ(drive_->getTheta(), 0.0);
}

TEST_F(DifferentialDriveTest, SetOdometry)
{
  drive_->setOdometry(5.0, 3.0, M_PI / 4.0);
  
  EXPECT_DOUBLE_EQ(drive_->getX(), 5.0);
  EXPECT_DOUBLE_EQ(drive_->getY(), 3.0);
  EXPECT_NEAR(drive_->getTheta(), M_PI / 4.0, EPSILON);
}

int main(int argc, char ** argv)
{
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}

