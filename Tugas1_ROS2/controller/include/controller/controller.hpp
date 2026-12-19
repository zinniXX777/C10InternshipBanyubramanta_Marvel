#ifndef CONTROLLER_HPP
#define CONTROLLER_HPP

#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/joy.hpp>
#include <geometry_msgs/msg/twist.hpp>
#include <memory>
#include <chrono>

class Controller : public rclcpp::Node {
public: 
Controller();
private:
bool is_armed_ = false;
bool cross_was_pressed_ = false;
rclcpp::Subscription<sensor_msgs::msg::Joy>::SharedPtr joy_sub_;
rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr cmd_vel_pub_;
void joy_callback (sensor_msgs::msg::Joy::SharedPtr msg); 
rclcpp::Time last_joy_time_;
rclcpp::TimerBase::SharedPtr timeout_timer_;
void check_timeout();
};

#endif
