#include <operator_node/operator_node.hpp>
#include <operator_node/window.hpp>
#include <QApplication>
#include <thread>


int main(int argc, char** argv) {

    // Inicjalizacja ROS2
    rclcpp::init(argc, argv);

    // Inicjalizacja Qt
    QApplication app(argc, argv);

    // Rejestrowanie typ Frame
    qRegisterMetaType<detector_interface::msg::Frame>("detector_interface::msg::Frame");

    // Uruchomienie OperatorNode
    auto node = std::make_shared<OperatorNode>();

    // Tworzenie okna aplikacji
    Window window;
    window.setRosNode(node.get());

    // Połącz sygnały
    QObject::connect(node.get(), &OperatorNode::frameReceived,
                     &window, &Window::onFrameReceived, Qt::QueuedConnection);
    QObject::connect(node.get(), &OperatorNode::commandResponseReceived,
                     &window, &Window::onCommandResponseReceived, Qt::QueuedConnection);

    // Uruchom ROS w osobnym wątku
    std::thread ros_thread([&node]() {
        rclcpp::spin(node);
    });

    // Pokaż GUI
    window.show();
    int result = app.exec();

    // Zakończ ROS
    rclcpp::shutdown();
    // Poczekaj na zakończenie wątku ROS
    ros_thread.join();

    return result;
}