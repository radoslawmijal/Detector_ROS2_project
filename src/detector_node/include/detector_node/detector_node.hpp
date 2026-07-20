#ifndef DETECTOR_NODE_HPP
#define DETECTOR_NODE_HPP

#include <rclcpp/rclcpp.hpp>
#include "detector_interface/msg/frame.hpp"
#include "detector_interface/srv/send_command.hpp"
#include "detector_node/detector_driver.hpp"

class DetectorNode : public rclcpp::Node {
public:
    DetectorNode();
    ~DetectorNode();

private:
    void handle_command(
        const std::shared_ptr<detector_interface::srv::SendCommand::Request> request,
        std::shared_ptr<detector_interface::srv::SendCommand::Response> response);
    
    void timerCallback();

    rclcpp::Publisher<detector_interface::msg::Frame>::SharedPtr publisher_;
    rclcpp::TimerBase::SharedPtr timer_;
    rclcpp::Service<detector_interface::srv::SendCommand>::SharedPtr command_service_;
    std::unique_ptr<DetectorDriver> driver_;
};

#endif // DETECTOR_NODE_HPP