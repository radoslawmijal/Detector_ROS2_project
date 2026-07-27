#include <operator_node/window.hpp>
#include <QtWidgets>

Window::Window(QWidget* parent) : QMainWindow(parent), operator_node_(nullptr), panel_selection_group_(nullptr) {
    // Ustawienia okna - standardowe, z możliwością zmiany rozmiaru
    setWindowTitle("Operator Panel");
    resize(800, 900);

    // Główny widget i layout
    auto *centralWidget = new QWidget(this);
    auto *mainLayout = new QVBoxLayout(centralWidget);
    setCentralWidget(centralWidget);

    // --- Zakładki ---
    auto* tabWidget = new QTabWidget();
    mainLayout->addWidget(tabWidget);

    // =================== Zakładka 1: Panel Operatora ===================
    auto* operatorTab = new QWidget();
    auto* operatorLayout = new QVBoxLayout(operatorTab);
    tabWidget->addTab(operatorTab, "Panel Operatora");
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
    operatorLayout->addWidget(groupsContainer, 1);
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
    operatorLayout->addWidget(panelSelectionBox);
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
    operatorLayout->addWidget(commandWidget);

    // =================== Zakładka 2: Parametry ===================
    auto* paramsTab = new QWidget();
    auto* paramsLayout = new QVBoxLayout(paramsTab);
    tabWidget->addTab(paramsTab, "Parametry");

    // Helper do tworzenia grupy parametrów
    auto createParamsGroup = [&](const QString& title, const QStringList& param_names, std::vector<QSpinBox*>& spinboxes_vec) {
        auto* groupBox = new QGroupBox(title);
        auto* gridLayout = new QGridLayout(groupBox);
        spinboxes_vec.resize(param_names.size());
        for (int i = 0; i < param_names.size(); ++i) {
            auto* label = new QLabel(param_names[i] + ":");
            auto* spinBox = new QSpinBox();
            spinBox->setRange(0, 65535);
            spinBox->setSingleStep(100);
            spinboxes_vec[i] = spinBox;
            gridLayout->addWidget(label, i, 0);
            gridLayout->addWidget(spinBox, i, 1);
        }
        return groupBox;
    };

    QStringList group1_names = {"Załączenie", "Opóźnienie", "Pomiar", "Zwłoka"};
    paramsLayout->addWidget(createParamsGroup("Parametry Grupa 1", group1_names, params_group1_spinboxes_));

    QStringList group2_names = {"Opóźnienie pomiaru", "Odstęp", "Korekta", "Zwłoka"};
    paramsLayout->addWidget(createParamsGroup("Parametry Grupa 2", group2_names, params_group2_spinboxes_));

    paramsLayout->addStretch();

    // Przyciski do zarządzania parametrami
    auto* paramsCommandWidget = new QWidget();
    auto* paramsCommandLayout = new QHBoxLayout(paramsCommandWidget);
    auto* readButton = new QPushButton("Odczytaj");
    auto* writeButton = new QPushButton("Ustaw");
    auto* defaultsButton = new QPushButton("Ustaw domyślne");
    paramsCommandLayout->addStretch();
    paramsCommandLayout->addWidget(readButton);
    paramsCommandLayout->addWidget(writeButton);
    paramsCommandLayout->addWidget(defaultsButton);
    paramsCommandLayout->addStretch();
    paramsLayout->addWidget(paramsCommandWidget);

    // Połączenie przycisków parametrów
    connect(readButton, &QPushButton::clicked, [this]() {
        if (!operator_node_) return;
        int checked_id = panel_selection_group_->checkedId();
        if (checked_id == -1 || checked_id == 255) {
            status_label_->setText("Status: Wybierz pojedynczy panel do odczytu parametrów.");
            return;
        }
        uint8_t address = static_cast<uint8_t>(checked_id);
        operator_node_->sendCommand(0x55, address); // Odczyt grupy 1
        operator_node_->sendCommand(0x75, address); // Odczyt grupy 2
    });

    connect(writeButton, &QPushButton::clicked, [this]() {
        if (!operator_node_) return;
        int checked_id = panel_selection_group_->checkedId();
        if (checked_id == -1) { status_label_->setText("Status: Wybierz panel docelowy."); return; }
        uint8_t address = static_cast<uint8_t>(checked_id);

        std::vector<uint8_t> data1, data2;
        for(QSpinBox* spinbox : params_group1_spinboxes_) { uint16_t val = spinbox->value(); data1.push_back(val & 0xFF); data1.push_back((val >> 8) & 0xFF); }
        operator_node_->sendCommand(0x50, address, data1); // Ustaw grupę 1

        for(QSpinBox* spinbox : params_group2_spinboxes_) { uint16_t val = spinbox->value(); data2.push_back(val & 0xFF); data2.push_back((val >> 8) & 0xFF); }
        operator_node_->sendCommand(0x70, address, data2); // Ustaw grupę 2
    });

    connect(defaultsButton, &QPushButton::clicked, [this]() {
        if (!operator_node_) return;
        int checked_id = panel_selection_group_->checkedId();
        if (checked_id == -1) { status_label_->setText("Status: Wybierz panel docelowy."); return; }
        uint8_t address = static_cast<uint8_t>(checked_id);
        operator_node_->sendCommand(0x4B, address);
    });
    
    // --- Etykieta statusu ---
    status_label_ = new QLabel("Status: Oczekiwanie na komendę...");
    status_label_->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(status_label_);

    // Ustaw styl globalny
    setStyleSheet("QMainWindow { background-color: #222222; } QWidget { color: white; font-size: 15px; }");
}

