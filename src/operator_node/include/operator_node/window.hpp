#ifndef WINDOW_HPP
#define WINDOW_HPP

#include "detector_interface/msg/frame.hpp"
#include "operator_node/operator_node.hpp"
#include <QMainWindow>
#include <vector>

class QFrame;
class QLabel;

/**
 * @class Window
 * @brief Klasa dziedzicząca po klasie QMainWindow, obsługuje ona stronę graficzną oraz interakcje z ROS2.
 * Odpowiada za wizualizację danych z topicu /detector_data oraz wysyłanie komend poprzez serwis.
 */
class Window : public QMainWindow {
    Q_OBJECT

public:
    Window(QWidget* parent = nullptr);
    virtual ~Window() = default;

    void setRosNode(OperatorNode* operator_node);

public slots:
    void onFrameReceived(const detector_interface::msg::Frame& frame);
    void onCommandResponseReceived(const QString& status);

private:
    OperatorNode* operator_node_;
    std::vector<QFrame*> panels_;
    QLabel* status_label_;
};

#endif // WINDOW_HPP