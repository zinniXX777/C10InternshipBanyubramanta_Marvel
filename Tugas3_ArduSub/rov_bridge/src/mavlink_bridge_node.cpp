#include <algorithm>
#include <cmath>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/joy.hpp>
#include <mavros_msgs/msg/override_rc_in.hpp>

class MavlinkBridge : public rclcpp::Node
{
public:
  MavlinkBridge() : Node("mavlink_bridge_node")
  {
    pub_ = create_publisher<mavros_msgs::msg::OverrideRCIn>("/mavros/rc/override", 10);
    sub_ = create_subscription<sensor_msgs::msg::Joy>(
      "/joy", 10, std::bind(&MavlinkBridge::on_joy, this, std::placeholders::_1));
    RCLCPP_INFO(get_logger(), "MAVLink Bridge Node aktif (Deadzone: 0.05, PWM: 1300-1700)");
  }

private:
  static uint16_t to_pwm(float v)
  {
    if (std::abs(v) < 0.05f) return 1500;
    v = std::clamp(v, -1.0f, 1.0f);
    return static_cast<uint16_t>(1500 + 200 * v);
  }

  void on_joy(const sensor_msgs::msg::Joy::SharedPtr joy)
  {
    if (joy->axes.size() < 5) return;

    mavros_msgs::msg::OverrideRCIn msg;
    msg.channels.fill(0);
    msg.channels[0] = 1500;
    msg.channels[1] = 1500;
    msg.channels[2] = to_pwm(joy->axes[4]);  // ch3 throttle
    msg.channels[3] = to_pwm(joy->axes[3]);  // ch4 yaw
    msg.channels[4] = to_pwm(joy->axes[1]);  // ch5 forward
    msg.channels[5] = to_pwm(joy->axes[0]);  // ch6 lateral
    pub_->publish(msg);
  }

  rclcpp::Publisher<mavros_msgs::msg::OverrideRCIn>::SharedPtr pub_;
  rclcpp::Subscription<sensor_msgs::msg::Joy>::SharedPtr sub_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<MavlinkBridge>());
  rclcpp::shutdown();
  return 0;
}
