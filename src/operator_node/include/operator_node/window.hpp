/**
 * @file window.hpp
 * @brief Definicja klasy Window, która wizualizuje dane w okienku za pomocą biblioteki Qt. 
 */
#ifndef WINDOW_HPP
#define WINDOW_HPP

#include "detector_interface/msg/frame.hpp"
#include "operator_node/operator_node.hpp"
#include <QMainWindow>
#include <vector>
#include <QMap>
#include <QVector>
#include <QPointF>
#include <QElapsedTimer>

class QFrame;
class QLabel;
class QButtonGroup;
class QSpinBox;
class QSlider;
class QChartView;
class QLineSeries;
class QLineEdit;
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
     * @param parent Wskaźnik na widget nadrzędny, domyślnie nullptr.
     */
    Window(QWidget* parent = nullptr);
    /**
     * @brief Destruktor klasy.
     * Zwalnia zasoby i zapewnia poprawne zamknięcie aplikacji.
     */
    virtual ~Window();

    /**
     * @brief Ustawia wskaźnik na węzeł ROS, umożliwiając komunikację.
     * @param operator_node Wskaźnik na instancję klasy OperatorNode.
     */
    void setRosNode(OperatorNode* operator_node);

public slots:
    /**
     * @brief Slot odbierający dane pomiarowe z węzła ROS.
     * Wywoływany po otrzymaniu nowej ramki z topicu `/detector_data`.
     * Aktualizuje kolory paneli wizualizacyjnych oraz dodaje nowe punkty do wykresu.
     * @param frame Obiekt ramki zawierający dane pomiarowe.
     */
    void onFrameReceived(const detector_interface::msg::Frame& frame);
    /**
     * @brief Slot odbierający odpowiedź z serwisu komend.
     * Aktualizuje interfejs użytkownika na podstawie odpowiedzi, np. wypełnia pola parametrów
     * po ich odczytaniu lub aktualizuje etykietę statusu.
     * @param response_frame Obiekt ramki zawierający odpowiedź z serwisu.
     */
    void onCommandResponseReceived(const detector_interface::msg::Frame& response_frame);

private slots:
    /**
     * @brief Slot obsługujący kliknięcie przycisku nagrywania.
     * Rozpoczyna lub kończy proces zapisu danych z wykresu do pliku CSV.
     * Zmienia tekst przycisku i stan interfejsu w zależności od trybu.
     */
    void onRecordButtonClicked();
    /**
     * @brief Slot obsługujący kliknięcie przycisku przełączania widoczności kanału.
     * Pokazuje lub ukrywa pojedynczą serię danych na wykresie i aktualizuje wygląd przycisku.
     */
    void onChannelToggleButtonClicked();
    /**
     * @brief Slot obsługujący kliknięcie przycisku przełączania widoczności panelu.
     * Pokazuje lub ukrywa wszystkie cztery serie danych powiązane z danym panelem.
     */
    void onPanelToggleButtonClicked();

private:
    /**
     * @brief Oblicza sumę kontrolną dla ramki danych (algorytm zaimplementowany w sterowniku).
     * @param frame_part Wektor bajtów (nagłówek + dane), dla których obliczana jest suma.  
     * @return 16-bitowa suma kontrolna.
     */
    uint16_t calculateChecksum(const std::vector<uint8_t>& frame_part);

    /**
     * @brief Wyświetla bajty ramki w dedykowanych polach GUI.
     * @param frame Wektor bajtów do wyświetlenia.
     * @param widgets Wektor wskaźników na QLineEdit, w których dane zostaną pokazane.
     */
    void displayFrame(const std::vector<uint8_t>& frame, const std::vector<QLineEdit*>& widgets);

private:
    /** @brief Wskaźnik na węzeł ROS2, używany do wysyłania komend i odbierania danych. */
    OperatorNode* operator_node_;
    /** @brief Wektor wskaźników na ramki (QFrame) reprezentujące wizualnie 12 kanałów detektora. */
    std::vector<QFrame*> panels_;
    /** @brief Etykieta na dole okna, wyświetlająca aktualny status aplikacji lub ostatnią operację. */
    QLabel* status_label_;
    /** @brief Grupa przycisków radiowych do wyboru panelu docelowego w zakładce "Panel Operatora". */
    QButtonGroup* panel_selection_group_;
    /** @brief Grupa przycisków radiowych do wyboru panelu docelowego w zakładce "Parametry", zsynchronizowana z `panel_selection_group_`. */
    QButtonGroup* panel_selection_group_params_;
    /** @brief Grupa przycisków radiowych do wyboru panelu docelowego w zakładce "Wykresy", zsynchronizowana z `panel_selection_group_`. */
    QButtonGroup* panel_selection_group_charts_;
    /** @brief Wektor pól (QSpinBox) do wprowadzania wartości dla pierwszej grupy parametrów. */
    std::vector<QSpinBox*> params_group1_spinboxes_;
    /** @brief Wektor pól (QSpinBox) do wprowadzania wartości dla drugiej grupy parametrów. */
    std::vector<QSpinBox*> params_group2_spinboxes_;
    /** @brief Suwak do ustawiania parametru czułości. */
    QSlider* sensitivity_slider_;
    /** @brief Etykieta wyświetlająca aktualną wartość czułości wybraną na suwaku. */
    QLabel* sensitivity_label_;
    /** @brief Widżet wyświetlający wykres z danymi pomiarowymi. */
    QChartView* chart_view_;
    /** @brief Wektor przechowujący 12 serii danych (QLineSeries), po jednej dla każdego kanału na wykresie. */
    std::vector<QLineSeries*> series_;
    /** @brief Licznik czasu (w sekundach) dla osi X wykresu, inkrementowany przy każdym nowym pomiarze. */
    double time_counter_;
    /** @brief Timer do precyzyjnego mierzenia czasu dla osi X wykresu. */
    QElapsedTimer chart_timer_;
    /** @brief Przycisk do rozpoczynania i kończenia zapisu danych z wykresu do pliku. */
    QPushButton* record_button_;
    /** @brief Wektor przycisków do przełączania widoczności pojedynczych kanałów na wykresie. */
    std::vector<QPushButton*> channel_toggle_buttons_;
    /** @brief Wektor przycisków do przełączania widoczności wszystkich kanałów w danym panelu. */
    std::vector<QPushButton*> panel_toggle_buttons_;
    /** @brief Widżety do wyświetlania bajtów wysłanej ramki. */
    std::vector<QLineEdit*> sent_frame_widgets_;
    /** @brief Widżety do wyświetlania bajtów odebranej ramki. */
    std::vector<QLineEdit*> received_frame_widgets_;
    /** @brief Flaga logiczna wskazująca, czy aktualnie trwa nagrywanie danych z wykresu. */
    bool is_recording_;
    /** @brief Kontener przechowujący nagrane punkty danych (czas, wartość) dla każdego kanału przed zapisem do pliku. */
    QMap<int, QVector<QPointF>> recorded_data_;
    /** @brief Przycisk do czyszczenia wszystkich danych z wykresu. */
    QPushButton* clear_button_;
    /** @brief  Przycisk do zerowania wyjść wykrywacza. */
    QPushButton* output_zeroing_;
    /** @brief Przechowuje sumę kontrolną dla parametrów grupy 1, aby zachować ich wzajemną zależność. */
    int group1_params_sum_;
};

#endif // WINDOW_HPP