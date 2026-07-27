#ifndef WINDOW_HPP
#define WINDOW_HPP

#include "detector_interface/msg/frame.hpp"
#include "operator_node/operator_node.hpp"
#include <QMainWindow>
#include <vector>

class QFrame;
class QLabel;
class QButtonGroup;

/**
 * @class Window
 * @brief Klasa dziedzicząca po klasie QMainWindow, obsługuje ona stronę graficzną oraz interakcje z ROS2.
 * Odpowiada za wizualizację danych z topicu /detector_data oraz wysyłanie komend poprzez serwis.
 */
class Window : public QMainWindow {
    Q_OBJECT

public:
    /**
     * @brief Konstruktor klasy.
     */
    Window(QWidget* parent = nullptr);
    /**
     * @brief Destruktor klasy.
     */
    virtual ~Window() = default;

    /**
     * @brief Funkcja pobierająca węzeł ROS.
     */
    void setRosNode(OperatorNode* operator_node);

public slots:
    /**
     * @brief Funkcja odbierająca sygnał o otrzymaniu ramki.
     * Wylicza ona, który panel oraz kanał należy zmodyfikować. Na podstawie wartości z topicu,
     * zmienia kolor panelu, czerwony - wysoka wartość, zielony - niska.
     */
    void onFrameReceived(const detector_interface::msg::Frame& frame);
    /**
     * @brief Funkcja odbierająca sygnał o otrzymaniu odpowiedzi od serwisu.
     * Ustawia on napis statusu o obecnym stanie panelu, względem komend.
     */
    void onCommandResponseReceived(const QString& status);

private:
    OperatorNode* operator_node_;
    std::vector<QFrame*> panels_;
    QLabel* status_label_;
    QButtonGroup* panel_selection_group_;
};

#endif // WINDOW_HPP