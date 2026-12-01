#include "MainWindow.h"
#include <QVBoxLayout>
#include <QKeyEvent>
#include <QMessageBox>
#include <QApplication>
#include <QFocusEvent>
#include <QTimer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), activeKeysCount(0) {
    setWindowTitle("Piano Synth");
    resize(800, 300);

    setFocusPolicy(Qt::StrongFocus);

    setupUI();

    if (statusBar()) {
        statusBar()->showMessage("Piano Synth Ready - White keys: Z X C V B N M ,  Black keys: S D G H J");
    }
}

void MainWindow::setupUI() {
    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);

    // Mixer panel
    mixerPanel = new MixerPanel(&synth, this);
    mainLayout->addWidget(mixerPanel);

    // Piano keyboard
    pianoKeyboard = new PianoKeyboard(&synth, this);
    mainLayout->addWidget(pianoKeyboard);

    // Connect signals
    connect(pianoKeyboard, &PianoKeyboard::notePlayed,
            this, &MainWindow::onNotePlayed);
    connect(pianoKeyboard, &PianoKeyboard::noteStopped,
            this, &MainWindow::onNoteStopped);

    // Подключаем сигнал запроса фокуса
    connect(mixerPanel, &MixerPanel::requestKeyboardFocus, this, [this]() {
        pianoKeyboard->setKeyboardFocus();
    });

    try {
        synth.start();
    } catch (const std::exception &e) {
        QMessageBox::critical(this, "Audio Error",
                              QString("Failed to start audio: %1").arg(e.what()));
        if (statusBar()) {
            statusBar()->showMessage("Audio initialization failed");
        }
    }

    // Устанавливаем фокус на клавиатуру после инициализации
    QTimer::singleShot(100, this, [this]() {
        pianoKeyboard->setKeyboardFocus();
    });
}

// ... остальные методы без изменений ...
// Добавляем метод для принудительного захвата фокуса
void MainWindow::showEvent(QShowEvent *event) {
    QMainWindow::showEvent(event);
    // Захватываем фокус после показа окна
    QTimer::singleShot(100, this, [this]() {
        setFocus();
        activateWindow();
        raise();
    });
}

// Улучшаем обработку фокуса
void MainWindow::focusInEvent(QFocusEvent *event) {
    QMainWindow::focusInEvent(event);
    if (statusBar()) {
        statusBar()->showMessage("Keyboard focus active - Use Z S X D C V G B H N J M keys");
    }
}

void MainWindow::focusOutEvent(QFocusEvent *event) {
    QMainWindow::focusOutEvent(event);
    if (statusBar()) {
        statusBar()->showMessage("Keyboard focus lost - Click on window to regain focus");
    }
}

// Остальные методы без изменений...
MainWindow::~MainWindow() {
    cleanup();
}

void MainWindow::cleanup() {
    synth.stop();
}

void MainWindow::onNotePlayed(const QString& noteName, double frequency) {
    activeKeysCount++;
    if (statusBar()) {
        statusBar()->showMessage(QString("Pressed %1 (%2 Hz) - %3 keys active")
                                     .arg(noteName)
                                     .arg(frequency, 0, 'f', 2)
                                     .arg(activeKeysCount));
    }
}

void MainWindow::onNoteStopped(const QString& noteName) {
    (void)noteName;

    activeKeysCount = (activeKeysCount > 0) ? activeKeysCount - 1 : 0;

    if (statusBar()) {
        if (activeKeysCount <= 0) {
            statusBar()->showMessage("Ready");
        } else {
            statusBar()->showMessage(QString("%1 keys active").arg(activeKeysCount));
        }
    }
}

void MainWindow::keyPressEvent(QKeyEvent *event) {
    if (event->isAutoRepeat()) {
        event->accept();
        return;
    }

    int scancode = event->nativeScanCode();  // <── физический код клавиши
    pianoKeyboard->handleKeyPress(scancode);
    event->accept();
}

void MainWindow::keyReleaseEvent(QKeyEvent *event) {
    if (event->isAutoRepeat()) {
        event->accept();
        return;
    }

    int scancode = event->nativeScanCode();
    pianoKeyboard->handleKeyRelease(scancode);
    event->accept();
}

void MainWindow::mousePressEvent(QMouseEvent *event) {
    // При любом клике по окну захватываем фокус
    setFocus();
    activateWindow();
    QMainWindow::mousePressEvent(event);
}

void MainWindow::updateActiveKeysDisplay() {
    if (statusBar()) {
        if (activeKeysCount <= 0) {
            statusBar()->showMessage("Ready");
        } else {
            statusBar()->showMessage(QString("%1 keys active").arg(activeKeysCount));
        }
    }
}
