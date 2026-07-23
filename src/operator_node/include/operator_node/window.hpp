#ifndef WINDOW_HPP
#define WINDOW_HPP

#include "detector_interface/msg/frame.hpp"
#include "operator_node/operator_node.hpp"
#include <QMainWindow>

class Window : public QMainWindow {
    Q_OBJECT

public:
    Window(QWidget* parent = nullptr);
    virtual ~Window() = default;

    void setRosNode(OperatorNode* operator_node);

public slots:
    void onFrameReceived(const detector_interface::msg::Frame& frame);

private:
    OperatorNode* operator_node_;
};

#endif // WINDOW_HPP