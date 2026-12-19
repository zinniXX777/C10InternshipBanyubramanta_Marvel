#!/usr/bin/env python3
import rclpy
from rclpy.node import Node

def main():
    rclpy.init()
    node = Node('sim_suction_manager')
    node.get_logger().info('sim_suction_manager dummy node running.')
    rclpy.spin(node)
    rclpy.shutdown()

if __name__ == '__main__':
    main()
