#ifndef OPERATOR_NODE_HPP
#define OPERATOR_NODE_HPP

#include "detector_interface/msg/frame.hpp"
#include "detector_interface/srv/move.hpp"
#include <rclcpp/rclcpp.hpp>
#include <QObject>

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

signals:
    // Sygnał emitowany po odebraniu nowej ramki danych z topicu ROS
    void frameReceived(const detector_interface::msg::Frame& frame);

private:
    void topicCallback(const detector_interface::msg::Frame::SharedPtr msg);

    rclcpp::Subscriber<detector_interface::msg::Frame>::SharedPtr subscriber_;
    rclcpp::Client<detector_interface::srv::Move>::SharedPtr client_;
};

#endif // OPERATOR_NODE_HPP