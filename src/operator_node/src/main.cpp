#include <operator_node/operator_node.hpp>
#include <operator_node/window.hpp>
#include <QApplication>
#include <QPalette>
#include <QColor>
#include <QStyleFactory>
#include <thread>

int main(int argc, char** argv) {

    // Inicjalizacja ROS2
    rclcpp::init(argc, argv);
 
    // Inicjalizacja Qt
    QApplication app(argc, argv);

    // Ustawienie stylu "Fusion" i ciemnej palety, aby zapewnić spójny wygląd na wszystkich platformach.
    // Zapobiega to problemom z domyślnym motywem systemu (np. białym tłem w kontenerze Docker).
    app.setStyle(QStyleFactory::create("Fusion"));

    QPalette darkPalette;
    // Kolor tła okna, zgodny z oryginalnym stylesheet (#222222)
    darkPalette.setColor(QPalette::Window, QColor(34, 34, 34));
    darkPalette.setColor(QPalette::WindowText, Qt::white);
    // Tło dla pól edycji, list, etc.
    darkPalette.setColor(QPalette::Base, QColor(45, 45, 45));
    darkPalette.setColor(QPalette::AlternateBase, QColor(53, 53, 53));
    darkPalette.setColor(QPalette::ToolTipBase, Qt::white);
    darkPalette.setColor(QPalette::ToolTipText, Qt::black);
    darkPalette.setColor(QPalette::Text, Qt::white);
    darkPalette.setColor(QPalette::Button, QColor(53, 53, 53));
    darkPalette.setColor(QPalette::ButtonText, Qt::white);
    darkPalette.setColor(QPalette::BrightText, Qt::red);
    darkPalette.setColor(QPalette::Link, QColor(42, 130, 218));
    // Kolor podświetlenia zaznaczonego tekstu/elementu
    darkPalette.setColor(QPalette::Highlight, QColor(42, 130, 218));
    darkPalette.setColor(QPalette::HighlightedText, Qt::black);

    // Kolory dla elementów nieaktywnych
    darkPalette.setColor(QPalette::Disabled, QPalette::Text, QColor(127, 127, 127));
    darkPalette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(127, 127, 127));

    app.setPalette(darkPalette);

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