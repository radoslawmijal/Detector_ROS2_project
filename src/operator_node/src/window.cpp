#include <operator_node/window.hpp>
#include <QtWidgets>
#include <QFileDialog>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QtCharts/QLegend>

Window::Window(QWidget* parent)
    : QMainWindow(parent), operator_node_(nullptr), panel_selection_group_(nullptr),
      panel_selection_group_params_(nullptr), panel_selection_group_charts_(nullptr),
      sensitivity_slider_(nullptr), sensitivity_label_(nullptr),
      chart_view_(nullptr), time_counter_(0.0), group1_params_sum_(0),
      record_button_(nullptr),
      channel_toggle_buttons_(12, nullptr), panel_toggle_buttons_(3, nullptr), is_recording_(false), clear_button_(nullptr),
      output_zeroing_(nullptr)
{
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
            
            // Wyświetl wysyłaną ramkę
            std::vector<uint8_t> frame_part = {0x3A, address, (uint8_t)0x53};
            uint16_t crc = calculateChecksum(frame_part);
            std::vector<uint8_t> full_frame = frame_part;
            full_frame.push_back(crc & 0xFF);
            full_frame.push_back((crc >> 8) & 0xFF);
            displayFrame(full_frame, sent_frame_widgets_);
            displayFrame({}, received_frame_widgets_);

            operator_node_->sendCommand(0x53, address);
        }
    });
    connect(stopButton, &QPushButton::clicked, [this]() {
        if (operator_node_) {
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

    // Skopiowany panel wyboru adresu
    auto* panelSelectionBoxParams = new QGroupBox("Wybór panelu docelowego");
    auto* radioLayoutParams = new QHBoxLayout(panelSelectionBoxParams);
    auto* radioPanel1Params = new QRadioButton("Panel 1");
    auto* radioPanel2Params = new QRadioButton("Panel 2");
    auto* radioPanel3Params = new QRadioButton("Panel 3");
    auto* radioAllParams = new QRadioButton("Wszystkie");

    panel_selection_group_params_ = new QButtonGroup(this);
    panel_selection_group_params_->addButton(radioPanel1Params, 48);
    panel_selection_group_params_->addButton(radioPanel2Params, 49);
    panel_selection_group_params_->addButton(radioPanel3Params, 50);
    panel_selection_group_params_->addButton(radioAllParams, 255);
    radioAllParams->setChecked(true);

    radioLayoutParams->addWidget(radioPanel1Params);
    radioLayoutParams->addWidget(radioPanel2Params);
    radioLayoutParams->addWidget(radioPanel3Params);
    radioLayoutParams->addStretch();
    radioLayoutParams->addWidget(radioAllParams);
    paramsLayout->addWidget(panelSelectionBoxParams);

    // Synchronizacja grup przycisków radio
    connect(panel_selection_group_, QOverload<int, bool>::of(&QButtonGroup::idToggled), this, [this](int id, bool checked) {
        if (checked) {
            QSignalBlocker blocker(panel_selection_group_params_);
            if (panel_selection_group_params_->button(id))
                panel_selection_group_params_->button(id)->setChecked(true);
        }
        // Synchronizacja z nową grupą dla wykresów
        if (panel_selection_group_charts_ && panel_selection_group_charts_->button(id)) panel_selection_group_charts_->button(id)->setChecked(true);
    });
    connect(panel_selection_group_params_, QOverload<int, bool>::of(&QButtonGroup::idToggled), this, [this](int id, bool checked) {
        if (checked) {
            QSignalBlocker blocker(panel_selection_group_);
            if (panel_selection_group_->button(id))
                panel_selection_group_->button(id)->setChecked(true);
        }
        // Synchronizacja z nową grupą dla wykresów
        if (panel_selection_group_charts_ && panel_selection_group_charts_->button(id)) panel_selection_group_charts_->button(id)->setChecked(true);
    });
    // Helper do tworzenia grupy parametrów
    auto createParamsGroup = [&](const QString& title, const QStringList& param_names, std::vector<QSpinBox*>& spinboxes_vec) {
        auto* groupBox = new QGroupBox(title);
        auto* gridLayout = new QGridLayout(groupBox);
        spinboxes_vec.resize(param_names.size());
        for (int i = 0; i < param_names.size(); ++i) {
            auto* label = new QLabel(param_names[i] + ":");
            auto* spinBox = new QSpinBox();
            spinBox->setRange(0, 65535);
            spinBox->setSingleStep(1);
            spinboxes_vec[i] = spinBox;
            gridLayout->addWidget(label, i, 0);
            gridLayout->addWidget(spinBox, i, 1);
        }
        return groupBox;
    };

    QStringList group1_names = {"Załączenie", "Opóźnienie", "Pomiar", "Zwłoka"};
    paramsLayout->addWidget(createParamsGroup("Parametry Grupa 1", group1_names, params_group1_spinboxes_));

    // Ustawienie domyślnych wartości i logiki dla grupy 1
    if (params_group1_spinboxes_.size() == 4) {
        params_group1_spinboxes_[0]->setValue(50);
        params_group1_spinboxes_[1]->setValue(5);
        params_group1_spinboxes_[2]->setValue(20);
        params_group1_spinboxes_[3]->setValue(300);

        // Inicjalizacja sumy kontrolnej
        group1_params_sum_ = 50 + 5 + 20 + 300;

        auto p1 = params_group1_spinboxes_[0];
        auto p2 = params_group1_spinboxes_[1];
        auto p3 = params_group1_spinboxes_[2];
        auto p4 = params_group1_spinboxes_[3];

        // Gdy zmienia się jeden z pierwszych 3 parametrów, aktualizuj czwarty, aby suma była stała
        auto update_p4_on_dependency_change = [this, p1, p2, p3, p4]() {
            int new_p4_value = group1_params_sum_ - (p1->value() + p2->value() + p3->value());
            p4->setValue(new_p4_value);
        };

        connect(p1, QOverload<int>::of(&QSpinBox::valueChanged), this, update_p4_on_dependency_change);
        connect(p2, QOverload<int>::of(&QSpinBox::valueChanged), this, update_p4_on_dependency_change);
        connect(p3, QOverload<int>::of(&QSpinBox::valueChanged), this, update_p4_on_dependency_change);

        // Gdy czwarty parametr jest zmieniany (przez użytkownika lub programowo), zaktualizuj sumę
        connect(p4, QOverload<int>::of(&QSpinBox::valueChanged), this, [this, p1, p2, p3, p4]() {
            group1_params_sum_ = p1->value() + p2->value() + p3->value() + p4->value();
        });
    }

    QStringList group2_names = {"Opóźnienie pomiaru", "Odstęp", "Korekta", "Zwłoka"};
    paramsLayout->addWidget(createParamsGroup("Parametry Grupa 2", group2_names, params_group2_spinboxes_));

    // Ustawienie domyślnych wartości i zablokowanie ostatniego parametru dla grupy 2
    if (params_group2_spinboxes_.size() == 4) {
        params_group2_spinboxes_[0]->setValue(5);
        params_group2_spinboxes_[1]->setValue(5);
        params_group2_spinboxes_[2]->setValue(1);
        params_group2_spinboxes_[3]->setValue(1);
    }

    // Sekcja Czułości
    auto* sensitivityGroup = new QGroupBox("Czułość");
    auto* sensitivityLayout = new QHBoxLayout(sensitivityGroup);
    sensitivity_slider_ = new QSlider(Qt::Horizontal);
    sensitivity_slider_->setRange(0, 5); // 6 kroków (0-5)
    sensitivity_slider_->setSingleStep(1);
    sensitivity_slider_->setPageStep(1);
    sensitivity_slider_->setTickPosition(QSlider::TicksBelow);
    sensitivity_slider_->setTickInterval(1);
    sensitivity_slider_->setValue(3); // Domyślnie 60%
    sensitivity_label_ = new QLabel("60 %");
    sensitivity_label_->setMinimumWidth(45);
    connect(sensitivity_slider_, &QSlider::valueChanged, this, [this](int value){
        // Mapowanie wartości suwaka (0-5) na procenty (0-100)
        sensitivity_label_->setText(QString("%1 %").arg(value * 20));
    });
    auto* setSensitivityButton = new QPushButton("Ustaw");
    sensitivityLayout->addWidget(sensitivity_slider_);
    sensitivityLayout->addWidget(sensitivity_label_);
    sensitivityLayout->addWidget(setSensitivityButton);
    paramsLayout->addWidget(sensitivityGroup);
 
    connect(setSensitivityButton, &QPushButton::clicked, [this](){
        if (!operator_node_) return;
        int checked_id = panel_selection_group_->checkedId();
        if (checked_id == -1) { status_label_->setText("Status: Wybierz panel docelowy."); return; }
        uint8_t address = static_cast<uint8_t>(checked_id);
 
        int slider_value = sensitivity_slider_->value(); // Wartość 0-5
        
        // Mapowanie indeksu suwaka na 1-bajtowy payload
        const std::vector<uint8_t> sensitivity_values = {
            0xFF, // 0%
            0xCC, // 20%
            0x99, // 40%
            0x66, // 60%
            0x33, // 80%
            0x00  // 100%
        };
        
        if (slider_value < 0 || slider_value >= static_cast<int>(sensitivity_values.size())) return;
 
        std::vector<uint8_t> data_sens = {sensitivity_values[slider_value]};
 
        std::vector<uint8_t> frame_part = {0x3A, address, (uint8_t)0x47};
        frame_part.insert(frame_part.end(), data_sens.begin(), data_sens.end());
        uint16_t crc = calculateChecksum(frame_part);
        std::vector<uint8_t> full_frame = frame_part;
        full_frame.push_back(crc & 0xFF);
        full_frame.push_back((crc >> 8) & 0xFF);
        displayFrame(full_frame, sent_frame_widgets_);
        displayFrame({}, received_frame_widgets_);
 
        operator_node_->sendCommand(0x47, address, data_sens);
    });

    paramsLayout->addStretch();

    // Przyciski do zarządzania parametrami
    auto* paramsCommandWidget = new QWidget();
    auto* paramsCommandLayout = new QHBoxLayout(paramsCommandWidget);
    auto* readGroup1Button = new QPushButton("Odczytaj Gr. 1");
    auto* readGroup2Button = new QPushButton("Odczytaj Gr. 2");
    auto* writeGroup1Button = new QPushButton("Ustaw Gr. 1");
    auto* writeGroup2Button = new QPushButton("Ustaw Gr. 2");
    auto* defaultsButton = new QPushButton("Ustaw domyślne");
    auto* saveButton = new QPushButton("Zapisz do pliku");
    auto* loadButton = new QPushButton("Wczytaj z pliku");
    paramsCommandLayout->addStretch();
    paramsCommandLayout->addWidget(readGroup1Button);
    paramsCommandLayout->addWidget(readGroup2Button);
    paramsCommandLayout->addWidget(writeGroup1Button);
    paramsCommandLayout->addWidget(writeGroup2Button);
    paramsCommandLayout->addWidget(defaultsButton);
    paramsCommandLayout->addStretch();
    paramsCommandLayout->addWidget(loadButton);
    paramsCommandLayout->addWidget(saveButton);
    paramsLayout->addWidget(paramsCommandWidget);

    // --- Wizualizacja Ramek ---
    auto* frameVizGroup = new QGroupBox("Wizualizacja Ramek Komend");
    auto* frameVizLayout = new QGridLayout(frameVizGroup);
    frameVizLayout->setSpacing(5);

    // Nagłówki ramki
    frameVizLayout->addWidget(new QLabel("<b>Start</b>"), 0, 1, Qt::AlignCenter);
    frameVizLayout->addWidget(new QLabel("<b>Adr</b>"), 0, 2, Qt::AlignCenter);
    frameVizLayout->addWidget(new QLabel("<b>Cmd</b>"), 0, 3, Qt::AlignCenter);
    auto* dataLabel = new QLabel("<b>Dane (do 8 bajtów)</b>");
    dataLabel->setAlignment(Qt::AlignCenter);
    frameVizLayout->addWidget(dataLabel, 0, 4, 1, 8, Qt::AlignCenter);
    auto* crcLabel = new QLabel("<b>CRC (2 bajty)</b>");
    crcLabel->setAlignment(Qt::AlignCenter);
    frameVizLayout->addWidget(crcLabel, 0, 12, 1, 2, Qt::AlignCenter);

    // Tworzenie miejsc na bajty
    auto createFrameWidgets = [&](std::vector<QLineEdit*>& widgets_vec) {
        widgets_vec.resize(13);
        for(int i = 0; i < 13; ++i) {
            widgets_vec[i] = new QLineEdit("--");
            widgets_vec[i]->setReadOnly(true);
            widgets_vec[i]->setFixedSize(35, 25);
            widgets_vec[i]->setAlignment(Qt::AlignCenter);
            widgets_vec[i]->setStyleSheet("background-color: #3a3a3a; border: 1px solid #555; font-family: 'monospace';");
        }
    };

    // Paski na bajty
    createFrameWidgets(sent_frame_widgets_);
    createFrameWidgets(received_frame_widgets_);

    // Wysłana ramka
    frameVizLayout->addWidget(new QLabel("Wysłana:"), 1, 0, Qt::AlignRight);
    for(int i = 0; i < 13; ++i) {
        frameVizLayout->addWidget(sent_frame_widgets_[i], 1, i + 1);
    }

    // Odebrana ramka
    frameVizLayout->addWidget(new QLabel("Odebrana:"), 2, 0, Qt::AlignRight);
    for(int i = 0; i < 13; ++i) {
        frameVizLayout->addWidget(received_frame_widgets_[i], 2, i + 1);
    }
    paramsLayout->addWidget(frameVizGroup);


    // Połączenie przycisków parametrów
    connect(readGroup1Button, &QPushButton::clicked, [this]() {
        if (!operator_node_) return;
        int checked_id = panel_selection_group_->checkedId();
        if (checked_id == -1) {
            status_label_->setText("Status: Wybierz panel docelowy do odczytu parametrów.");
            return;
        }
        uint8_t address = static_cast<uint8_t>(checked_id);
        std::vector<uint8_t> data(8, 0x30); // 8 bajtów '0' jako placeholder

        // Wyświetl wysyłaną ramkę
        std::vector<uint8_t> frame_part = {0x3A, address, (uint8_t)0x55};
        frame_part.insert(frame_part.end(), data.begin(), data.end());
        uint16_t crc = calculateChecksum(frame_part);
        std::vector<uint8_t> full_frame = frame_part;
        full_frame.push_back(crc & 0xFF);
        full_frame.push_back((crc >> 8) & 0xFF);
        displayFrame(full_frame, sent_frame_widgets_);
        displayFrame({}, received_frame_widgets_);

        operator_node_->sendCommand(0x55, address, data); // Odczyt grupy 1
    });

    connect(readGroup2Button, &QPushButton::clicked, [this]() {
        if (!operator_node_) return;
        int checked_id = panel_selection_group_->checkedId();
        if (checked_id == -1) {
            status_label_->setText("Status: Wybierz panel docelowy do odczytu parametrów.");
            return;
        }
        uint8_t address = static_cast<uint8_t>(checked_id);
        std::vector<uint8_t> data(8, 0x30); // 8 bajtów '0' jako placeholder

        // Wyświetl wysyłaną ramkę
        std::vector<uint8_t> frame_part = {0x3A, address, (uint8_t)0x75};
        frame_part.insert(frame_part.end(), data.begin(), data.end());
        uint16_t crc = calculateChecksum(frame_part);
        std::vector<uint8_t> full_frame = frame_part;
        full_frame.push_back(crc & 0xFF);
        full_frame.push_back((crc >> 8) & 0xFF);
        displayFrame(full_frame, sent_frame_widgets_);
        displayFrame({}, received_frame_widgets_);

        operator_node_->sendCommand(0x75, address, data); // Odczyt grupy 2
    });

    connect(writeGroup1Button, &QPushButton::clicked, [this]() {
        if (!operator_node_) return;
        int checked_id = panel_selection_group_->checkedId();
        if (checked_id == -1) { status_label_->setText("Status: Wybierz panel docelowy."); return; }
        uint8_t address = static_cast<uint8_t>(checked_id);

        std::vector<uint8_t> data1;
        for(QSpinBox* spinbox : params_group1_spinboxes_) { uint16_t val = spinbox->value(); data1.push_back(val & 0xFF); data1.push_back((val >> 8) & 0xFF); }

        // Wyświetl i wyślij komendę dla grupy 1
        std::vector<uint8_t> frame_part1 = {0x3A, address, (uint8_t)0x50};
        frame_part1.insert(frame_part1.end(), data1.begin(), data1.end());
        uint16_t crc1 = calculateChecksum(frame_part1);
        std::vector<uint8_t> full_frame1 = frame_part1;
        full_frame1.push_back(crc1 & 0xFF);
        full_frame1.push_back((crc1 >> 8) & 0xFF);
        displayFrame(full_frame1, sent_frame_widgets_);
        displayFrame({}, received_frame_widgets_);
        operator_node_->sendCommand(0x50, address, data1); // Ustaw grupę 1
    });

    connect(writeGroup2Button, &QPushButton::clicked, [this]() {
        if (!operator_node_) return;
        int checked_id = panel_selection_group_->checkedId();
        if (checked_id == -1) { status_label_->setText("Status: Wybierz panel docelowy."); return; }
        uint8_t address = static_cast<uint8_t>(checked_id);

        std::vector<uint8_t> data2;
        for(QSpinBox* spinbox : params_group2_spinboxes_) { uint16_t val = spinbox->value(); data2.push_back(val & 0xFF); data2.push_back((val >> 8) & 0xFF); }
        
        // Wyświetl i wyślij komendę dla grupy 2
        std::vector<uint8_t> frame_part2 = {0x3A, address, (uint8_t)0x70};
        frame_part2.insert(frame_part2.end(), data2.begin(), data2.end());
        uint16_t crc2 = calculateChecksum(frame_part2);
        std::vector<uint8_t> full_frame2 = frame_part2;
        full_frame2.push_back(crc2 & 0xFF);
        full_frame2.push_back((crc2 >> 8) & 0xFF);
        displayFrame(full_frame2, sent_frame_widgets_);
        displayFrame({}, received_frame_widgets_);
        operator_node_->sendCommand(0x70, address, data2); // Ustaw grupę 2
    });

    connect(defaultsButton, &QPushButton::clicked, [this]() {
        if (!operator_node_) return;
        int checked_id = panel_selection_group_->checkedId();
        if (checked_id == -1) { status_label_->setText("Status: Wybierz panel docelowy."); return; }
        uint8_t address = static_cast<uint8_t>(checked_id);
        
        std::vector<uint8_t> data(8, 0x30); // 8 bajtów '0' jako placeholder
        // Wyświetl wysyłaną ramkę
        std::vector<uint8_t> frame_part = {0x3A, address, (uint8_t)0x4B};
        frame_part.insert(frame_part.end(), data.begin(), data.end());
        uint16_t crc = calculateChecksum(frame_part);
        std::vector<uint8_t> full_frame = frame_part;
        full_frame.push_back(crc & 0xFF);
        full_frame.push_back((crc >> 8) & 0xFF);
        displayFrame(full_frame, sent_frame_widgets_);
        displayFrame({}, received_frame_widgets_);
        operator_node_->sendCommand(0x4B, address, data);
    });

    connect(saveButton, &QPushButton::clicked, [this]() {
        QString fileName = QFileDialog::getSaveFileName(this, "Zapisz parametry", "", "Pliki JSON (*.json);;Wszystkie pliki (*)");
        if (fileName.isEmpty()) return;

        QJsonObject params;
        QJsonArray group1, group2;
        for (QSpinBox* spinbox : params_group1_spinboxes_) { group1.append(spinbox->value()); }
        for (QSpinBox* spinbox : params_group2_spinboxes_) { group2.append(spinbox->value()); }
        params["grupa1"] = group1;
        params["grupa2"] = group2;
        // Zapisz bezpośrednio indeks suwaka (0-5)
        params["czulosc"] = sensitivity_slider_->value();

        QJsonDocument saveDoc(params);
        QFile saveFile(fileName);
        if (!saveFile.open(QIODevice::WriteOnly)) {
            status_label_->setText("Status: Nie można zapisać pliku.");
            return;
        }
        saveFile.write(saveDoc.toJson());
        saveFile.close();
        status_label_->setText("Status: Parametry zapisano do pliku.");
    });

    connect(loadButton, &QPushButton::clicked, [this]() {
        QString fileName = QFileDialog::getOpenFileName(this, "Wczytaj parametry", "", "Pliki JSON (*.json);;Wszystkie pliki (*)");
        if (fileName.isEmpty()) return;

        QFile loadFile(fileName);
        if (!loadFile.open(QIODevice::ReadOnly)) {
            status_label_->setText("Status: Nie można otworzyć pliku.");
            return;
        }

        QByteArray saveData = loadFile.readAll();
        QJsonDocument loadDoc(QJsonDocument::fromJson(saveData));
        QJsonObject params = loadDoc.object();

        if (params.contains("grupa1") && params["grupa1"].isArray()) {
            QJsonArray group1 = params["grupa1"].toArray();
            for (int i = 0; i < group1.size() && i < static_cast<int>(params_group1_spinboxes_.size()); ++i) {
                params_group1_spinboxes_[i]->setValue(group1[i].toInt());
            }
        }
        if (params.contains("grupa2") && params["grupa2"].isArray()) {
            QJsonArray group2 = params["grupa2"].toArray();
            for (int i = 0; i < group2.size() && i < static_cast<int>(params_group2_spinboxes_.size()); ++i) {
                params_group2_spinboxes_[i]->setValue(group2[i].toInt());
            }
        }
        if (params.contains("czulosc") && params["czulosc"].isDouble()) {
            // Wczytaj bezpośrednio indeks suwaka (0-5)
            sensitivity_slider_->setValue(params["czulosc"].toInt());
        }
        status_label_->setText("Status: Parametry wczytano z pliku.");
    });
    
    // =================== Zakładka 3: Wykres ===================
    auto* chartsTab = new QWidget();
    auto* chartsLayout = new QVBoxLayout(chartsTab);
    tabWidget->addTab(chartsTab, "Wykres");

    // Skopiowany panel wyboru adresu dla zakładki wykresów
    auto* panelSelectionBoxCharts = new QGroupBox("Wybór panelu docelowego");
    auto* radioLayoutCharts = new QHBoxLayout(panelSelectionBoxCharts);
    auto* radioPanel1Charts = new QRadioButton("Panel 1");
    auto* radioPanel2Charts = new QRadioButton("Panel 2");
    auto* radioPanel3Charts = new QRadioButton("Panel 3");
    auto* radioAllCharts = new QRadioButton("Wszystkie");

    panel_selection_group_charts_ = new QButtonGroup(this);
    panel_selection_group_charts_->addButton(radioPanel1Charts, 48);
    panel_selection_group_charts_->addButton(radioPanel2Charts, 49);
    panel_selection_group_charts_->addButton(radioPanel3Charts, 50);
    panel_selection_group_charts_->addButton(radioAllCharts, 255);
    radioAllCharts->setChecked(true);

    radioLayoutCharts->addWidget(radioPanel1Charts);
    radioLayoutCharts->addWidget(radioPanel2Charts);
    radioLayoutCharts->addWidget(radioPanel3Charts);
    radioLayoutCharts->addStretch();
    radioLayoutCharts->addWidget(radioAllCharts);
    chartsLayout->addWidget(panelSelectionBoxCharts);

    // Synchronizacja nowej grupy z pozostałymi
    connect(panel_selection_group_charts_, QOverload<int, bool>::of(&QButtonGroup::idToggled), this, [this](int id, bool checked) {
        if (checked) {
            QSignalBlocker blocker(panel_selection_group_);
            if (panel_selection_group_->button(id)) panel_selection_group_->button(id)->setChecked(true);
            QSignalBlocker blocker2(panel_selection_group_params_);
            if (panel_selection_group_params_->button(id)) panel_selection_group_params_->button(id)->setChecked(true);
        }
    });

    // Utworzenie wykresu
    auto* chart = new QChart();
    chart->setTitle("Pomiary w czasie rzeczywistym");
    chart->setTheme(QChart::ChartThemeDark);
    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignBottom);

    // Oś X (czas)
    auto* axisX = new QValueAxis();
    axisX->setTitleText("Czas (s)");
    axisX->setLabelFormat("%.1f");
    axisX->setRange(0, 5);
    chart->addAxis(axisX, Qt::AlignBottom);

    // Oś Y (wartość)
    auto* axisY = new QValueAxis();
    axisY->setTitleText("Wartość");
    axisY->setRange(0, 4095);
    chart->addAxis(axisY, Qt::AlignLeft);

    // Utworzenie serii danych (12 kanałów)
    series_.resize(12);
    QList<QColor> colors = {
    Qt::red, Qt::darkRed, Qt::magenta, Qt::darkMagenta,
    Qt::yellow, Qt::darkYellow, Qt::green, Qt::darkGreen,
    Qt::cyan, Qt::darkCyan, Qt::blue, Qt::darkBlue};
    
    for (int i = 0; i < 12; ++i) {
        series_[i] = new QLineSeries();
        int panel_num = (i / 4) + 1;
        int channel_num = (i % 4) + 1;
        series_[i]->setName(QString("P%1 K%2").arg(panel_num).arg(channel_num));
        QPen pen(colors[i]);
        pen.setWidth(2);
        series_[i]->setPen(pen);
        chart->addSeries(series_[i]);
        series_[i]->attachAxis(axisX);
        series_[i]->attachAxis(axisY);
    }

    // Utworzenie widoku wykresu
    chart_view_ = new QChartView(chart);
    chart_view_->setRenderHint(QPainter::Antialiasing);
    chartsLayout->addWidget(chart_view_);

    // --- Panel sterowania widocznością kanałów i paneli ---
    auto* visibilityControlGroup = new QGroupBox("Widoczność kanałów i paneli");
    auto* visibilityLayout = new QGridLayout(visibilityControlGroup);

    // Nagłówki kolumn
    visibilityLayout->addWidget(new QLabel("Panel"), 0, 0, Qt::AlignCenter);
    visibilityLayout->addWidget(new QLabel("Kanał 1"), 0, 1, Qt::AlignCenter);
    visibilityLayout->addWidget(new QLabel("Kanał 2"), 0, 2, Qt::AlignCenter);
    visibilityLayout->addWidget(new QLabel("Kanał 3"), 0, 3, Qt::AlignCenter);
    visibilityLayout->addWidget(new QLabel("Kanał 4"), 0, 4, Qt::AlignCenter);

    // Przyciski dla każdego panelu i kanału
    for (int panel_idx = 0; panel_idx < 3; ++panel_idx) {
        // Przycisk dla całego panelu
        panel_toggle_buttons_[panel_idx] = new QPushButton(QString("Panel %1 ON").arg(panel_idx + 1));
        // Używamy QObject::setProperty do przechowywania indeksu panelu
        panel_toggle_buttons_[panel_idx]->setProperty("panel_index", panel_idx);
        panel_toggle_buttons_[panel_idx]->setStyleSheet("background-color: #28a745;"); // Zielony - ON
        connect(panel_toggle_buttons_[panel_idx], &QPushButton::clicked, this, &Window::onPanelToggleButtonClicked);
        visibilityLayout->addWidget(panel_toggle_buttons_[panel_idx], panel_idx + 1, 0);

        for (int channel_in_panel_idx = 0; channel_in_panel_idx < 4; ++channel_in_panel_idx) {
            int series_idx = panel_idx * 4 + channel_in_panel_idx;
            channel_toggle_buttons_[series_idx] = new QPushButton(QString("K%1 ON").arg(channel_in_panel_idx + 1));
            // Używamy QObject::setProperty do przechowywania indeksu serii
            channel_toggle_buttons_[series_idx]->setProperty("series_index", series_idx);
            channel_toggle_buttons_[series_idx]->setStyleSheet("background-color: #28a745;"); // Zielony - ON
            connect(channel_toggle_buttons_[series_idx], &QPushButton::clicked, this, &Window::onChannelToggleButtonClicked);
            visibilityLayout->addWidget(channel_toggle_buttons_[series_idx], panel_idx + 1, channel_in_panel_idx + 1);
        }
    }
    chartsLayout->addWidget(visibilityControlGroup);

    // --- Panel sterowania wykresem (zapis i czyszczenie) ---
    auto* recordControlWidget = new QWidget();
    auto* recordControlLayout = new QHBoxLayout(recordControlWidget);
    
    record_button_ = new QPushButton("Rozpocznij zapis");
    clear_button_ = new QPushButton("Wyczyść wykres");
    clear_button_->setEnabled(false); // Domyślnie wyłączony
    output_zeroing_ = new QPushButton("Zeruj wyjścia");

    recordControlLayout->addStretch();
    recordControlLayout->addWidget(record_button_);
    recordControlLayout->addWidget(clear_button_);
    recordControlLayout->addWidget(output_zeroing_);
    recordControlLayout->addStretch();
    chartsLayout->addWidget(recordControlWidget);

    connect(record_button_, &QPushButton::clicked, this, &Window::onRecordButtonClicked);

    // Połączenie przycisku czyszczenia wykresu
    connect(clear_button_, &QPushButton::clicked, [this]() {
        for (int i = 0; i < 12; ++i) {
            series_[i]->clear();
        }
        time_counter_ = 0.0;
        chart_timer_.restart(); // Zrestartuj timer

        // Reset osi X i Y do wartości domyślnej
        if (chart_view_) {
            auto* axisY = static_cast<QValueAxis*>(chart_view_->chart()->axes(Qt::Vertical).first());
            axisY->setRange(0, 4095);
            auto* axisX = static_cast<QValueAxis*>(chart_view_->chart()->axes(Qt::Horizontal).first());
            axisX->setRange(0, 5.0);
        }

        clear_button_->setEnabled(false); // Wyłącz przycisk po wyczyszczeniu
    });

    connect(output_zeroing_, &QPushButton::clicked, [this]() {
        if (!operator_node_) return;
        // Wyślij komendę zerowania
        status_label_->setText("Status: Wysyłanie komendy zerowania wyjść...");
        int checked_id = panel_selection_group_charts_->checkedId(); // Użyj nowej grupy dla wykresów
        uint8_t address = (checked_id != -1) ? static_cast<uint8_t>(checked_id) : 255;
        output_zeroing_->setEnabled(false);
        operator_node_->sendCommand(0x43, address);
    });

    // =================== Zakładka 4: Notatki ===================
    auto* notesTab = new QWidget();
    auto* notesLayout = new QVBoxLayout(notesTab);
    tabWidget->addTab(notesTab, "Notatki");

    // Miejsce na tekst
    auto* notesTextEdit = new QTextEdit();
    notesTextEdit->setPlaceholderText("Wpisz swoje uwagi lub komentarze dotyczące zapisu danych...");
    notesLayout->addWidget(notesTextEdit);

    // Deklaracja guzików
    auto* notesButtonsWidget = new QWidget();
    auto* notesButtonsLayout = new QHBoxLayout(notesButtonsWidget);
    auto* saveNotesButton = new QPushButton("Zapisz uwagi do pliku .txt");
    auto* clearNotesButton = new QPushButton("Wyczyść pole");

    // Przypisanie layoutów
    notesButtonsLayout->addStretch();
    notesButtonsLayout->addWidget(saveNotesButton);
    notesButtonsLayout->addWidget(clearNotesButton);
    notesButtonsLayout->addStretch();
    notesLayout->addWidget(notesButtonsWidget);

    // Połączenie przycisków
    connect(saveNotesButton, &QPushButton::clicked, [this, notesTextEdit]() {
        QString fileName = QFileDialog::getSaveFileName(this, "Zapisz uwagi", "", "Pliki tekstowe (*.txt);;Wszystkie pliki (*)");
        if (fileName.isEmpty()) { status_label_->setText("Status: Zapis uwag anulowany."); return; }
        QFile file(fileName);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) { status_label_->setText("Status: Błąd! Nie można otworzyć pliku do zapisu uwag."); return; }
        QTextStream out(&file);
        out << notesTextEdit->toPlainText();
        file.close();
        status_label_->setText(QString("Status: Uwagi zapisano pomyślnie do pliku %1.").arg(QFileInfo(fileName).fileName()));
    });

    connect(clearNotesButton, &QPushButton::clicked, notesTextEdit, &QTextEdit::clear);

    // --- Etykieta statusu ---
    status_label_ = new QLabel("Status: Oczekiwanie na komendę...");
    status_label_->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(status_label_);

    chart_timer_.start();

}

