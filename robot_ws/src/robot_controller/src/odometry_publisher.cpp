#include <chrono>
#include <memory>
#include <string>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float32.hpp"
#include "nav_msgs/msg/odometry.hpp"
#include "geometry_msgs/msg/transform_stamped.hpp"
#include "tf2/LinearMath/Quaternion.h"
#include "tf2_ros/transform_broadcaster.h"
#include "robot_controller/differential_drive.hpp"

using namespace std::chrono_literals;

namespace robot_controller
{

/**
 * @brief Odometry Publisher Node
 * 
 * This node subscribes to motor encoder data and publishes odometry
 * information including pose, velocity, and TF transforms.
 */
class OdometryPublisher : public rclcpp::Node
{
public:
  OdometryPublisher()
  : Node("odometry_publisher"),
    drive_(nullptr)
  {
    // Declare parameters
    this->declare_parameter("wheel_separation", 0.5);
    this->declare_parameter("wheel_radius", 0.1);
    this->declare_parameter("publish_rate", 50.0);
    this->declare_parameter("publish_tf", true);
    this->declare_parameter("odom_frame", "odom");
    this->declare_parameter("base_frame", "base_link");

    // Get parameters
    wheel_separation_ = this->get_parameter("wheel_separation").as_double();
    wheel_radius_ = this->get_parameter("wheel_radius").as_double();
    double publish_rate = this->get_parameter("publish_rate").as_double();
    publish_tf_ = this->get_parameter("publish_tf").as_bool();
    odom_frame_ = this->get_parameter("odom_frame").as_string();
    base_frame_ = this->get_parameter("base_frame").as_string();

    // Initialize differential drive
    drive_ = std::make_unique<DifferentialDrive>(wheel_separation_, wheel_radius_);

    // Create TF broadcaster
    tf_broadcaster_ = std::make_shared<tf2_ros::TransformBroadcaster>(this);

    // Create subscribers for motor speeds (simulating encoder feedback)
    left_motor_sub_ = this->create_subscription<std_msgs::msg::Float32>(
      "motor/left/speed",
      10,
      std::bind(&OdometryPublisher::leftMotorCallback, this, std::placeholders::_1));

    right_motor_sub_ = this->create_subscription<std_msgs::msg::Float32>(
      "motor/right/speed",
      10,
      std::bind(&OdometryPublisher::rightMotorCallback, this, std::placeholders::_1));

    // Create publisher for odometry
    odom_pub_ = this->create_publisher<nav_msgs::msg::Odometry>("odom", 10);

    // Create timer for periodic publishing
    auto timer_period = std::chrono::duration<double>(1.0 / publish_rate);
    timer_ = this->create_wall_timer(
      std::chrono::duration_cast<std::chrono::milliseconds>(timer_period),
      std::bind(&OdometryPublisher::timerCallback, this));

    last_time_ = this->now();

    RCLCPP_INFO(this->get_logger(), "Odometry Publisher Node Started");
    RCLCPP_INFO(this->get_logger(), "Publishing odometry on topic: odom");
    RCLCPP_INFO(this->get_logger(), "Odom frame: %s, Base frame: %s", 
                odom_frame_.c_str(), base_frame_.c_str());
  }

private:
  void leftMotorCallback(const std_msgs::msg::Float32::SharedPtr msg)
  {
    left_wheel_velocity_ = msg->data;
  }

  void rightMotorCallback(const std_msgs::msg::Float32::SharedPtr msg)
  {
    right_wheel_velocity_ = msg->data;
  }

  void timerCallback()
  {
    auto current_time = this->now();
    double dt = (current_time - last_time_).seconds();

    if (dt <= 0.0) {
      return;
    }

    // Calculate wheel distances traveled
    double left_distance = left_wheel_velocity_ * dt;
    double right_distance = right_wheel_velocity_ * dt;

    // Update odometry
    drive_->updateOdometry(left_distance, right_distance, dt);

    // Publish odometry message
    publishOdometry(current_time);

    // Publish TF transform
    if (publish_tf_) {
      publishTransform(current_time);
    }

    last_time_ = current_time;
  }

  void publishOdometry(const rclcpp::Time & stamp)
  {
    auto odom_msg = nav_msgs::msg::Odometry();

    // Header
    odom_msg.header.stamp = stamp;
    odom_msg.header.frame_id = odom_frame_;
    odom_msg.child_frame_id = base_frame_;

    // Pose
    odom_msg.pose.pose.position.x = drive_->getX();
    odom_msg.pose.pose.position.y = drive_->getY();
    odom_msg.pose.pose.position.z = 0.0;

    // Convert yaw to quaternion
    tf2::Quaternion q;
    q.setRPY(0.0, 0.0, drive_->getTheta());
    odom_msg.pose.pose.orientation.x = q.x();
    odom_msg.pose.pose.orientation.y = q.y();
    odom_msg.pose.pose.orientation.z = q.z();
    odom_msg.pose.pose.orientation.w = q.w();

    // Pose covariance (simplified)
    odom_msg.pose.covariance[0] = 0.001;   // x
    odom_msg.pose.covariance[7] = 0.001;   // y
    odom_msg.pose.covariance[35] = 0.001;  // yaw

    // Twist (velocity)
    odom_msg.twist.twist.linear.x = drive_->getLinearVelocity();
    odom_msg.twist.twist.linear.y = 0.0;
    odom_msg.twist.twist.angular.z = drive_->getAngularVelocity();

    // Twist covariance (simplified)
    odom_msg.twist.covariance[0] = 0.001;   // vx
    odom_msg.twist.covariance[35] = 0.001;  // vtheta

    odom_pub_->publish(odom_msg);
  }

  void publishTransform(const rclcpp::Time & stamp)
  {
    geometry_msgs::msg::TransformStamped transform;

    // Header
    transform.header.stamp = stamp;
    transform.header.frame_id = odom_frame_;
    transform.child_frame_id = base_frame_;

    // Translation
    transform.transform.translation.x = drive_->getX();
    transform.transform.translation.y = drive_->getY();
    transform.transform.translation.z = 0.0;

    // Rotation
    tf2::Quaternion q;
    q.setRPY(0.0, 0.0, drive_->getTheta());
    transform.transform.rotation.x = q.x();
    transform.transform.rotation.y = q.y();
    transform.transform.rotation.z = q.z();
    transform.transform.rotation.w = q.w();

    tf_broadcaster_->sendTransform(transform);
  }

  // Robot parameters
  double wheel_separation_;
  double wheel_radius_;
  bool publish_tf_;
  std::string odom_frame_;
  std::string base_frame_;

  // State variables
  double left_wheel_velocity_{0.0};
  double right_wheel_velocity_{0.0};
  rclcpp::Time last_time_;

  // Differential drive kinematics
  std::unique_ptr<DifferentialDrive> drive_;

  // ROS 2 interfaces
  rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr left_motor_sub_;
  rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr right_motor_sub_;
  rclcpp::Publisher<nav_msgs::msg::Odometry>::SharedPtr odom_pub_;
  std::shared_ptr<tf2_ros::TransformBroadcaster> tf_broadcaster_;
  rclcpp::TimerBase::SharedPtr timer_;
};

}  // namespace robot_controller

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<robot_controller::OdometryPublisher>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}

