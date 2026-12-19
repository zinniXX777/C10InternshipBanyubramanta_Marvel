#include <chrono>
#include <cmath>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include <ament_index_cpp/get_package_share_directory.hpp>
#include <rclcpp/rclcpp.hpp>

#include <behaviortree_cpp/bt_factory.h>
#include <behaviortree_cpp/loggers/groot2_publisher.h>
#include <behaviortree_ros2/bt_action_node.hpp>
#include <behaviortree_ros2/bt_service_node.hpp>
#include <behaviortree_ros2/bt_topic_pub_node.hpp>
#include <behaviortree_ros2/bt_topic_sub_node.hpp>

#include <geometry_msgs/msg/twist.hpp>
#include <std_msgs/msg/bool.hpp>
#include <std_msgs/msg/float32.hpp>
#include <turtlesim/action/rotate_absolute.hpp>
#include <turtlesim/msg/pose.hpp>
#include <turtlesim/srv/set_pen.hpp>

using namespace BT;

// 1. PRIORITAS 1: Monitor /emergency_stop (default: false)
class IsEmergencyStop : public RosTopicSubNode<std_msgs::msg::Bool>
{
public:
  IsEmergencyStop(const std::string& name, const NodeConfig& conf,
                  const RosNodeParams& params)
    : RosTopicSubNode<std_msgs::msg::Bool>(name, conf, params)
  {
  }

  NodeStatus onTick(const std::shared_ptr<std_msgs::msg::Bool>& last_msg) override
  {
    if (last_msg) {
      estop_active_ = last_msg->data;
    }
    return estop_active_ ? NodeStatus::SUCCESS : NodeStatus::FAILURE;
  }

private:
  bool estop_active_ = false;
};

// 2. PRIORITAS 2A: Monitor /battery_level (default: 100.0)
class IsBatteryLow : public RosTopicSubNode<std_msgs::msg::Float32>
{
public:
  IsBatteryLow(const std::string& name, const NodeConfig& conf,
               const RosNodeParams& params)
    : RosTopicSubNode<std_msgs::msg::Float32>(name, conf, params)
  {
  }

  static PortsList providedPorts()
  {
    return providedBasicPorts({
        InputPort<double>("threshold", 20.0, "Low battery threshold"),
    });
  }

  NodeStatus onTick(const std::shared_ptr<std_msgs::msg::Float32>& last_msg) override
  {
    if (last_msg) {
      battery_level_ = last_msg->data;
    }
    double threshold = 20.0;
    getInput("threshold", threshold);
    return (battery_level_ <= threshold) ? NodeStatus::SUCCESS : NodeStatus::FAILURE;
  }

private:
  float battery_level_ = 100.0f;
};

// 3. PRIORITAS 2B: Cek jarak ke Home (5.5, 5.5) dan hitung sudut {home_theta}
class CheckAtHome : public RosTopicSubNode<turtlesim::msg::Pose>
{
public:
  CheckAtHome(const std::string& name, const NodeConfig& conf,
              const RosNodeParams& params)
    : RosTopicSubNode<turtlesim::msg::Pose>(name, conf, params)
  {
  }

  static PortsList providedPorts()
  {
    return providedBasicPorts({
        InputPort<double>("home_x", 5.5, "Home X coordinate"),
        InputPort<double>("home_y", 5.5, "Home Y coordinate"),
        InputPort<double>("tolerance", 0.5, "Arrival distance threshold"),
        OutputPort<double>("home_theta", "Heading toward home (rad)"),
    });
  }

  NodeStatus onTick(const std::shared_ptr<turtlesim::msg::Pose>& last_msg) override
  {
    if (last_msg) {
      cached_pose_ = *last_msg;
    }
    if (!cached_pose_.has_value()) {
      return NodeStatus::FAILURE;
    }

    double home_x = 5.5;
    double home_y = 5.5;
    double tolerance = 0.5;
    getInput("home_x", home_x);
    getInput("home_y", home_y);
    getInput("tolerance", tolerance);

    const auto& p = cached_pose_.value();
    const double dx = home_x - p.x;
    const double dy = home_y - p.y;
    const double dist = std::hypot(dx, dy);

    setOutput("home_theta", std::atan2(dy, dx));
    return (dist < tolerance) ? NodeStatus::SUCCESS : NodeStatus::FAILURE;
  }

private:
  std::optional<turtlesim::msg::Pose> cached_pose_;
};