Window::~Window()
{
    // Dzięki mechanizmowi rodzic-dziecko w Qt oraz przekazaniu własności
    // serii danych do obiektu QChart, nie jest wymagane ręczne zwalnianie pamięci.
    // Wszystkie obiekty zostaną usunięte automatycznie po zamknięciu okna.
}

// Ustawienie węzła ROS
void Window::setRosNode(OperatorNode* operator_node) {
    operator_node_ = operator_node;
}

void Window::onFrameReceived(const detector_interface::msg::Frame& frame) {
    // Ten slot obsługuje teraz tylko dane pomiarowe z topicu
    if (frame.command != 0x57) return; // Komenda pomiarowa
    if (frame.adrr < 48 || frame.adrr > 50) return;
    if (frame.data_bytes.size() < 4) return;

    int group_index = frame.adrr - 48;
    int base_panel_index = group_index * 4;

    // Aktualizacja kolorów paneli
    for (int i = 0; i < 4; ++i) {
        int panel_idx = base_panel_index + i;
        if (panel_idx >= static_cast<int>(panels_.size()) || panels_[panel_idx] == nullptr) continue;

        double value = std::min(static_cast<double>(frame.data_bytes[i]), 4095.0);
        int hue = 120 - static_cast<int>((value / 4095.0) * 120.0);
        QColor color = QColor::fromHsv(hue, 255, 220);
        panels_[panel_idx]->setStyleSheet(QString("background-color: %1; border-radius: 5px;").arg(color.name()));
    }

    // Aktualizacja wykresu
    time_counter_ = chart_timer_.elapsed() / 1000.0; // Pobierz czas w sekundach z timera
    const int max_points = 500; // Liczba punktów do trzymania na wykresie

    for (int i = 0; i < 4; ++i) {
        int series_idx = base_panel_index + i;
        double value = static_cast<double>(frame.data_bytes[i]);
        series_[series_idx]->append(time_counter_, value);

        if (is_recording_) {
            recorded_data_[series_idx].append(QPointF(time_counter_, value));
        }

        if (series_[series_idx]->count() > max_points) {
            series_[series_idx]->remove(0);
        }
    }
    // Włącz przycisk czyszczenia, jeśli są dane na wykresie i nie nagrywamy
    if (!is_recording_ && !clear_button_->isEnabled() && time_counter_ > 0.0) {
        clear_button_->setEnabled(true);
    }

    // Aktualizacja zakresu osi X, aby wykres się przesuwał
    if (chart_view_) {
        auto* axisX = static_cast<QValueAxis*>(chart_view_->chart()->axes(Qt::Horizontal).first());
        if (time_counter_ > 5.0) {
            axisX->setRange(time_counter_ - 5.0, time_counter_);
        }
        
        // Dynamiczna oś Y
        double max_y_value = 0.0;
        bool has_visible_data = false;

        for (int i = 0; i < 12; ++i) {
            if (series_[i] && series_[i]->isVisible() && series_[i]->count() > 0) {
                has_visible_data = true;
                int point_count = series_[i]->count();
                for (int j = 0; j < point_count; ++j) {
                    double y = series_[i]->at(j).y();
                    if (y > max_y_value) {
                        max_y_value = y;
                    }
                }
            }
        }

        auto* axisY = static_cast<QValueAxis*>(chart_view_->chart()->axes(Qt::Vertical).first());
        if (has_visible_data) {
            // Ustaw nowy zakres z marginesem, zaokrąglony w górę do najbliższej 50-tki
            double top_margin = 50.0;
            double new_max_y = std::ceil((max_y_value + 1.0) / top_margin) * top_margin;
            if (new_max_y < 100.0) new_max_y = 100.0; // Minimalny zakres

            // Aktualizuj tylko, jeśli zmiana jest znacząca, aby uniknąć drgań
            if (std::abs(axisY->max() - new_max_y) > 1.0) {
                axisY->setRange(0, new_max_y);
            }
        } else {
            // Jeśli brak danych na widocznych seriach, wróć do domyślnego zakresu
            if (std::abs(axisY->max() - 4095.0) > 1.0) {
                axisY->setRange(0, 4095);
            }
        }
    }
}

