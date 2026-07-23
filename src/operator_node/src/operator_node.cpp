#include <operator_node/operator_node.hpp>

OperatorNode::OperatorNode() : QObject(), Node("operator_node") {
    auto sensor_qos = rclcpp::QoS(rclcpp::KeepLast(10)).best_effort().durability_volatile();

    subscriber_ = this->create_subscription<detector_interface::msg::Frame>(
        "detector_data",
        sensor_qos,
        std::bind(&OperatorNode::topicCallback, this, std::placeholders::_1));

    client_ = this->create_client<detector_interface::srv::SendCommand>("send_command");
}

OperatorNode::~OperatorNode() {}

void OperatorNode::topicCallback(const detector_interface::msg::Frame::SharedPtr msg) {
    emit frameReceived(*msg);
}

void OperatorNode::sendCommand(const std::string& command) {
    if (!client_->wait_for_service(std::chrono::seconds(1))) {
        RCLCPP_ERROR(this->get_logger(), "Serwis 'send_command' jest niedostępny.");
        return;
    }

    auto request = std::make_shared<detector_interface::srv::SendCommand::Request>();
    request->adrr = 255; // Adres rozgłoszeniowy do wszystkich paneli

    if (command == "start") {
        request->command = 'S'; // 'S' for Start, 83 w ASCII
        RCLCPP_INFO(this->get_logger(), "Wysyłanie komendy START...");
    } else if (command == "stop") {
        request->command = 'H'; // 'H' for Halt, 72 w ASCII
        RCLCPP_INFO(this->get_logger(), "Wysyłanie komendy STOP...");
    } else {
        RCLCPP_WARN(this->get_logger(), "Nieznana komenda: %s", command.c_str());
        return;
    }

    // Te komendy nie wymagają dodatkowych danych
    request->data_bytes = {};

    // Asynchroniczne wysłanie żądania
    using ServiceResponseFuture = rclcpp::Client<detector_interface::srv::SendCommand>::SharedFuture;
    auto response_received_callback = [this](ServiceResponseFuture future) {
        try {
            auto response = future.get();
            if (response->success) {
                emit commandResponseReceived(QString("Sukces: %1").arg(response->message.c_str()));
            } else {
                emit commandResponseReceived(QString("Błąd: %1").arg(response->message.c_str()));
            }
        } catch (const std::exception &e) {
            RCLCPP_ERROR(this->get_logger(), "Wyjątek podczas odbierania odpowiedzi z serwisu: %s", e.what());
        }
    };
    client_->async_send_request(request, response_received_callback);
}