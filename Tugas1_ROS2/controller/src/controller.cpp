#include "controller/controller.hpp"
#include <functional>

Controller::Controller() : rclcpp::Node("controller"){
cmd_vel_pub_ = create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);
last_joy_time_ = this->now();
joy_sub_ = create_subscription<sensor_msgs::msg::Joy>(
"/joy",
10,
std::bind(&Controller::joy_callback, this, std::placeholders::_1)); 
timeout_timer_ = create_wall_timer(
    std::chrono::milliseconds(100),
    std::bind(&Controller::check_timeout, this)
);
}

void Controller::check_timeout() {
    double elapsed = (this->now() - last_joy_time_).seconds();

    if (elapsed > 0.5 && is_armed_ == true) {
	is_armed_ = false;
geometry_msgs::msg::Twist cmd;
cmd_vel_pub_->publish(cmd);
cross_was_pressed_ = true;
}
}

void Controller::joy_callback(sensor_msgs::msg::Joy::SharedPtr msg){
if (msg->axes.size() < 8 || msg->buttons.size() < 1){
    return;
}

last_joy_time_ = this->now();

bool cross_pressed_ = msg->buttons[0];
if(cross_pressed_ == true && cross_was_pressed_ == false){
   is_armed_ = !is_armed_;
}
cross_was_pressed_ = cross_pressed_;

double roll = msg->axes[3];
double pitch = msg->axes[4];
double x = msg->axes[1];
double y = msg->axes[0];
double depth = msg->axes[7];
double yaw = msg->axes[6];

geometry_msgs::msg::Twist cmd;

if(is_armed_ == true){
cmd.linear.x = x;
cmd.linear.y = y;
cmd.linear.z = depth;
cmd.angular.x = roll;
cmd.angular.y = pitch;
cmd.angular.z = yaw;
}
cmd_vel_pub_->publish(cmd);
}

