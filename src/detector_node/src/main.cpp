#include <detector_node/detector_driver.hpp>
#include <detector_node/detector_node.hpp>

int main(int argc, char** argv) {

    rclcpp::init(argc, argv);
    std::shared_ptr<DetectorNode> node = std::make_shared<DetectorNode>();
    rclcpp::spin(node);
    rclcpp::shutdown();

    return 0;
}