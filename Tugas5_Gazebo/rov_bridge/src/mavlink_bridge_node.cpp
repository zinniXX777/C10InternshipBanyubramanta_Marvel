#include <algorithm>
#include <cmath>
#include <vector>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/joy.hpp>
#include <mavros_msgs/msg/override_rc_in.hpp>
#include <mavros_msgs/srv/command_bool.hpp>
#include <std_msgs/msg/empty.hpp>
#include <std_msgs/msg/float64.hpp>

class MavlinkBridge : public rclcpp::Node
{
public:
  MavlinkBridge() : Node("mavlink_bridge_node")
  {
    pub_ = create_publisher<mavros_msgs::msg::OverrideRCIn>("/mavros/rc/override", 10);
    servo_pub_ = create_publisher<std_msgs::msg::Float64>("/model/membanyu/servo_cmd", 10);
    attach_pub_ = create_publisher<std_msgs::msg::Empty>("/model/membanyu/suction_attach", 10);
    detach_pub_ = create_publisher<std_msgs::msg::Empty>("/model/membanyu/suction_detach", 10);

    sub_ = create_subscription<sensor_msgs::msg::Joy>(
      "/joy", 10, std::bind(&MavlinkBridge::on_joy, this, std::placeholders::_1));
    arm_client_ = create_client<mavros_msgs::srv::CommandBool>("/mavros/cmd/arming");

    RCLCPP_INFO(
      get_logger(),
      "MAVLink Bridge Node aktif (All DOF ch1-ch6) | Btn0: ARM, Btn1: DISARM, Btn2: GRAB, Btn3: RELEASE");
  }

private:
  static uint16_t to_pwm(float v)
  {
    if (std::abs(v) < 0.05f) return 1500;
    v = std::clamp(v, -1.0f, 1.0f);
    return static_cast<uint16_t>(1500 + 200 * v);
  }

  void send_arm_cmd(bool arm)
  {
    if (!arm_client_->service_is_ready()) {
      RCLCPP_WARN(get_logger(), "Service /mavros/cmd/arming belum siap");
      return;
    }
    auto req = std::make_shared<mavros_msgs::srv::CommandBool::Request>();
    req->value = arm;
    arm_client_->async_send_request(req);
    RCLCPP_INFO(get_logger(), "Kirim perintah: %s", arm ? "ARM" : "DISARM");
  }

  void set_grab(bool grab)
  {
    std_msgs::msg::Float64 servo_msg;
    std_msgs::msg::Empty empty_msg;

    if (grab) {
      servo_msg.data = 1.0;
      servo_pub_->publish(servo_msg);
      attach_pub_->publish(empty_msg);
      RCLCPP_INFO(get_logger(), "GRAB aktif (suction_attach + servo=1.0)");
    } else {
      servo_msg.data = 0.0;
      servo_pub_->publish(servo_msg);
      detach_pub_->publish(empty_msg);
      RCLCPP_INFO(get_logger(), "RELEASE aktif (suction_detach + servo=0.0)");
    }
  }

  void on_joy(const sensor_msgs::msg::Joy::SharedPtr joy)
  {
    if (joy->axes.size() < 5) return;

    // --- 1. Tombol (Edge Detection) ---
    if (prev_buttons_.size() < joy->buttons.size()) {
      prev_buttons_.assign(joy->buttons.size(), 0);
    }

    auto pressed = [&](size_t idx) {
      return idx < joy->buttons.size() && joy->buttons[idx] == 1 && prev_buttons_[idx] == 0;
    };

    if (pressed(0)) send_arm_cmd(true);    // Btn 0: ARM
    if (pressed(1)) send_arm_cmd(false);   // Btn 1: DISARM
    if (pressed(2)) set_grab(true);        // Btn 2: GRAB
    if (pressed(3)) set_grab(false);       // Btn 3: RELEASE

    prev_buttons_ = joy->buttons;

    // --- 2. Kontrol Gerak (Semua Channel DOF: ch1 - ch6) ---
    float pitch_input = (joy->axes.size() > 7) ? joy->axes[7] : 0.0f;  // D-pad atas/bawah
    float roll_input  = (joy->axes.size() > 6) ? joy->axes[6] : 0.0f;  // D-pad kiri/kanan

    mavros_msgs::msg::OverrideRCIn msg;
    msg.channels.fill(0);
    msg.channels[0] = to_pwm(pitch_input);    // ch1 pitch
    msg.channels[1] = to_pwm(roll_input);     // ch2 roll
    msg.channels[2] = to_pwm(joy->axes[4]);   // ch3 throttle (naik/turun)
    msg.channels[3] = to_pwm(-joy->axes[3]);  // ch4 yaw (belok kiri/kanan)
    msg.channels[4] = to_pwm(joy->axes[1]);   // ch5 forward (maju/mundur)
    msg.channels[5] = to_pwm(-joy->axes[0]);  // ch6 lateral (geser kiri/kanan)
    pub_->publish(msg);
  }

  rclcpp::Publisher<mavros_msgs::msg::OverrideRCIn>::SharedPtr pub_;
  rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr servo_pub_;
  rclcpp::Publisher<std_msgs::msg::Empty>::SharedPtr attach_pub_;
  rclcpp::Publisher<std_msgs::msg::Empty>::SharedPtr detach_pub_;
  rclcpp::Subscription<sensor_msgs::msg::Joy>::SharedPtr sub_;
  rclcpp::Client<mavros_msgs::srv::CommandBool>::SharedPtr arm_client_;
  std::vector<int32_t> prev_buttons_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<MavlinkBridge>());
  rclcpp::shutdown();
  return 0;
}
