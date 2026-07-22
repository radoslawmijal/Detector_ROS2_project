#include <rclcpp/rclcpp.hpp>
#include "detector_interface/msg/frame.hpp"
#include <chrono>

/**
 * @brief Węzeł diagnostyczny do sprawdzania opóźnień w czasie rzeczywistym.
 * Nasłuchuje na topiku /detector_data z odpowiednim profilem QoS i sprawdza,
 * czy którakolwiek z odebranych wartości danych przekracza próg 1000.
 */
class RealtimeCheckerNode : public rclcpp::Node
{
public:
    RealtimeCheckerNode() : Node("realtime_checker")
    {
        // WAŻNE: Używamy dokładnie tego samego profilu QoS co publisher.
        auto sensor_qos = rclcpp::QoS(rclcpp::KeepLast(10)).best_effort().durability_volatile();

        subscription_ = this->create_subscription<detector_interface::msg::Frame>(
            "detector_data",
            sensor_qos, // Zastosowanie kompatybilnego QoS
            std::bind(&RealtimeCheckerNode::topic_callback, this, std::placeholders::_1));

        RCLCPP_INFO(this->get_logger(), "Węzeł diagnostyczny uruchomiony. Nasłuchuję na /detector_data...");
    }

private:
    void topic_callback(const detector_interface::msg::Frame & msg) const
    {
        if (!msg.is_valid) {
            return; // Ignoruj nieprawidłowe ramki
        }

        bool high_value_found = false;
        // Przeszukaj wektor danych w poszukiwaniu wartości > 1000
        for (const uint16_t& value : msg.data_bytes) {
            if (value > 1000) {
                high_value_found = true;
                break; // Wystarczy znaleźć jedną taką wartość
            }
        }

        if (high_value_found) {
            RCLCPP_INFO(this->get_logger(), "TAK (wartość > 1000 znaleziona)");
        } else {
            // Możesz odkomentować poniższą linię, jeśli chcesz widzieć też negatywne wyniki,
            // ale może to zaśmiecić konsolę.
            RCLCPP_INFO(this->get_logger(), "NIE (brak wartości > 1000)");
        }
    }

    rclcpp::Subscription<detector_interface::msg::Frame>::SharedPtr subscription_;
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<RealtimeCheckerNode>());
    rclcpp::shutdown();
    return 0;
}