// 4A. PRIORITAS 3A: Cek apakah robot keluar batas geofence (misal teleport)
class CheckNotOutOfBounds : public RosTopicSubNode<turtlesim::msg::Pose>
{
public:
  CheckNotOutOfBounds(const std::string& name, const NodeConfig& conf,
                      const RosNodeParams& params)
    : RosTopicSubNode<turtlesim::msg::Pose>(name, conf, params)
  {
  }

  static PortsList providedPorts()
  {
    return providedBasicPorts({
        InputPort<double>("margin", 2.0, "Geofence margin"),
        OutputPort<double>("escape_theta", "Heading back toward center (rad)"),
    });
  }

  NodeStatus onTick(const std::shared_ptr<turtlesim::msg::Pose>& last_msg) override
  {
    if (last_msg) {
      cached_pose_ = *last_msg;
    }
    if (!cached_pose_.has_value()) {
      return NodeStatus::SUCCESS;
    }

    double margin = 2.0;
    getInput("margin", margin);

    constexpr double kPi = 3.14159265358979323846;
    const auto& p = cached_pose_.value();
    const double min_xy = margin - 0.35;
    const double max_xy = (11.08 - margin) + 0.35;

    if (p.x > max_xy) {
      setOutput("escape_theta", kPi);
      return NodeStatus::FAILURE;
    }
    if (p.x < min_xy) {
      setOutput("escape_theta", 0.0);
      return NodeStatus::FAILURE;
    }
    if (p.y > max_xy) {
      setOutput("escape_theta", -kPi / 2.0);
      return NodeStatus::FAILURE;
    }
    if (p.y < min_xy) {
      setOutput("escape_theta", kPi / 2.0);
      return NodeStatus::FAILURE;
    }

    return NodeStatus::SUCCESS;
  }

private:
  std::optional<turtlesim::msg::Pose> cached_pose_;
};

// 4B. PRIORITAS 3B: Cek sudut belok patroli persegi (tetap di dalam geofence)
class CheckPatrolStraight : public RosTopicSubNode<turtlesim::msg::Pose>
{
public:
  CheckPatrolStraight(const std::string& name, const NodeConfig& conf,
                      const RosNodeParams& params)
    : RosTopicSubNode<turtlesim::msg::Pose>(name, conf, params)
  {
  }

  static PortsList providedPorts()
  {
    return providedBasicPorts({
        InputPort<double>("margin", 2.0, "Patrol margin"),
        OutputPort<double>("turn_theta", "90 deg CCW patrol corner heading"),
    });
  }

  NodeStatus onTick(const std::shared_ptr<turtlesim::msg::Pose>& last_msg) override
  {
    if (last_msg) {
      cached_pose_ = *last_msg;
    }
    if (!cached_pose_.has_value()) {
      return NodeStatus::SUCCESS;
    }

    double margin = 2.0;
    getInput("margin", margin);

    constexpr double kPi = 3.14159265358979323846;
    const auto& p = cached_pose_.value();
    const double min_xy = margin;
    const double max_xy = 11.08 - margin;
    const double dx = std::cos(p.theta);
    const double dy = std::sin(p.theta);

    if (p.x >= max_xy && dx > 0.1) {
      setOutput("turn_theta", (p.y >= max_xy) ? kPi : (kPi / 2.0));
      return NodeStatus::FAILURE;
    }
    if (p.y >= max_xy && dy > 0.1) {
      setOutput("turn_theta", (p.x <= min_xy) ? (-kPi / 2.0) : kPi);
      return NodeStatus::FAILURE;
    }
    if (p.x <= min_xy && dx < -0.1) {
      setOutput("turn_theta", (p.y <= min_xy) ? 0.0 : (-kPi / 2.0));
      return NodeStatus::FAILURE;
    }
    if (p.y <= min_xy && dy < -0.1) {
      setOutput("turn_theta", (p.x >= max_xy) ? (kPi / 2.0) : 0.0);
      return NodeStatus::FAILURE;
    }

    return NodeStatus::SUCCESS;
  }

private:
  std::optional<turtlesim::msg::Pose> cached_pose_;
};

// 5. PUBLISHER: Gerak maju / berhenti
class DriveForward : public RosTopicPubNode<geometry_msgs::msg::Twist>
{
public:
  DriveForward(const std::string& name, const NodeConfig& conf,
               const RosNodeParams& params)
    : RosTopicPubNode<geometry_msgs::msg::Twist>(name, conf, params)
  {
  }

  static PortsList providedPorts()
  {
    return providedBasicPorts({
        InputPort<double>("speed", 2.0, "Forward linear velocity"),
    });
  }

  bool setMessage(geometry_msgs::msg::Twist& msg) override
  {
    getInput("speed", msg.linear.x);
    msg.angular.z = 0.0;
    return true;
  }
};