// Ustawienie węzła ROS
void Window::setRosNode(OperatorNode* operator_node) {
    operator_node_ = operator_node;
}

void Window::onFrameReceived(const detector_interface::msg::Frame& frame) {
    // Ten slot obsługuje teraz tylko dane pomiarowe z topicu
    if (frame.command == 0x57) { // Komenda pomiarowa
        if (frame.adrr < 48 || frame.adrr > 50) return;
        if (frame.data_bytes.size() < 4) return;

        int group_index = frame.adrr - 48;
        int base_panel_index = group_index * 4;

        for (int i = 0; i < 4; ++i) {
            int panel_index = base_panel_index + i;
            if (panel_index >= static_cast<int>(panels_.size()) || panels_[panel_index] == nullptr) continue;

            double value = std::min(static_cast<double>(frame.data_bytes[i]), 2000.0);
            int hue = 120 - static_cast<int>((value / 2000.0) * 120.0);
            QColor color = QColor::fromHsv(hue, 255, 220);
            panels_[panel_index]->setStyleSheet(QString("background-color: %1; border-radius: 5px;").arg(color.name()));
        }
    }
}

void Window::onCommandResponseReceived(const detector_interface::msg::Frame& response_frame) {
    if (!response_frame.is_valid) {
        status_label_->setText(QString("Status: Błąd komendy! %1").arg(response_frame.error_msg.c_str()));
        return;
    }

    uint8_t cmd = response_frame.command;
    QString status_msg;

    if (cmd == 0x55) { // Odczyt parametrów grupy 1
        if (response_frame.data_bytes.size() >= 4) {
            for (size_t i = 0; i < 4 && i < params_group1_spinboxes_.size(); ++i) {
                params_group1_spinboxes_[i]->setValue(response_frame.data_bytes[i]);
            }
            status_msg = QString("Odczytano parametry grupy 1 dla panelu %1.").arg(response_frame.adrr);
        }
    } else if (cmd == 0x75) { // Odczyt parametrów grupy 2
        if (response_frame.data_bytes.size() >= 4) {
            for (size_t i = 0; i < 4 && i < params_group2_spinboxes_.size(); ++i) {
                params_group2_spinboxes_[i]->setValue(response_frame.data_bytes[i]);
            }
            status_msg = QString("Odczytano parametry grupy 2 dla panelu %1.").arg(response_frame.adrr);
        }
    } else if (cmd == 0x50 || cmd == 0x70) {
        status_msg = QString("Ustawiono parametry dla panelu %1.").arg(response_frame.adrr);
    } else if (cmd == 0x4B) {
        status_msg = QString("Ustawiono domyślne parametry dla panelu %1.").arg(response_frame.adrr);
    } else if (cmd == 0x53) {
        status_msg = "Komenda START wysłana pomyślnie.";
    } else if (cmd == 0x48) {
        status_msg = "Komenda STOP wysłana pomyślnie.";
    } else {
        status_msg = QString("Otrzymano odpowiedź dla nieznanej komendy 0x%1.").arg(QString::number(cmd, 16));
    }

    if (!status_msg.isEmpty()) {
        status_label_->setText("Status: " + status_msg);
    }
}