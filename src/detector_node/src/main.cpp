#include <detector_node/detector_node.hpp>

int main(int argc, char** argv) {

    // Inicjuj ROS
    rclcpp::init(argc, argv);
    // Uruchom węzeł
    auto node = std::make_shared<DetectorNode>();
    // Stwórz jednowątkowy executor i uruchom w nim węzeł
    rclcpp::spin(node);
    // Zamknij ROS
    rclcpp::shutdown();

    return 0;
}