#include <operator_node/window.hpp>
#include <QtWidgets> // Wygodny include dla wielu widgetów

Window::Window(QWidget* parent) : QMainWindow(parent), operator_node_(nullptr) {
    // Ustawienia okna
    showFullScreen();
    setWindowFlags(Qt::FramelessWindowHint); // Ukrycie domyślnej ramki okna

    // Główny widget i layout
    auto *centralWidget = new QWidget(this);
    auto *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    // --- Górny pasek z przyciskami okna ---
    auto *titleBarWidget = new QWidget(this);
    auto *titleBarLayout = new QHBoxLayout(titleBarWidget);
    titleBarLayout->setContentsMargins(0, 0, 0, 0);

    auto *titleLabel = new QLabel("Operator Panel", this);
    titleLabel->setStyleSheet("font-weight: bold;");

    auto *minBtn = new QPushButton("_", this);
    auto *adjBtn = new QPushButton("□", this);
    auto *closeBtn = new QPushButton("✕", this);

    QString buttonStyle = "QPushButton { background-color: #444; border: none; padding: 5px 10px; } QPushButton:hover { background-color: #555; }";
    minBtn->setStyleSheet(buttonStyle);
    adjBtn->setStyleSheet(buttonStyle);
    closeBtn->setStyleSheet(buttonStyle);

    connect(minBtn, &QPushButton::clicked, this, &QWidget::showMinimized);
    connect(adjBtn, &QPushButton::clicked, [this]() {
        if (this->isFullScreen()) {
            this->showNormal();
        } else {
            this->showFullScreen();
        }
    });
    connect(closeBtn, &QPushButton::clicked, this, &QWidget::close);

    titleBarLayout->addWidget(titleLabel);
    titleBarLayout->addStretch();
    titleBarLayout->addWidget(minBtn);
    titleBarLayout->addWidget(adjBtn);
    titleBarLayout->addWidget(closeBtn);

    mainLayout->addWidget(titleBarWidget);

    // --- Siatka paneli 3x4 ---
    auto *gridLayout = new QGridLayout();
    gridLayout->setSpacing(10);

    panels_.resize(12);
    for (int i = 0; i < 12; ++i) {
        panels_[i] = new QFrame(this);
        panels_[i]->setFrameShape(QFrame::StyledPanel);
        panels_[i]->setMinimumSize(100, 100);
        panels_[i]->setStyleSheet("background-color: #333; border-radius: 5px;");

        int row = i / 3;
        int col = i % 3;
        gridLayout->addWidget(panels_[i], row, col);
    }

    mainLayout->addLayout(gridLayout);
    setCentralWidget(centralWidget);

    // --- Panel z przyciskami komend ---
    auto *commandWidget = new QWidget(this);
    auto *commandLayout = new QHBoxLayout(commandWidget);

    auto *startButton = new QPushButton("START", this);
    auto *stopButton = new QPushButton("STOP", this);

    QString startButtonStyle = "QPushButton { background-color: #28a745; border: none; padding: 10px 20px; border-radius: 5px; font-weight: bold; } QPushButton:hover { background-color: #218838; }";
    startButton->setStyleSheet(startButtonStyle);
    stopButton->setStyleSheet("QPushButton { background-color: #dc3545; border: none; padding: 10px 20px; border-radius: 5px; font-weight: bold; } QPushButton:hover { background-color: #c82333; }");

    connect(startButton, &QPushButton::clicked, [this]() {
        if (operator_node_) operator_node_->sendCommand("start");
    });
    connect(stopButton, &QPushButton::clicked, [this]() {
        if (operator_node_) operator_node_->sendCommand("stop");
    });

    commandLayout->addStretch();
    commandLayout->addWidget(startButton);
    commandLayout->addWidget(stopButton);
    commandLayout->addStretch();

    mainLayout->addWidget(commandWidget);

    // --- Etykieta statusu ---
    status_label_ = new QLabel("Status: Oczekiwanie na komendę...", this);
    status_label_->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(status_label_);

    setStyleSheet("QWidget { background-color: #222222; color: white; font-size: 15px; }");
}

void Window::setRosNode(OperatorNode* operator_node) {
    operator_node_ = operator_node;
}

void Window::onFrameReceived(const detector_interface::msg::Frame& frame) {
    if (frame.data_bytes.size() < 12 || panels_.size() < 12) {
        return;
    }

    for (int i = 0; i < 12; ++i) {
        if (panels_[i] == nullptr) continue;

        double value = std::min(static_cast<double>(frame.data_bytes[i]), 2000.0);
        int hue = 120 - (value / 2000.0) * 120.0;
        QColor color = QColor::fromHsv(hue, 255, 220);

        panels_[i]->setStyleSheet(QString("background-color: %1; border-radius: 5px;").arg(color.name()));
    }
}

void Window::onCommandResponseReceived(const QString& status) {
    status_label_->setText(QString("Status: %1").arg(status));
}