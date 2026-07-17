#ifndef DETECTOR_NODE_HPP
#define DETECTOR_NODE_HPP

#include <rclcpp/rclcpp.hpp>
#include "detector_interface/msg/frame.hpp"
#include "detector_node/detector_driver.hpp"

class DetectorNode : public rclcpp::Node {
    public:
        DetectorNode() : Node("detector_node") {
            // Ustawienie parametrow
            this->declare_parameter<std::string>("serial_port", "/dev/ttyUSB0"); // wykrywacz: /dev/ttyUSB0, python: /tmp/ttyV0
            this->declare_parameter<int>("baud_rate", 115200);

            std::string port = this->get_parameter("serial_port").as_string();
            int baudrate = this->get_parameter("baud_rate").as_int();

            // Łączenie się z detektorem
            driver_ = std::make_unique<DetectorDriver>(port, baudrate);

            if (!driver_->connect()) {
                RCLCPP_ERROR(this->get_logger(), "Nie można połączyć się z detektorem.");
            } else {
                RCLCPP_INFO(this->get_logger(), "Połączono z detektorem na porcie %s z prędkością %d bps.", port.c_str(), baudrate);

            // Tworzenie publishera
            publisher_ = this->create_publisher<detector_interface::msg::Frame>("detector_measurements", 10);

            // Tworzenie timera
            timer_ = this->create_wall_timer(
                std::chrono::milliseconds(200),
                std::bind(&DetectorNode::timerCallback, this)
                );
            }

            // ------ Wysłanie komendy START
            // std::this_thread::sleep_for(std::chrono::seconds(1));
            // this->sendCommand(0xFF, 0x53, {});
            // RCLCPP_INFO(this->get_logger(), "Wysłano komendę START");
            // std::this_thread::sleep_for(std::chrono::seconds(1));
        }

        ~DetectorNode() {
            // Zamknięcie portu
            if(driver_ && driver_->isConnected()) {
                driver_->disconnect();
                RCLCPP_INFO(this->get_logger(), "Rozłączono z detektorem.");
            }
        }
private:

        void sendCommand(uint8_t adrr, uint8_t command, const std::vector<uint8_t>& data_bytes) {
            driver_->sendCommand(adrr, command, data_bytes);
        }

        void timerCallback() {
            DetectorData data = driver_->readData();

            // Pominięcie publikowania pustych ramek
            if (!data.is_valid && data.error_msg == "EMPTY") {
                return;
            }

            auto message = detector_interface::msg::Frame();
            message.is_valid = data.is_valid;

            if (message.is_valid) {
                // Wypełnianie wiadomości danymi
                message.adrr = data.adrr;
                message.command = data.command;
                message.data_bytes = data.data_bytes;
            } else {
                // Wypełnianie wiadomości informacją o błędzie
                message.error_msg = data.error_msg;
            }
            publisher_->publish(message);
        }

        rclcpp::Publisher<detector_interface::msg::Frame>::SharedPtr publisher_;
        rclcpp::TimerBase::SharedPtr timer_;
        std::unique_ptr<DetectorDriver> driver_;
};

#endif // DETECTOR_NODE_HPP