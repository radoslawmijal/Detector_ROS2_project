/**
 * @file detector_node.hpp
 * @brief Definicja klasy DetectorNode, która jest węzłem ROS2 zarządzającym komunikacją z detektorem.
 */

#ifndef DETECTOR_NODE_HPP
#define DETECTOR_NODE_HPP

#include <rclcpp/rclcpp.hpp>
#include "detector_interface/msg/frame.hpp"
#include "detector_interface/srv/send_command.hpp"
#include "detector_node/detector_driver.hpp"

/**
 * @class DetectorNode
 * @brief Węzeł ROS2 odpowiedzialny za komunikację ze sprzętowym detektorem PWM.
 *
 * Ten węzeł inicjalizuje sterownik `DetectorDriver` do komunikacji niskopoziomowej.
 * Uruchamia serwer serwisu `/detector_command` do odbierania komend od innych węzłów (np. od GUI).
 * W pętli odczytuje dane pomiarowe z detektora i publikuje je na topicu `/detector_data`.
 */
class DetectorNode : public rclcpp::Node {
public:
    /**
     * @brief Konstruktor klasy.
     * Inicjalizuje publisher, serwer serwisu, timer oraz sterownik `DetectorDriver`.
     */
    DetectorNode();
    /**
     * @brief Destruktor klasy.
     * Zapewnia poprawne zamknięcie zasobów.
     */
    ~DetectorNode();

private:
    /**
     * @brief Funkcja zwrotna (callback) dla serwisu `/detector_command`.
     * Wywoływana, gdy klient wyśle żądanie do serwisu. Przekazuje komendę do sterownika i zwraca odpowiedź.
     * @param request Wskaźnik na obiekt żądania serwisu, zawierający komendę do wykonania.
     * @param response Wskaźnik na obiekt odpowiedzi serwisu, który zostanie wypełniony danymi zwrotnymi.
     */
    void handle_command(
        const std::shared_ptr<detector_interface::srv::SendCommand::Request> request,
        std::shared_ptr<detector_interface::srv::SendCommand::Response> response);
    
    /**
     * @brief Funkcja zwrotna (callback) dla timera.
     * Wywoływana cyklicznie. Odczytuje dane pomiarowe z detektora za pomocą sterownika
     * i publikuje je na topicu `/detector_data`.
     */
    void timerCallback();

    /** @brief Publisher do wysyłania danych pomiarowych na topic `/detector_data`. */
    rclcpp::Publisher<detector_interface::msg::Frame>::SharedPtr publisher_;
    /** @brief Timer wywołujący cyklicznie funkcję `timerCallback`. */
    rclcpp::TimerBase::SharedPtr timer_;
    /** @brief Serwer serwisu do odbierania komend na `/detector_command`. */
    rclcpp::Service<detector_interface::srv::SendCommand>::SharedPtr command_service_;
    /** @brief Wskaźnik na obiekt sterownika niskopoziomowego do komunikacji sprzętowej. */
    std::unique_ptr<DetectorDriver> driver_;
};

#endif // DETECTOR_NODE_HPP