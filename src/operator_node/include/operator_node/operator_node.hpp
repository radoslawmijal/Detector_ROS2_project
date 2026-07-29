/**
 * @file operator_node.hpp
 * @brief Definicja klasy OperatorNode, która odpowiada za wizualizację oraz komunikacje danych.
 */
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
    /**
     * @brief Konstruktor klasy.
     */
    OperatorNode();
    /**
     * @brief Destruktor klasy.
     */
    ~OperatorNode();

public slots:
    /**
     * @brief Slot wysyłający komende na serwis.
     * Mechanizm z biblioteki Qt, umożliwiający łączenie zdarzeń z ich natychmiastową wizualizacją.
     * Funkcja tworząca ramkę oraz następnie wysyłająca na serwis ROS zapytanie i czekająca na odpowiedź, nie blokując wątku.
     */ 
    void sendCommand(const uint16_t command, const uint8_t adrrToSend = 255, const std::vector<uint8_t>& data_bytes = {});

signals:
    /**
     *  @brief Sygnał emitowany po otrzymaniu ramki.
     * Sygnał emitowany po odebraniu nowej ramki danych z topicu /detector_data.
    */ 
    void frameReceived(const detector_interface::msg::Frame& frame);
    /**
     * @brief Sygnał emitowany po otrzymaniu odpowiedzi od serwisu /detector_command.
     * Przekazuje całą ramkę odpowiedzi z serwisu.
     */
    void commandResponseReceived(const detector_interface::msg::Frame& response_frame);

private:
    /**
     * @brief Funkcja wywołująca się dla danych z topicu.
     * Funkcja wykonuje się, po odebraniu nowych danych z topicu /detector_data. 
     */
    void topicCallback(const detector_interface::msg::Frame::SharedPtr msg);

    /**
     * @brief Subscriber na topicu /detector_data.
     * Subskrybuje topic, nadający dane z wykrywacza w formacie Frame.
     */
    rclcpp::Subscription<detector_interface::msg::Frame>::SharedPtr subscriber_;
    /**
     * @brief Klient serwisu /detector_command.
     * Wysyła zapytania i odbiera odpowiedź odnośnie komend przesyłanych do wykrywacza przez serwis.
     */
    rclcpp::Client<detector_interface::srv::SendCommand>::SharedPtr client_;
};

#endif // OPERATOR_NODE_HPP