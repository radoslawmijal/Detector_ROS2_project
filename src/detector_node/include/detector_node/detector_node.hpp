#ifndef DETECTOR_NODE_HPP
#define DETECTOR_NODE_HPP

#include <rclcpp/rclcpp.hpp>
#include "detector_interface/msg/frame.hpp"
#include "detector_interface/srv/send_command.hpp"
#include "detector_node/detector_driver.hpp"

/**
 * @class DetectorNode
 * @brief Klasa dziedzicząca po klasie rclcpp::Node. Odpowiada za obsługę komunikacji oraz przesyłu danych, z wykorzystaniem struktury ROS2.
 */
class DetectorNode : public rclcpp::Node {
public:
    /**
     * @brief Konstruktor klasy.
     */
    DetectorNode();
    /**
     * @brief Destruktor klasy.
     */
    ~DetectorNode();

private:
    /**
     * @brief Funkcja obsługująca komendy wysyłane do wykrywacza oraz przesyłąne za pomocą serwisu ROS2.
     * @param request - komenda wysyłana do wykrywacza (niestandardowy typ)
     * @param response - odpowiedź otrzymana od wykrywacza (niestandardowy typ)
     */
    void handle_command(
        const std::shared_ptr<detector_interface::srv::SendCommand::Request> request,
        std::shared_ptr<detector_interface::srv::SendCommand::Response> response);
    
    /**
     * @brief Funkcja cykliczna programu. Obsługuję odczyt danych oraz ich publikowanie na topic ROS2.
     */
    void timerCallback();

    rclcpp::Publisher<detector_interface::msg::Frame>::SharedPtr publisher_;
    rclcpp::TimerBase::SharedPtr timer_;
    rclcpp::Service<detector_interface::srv::SendCommand>::SharedPtr command_service_;
    std::unique_ptr<DetectorDriver> driver_;
};

#endif // DETECTOR_NODE_HPP