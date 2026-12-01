#include "MainWindow.h"
#include <QVBoxLayout>
#include <QMessageBox>
#include <QApplication>
#include <QTimer>
#include <QScrollArea>
#include <QStatusBar>
#include <QScrollBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    activeKeysCount(0),           // Простой тип первый
    synth(),                      // Объект
    mixerPanel(nullptr),          // Указатели в порядке объявления
    pianoKeyboard(nullptr),
    midiManager(nullptr),
    midiArea(nullptr)
{
    setWindowTitle("SynthDemo");
    resize(800, 400);
    setFocusPolicy(Qt::StrongFocus);

    setupUI();
}

// Остальной код остается без изменений...
void MainWindow::setupUI() {
    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);

    // Mixer panel
    mixerPanel = new MixerPanel(&synth, this);
    mainLayout->addWidget(mixerPanel);

    // Подключаем сигналы mixer panel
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

    // MIDI Manager (создаем перед MidiArea)
    midiManager = new MidiManager(this);
    connect(midiManager, &MidiManager::noteOn, this, &MainWindow::onMidiNoteOn);
    connect(midiManager, &MidiManager::noteOff, this, &MainWindow::onMidiNoteOff);

    // MIDI → PianoKeyboard (для визуализации)
    connect(midiManager, &MidiManager::noteOn,
            pianoKeyboard, &PianoKeyboard::onMidiNoteOn);
    connect(midiManager, &MidiManager::noteOff,
            pianoKeyboard, &PianoKeyboard::onMidiNoteOff);
    connect(midiManager, &MidiManager::controlChange, this, [this](int controller, int value) {
        synth.handleControlChange(controller, value);
    });

    connect(midiManager, &MidiManager::pitchBend, this, [this](int value) {
        synth.handlePitchBend(value);
    });
    // MidiArea (создаем после MidiManager)
    midiArea = new MidiArea(midiManager, this);
    connect(midiArea, &MidiArea::midiConnected, this, &MainWindow::onMidiConnected);
    connect(midiArea, &MidiArea::midiDisconnected, this, &MainWindow::onMidiDisconnected);
    mainLayout->addWidget(midiArea);

    // Connect piano keyboard signals
    connect(pianoKeyboard, &PianoKeyboard::notePlayed,
            this, &MainWindow::onNotePlayed);
    connect(pianoKeyboard, &PianoKeyboard::noteStopped,
            this, &MainWindow::onNoteStopped);

    // Подключаем сигнал запроса фокуса
    connect(mixerPanel, &MixerPanel::requestKeyboardFocus, this, [this]() {
        pianoKeyboard->setKeyboardFocus();
    });

    // Связываем сигнал tuningChanged
    connect(mixerPanel, &MixerPanel::tuningChanged,
            pianoKeyboard, &PianoKeyboard::onTuningChanged);

    // Инициализируем MIDI
    if (midiManager->initialize()) {
        midiArea->refreshPorts();
    }

    try {
        synth.start();
    } catch (const std::exception &e) {
        QMessageBox::critical(this, "Audio Error",
                              QString("Failed to start audio: %1").arg(e.what()));
    }

    // Устанавливаем фокус на клавиатуру после инициализации
    QTimer::singleShot(100, this, [this, scrollArea]() {
        pianoKeyboard->setKeyboardFocus();
        centerKeyboardInScroll(scrollArea);
    });
}


void MainWindow::onMidiConnected(const QString& portName)
{
    // Убрали обновление статус бара
    qDebug() << "MIDI connected:" << portName;
}

void MainWindow::onMidiDisconnected()
{
    // Убрали обновление статус бара
    qDebug() << "MIDI disconnected";
}

void MainWindow::onMidiNoteOn(int note, int velocity)
{
    synth.handleMidiNoteOn(note, velocity);

    // Визуальная обратная связь - можно подсветить соответствующую клавишу
    int keyIndex = note - 21;
    if (keyIndex >= 0 && keyIndex < 88) {
        // Здесь можно добавить визуальное выделение MIDI-нот
        qDebug() << "MIDI Note On - Visual key:" << keyIndex;
    }
}

void MainWindow::onMidiNoteOff(int note)
{
    synth.handleMidiNoteOff(note);

    int keyIndex = note - 21;
    if (keyIndex >= 0 && keyIndex < 88) {
        // Снять визуальное выделение
        qDebug() << "MIDI Note Off - Visual key:" << keyIndex;
    }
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
    // Убрали обновление статус бара
}

void MainWindow::onOctaveShiftChanged(int shift) {
    pianoKeyboard->setOctaveShift(shift);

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
    // Убрали обновление статус бара
}

void MainWindow::focusOutEvent(QFocusEvent *event) {
    QMainWindow::focusOutEvent(event);
    // Убрали обновление статус бара
}

MainWindow::~MainWindow() {
    cleanup();
}

void MainWindow::cleanup() {
    synth.stop();
}

void MainWindow::onNotePlayed(const QString& noteName, double frequency) {
    activeKeysCount++;
    // Убрали обновление статус бара
    qDebug() << "Pressed" << noteName << "(" << frequency << "Hz ) -" << activeKeysCount << "keys active";
}

void MainWindow::onNoteStopped(const QString& noteName) {
    (void)noteName;

    activeKeysCount = (activeKeysCount > 0) ? activeKeysCount - 1 : 0;
    // Убрали обновление статус бара
    qDebug() << "Note stopped -" << activeKeysCount << "keys active";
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


