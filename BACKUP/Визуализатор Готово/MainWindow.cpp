#include "MainWindow.h"
#include <QVBoxLayout>
#include <QMessageBox>
#include <QApplication>
#include <QTimer>
#include <QScrollArea>
#include <QStatusBar>
#include <QScrollBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), activeKeysCount(0) {
    setWindowTitle("Piano Synth - Advanced");
    resize(800, 350);
    setFocusPolicy(Qt::StrongFocus);

    setupUI();

    if (statusBar()) {
        statusBar()->showMessage("Piano Synth Ready - Tuning: 440.0 Hz, Octave: C4");
    }
}

void MainWindow::setupUI() {
    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);

    // Mixer panel
    mixerPanel = new MixerPanel(&synth, this);
    mainLayout->addWidget(mixerPanel);

    // Подключаем новые сигналы
    connect(mixerPanel, &MixerPanel::tuningChanged, this, &MainWindow::onTuningChanged);
    connect(mixerPanel, &MixerPanel::octaveShiftChanged, this, &MainWindow::onOctaveShiftChanged);

    // Piano keyboard
    pianoKeyboard = new PianoKeyboard(&synth, this);

    // Создаем скролл-область для клавиатуры
    QScrollArea* scrollArea = new QScrollArea(this);
    scrollArea->setWidget(pianoKeyboard);
    scrollArea->setWidgetResizable(false);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea->setFixedHeight(240);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setMinimumWidth(600);

    mainLayout->addWidget(scrollArea);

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
    QTimer::singleShot(100, this, [this, scrollArea]() {
        pianoKeyboard->setKeyboardFocus();

        // Центрируем клавиатуру в скролле
        centerKeyboardInScroll(scrollArea);
    });
}

// Новый метод для центрирования клавиатуры
void MainWindow::centerKeyboardInScroll(QScrollArea* scrollArea) {
    if (!scrollArea || !pianoKeyboard) return;

    // Ждем полной инициализации виджетов
    QTimer::singleShot(200, this, [this, scrollArea]() {
        QScrollBar* horizontalScrollBar = scrollArea->horizontalScrollBar();
        if (horizontalScrollBar) {
            // Получаем текущий сдвиг октавы из mixerPanel
            int currentOctaveShift = mixerPanel->getOctaveShift();

            // Получаем позицию центра для текущей октавы
            int centerPosition = pianoKeyboard->getOctaveCenterPosition(currentOctaveShift);

            int scrollAreaWidth = scrollArea->viewport()->width();

            // Вычисляем позицию скролла для центрирования
            int scrollPosition = centerPosition - (scrollAreaWidth / 2);

            // Ограничиваем позицию скролла
            scrollPosition = std::max(0, std::min(scrollPosition,
                                                  horizontalScrollBar->maximum()));

            horizontalScrollBar->setValue(scrollPosition);

            qDebug() << "Keyboard centered for octave shift" << currentOctaveShift
                     << "Center position:" << centerPosition
                     << "Scroll position:" << scrollPosition;
        }
    });
}

void MainWindow::onTuningChanged(double frequency) {
    pianoKeyboard->setTuningFrequency(frequency);
    if (statusBar()) {
        statusBar()->showMessage(QString("Tuning changed to: %1 Hz").arg(frequency, 0, 'f', 3));
    }
}

void MainWindow::onOctaveShiftChanged(int shift) {
    pianoKeyboard->setOctaveShift(shift);
    QString octaveName;
    switch (shift) {
    case -3: octaveName = "C1"; break;
    case -2: octaveName = "C2"; break;
    case -1: octaveName = "C3"; break;
    case 0: octaveName = "C4"; break;
    case 1: octaveName = "C5"; break;
    case 2: octaveName = "C6"; break;
    case 3: octaveName = "C7"; break;
    default: octaveName = "C4"; break;
    }
    if (statusBar()) {
        statusBar()->showMessage(QString("Octave shifted to: %1").arg(octaveName));
    }

    // Центрируем клавиатуру при смене октавы
    QTimer::singleShot(100, this, [this]() {
        // Находим скролл-область
        QScrollArea* scrollArea = findChild<QScrollArea*>();
        if (scrollArea) {
            centerKeyboardInScroll(scrollArea);
        }
    });
}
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
        statusBar()->showMessage("Keyboard focus active");
    }
}

void MainWindow::focusOutEvent(QFocusEvent *event) {
    QMainWindow::focusOutEvent(event);
    if (statusBar()) {
        statusBar()->showMessage("Keyboard focus lost - Click on window to regain focus");
    }
}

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

    int scancode = event->nativeScanCode();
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
