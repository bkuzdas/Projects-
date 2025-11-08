#!/usr/bin/env python3
"""
Keyboard teleoperation node for differential drive robot.

This node allows controlling the robot using keyboard input.
Publishes velocity commands to /cmd_vel topic.
"""

import sys
import termios
import tty
import select
import rclpy
from rclpy.node import Node
from geometry_msgs.msg import Twist


class TeleopKeyboard(Node):
    """Keyboard teleoperation node."""

    # Key bindings
    MOVE_BINDINGS = {
        'w': (1, 0, 0, 0),   # Forward
        'W': (1, 0, 0, 0),
        's': (-1, 0, 0, 0),  # Backward
        'S': (-1, 0, 0, 0),
        'a': (0, 0, 0, 1),   # Turn left
        'A': (0, 0, 0, 1),
        'd': (0, 0, 0, -1),  # Turn right
        'D': (0, 0, 0, -1),
    }

    ARROW_BINDINGS = {
        '\x1b[A': (1, 0, 0, 0),   # Up arrow - Forward
        '\x1b[B': (-1, 0, 0, 0),  # Down arrow - Backward
        '\x1b[D': (0, 0, 0, 1),   # Left arrow - Turn left
        '\x1b[C': (0, 0, 0, -1),  # Right arrow - Turn right
    }

    SPEED_BINDINGS = {
        '+': (1.1, 1.1),   # Increase speed
        '=': (1.1, 1.1),
        '-': (0.9, 0.9),   # Decrease speed
        '_': (0.9, 0.9),
    }

    def __init__(self):
        """Initialize the teleoperation node."""
        super().__init__('teleop_keyboard')

        # Declare parameters
        self.declare_parameter('linear_speed', 0.5)
        self.declare_parameter('angular_speed', 1.0)
        self.declare_parameter('linear_step', 0.1)
        self.declare_parameter('angular_step', 0.2)

        # Get parameters
        self.linear_speed = self.get_parameter('linear_speed').value
        self.angular_speed = self.get_parameter('angular_speed').value
        self.linear_step = self.get_parameter('linear_step').value
        self.angular_step = self.get_parameter('angular_step').value

        # Create publisher
        self.cmd_vel_pub = self.create_publisher(Twist, 'cmd_vel', 10)

        # Current velocity targets
        self.target_linear = 0.0
        self.target_angular = 0.0

        # Terminal settings
        self.settings = None
        if sys.platform != 'win32':
            self.settings = termios.tcgetattr(sys.stdin)

        self.get_logger().info('Keyboard Teleoperation Node Started')
        self.get_logger().info(f'Linear speed: {self.linear_speed:.2f} m/s')
        self.get_logger().info(f'Angular speed: {self.angular_speed:.2f} rad/s')
        self.print_usage()

    def print_usage(self):
        """Print usage instructions."""
        msg = """
---------------------------
Robot Keyboard Teleoperation
---------------------------
Moving around:
   W/↑
A/← S/↓ D/→

W/↑ : Move forward
S/↓ : Move backward
A/← : Turn left
D/→ : Turn right

Space : Stop
+/= : Increase speed
-/_ : Decrease speed

Q/Esc : Quit

Current speeds:
  Linear: {:.2f} m/s
  Angular: {:.2f} rad/s
---------------------------
        """.format(self.linear_speed, self.angular_speed)
        self.get_logger().info(msg)

    def get_key(self, timeout=0.1):
        """
        Get a single keypress from stdin.
        
        Args:
            timeout: Timeout in seconds
            
        Returns:
            The pressed key or None if timeout
        """
        if sys.platform == 'win32':
            # Windows
            import msvcrt
            if msvcrt.kbhit():
                key = msvcrt.getch().decode('utf-8')
                # Handle arrow keys on Windows
                if key == '\xe0':
                    key2 = msvcrt.getch().decode('utf-8')
                    if key2 == 'H':
                        return '\x1b[A'  # Up
                    elif key2 == 'P':
                        return '\x1b[B'  # Down
                    elif key2 == 'K':
                        return '\x1b[D'  # Left
                    elif key2 == 'M':
                        return '\x1b[C'  # Right
                return key
            return None
        else:
            # Unix/Linux
            tty.setraw(sys.stdin.fileno())
            rlist, _, _ = select.select([sys.stdin], [], [], timeout)
            if rlist:
                key = sys.stdin.read(1)
                # Check for arrow keys (escape sequences)
                if key == '\x1b':
                    # Check if there are more characters (arrow key sequence)
                    rlist, _, _ = select.select([sys.stdin], [], [], 0.1)
                    if rlist:
                        key += sys.stdin.read(2)
                return key
            return None

    def restore_terminal(self):
        """Restore terminal settings."""
        if sys.platform != 'win32' and self.settings is not None:
            termios.tcsetattr(sys.stdin, termios.TCSADRAIN, self.settings)

    def publish_velocity(self):
        """Publish the current velocity command."""
        twist = Twist()
        twist.linear.x = self.target_linear
        twist.linear.y = 0.0
        twist.linear.z = 0.0
        twist.angular.x = 0.0
        twist.angular.y = 0.0
        twist.angular.z = self.target_angular
        self.cmd_vel_pub.publish(twist)

    def stop(self):
        """Stop the robot."""
        self.target_linear = 0.0
        self.target_angular = 0.0
        self.publish_velocity()
        self.get_logger().info('Stopped')

    def run(self):
        """Main loop for reading keyboard input."""
        try:
            while rclpy.ok():
                key = self.get_key()

                if key is None:
                    continue

                # Check for quit commands
                if key in ['\x03', 'q', 'Q', '\x1b']:  # Ctrl+C, q, Q, or Esc
                    self.get_logger().info('Quitting...')
                    break

                # Check for stop command
                if key == ' ':
                    self.stop()
                    continue

                # Check for movement commands
                if key in self.MOVE_BINDINGS:
                    x, y, z, th = self.MOVE_BINDINGS[key]
                    self.target_linear = x * self.linear_speed
                    self.target_angular = th * self.angular_speed
                    self.publish_velocity()
                    self.get_logger().info(
                        f'Linear: {self.target_linear:.2f}, '
                        f'Angular: {self.target_angular:.2f}'
                    )

                # Check for arrow key commands
                elif key in self.ARROW_BINDINGS:
                    x, y, z, th = self.ARROW_BINDINGS[key]
                    self.target_linear = x * self.linear_speed
                    self.target_angular = th * self.angular_speed
                    self.publish_velocity()
                    self.get_logger().info(
                        f'Linear: {self.target_linear:.2f}, '
                        f'Angular: {self.target_angular:.2f}'
                    )

                # Check for speed adjustment commands
                elif key in self.SPEED_BINDINGS:
                    linear_mult, angular_mult = self.SPEED_BINDINGS[key]
                    self.linear_speed *= linear_mult
                    self.angular_speed *= angular_mult
                    self.get_logger().info(
                        f'Speed - Linear: {self.linear_speed:.2f} m/s, '
                        f'Angular: {self.angular_speed:.2f} rad/s'
                    )

        except Exception as e:
            self.get_logger().error(f'Error: {e}')

        finally:
            # Stop the robot before exiting
            self.stop()
            self.restore_terminal()


def main(args=None):
    """Main entry point for the teleoperation node."""
    rclpy.init(args=args)

    try:
        node = TeleopKeyboard()
        node.run()
    except KeyboardInterrupt:
        pass
    finally:
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()