void Window::onCommandResponseReceived(const detector_interface::msg::Frame& response_frame) {
    // Sprawdzenie poprawności odpowiedzi
    if (!response_frame.is_valid) {
        displayFrame({}, received_frame_widgets_); // Wyczyść w razie błędu
        status_label_->setText(QString("Status: Błąd komendy! %1").arg(response_frame.error_msg.c_str()));
        // Włącz przycisk zerowania ponownie, jeśli operacja się nie powiodła
        if (output_zeroing_) output_zeroing_->setEnabled(true);
        return;
    }

    uint8_t cmd = response_frame.command;
    QString status_msg;

    // Zrekonstruuj i wyświetl odebraną ramkę
    std::vector<uint8_t> received_part = {0x3A, response_frame.adrr, response_frame.command};
    if (cmd == 0x47) { // Specjalna obsługa dla czułości (1 bajt danych)
        if (!response_frame.data_bytes.empty()) {
            received_part.push_back(static_cast<uint8_t>(response_frame.data_bytes[0]));
        }
    } else { // Standardowa obsługa dla wartości 16-bitowych
        for (uint16_t val : response_frame.data_bytes) {
            received_part.push_back(val & 0xFF);
            received_part.push_back((val >> 8) & 0xFF);
        }
    }
    // Komendy bez danych (np. potwierdzenie START/STOP) nie wchodzą w pętlę, co jest poprawne

    uint16_t received_crc = calculateChecksum(received_part);
    std::vector<uint8_t> full_received_frame = received_part;
    full_received_frame.push_back(received_crc & 0xFF);
    full_received_frame.push_back((received_crc >> 8) & 0xFF);
    displayFrame(full_received_frame, received_frame_widgets_);


    // Przetwarzanie danych z odpowiedzi
    if (cmd == 0x55 || cmd == 0x50) { // Odczyt (0x55) lub potwierdzenie ustawienia (0x50) parametrów grupy 1
        if (response_frame.data_bytes.size() >= 4) {
            for (size_t i = 0; i < 4 && i < params_group1_spinboxes_.size(); ++i) {
                params_group1_spinboxes_[i]->setValue(response_frame.data_bytes[i]);
            }
            status_msg = (cmd == 0x55) ?
                QString("Odczytano parametry grupy 1 dla panelu %1.").arg(response_frame.adrr - 47) :
                QString("Ustawiono parametry grupy 1 dla panelu %1.").arg(response_frame.adrr - 47);
        }
    } else if (cmd == 0x75 || cmd == 0x70) { // Odczyt (0x75) lub potwierdzenie ustawienia (0x70) parametrów grupy 2
        if (response_frame.data_bytes.size() >= 4) {
            for (size_t i = 0; i < 4 && i < params_group2_spinboxes_.size(); ++i) {
                params_group2_spinboxes_[i]->setValue(response_frame.data_bytes[i]);
            }
            status_msg = (cmd == 0x75) ?
                QString("Odczytano parametry grupy 2 dla panelu %1.").arg(response_frame.adrr - 47) :
                QString("Ustawiono parametry grupy 2 dla panelu %1.").arg(response_frame.adrr - 47);
        }
    } else if (cmd == 0x47) { // Potwierdzenie ustawienia czułości
        if (response_frame.data_bytes.size() >= 1) {
            const std::vector<uint8_t> sensitivity_values = {
                0xFF, 0xCC, 0x99, 0x66, 0x33, 0x00
            };
            uint8_t received_byte = static_cast<uint8_t>(response_frame.data_bytes[0]);

            bool found = false;
            for(size_t i = 0; i < sensitivity_values.size(); ++i) {
                if (sensitivity_values[i] == received_byte) {
                    sensitivity_slider_->setValue(i);
                    found = true;
                    break;
                }
            }
            if (found) {
                status_msg = QString("Ustawiono czułość dla panelu %1.").arg(response_frame.adrr);
            } else {
                status_msg = QString("Otrzymano nieznaną odpowiedź czułości (%1) dla panelu %2.").arg(received_byte).arg(response_frame.adrr);
            }
        }
    } else if (cmd == 0x4B) {
        status_msg = QString("Ustawiono domyślne parametry dla panelu %1.").arg(response_frame.adrr);
    } else if (cmd == 0x43) {
        status_msg = "Komenda zerowania wyjść wykonana pomyślnie.";
        if (output_zeroing_) output_zeroing_->setEnabled(true);
    } else if (cmd == 0x53) {
        status_msg = "Komenda START wysłana pomyślnie.";
    } else if (cmd == 0x48) {
        status_msg = "Komenda STOP wysłana pomyślnie.";

        // Zmień kolor paneli na szary po otrzymaniu potwierdzenia komendy STOP
        auto set_panels_to_grey = [this](int start_idx, int count) {
            for (int i = 0; i < count; ++i) {
                int panel_idx = start_idx + i;
                if (panel_idx < static_cast<int>(panels_.size()) && panels_[panel_idx]) {
                    panels_[panel_idx]->setStyleSheet("background-color: #808080; border-radius: 5px;");
                }
            }
        };

        if (response_frame.adrr == 255) {
            set_panels_to_grey(0, 12);
        } else if (response_frame.adrr >= 48 && response_frame.adrr <= 50) {
            int group_idx = response_frame.adrr - 48;
            set_panels_to_grey(group_idx * 4, 4);
        }

    } else {
        status_msg = QString("Otrzymano odpowiedź dla nieznanej komendy 0x%1.").arg(QString::number(cmd, 16));
    }
    // Aktualizacja etykiety statusu
    if (!status_msg.isEmpty()) {
        status_label_->setText("Status: " + status_msg);
    }
}

