#include <operator_node/window.hpp>
#include <QtWidgets>

Window::Window(QWidget* parent) : QMainWindow(parent), operator_node_(nullptr), panel_selection_group_(nullptr) {
    // Ustawienia okna - standardowe, z możliwością zmiany rozmiaru
    setWindowTitle("Operator Panel");
    resize(800, 900);

    // Główny widget i layout
    auto *centralWidget = new QWidget(this);
    auto *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    // --- Grupy paneli ---
    // Główny kontener dla grup, używający layoutu horyzontalnego
    auto* groupsContainer = new QWidget();
    auto* groupsLayout = new QHBoxLayout(groupsContainer);
    groupsLayout->setSpacing(15);

    panels_.resize(12);
    // Stwórz 3 grupy, każda zawierająca 4 panele
    for (int group_idx = 0; group_idx < 3; ++group_idx) {
        // Użyj QGroupBox, aby wizualnie oddzielić grupy
        auto* groupBox = new QGroupBox(QString("Panel %1").arg(group_idx + 1));
        groupBox->setStyleSheet("QGroupBox { border: 1px solid gray; border-radius: 5px; margin-top: 1ex; } "
                                "QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top center; padding: 0 3px; }");
        auto* groupLayout = new QHBoxLayout(groupBox);
        groupLayout->setSpacing(5);
        // Ustawienie graficzne paneli
        for (int panel_in_group_idx = 0; panel_in_group_idx < 4; ++panel_in_group_idx) {
            int panel_idx = group_idx * 4 + panel_in_group_idx;
            panels_[panel_idx] = new QFrame();
            panels_[panel_idx]->setFrameShape(QFrame::StyledPanel);
            panels_[panel_idx]->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            panels_[panel_idx]->setMinimumSize(30, 50);
            panels_[panel_idx]->setStyleSheet("background-color: #333; border-radius: 5px;");
            groupLayout->addWidget(panels_[panel_idx]);
        }
        groupsLayout->addWidget(groupBox);
    }

    // Dodaj siatkę do głównego layoutu, z rozciąganiem (stretch factor = 1)
    mainLayout->addWidget(groupsContainer, 1);

    // --- Panel wyboru adresu ---
    auto* panelSelectionBox = new QGroupBox("Wybór panelu docelowego");
    auto* radioLayout = new QHBoxLayout(panelSelectionBox);

    auto* radioPanel1 = new QRadioButton("Panel 1");
    auto* radioPanel2 = new QRadioButton("Panel 2");
    auto* radioPanel3 = new QRadioButton("Panel 3");
    auto* radioAll = new QRadioButton("Wszystkie");

    panel_selection_group_ = new QButtonGroup(this);
    // Mapowanie: Panel 1 -> adr 48, Panel 2 -> adr 49, Panel 3 -> adr 50, Wszystkie -> 255
    panel_selection_group_->addButton(radioPanel1, 48);
    panel_selection_group_->addButton(radioPanel2, 49);
    panel_selection_group_->addButton(radioPanel3, 50);
    panel_selection_group_->addButton(radioAll, 255);
    radioAll->setChecked(true); // Domyślnie zaznaczone "Wszystkie"

    radioLayout->addWidget(radioPanel1);
    radioLayout->addWidget(radioPanel2);
    radioLayout->addWidget(radioPanel3);
    radioLayout->addStretch();
    radioLayout->addWidget(radioAll);
    mainLayout->addWidget(panelSelectionBox);

    // --- Panel z przyciskami komend ---
    auto *commandWidget = new QWidget();
    auto *commandLayout = new QHBoxLayout(commandWidget);

    // Tworzenie przycisków
    auto *startButton = new QPushButton("START");
    auto *stopButton = new QPushButton("STOP");

    // Ustawienie stylu
    QString startButtonStyle = "QPushButton { background-color: #28a745; border: none; padding: 10px 20px; border-radius: 5px; font-weight: bold; } QPushButton:hover { background-color: #218838; }";
    startButton->setStyleSheet(startButtonStyle);
    stopButton->setStyleSheet("QPushButton { background-color: #dc3545; border: none; padding: 10px 20px; border-radius: 5px; font-weight: bold; } QPushButton:hover { background-color: #c82333; }");

    // Połącz przyciski z odpowiednimi funkcjami
    connect(startButton, &QPushButton::clicked, [this]() {
        if (operator_node_) {
            // Pobierz zaznaczony adres. Domyślnie 255, jeśli nic nie jest zaznaczone.
            int checked_id = panel_selection_group_->checkedId();
            uint8_t address = (checked_id != -1) ? static_cast<uint8_t>(checked_id) : 255;
            operator_node_->sendCommand(0x53, address);
        }
    });
    connect(stopButton, &QPushButton::clicked, [this]() {
        if (operator_node_) {
            // Pobierz zaznaczony adres. Domyślnie 255, jeśli nic nie jest zaznaczone.
            int checked_id = panel_selection_group_->checkedId();
            uint8_t address = (checked_id != -1) ? static_cast<uint8_t>(checked_id) : 255;
            operator_node_->sendCommand(0x48, address);
        }
    });

    // Dodaj przyciski do layoutu
    commandLayout->addStretch();
    commandLayout->addWidget(startButton);
    commandLayout->addWidget(stopButton);
    commandLayout->addStretch();
    mainLayout->addWidget(commandWidget);

    // --- Etykieta statusu ---
    status_label_ = new QLabel("Status: Oczekiwanie na komendę...");
    status_label_->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(status_label_);

    // Ustaw główny widget dla okna
    setCentralWidget(centralWidget);

    // Ustaw styl globalny
    setStyleSheet("QMainWindow { background-color: #222222; } QWidget { color: white; font-size: 15px; }");
}

// Ustawienie węzła ROS
void Window::setRosNode(OperatorNode* operator_node) {
    operator_node_ = operator_node;
}

void Window::onFrameReceived(const detector_interface::msg::Frame& frame) {
    // Sprawdź, czy adres panelu jest poprawny (48, 49, lub 50)
    if (frame.adrr < 48 || frame.adrr > 50) {
        return;
    }

    // Sprawdź, czy mamy wystarczająco danych dla 4 segmentów
    if (frame.data_bytes.size() < 4) {
        return;
    }

    // `frame.adrr` to numer grupy paneli (48, 49, lub 50)
    // Mapujemy adres na indeks grupy (0, 1, lub 2)
    int group_index = frame.adrr - 48;
    int base_panel_index = group_index * 4;

    // Aktualizuj 4 panele w tej grupie
    for (int i = 0; i < 4; ++i) {
        int panel_index = base_panel_index + i;

        if (panel_index >= static_cast<int>(panels_.size()) || panels_[panel_index] == nullptr) {
            continue;
        }

        // Pobierz wartość i zamień ją na kolor
        double value = std::min(static_cast<double>(frame.data_bytes[i]), 2000.0);
        int hue = 120 - static_cast<int>((value / 2000.0) * 120.0);
        QColor color = QColor::fromHsv(hue, 255, 220);

        // Ustaw styl (kolor tła) odpowiedniego segmentu
        panels_[panel_index]->setStyleSheet(QString("background-color: %1; border-radius: 5px;").arg(color.name()));
    }
}

// Ustawienie statusu napisu
void Window::onCommandResponseReceived(const QString& status) {
    status_label_->setText(QString("Status: %1").arg(status));
}