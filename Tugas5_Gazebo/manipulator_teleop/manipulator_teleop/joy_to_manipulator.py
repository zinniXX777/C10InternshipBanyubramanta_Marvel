#!/usr/bin/env python3
import rclpy
from rclpy.node import Node
from sensor_msgs.msg import Joy
from std_msgs.msg import Float64


class JoyToManipulator(Node):
    def __init__(self):
        super().__init__('joy_to_manipulator')

        self.declare_parameter('step', 0.04)
        self.declare_parameter('rate_hz', 20.0)

        self.step = float(self.get_parameter('step').value)
        rate_hz = float(self.get_parameter('rate_hz').value)

        # Subscriber ke joystick
        self.create_subscription(Joy, '/joy', self.joy_cb, 10)

        # Publisher ke 3 topik bridge Gazebo
        self.pub_j1 = self.create_publisher(Float64, '/model/membanyu/arm_joint_1_cmd', 10)
        self.pub_j2 = self.create_publisher(Float64, '/model/membanyu/arm_joint_2_cmd', 10)
        self.pub_j3 = self.create_publisher(Float64, '/model/membanyu/servo_cmd', 10)

        # Posisi awal (radian) sesuai limit manipulator.xacro
        self.j1 = 0.0  # arm_joint_1 (-2.0 .. 2.0)
        self.j2 = 0.0  # arm_joint_2 (-2.75 .. 2.75)
        self.j3 = 0.0  # servo_joint (-2.0 .. 2.0)

        self.buttons = []

        self.create_timer(1.0 / rate_hz, self.timer_cb)
        self.get_logger().info(
            'JoyToManipulator aktif | Btn 4/5: Bahu | Btn 6/7: Siku | Btn 8/9: Gripper'
        )

    @staticmethod
    def clamp(val, lo, hi):
        return max(lo, min(hi, val))

    def pressed(self, idx: int) -> bool:
        return idx < len(self.buttons) and bool(self.buttons[idx])

    def joy_cb(self, msg: Joy):
        self.buttons = list(msg.buttons)

    def timer_cb(self):
        if not self.buttons:
            return

        changed = False

        # Btn 4 & 5 -> arm_joint_1 (Bahu)
        if self.pressed(4):
            self.j1 += self.step
            changed = True
        if self.pressed(5):
            self.j1 -= self.step
            changed = True

        # Btn 6 & 7 -> arm_joint_2 (Siku)
        if self.pressed(6):
            self.j2 += self.step
            changed = True
        if self.pressed(7):
            self.j2 -= self.step
            changed = True

        # Btn 8 & 9 -> servo_joint (Pergelangan / Gripper)
        if self.pressed(8):
            self.j3 += self.step
            changed = True
        if self.pressed(9):
            self.j3 -= self.step
            changed = True

        if changed:
            self.j1 = self.clamp(self.j1, -2.0, 2.0)
            self.j2 = self.clamp(self.j2, -2.75, 2.75)
            self.j3 = self.clamp(self.j3, -2.0, 2.0)

            self.pub_j1.publish(Float64(data=self.j1))
            self.pub_j2.publish(Float64(data=self.j2))
            self.pub_j3.publish(Float64(data=self.j3))


def main(args=None):
    rclpy.init(args=args)
    node = JoyToManipulator()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == '__main__':
    main()
