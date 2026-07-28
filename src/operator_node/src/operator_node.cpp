#include <operator_node/operator_node.hpp>

OperatorNode::OperatorNode() : QObject(), Node("operator_node") {
    // Polityka QoS
    auto sensor_qos = rclcpp::QoS(rclcpp::KeepLast(10)).best_effort().durability_volatile();

    // Subskrybent topicu detector_data
    subscriber_ = this->create_subscription<detector_interface::msg::Frame>(
        "detector_data",
        sensor_qos,
        std::bind(&OperatorNode::topicCallback, this, std::placeholders::_1));

    // Klient serwisu detector_command
    client_ = this->create_client<detector_interface::srv::SendCommand>("detector_command");
}

OperatorNode::~OperatorNode() {}

void OperatorNode::topicCallback(const detector_interface::msg::Frame::SharedPtr msg) {
    emit frameReceived(*msg);
}

void OperatorNode::sendCommand(const uint16_t command, const uint8_t adrr, const std::vector<uint8_t>& data_bytes) {
    // Serwis niedostępny
    if (!client_->wait_for_service(std::chrono::seconds(1))) {
        RCLCPP_ERROR(this->get_logger(), "Serwis 'detector_command' jest niedostępny.");
        return;
    }

    // Zapytanie do serwisu
    auto request = std::make_shared<detector_interface::srv::SendCommand::Request>();
    request->command = command; // Komenda do wykonania
    request->adrr = adrr;       // Adres rozgłoszeniowy do wszystkich paneli
    request->data_bytes = data_bytes; // Dane

    if (command == 0x53) {
        RCLCPP_INFO(this->get_logger(), "Wysyłanie komendy START...");
    } else if (command == 0x48) {
        RCLCPP_INFO(this->get_logger(), "Wysyłanie komendy STOP...");
    } else if (command == 0x55) {
        RCLCPP_INFO(this->get_logger(), "Wysyłanie komendy odczytu parametrów grupy 1...");
    } else if (command == 0x75) {
        RCLCPP_INFO(this->get_logger(), "Wysyłanie komendy odczytu parametrów grupy 2...");
    } else if (command == 0x43) {
        RCLCPP_INFO(this->get_logger(), "Wysyłanie komendy zerowania wyjścia...");
    } else if (command == 0x5A) {
        RCLCPP_INFO(this->get_logger(), "Wysyłanie komendy zapamiętania parametrów...");
    } else if (command == 0x4B) {
        RCLCPP_INFO(this->get_logger(), "Wysyłanie komendy domyślnych parametrów...");
    } else if (command == 0x47) {
        RCLCPP_INFO(this->get_logger(), "Wysyłanie komendy wzmocnienia...");
    } else if (command == 0x50) {
        RCLCPP_INFO(this->get_logger(), "Wysłanie komendy ustawienia parametrów grupy 1...");
    } else if (command == 0x70) {
        RCLCPP_INFO(this->get_logger(), "Wysyłanie komendy ustawienia parametrów grupy 2...");
    } else {
        RCLCPP_WARN(this->get_logger(), "Nieznana komenda.");
        return;
    }

    // Asynchroniczne wysłanie żądania
    using ServiceResponseFuture = rclcpp::Client<detector_interface::srv::SendCommand>::SharedFuture;
    auto response_received_callback = [this](ServiceResponseFuture future) {
        detector_interface::msg::Frame response_frame;
        try {
            // Oczekiwanie na odpowiedź od serwera, bez blokowania wątku
            auto response = future.get();
            response_frame = response->frame;
            emit commandResponseReceived(response_frame);
        } catch (const std::exception &e) {
            RCLCPP_ERROR(this->get_logger(), "Wyjątek podczas odbierania odpowiedzi z serwisu: %s", e.what());
            response_frame.is_valid = false;
            response_frame.error_msg = e.what();
            emit commandResponseReceived(response_frame);
        }
    };
    // Wysłanie zapytania
    client_->async_send_request(request, response_received_callback);
}