// 6. SERVICE: Ubah warna pena
class SetPenColor : public RosServiceNode<turtlesim::srv::SetPen>
{
public:
  SetPenColor(const std::string& name, const NodeConfig& conf,
              const RosNodeParams& params)
    : RosServiceNode<turtlesim::srv::SetPen>(name, conf, params)
  {
  }

  static PortsList providedPorts()
  {
    return providedBasicPorts({
        InputPort<int>("r", 0, "Red (0-255)"),
        InputPort<int>("g", 255, "Green (0-255)"),
        InputPort<int>("b", 0, "Blue (0-255)"),
        InputPort<int>("width", 3, "Line width"),
    });
  }

  bool setRequest(Request::SharedPtr& request) override
  {
    int r = 0, g = 255, b = 0, width = 3;
    getInput("r", r);
    getInput("g", g);
    getInput("b", b);
    getInput("width", width);

    request->r = static_cast<uint8_t>(r);
    request->g = static_cast<uint8_t>(g);
    request->b = static_cast<uint8_t>(b);
    request->width = static_cast<uint8_t>(width);
    request->off = 0;
    return true;
  }

  NodeStatus onResponseReceived(const Response::SharedPtr&) override
  {
    return NodeStatus::SUCCESS;
  }
};

// 7. ACTION: Rotasi asinkron
class RotateTurtle : public RosActionNode<turtlesim::action::RotateAbsolute>
{
public:
  using RosActionNode<turtlesim::action::RotateAbsolute>::onFailure;

  RotateTurtle(const std::string& name, const NodeConfig& conf,
               const RosNodeParams& params)
    : RosActionNode<turtlesim::action::RotateAbsolute>(name, conf, params)
  {
  }

  static PortsList providedPorts()
  {
    return providedBasicPorts({
        InputPort<double>("theta", "Target absolute heading in radians"),
    });
  }

  bool setGoal(Goal& goal) override
  {
    double theta = 0.0;
    if (!getInput("theta", theta)) {
      return false;
    }
    goal.theta = static_cast<float>(theta);
    return true;
  }

  NodeStatus onFeedback(const std::shared_ptr<const Feedback> feedback) override
  {
    RCLCPP_DEBUG(logger(), "Remaining rotation: %.2f rad", feedback->remaining);
    return NodeStatus::RUNNING;
  }

  NodeStatus onResultReceived(const WrappedResult& wr) override
  {
    return (wr.code == rclcpp_action::ResultCode::SUCCEEDED)
               ? NodeStatus::SUCCESS
               : NodeStatus::FAILURE;
  }

  NodeStatus onFailure(ActionNodeErrorCode error) override
  {
    RCLCPP_ERROR(logger(), "RotateTurtle failed: %s", toStr(error));
    return NodeStatus::FAILURE;
  }
};

int main(int argc, char** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<rclcpp::Node>("auv_mission_bt_runner");

  BehaviorTreeFactory factory;

  factory.registerNodeType<IsEmergencyStop>("IsEmergencyStop", RosNodeParams{node, "/emergency_stop"});
  factory.registerNodeType<IsBatteryLow>("IsBatteryLow", RosNodeParams{node, "/battery_level"});
  factory.registerNodeType<CheckAtHome>("CheckAtHome", RosNodeParams{node, "/turtle1/pose"});
  factory.registerNodeType<CheckNotOutOfBounds>("CheckNotOutOfBounds", RosNodeParams{node, "/turtle1/pose"});
  factory.registerNodeType<CheckPatrolStraight>("CheckPatrolStraight", RosNodeParams{node, "/turtle1/pose"});
  factory.registerNodeType<DriveForward>("DriveForward", RosNodeParams{node, "/turtle1/cmd_vel"});
  factory.registerNodeType<SetPenColor>("SetPenColor", RosNodeParams{node, "/turtle1/set_pen"});
  factory.registerNodeType<RotateTurtle>("RotateTurtle", RosNodeParams{node, "/turtle1/rotate_absolute"});

  const std::string pkg_dir =
      ament_index_cpp::get_package_share_directory("turtlesim_bt_tutorial");
  auto tree = factory.createTreeFromFile(pkg_dir + "/trees/auv_mission_tree.xml");

  Groot2Publisher groot_pub(tree, 1667);

  RCLCPP_INFO(node->get_logger(), "Starting AUV Mission Behavior Tree...");
  while (rclcpp::ok()) {
    tree.tickOnce();
    tree.sleep(std::chrono::milliseconds(10));
  }

  rclcpp::shutdown();
  return 0;
}
