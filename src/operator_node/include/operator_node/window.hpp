#ifndef WINDOW_HPP
#define WINDOW_HPP

#include "detector_interface/msg/frame.hpp"
#include "operator_node/operator_node.hpp"
#include <QMainWindow>
#include <vector>
#include <QMap>
#include <QVector>
#include <QPointF>

class QFrame;
class QLabel;
class QButtonGroup;
class QSpinBox;
class QSlider;
class QChartView;
class QLineSeries;
class QPushButton;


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
    virtual ~Window();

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
     * @brief Funkcja odbierająca odpowiedź z serwisu komend.
     * Aktualizuje interfejs użytkownika na podstawie odpowiedzi, np. wypełnia pola parametrów
     * po ich odczytaniu lub aktualizuje etykietę statusu.
     */
    void onCommandResponseReceived(const detector_interface::msg::Frame& response_frame);

private slots: // Nowy slot do obsługi przycisku nagrywania
    void onRecordButtonClicked();
    void onChannelToggleButtonClicked();
    void onPanelToggleButtonClicked();

private:
    OperatorNode* operator_node_;
    std::vector<QFrame*> panels_;
    QLabel* status_label_;
    QButtonGroup* panel_selection_group_;
    QButtonGroup* panel_selection_group_params_;
    std::vector<QSpinBox*> params_group1_spinboxes_;
    std::vector<QSpinBox*> params_group2_spinboxes_;
    QSlider* sensitivity_slider_;
    QLabel* sensitivity_label_;
    QChartView* chart_view_;
    std::vector<QLineSeries*> series_;
    double time_counter_;
    QPushButton* record_button_; // Jeden przycisk do nagrywania
    std::vector<QPushButton*> channel_toggle_buttons_; // Przyciski do włączania/wyłączania kanałów
    std::vector<QPushButton*> panel_toggle_buttons_;   // Przyciski do włączania/wyłączania całych paneli
    bool is_recording_;
    QMap<int, QVector<QPointF>> recorded_data_;
    QPushButton* clear_button_;
};

#endif // WINDOW_HPP