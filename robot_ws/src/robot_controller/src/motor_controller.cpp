#include <chrono>
#include <memory>
#include <string>

#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include "std_msgs/msg/float32.hpp"
#include "robot_controller/differential_drive.hpp"

using namespace std::chrono_literals;

namespace robot_controller
{

/**
 * @brief Motor Controller Node for differential drive robot
 * 
 * This node subscribes to velocity commands and publishes motor speeds
 * for left and right motors. It handles velocity limiting and motor control.
 */
class MotorController : public rclcpp::Node
{
public:
  MotorController()
  : Node("motor_controller"),
    drive_(nullptr)
  {
    // Declare parameters
    this->declare_parameter("wheel_separation", 0.5);
    this->declare_parameter("wheel_radius", 0.1);
    this->declare_parameter("max_linear_velocity", 1.0);
    this->declare_parameter("max_angular_velocity", 2.0);
    this->declare_parameter("publish_rate", 50.0);
    this->declare_parameter("cmd_vel_timeout", 0.5);

    // Get parameters
    wheel_separation_ = this->get_parameter("wheel_separation").as_double();
    wheel_radius_ = this->get_parameter("wheel_radius").as_double();
    max_linear_vel_ = this->get_parameter("max_linear_velocity").as_double();
    max_angular_vel_ = this->get_parameter("max_angular_velocity").as_double();
    double publish_rate = this->get_parameter("publish_rate").as_double();
    cmd_vel_timeout_ = this->get_parameter("cmd_vel_timeout").as_double();

    // Initialize differential drive
    drive_ = std::make_unique<DifferentialDrive>(wheel_separation_, wheel_radius_);

    // Create subscribers
    cmd_vel_sub_ = this->create_subscription<geometry_msgs::msg::Twist>(
      "cmd_vel",
      10,
      std::bind(&MotorController::cmdVelCallback, this, std::placeholders::_1));

    // Create publishers
    left_motor_pub_ = this->create_publisher<std_msgs::msg::Float32>("motor/left/speed", 10);
    right_motor_pub_ = this->create_publisher<std_msgs::msg::Float32>("motor/right/speed", 10);
    left_current_pub_ = this->create_publisher<std_msgs::msg::Float32>("motor/left/current", 10);
    right_current_pub_ = this->create_publisher<std_msgs::msg::Float32>("motor/right/current", 10);

    // Create timer for periodic publishing
    auto timer_period = std::chrono::duration<double>(1.0 / publish_rate);
    timer_ = this->create_wall_timer(
      std::chrono::duration_cast<std::chrono::milliseconds>(timer_period),
      std::bind(&MotorController::timerCallback, this));

    RCLCPP_INFO(this->get_logger(), "Motor Controller Node Started");
    RCLCPP_INFO(this->get_logger(), "Wheel separation: %.3f m", wheel_separation_);
    RCLCPP_INFO(this->get_logger(), "Wheel radius: %.3f m", wheel_radius_);
    RCLCPP_INFO(this->get_logger(), "Max linear velocity: %.3f m/s", max_linear_vel_);
    RCLCPP_INFO(this->get_logger(), "Max angular velocity: %.3f rad/s", max_angular_vel_);
  }

private:
  void cmdVelCallback(const geometry_msgs::msg::Twist::SharedPtr msg)
  {
    // Update last command time
    last_cmd_vel_time_ = this->now();

    // Limit velocities to maximum values
    double linear_vel = std::clamp(msg->linear.x, -max_linear_vel_, max_linear_vel_);
    double angular_vel = std::clamp(msg->angular.z, -max_angular_vel_, max_angular_vel_);

    // Convert to wheel velocities
    auto wheel_speeds = drive_->velocityToWheelSpeeds(linear_vel, angular_vel);
    target_left_speed_ = wheel_speeds.first;
    target_right_speed_ = wheel_speeds.second;

    RCLCPP_DEBUG(this->get_logger(), 
                 "Cmd vel: linear=%.2f, angular=%.2f -> left=%.2f, right=%.2f",
                 linear_vel, angular_vel, target_left_speed_, target_right_speed_);
  }

  void timerCallback()
  {
    // Check for command timeout
    auto time_since_last_cmd = (this->now() - last_cmd_vel_time_).seconds();
    if (time_since_last_cmd > cmd_vel_timeout_) {
      target_left_speed_ = 0.0;
      target_right_speed_ = 0.0;
    }

    // Publish motor speeds
    auto left_msg = std_msgs::msg::Float32();
    left_msg.data = static_cast<float>(target_left_speed_);
    left_motor_pub_->publish(left_msg);

    auto right_msg = std_msgs::msg::Float32();
    right_msg.data = static_cast<float>(target_right_speed_);
    right_motor_pub_->publish(right_msg);

    // Simulate motor current (in real application, read from hardware)
    // Current is proportional to speed (simplified model)
    auto left_current = std_msgs::msg::Float32();
    left_current.data = static_cast<float>(std::abs(target_left_speed_) * 2.0);  // Example: 2A per m/s
    left_current_pub_->publish(left_current);

    auto right_current = std_msgs::msg::Float32();
    right_current.data = static_cast<float>(std::abs(target_right_speed_) * 2.0);
    right_current_pub_->publish(right_current);
  }

  // Robot parameters
  double wheel_separation_;
  double wheel_radius_;
  double max_linear_vel_;
  double max_angular_vel_;
  double cmd_vel_timeout_;

  // State variables
  double target_left_speed_{0.0};
  double target_right_speed_{0.0};
  rclcpp::Time last_cmd_vel_time_{0, 0, RCL_ROS_TIME};

  // Differential drive kinematics
  std::unique_ptr<DifferentialDrive> drive_;

  // ROS 2 interfaces
  rclcpp::Subscription<geometry_msgs::msg::Twist>::SharedPtr cmd_vel_sub_;
  rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr left_motor_pub_;
  rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr right_motor_pub_;
  rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr left_current_pub_;
  rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr right_current_pub_;
  rclcpp::TimerBase::SharedPtr timer_;
};

}  // namespace robot_controller

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<robot_controller::MotorController>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}

