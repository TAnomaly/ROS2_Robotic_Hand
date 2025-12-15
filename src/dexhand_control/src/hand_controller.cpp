/**
 * DexHand V2 Joint Controller
 * 
 * ROS2 C++ node that publishes joint states for RViz visualization.
 * Sequential finger closing animation.
 */

#include <chrono>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/joint_state.hpp"

using namespace std::chrono_literals;

class HandController : public rclcpp::Node
{
public:
    HandController() : Node("hand_controller"), time_(0.0)
    {
        publisher_ = this->create_publisher<sensor_msgs::msg::JointState>(
            "joint_states", 10);

        // All movable joints
        joint_names_ = {
            "R_Index_Yaw", "R_Index_Pitch", "R_Index_Flexor", "R_Index_DIP",
            "R_Middle_Yaw", "R_Middle_Pitch", "R_Middle_Flexor", "R_Middle_DIP",
            "R_Ring_Yaw", "R_Ring_Pitch", "R_Ring_Flexor", "R_Ring_DIP",
            "R_Pinky_Yaw", "R_Pinky_Pitch", "R_Pinky_Flexor", "R_Pinky_DIP",
            "R_Thumb_Yaw", "R_Thumb_Roll", "R_Thumb_Pitch", "R_Thumb_Flexor", "R_Thumb_DIP"
        };

        timer_ = this->create_wall_timer(
            20ms, std::bind(&HandController::publish_joint_states, this));

        RCLCPP_INFO(this->get_logger(), "DexHand Controller started! Sequential finger animation.");
    }

private:
    void publish_joint_states()
    {
        auto msg = sensor_msgs::msg::JointState();
        msg.header.stamp = this->now();
        msg.name = joint_names_;

        // 8 second cycle: all fingers close one by one, then reset
        double cycle = fmod(time_, 8.0);

        std::vector<double> positions;
        for (const auto& joint : joint_names_)
        {
            double pos = 0.0;
            double finger_val = 0.0;
            
            // Sequential timing for each finger
            if (joint.find("Index") != std::string::npos) {
                finger_val = get_finger_val(cycle, 0.5);
            } else if (joint.find("Middle") != std::string::npos) {
                finger_val = get_finger_val(cycle, 1.8);
            } else if (joint.find("Ring") != std::string::npos) {
                finger_val = get_finger_val(cycle, 3.1);
            } else if (joint.find("Pinky") != std::string::npos) {
                finger_val = get_finger_val(cycle, 4.4);
            } else if (joint.find("Thumb") != std::string::npos) {
                finger_val = get_finger_val(cycle, 5.7);
            }

            // Apply to joint type
            if (joint.find("Yaw") != std::string::npos || joint.find("Roll") != std::string::npos) {
                pos = 0.0;
            } else if (joint.find("Pitch") != std::string::npos) {
                pos = finger_val * 1.3;
            } else {
                pos = finger_val * 1.0;
            }
            
            positions.push_back(pos);
        }

        msg.position = positions;
        msg.velocity = std::vector<double>(joint_names_.size(), 0.0);
        msg.effort = std::vector<double>(joint_names_.size(), 0.0);
        publisher_->publish(msg);
        
        time_ += 0.02;
    }

    double get_finger_val(double t, double start) {
        if (t < start) return 0.0;
        if (t < start + 1.2) return (t - start) / 1.2;
        return 1.0;
    }

    rclcpp::Publisher<sensor_msgs::msg::JointState>::SharedPtr publisher_;
    rclcpp::TimerBase::SharedPtr timer_;
    std::vector<std::string> joint_names_;
    double time_;
};

int main(int argc, char* argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<HandController>());
    rclcpp::shutdown();
    return 0;
}
