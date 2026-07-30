#include "detector_node/detector_node.hpp"

DetectorNode::DetectorNode() : Node("detector_node") {
    // Ustawienie parametrow
    this->declare_parameter<std::string>("serial_port", "/dev/ttyUSB0");
    this->declare_parameter<int>("baud_rate", 115200);
    this->declare_parameter<int>("timeout_ms", 2000);
    this->declare_parameter<bool>("use_direction_pin", false);
    this->declare_parameter<std::string>("gpio_chip", "gpiochip0");
    this->declare_parameter<int>("direction_pin_line", 18);

    // Pobranie parametrow
    std::string port = this->get_parameter("serial_port").as_string();
    int baudrate = this->get_parameter("baud_rate").as_int();
    bool use_direction_pin = this->get_parameter("use_direction_pin").as_bool();
    std::string gpio_chip = this->get_parameter("gpio_chip").as_string();
    int direction_pin_line = this->get_parameter("direction_pin_line").as_int();

    // Łączenie się z detektorem
    driver_ = std::make_unique<DetectorDriver>(port, baudrate, use_direction_pin, gpio_chip, direction_pin_line);

    if (!driver_->connect()) {
        RCLCPP_ERROR(this->get_logger(), "Nie można połączyć się z detektorem.");
    } else {
        RCLCPP_INFO(this->get_logger(), "Połączono z detektorem na porcie %s z prędkością %d bps.", port.c_str(), baudrate);

        // Ustawienie profilu QoS dla danych z czujnika
        auto sensor_qos = rclcpp::QoS(rclcpp::KeepLast(10)).best_effort().durability_volatile();

        // Tworzenie publishera
        publisher_ = this->create_publisher<detector_interface::msg::Frame>("detector_data", sensor_qos);

        // Tworzenie serwisu
        command_service_ = this->create_service<detector_interface::srv::SendCommand>(
            "detector_command",
            std::bind(&DetectorNode::handle_command, this, std::placeholders::_1, std::placeholders::_2));
        RCLCPP_INFO(this->get_logger(), "Serwis 'detector_command' jest gotowy.");


        // Tworzenie timera do publikowania danych z częstotliwością 50 Hz
        timer_ = this->create_wall_timer(
            std::chrono::milliseconds(20),
            std::bind(&DetectorNode::timerCallback, this)
        );
    }
}

DetectorNode::~DetectorNode() {
    // Zamknięcie portu
    if(driver_ && driver_->isConnected()) {
        driver_->disconnect();
        RCLCPP_INFO(this->get_logger(), "Rozłączono z detektorem.");
    }
}


// Implementacja funkcji handle_command
void DetectorNode::handle_command(
    const std::shared_ptr<detector_interface::srv::SendCommand::Request> request,
    std::shared_ptr<detector_interface::srv::SendCommand::Response> response)
{
    uint8_t cmd = request->command;
    RCLCPP_INFO(this->get_logger(), "Otrzymano komendę: adr=0x%X, cmd=0x%X", request->adrr, cmd);

    // Komendy START/STOP nie oczekują odpowiedzi z danymi, więc wysyłamy i od razu zwracamy sukces
    if (cmd == 0x53 || cmd == 0x48) { // 0x53 - START, 0x48 - STOP
        driver_->sendCommand(request->adrr, cmd, request->data_bytes);
        response->frame.is_valid = true;
        response->frame.adrr = request->adrr;
        response->frame.command = cmd;
        if (cmd == 0x53) RCLCPP_INFO(this->get_logger(), "Komenda START wysłana pomyślnie.");
        else if (cmd == 0x48) RCLCPP_INFO(this->get_logger(), "Komenda STOP wysłana pomyślnie.");
        return;
    } else {
        // Pozostałe komendy oczekują odpowiedzi
        int timeout_ms = this->get_parameter("timeout_ms").as_int();

        DetectorData data = driver_->sendCommandAndWaitForResponse(
            request->adrr,
            cmd,
            request->data_bytes,
            timeout_ms
        );

        // Wypełnianie odpowiedzi
        response->frame.is_valid = data.is_valid;
        if (data.is_valid) {
            response->frame.adrr = data.adrr;
            response->frame.command = data.command;
            response->frame.data_bytes = data.data_bytes;
            RCLCPP_INFO(this->get_logger(), "Komenda wykonana pomyślnie, otrzymano odpowiedź.");
        } else {
            response->frame.error_msg = data.error_msg;
            RCLCPP_ERROR(this->get_logger(), "Błąd wykonania komendy: %s", data.error_msg.c_str());
        }
    }
}

// Implementacja funkcji timerCallback
void DetectorNode::timerCallback() {
    auto start_time = std::chrono::steady_clock::now();

    // Przetwarzaj dane w pętli, aby opróżnić bufor i zniwelować opóźnienia
    while (true) {
        DetectorData data = driver_->readData();

        if (!data.is_valid) {
            // Jeśli ramka jest nieprawidłowa, może to oznaczać brak danych w buforze.
            // Przerywamy pętlę, aby nie obciążać CPU.
            break;
        }

        auto message = detector_interface::msg::Frame();
        message.is_valid = data.is_valid;
        message.adrr = data.adrr;
        message.command = data.command;
        message.data_bytes = data.data_bytes;
        publisher_->publish(message);
    }

    auto end_time = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time).count();

    if (duration > 20000) { // Jeśli trwało to dłużej niż 20ms
        RCLCPP_WARN(this->get_logger(), "Pętla timerCallback trwała zbyt długo: %ld us", duration);
    }
}