void Window::onChannelToggleButtonClicked()
{
    // Przycisk do załączania kanałów
    QPushButton* button = qobject_cast<QPushButton*>(sender());
    if (!button) return;

    // Sprawdzenie indeksu
    int series_idx = button->property("series_index").toInt();
    if (series_idx < 0 || series_idx >= static_cast<int>(series_.size())) return;

    // Sprawdzenie, czy jest widoczny
    bool is_visible = series_[series_idx]->isVisible();
    series_[series_idx]->setVisible(!is_visible);

    if (is_visible) {
        button->setText(QString("K%1 OFF").arg((series_idx % 4) + 1));
        button->setStyleSheet("background-color: #dc3545;"); // Czerwony - OFF
    } else {
        button->setText(QString("K%1 ON").arg((series_idx % 4) + 1));
        button->setStyleSheet("background-color: #28a745;"); // Zielony - ON
    }

    // Sprawdź stan panelu i zaktualizuj przycisk panelu
    int panel_idx = series_idx / 4;
    bool all_channels_visible_in_panel = true;
    for (int i = 0; i < 4; ++i) {
        if (!series_[panel_idx * 4 + i]->isVisible()) {
            all_channels_visible_in_panel = false;
            break;
        }
    }
    if (all_channels_visible_in_panel) {
        panel_toggle_buttons_[panel_idx]->setText(QString("Panel %1 ON").arg(panel_idx + 1));
        panel_toggle_buttons_[panel_idx]->setStyleSheet("background-color: #28a745;");
    } else {
        panel_toggle_buttons_[panel_idx]->setText(QString("Panel %1 OFF").arg(panel_idx + 1));
        panel_toggle_buttons_[panel_idx]->setStyleSheet("background-color: #dc3545;");
    }
}

