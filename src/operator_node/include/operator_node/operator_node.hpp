#ifndef OPERATOR_NODE_HPP
#define OPERATOR_NODE_HPP

#include <rclcpp/rclcpp.hpp>
#include <QObject>
#include "detector_interface/msg/frame.hpp"
#include "detector_interface/srv/send_command.hpp"

/**
 * @class OperatorNode
 * @brief Klasa do wizualizacji danych oraz wysyłania poleceń przez ros service.
 *        Dziedziczy z QObject, aby móc emitować sygnały Qt.
 */
class OperatorNode : public QObject, public rclcpp::Node {
    Q_OBJECT

public:
    OperatorNode();
    ~OperatorNode();

public slots:
    void sendCommand(const std::string& command);

signals:
    // Sygnał emitowany po odebraniu nowej ramki danych z topicu ROS
    void frameReceived(const detector_interface::msg::Frame& frame);
    // Sygnał emitowany po otrzymaniu odpowiedzi z serwisu komend
    void commandResponseReceived(const QString& status);

private:
    void topicCallback(const detector_interface::msg::Frame::SharedPtr msg);

    rclcpp::Subscription<detector_interface::msg::Frame>::SharedPtr subscriber_;
    rclcpp::Client<detector_interface::srv::SendCommand>::SharedPtr client_;
};

#endif // OPERATOR_NODE_HPP