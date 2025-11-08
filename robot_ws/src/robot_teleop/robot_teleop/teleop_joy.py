#!/usr/bin/env python3
"""
Joystick/gamepad teleoperation node for differential drive robot.

This node allows controlling the robot using a joystick or gamepad.
Publishes velocity commands to /cmd_vel topic.
"""

import rclpy
from rclpy.node import Node
from geometry_msgs.msg import Twist
from sensor_msgs.msg import Joy


class TeleopJoy(Node):
    """Joystick teleoperation node."""

    def __init__(self):
        """Initialize the joystick teleoperation node."""
        super().__init__('teleop_joy')

        # Declare parameters
        self.declare_parameter('axis_linear', 1)
        self.declare_parameter('axis_angular', 0)
        self.declare_parameter('scale_linear', 1.0)
        self.declare_parameter('scale_angular', 2.0)
        self.declare_parameter('enable_button', 0)
        self.declare_parameter('enable_turbo_button', -1)
        self.declare_parameter('scale_linear_turbo', 2.0)

        # Get parameters
        self.axis_linear = self.get_parameter('axis_linear').value
        self.axis_angular = self.get_parameter('axis_angular').value
        self.scale_linear = self.get_parameter('scale_linear').value
        self.scale_angular = self.get_parameter('scale_angular').value
        self.enable_button = self.get_parameter('enable_button').value
        self.enable_turbo_button = self.get_parameter('enable_turbo_button').value
        self.scale_linear_turbo = self.get_parameter('scale_linear_turbo').value

        # Create subscriber for joystick
        self.joy_sub = self.create_subscription(
            Joy,
            'joy',
            self.joy_callback,
            10
        )

        # Create publisher for velocity commands
        self.cmd_vel_pub = self.create_publisher(Twist, 'cmd_vel', 10)

        self.get_logger().info('Joystick Teleoperation Node Started')
        self.get_logger().info(f'Linear axis: {self.axis_linear}')
        self.get_logger().info(f'Angular axis: {self.axis_angular}')
        self.get_logger().info(f'Enable button: {self.enable_button}')

    def joy_callback(self, msg):
        """
        Process joystick input and publish velocity commands.
        
        Args:
            msg: Joy message from joystick
        """
        # Check if enable button is pressed (if configured)
        if self.enable_button >= 0:
            if len(msg.buttons) <= self.enable_button or msg.buttons[self.enable_button] == 0:
                # Enable button not pressed, send stop command
                self.publish_stop()
                return

        # Get axis values
        linear = 0.0
        angular = 0.0

        if len(msg.axes) > self.axis_linear:
            linear = msg.axes[self.axis_linear]

        if len(msg.axes) > self.axis_angular:
            angular = msg.axes[self.axis_angular]

        # Check for turbo button
        scale_linear = self.scale_linear
        if self.enable_turbo_button >= 0:
            if len(msg.buttons) > self.enable_turbo_button and \
               msg.buttons[self.enable_turbo_button] == 1:
                scale_linear = self.scale_linear_turbo

        # Create and publish Twist message
        twist = Twist()
        twist.linear.x = linear * scale_linear
        twist.linear.y = 0.0
        twist.linear.z = 0.0
        twist.angular.x = 0.0
        twist.angular.y = 0.0
        twist.angular.z = angular * self.scale_angular

        self.cmd_vel_pub.publish(twist)

    def publish_stop(self):
        """Publish a stop command."""
        twist = Twist()
        twist.linear.x = 0.0
        twist.linear.y = 0.0
        twist.linear.z = 0.0
        twist.angular.x = 0.0
        twist.angular.y = 0.0
        twist.angular.z = 0.0
        self.cmd_vel_pub.publish(twist)


def main(args=None):
    """Main entry point for the joystick teleoperation node."""
    rclpy.init(args=args)

    try:
        node = TeleopJoy()
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()