void Window::onPanelToggleButtonClicked()
{
    // Przycisk do załączania paneli
    QPushButton* button = qobject_cast<QPushButton*>(sender());
    if (!button) return;

    // Sprawdzenie indeksu
    int panel_idx = button->property("panel_index").toInt();
    if (panel_idx < 0 || panel_idx >= static_cast<int>(panel_toggle_buttons_.size())) return;

    // Sprawdzamy, czy którykolwiek kanał w panelu jest widoczny.
    // Jeśli tak, to kliknięcie przycisku panelu ukryje wszystkie.
    // Jeśli wszystkie są ukryte, kliknięcie przycisku panelu pokaże wszystkie.
    bool any_channel_visible_in_panel = false;
    for (int i = 0; i < 4; ++i) {
        if (series_[panel_idx * 4 + i]->isVisible()) {
            any_channel_visible_in_panel = true;
            break;
        }
    }
    bool should_be_visible = !any_channel_visible_in_panel; // Nowy stan widoczności

    for (int i = 0; i < 4; ++i) {
        int series_idx = panel_idx * 4 + i;
        series_[series_idx]->setVisible(should_be_visible);
        // Aktualizuj odpowiadający przycisk kanału
        channel_toggle_buttons_[series_idx]->setText(QString("K%1 %2").arg(i + 1).arg(should_be_visible ? "ON" : "OFF"));
        channel_toggle_buttons_[series_idx]->setStyleSheet(QString("background-color: %1;").arg(should_be_visible ? "#28a745" : "#dc3545"));
    }
    button->setText(QString("Panel %1 %2").arg(panel_idx + 1).arg(should_be_visible ? "ON" : "OFF"));
    button->setStyleSheet(QString("background-color: %1;").arg(should_be_visible ? "#28a745" : "#dc3545"));
}

void Window::onRecordButtonClicked()
{
    if (!is_recording_) {
        // Rozpocznij nagrywanie
        is_recording_ = true;
        recorded_data_.clear();
        record_button_->setText("Zakończ i zapisz do pliku");
        clear_button_->setEnabled(false); // Wyłącz czyszczenie podczas nagrywania
        status_label_->setText("Status: Rozpoczęto nagrywanie danych z wykresu.");
    } else {
        // Zakończ nagrywanie i zapisz
        is_recording_ = false;
        record_button_->setText("Rozpocznij zapis");
        // Włącz przycisk czyszczenia, jeśli są dane na wykresie
        if (time_counter_ > 0.0) clear_button_->setEnabled(true);
        status_label_->setText("Status: Zakończono nagrywanie. Wybierz plik do zapisu.");

        QString fileName = QFileDialog::getSaveFileName(this, "Zapisz przebieg do pliku", "", "Pliki CSV (*.csv);;Wszystkie pliki (*)");
        if (fileName.isEmpty()) {
            status_label_->setText("Status: Zapis anulowany.");
            return;
        }

        QFile file(fileName);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            status_label_->setText("Status: Błąd! Nie można otworzyć pliku do zapisu.");
            return;
        }

        QTextStream out(&file);

        // Nagłówek pliku CSV
        out << "Czas (s)";
        for (int i = 0; i < 12; ++i) {
            int panel_num = (i / 4) + 1;
            int channel_num = (i % 4) + 1;
            out << "," << QString("P%1 K%2").arg(panel_num).arg(channel_num);
        }
        out << "\n";

        // Zebranie wszystkich unikalnych znaczników czasu
        QSet<double> all_timestamps;
        for (const auto& points : recorded_data_) {
            for (const QPointF& point : points) {
                all_timestamps.insert(point.x());
            }
        }

        // Posortowanie znaczników czasu
        QList<double> sorted_timestamps = all_timestamps.values();
        std::sort(sorted_timestamps.begin(), sorted_timestamps.end());

        // Utworzenie mapy do szybkiego wyszukiwania wartości (SeriesIndex -> Timestamp -> Value)
        QMap<int, QMap<double, double>> lookup_map;
        for (auto it = recorded_data_.constBegin(); it != recorded_data_.constEnd(); ++it) {
            for (const QPointF& point : it.value()) {
                lookup_map[it.key()][point.x()] = point.y();
            }
        }

        // Zapis danych wiersz po wierszu
        for (double timestamp : sorted_timestamps) {
            out << QString::number(timestamp, 'f', 3);
            for (int i = 0; i < 12; ++i) {
                out << ",";
                if (lookup_map.contains(i) && lookup_map[i].contains(timestamp)) {
                    out << QString::number(lookup_map[i][timestamp]);
                }
            }
            out << "\n";
        }

        // Zamknięcie pliku
        file.close();
        recorded_data_.clear();
        status_label_->setText(QString("Status: Dane zapisano pomyślnie do pliku %1.").arg(QFileInfo(fileName).fileName()));
    }
}

uint16_t Window::calculateChecksum(const std::vector<uint8_t>& frame_part) {
    uint32_t crc = 0;

    // Pętla po wszystkich bajtach w buforze i zastosowanie algorytmu
    for (const auto& byte : frame_part) {
        crc = (static_cast<unsigned char>(crc >> 8)) | (crc << 8);
        crc ^= byte;
        crc ^= (static_cast<unsigned char>(crc & 0xFF)) >> 4;
        crc ^= (crc << 8) << 4;
        crc ^= ((crc & 0xFF) << 4) << 1;
    }
    return static_cast<uint16_t>(crc);
}

void Window::displayFrame(const std::vector<uint8_t>& frame, const std::vector<QLineEdit*>& widgets) {
    for (size_t i = 0; i < widgets.size(); ++i) {
        if (widgets[i]) {
            if (i < frame.size()) {
                widgets[i]->setText(QString("%1").arg(frame[i], 2, 16, QChar('0')).toUpper());
            } else {
                widgets[i]->setText("--");
            }
        }
    }
}