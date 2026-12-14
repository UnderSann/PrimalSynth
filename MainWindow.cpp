#include "MainWindow.h"
#include "AccountDialog.h"
#include "MultiVoiceDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QApplication>
#include <QAbstractSpinBox>
#include <QLineEdit>
#include <QTimer>
#include <QScrollArea>
#include <QStatusBar>
#include <QScrollBar>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    activeKeysCount(0),
    synth(),
    currentPresetName(""),
    currentPresetLabel(nullptr),
    firebaseManager(nullptr),
    accountDialog(nullptr),
    multiVoiceDialog(nullptr),
    multiVoiceButton(nullptr),
    accountButton(nullptr),
    mixerScrollArea(nullptr),
    mixerPanel(nullptr),
    pianoScrollArea(nullptr),
    pianoKeyboard(nullptr),
    midiManager(nullptr),
    midiArea(nullptr)
{
    setWindowTitle("SynthDemo");
    resize(960, 720);
    setMinimumSize(760, 520);
    setFocusPolicy(Qt::StrongFocus);

    setupUI();
    qApp->installEventFilter(this);
}

void MainWindow::setupUI() {
    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(8, 8, 8, 8);
    mainLayout->setSpacing(6);

    // Менеджер облака Firebase
    firebaseManager = new FirebaseManager(this);
    connect(firebaseManager, &FirebaseManager::authSuccess, this, [this](const QString& email) {
        accountButton->setText("Аккаунт: " + email);
    });
    connect(firebaseManager, &FirebaseManager::signedOut, this, [this]() {
        accountButton->setText("Аккаунт");
    });

    // 1. Верхняя панель: название текущего пресета слева, кнопки Голоса и Аккаунт справа
    QHBoxLayout* topBarLayout = new QHBoxLayout();
    topBarLayout->setContentsMargins(4, 0, 0, 0);

    currentPresetLabel = new QLabel("Пресет: Без названия", this);
    QFont presetFont = currentPresetLabel->font();
    presetFont.setBold(true);
    currentPresetLabel->setFont(presetFont);
    topBarLayout->addWidget(currentPresetLabel);

    topBarLayout->addStretch();

    multiVoiceButton = new QPushButton("Голоса (1)", this);
    multiVoiceButton->setFixedHeight(28);
    multiVoiceButton->setMinimumWidth(110);
    multiVoiceButton->setFocusPolicy(Qt::NoFocus);
    multiVoiceButton->setToolTip("Открыть окно многоголосого режима и гармоник");
    connect(multiVoiceButton, &QPushButton::clicked, this, &MainWindow::onMultiVoiceClicked);
    topBarLayout->addWidget(multiVoiceButton);

    accountButton = new QPushButton("Аккаунт", this);
    accountButton->setFixedHeight(28);
    accountButton->setMinimumWidth(90);
    accountButton->setFocusPolicy(Qt::NoFocus);
    connect(accountButton, &QPushButton::clicked, this, &MainWindow::onAccountClicked);
    topBarLayout->addWidget(accountButton);

    mainLayout->addLayout(topBarLayout);

    // 2. Прокручиваемая область для MixerPanel
    mixerPanel = new MixerPanel(&synth, this);

    mixerScrollArea = new QScrollArea(this);
    mixerScrollArea->setWidget(mixerPanel);
    mixerScrollArea->setWidgetResizable(true);
    mixerScrollArea->setFrameShape(QFrame::NoFrame);
    mixerScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    mixerScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    mainLayout->addWidget(mixerScrollArea, 1);

    connect(mixerPanel, &MixerPanel::octaveShiftChanged, this, &MainWindow::onOctaveShiftChanged);
    connect(mixerPanel, &MixerPanel::requestSavePreset, this, [this]() {
        openPresetAccountDialog(0, true);
    });
    connect(mixerPanel, &MixerPanel::requestLoadPreset, this, [this]() {
        openPresetAccountDialog(0, false);
    });
    connect(mixerPanel, &MixerPanel::waveformChanged, this, [this](int) {
        if (multiVoiceDialog) {
            auto layers = synth.getVoiceLayers();
            if (!layers.isEmpty()) multiVoiceDialog->syncBaseLayer(layers[0]);
        }
    });

    // 3. Статично закреплённая клавиатура пианино
    pianoKeyboard = new PianoKeyboard(&synth, this);

    pianoScrollArea = new QScrollArea(this);
    pianoScrollArea->setWidget(pianoKeyboard);
    pianoScrollArea->setWidgetResizable(false);
    pianoScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    pianoScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    pianoScrollArea->setFixedHeight(240);
    pianoScrollArea->setFrameShape(QFrame::NoFrame);

    mainLayout->addWidget(pianoScrollArea, 0);

    // 4. MIDI Manager и статично закреплённая MidiArea
    midiManager = new MidiManager(this);
    connect(midiManager, &MidiManager::noteOn, this, [this](int note, int velocity) {
        synth.handleMidiNoteOn(note, velocity);
    });
    connect(midiManager, &MidiManager::noteOff, this, [this](int note) {
        synth.handleMidiNoteOff(note);
    });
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

    midiArea = new MidiArea(midiManager, this);
    midiArea->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    connect(midiArea, &MidiArea::midiConnected, this, &MainWindow::onMidiConnected);
    connect(midiArea, &MidiArea::midiDisconnected, this, &MainWindow::onMidiDisconnected);

    mainLayout->addWidget(midiArea, 0);

    // Сигналы пианино и микшера
    connect(pianoKeyboard, &PianoKeyboard::notePlayed,
            this, &MainWindow::onNotePlayed);
    connect(pianoKeyboard, &PianoKeyboard::noteStopped,
            this, &MainWindow::onNoteStopped);
    connect(mixerPanel, &MixerPanel::requestKeyboardFocus, this, [this]() {
        pianoKeyboard->setKeyboardFocus();
    });
    connect(mixerPanel, &MixerPanel::tuningChanged,
            pianoKeyboard, &PianoKeyboard::setTuningFrequency);

    if (midiManager->initialize()) {
        midiArea->refreshPorts();
    }

    try {
        synth.start();
    } catch (const std::exception &e) {
        QMessageBox::critical(this, "Audio Error",
                              QString("Failed to start audio: %1").arg(e.what()));
    }

    QTimer::singleShot(100, this, [this]() {
        pianoKeyboard->setKeyboardFocus();
        centerKeyboardInScroll(pianoScrollArea);
    });
}

bool MainWindow::isPianoScancode(int scancode) const {
    for (size_t i = 0; i < Constants::PianoMapping::MAPPING_COUNT; ++i) {
        if (Constants::PianoMapping::KEY_MAPPINGS[i].keyCode == scancode) {
            return true;
        }
    }
    return false;
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() == QEvent::ApplicationDeactivate) {
        synth.silenceAllVoices();
        return false;
    }

    if (!watched->isWidgetType()) {
        return QMainWindow::eventFilter(watched, event);
    }

    if (event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease) {
        QKeyEvent *keyEvent = static_cast<QKeyEvent*>(event);
        if (keyEvent->isAutoRepeat()) {
            return isPianoScancode(keyEvent->nativeScanCode());
        }

        int scancode = keyEvent->nativeScanCode();

        if (event->type() == QEvent::KeyRelease) {
            if (isPianoScancode(scancode)) {
                pianoKeyboard->handleKeyRelease(scancode);
            }
            return false;
        }

        QWidget *focused = QApplication::focusWidget();
        QLineEdit *lineEdit = qobject_cast<QLineEdit*>(focused);
        QAbstractSpinBox *spinBox = focused ? qobject_cast<QAbstractSpinBox*>(focused->parentWidget()) : nullptr;
        if (!spinBox) {
            spinBox = qobject_cast<QAbstractSpinBox*>(focused);
        }

        if (lineEdit && !spinBox) {
            return false;
        }

        if (spinBox) {
            int key = keyEvent->key();
            bool isSpinEditKey = (key >= Qt::Key_0 && key <= Qt::Key_9) ||
                                 key == Qt::Key_Period || key == Qt::Key_Comma ||
                                 key == Qt::Key_Minus || key == Qt::Key_Plus ||
                                 key == Qt::Key_Backspace || key == Qt::Key_Delete ||
                                 key == Qt::Key_Left || key == Qt::Key_Right ||
                                 key == Qt::Key_Up || key == Qt::Key_Down ||
                                 key == Qt::Key_Return || key == Qt::Key_Enter ||
                                 key == Qt::Key_Tab || key == Qt::Key_Escape;
            if (isSpinEditKey) {
                return false;
            }
        }

        if (isPianoScancode(scancode)) {
            pianoKeyboard->handleKeyPress(scancode);
            return true;
        }
    }

    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::setCurrentPresetName(const QString& name) {
    currentPresetName = name.trimmed();
    if (currentPresetName.isEmpty()) {
        currentPresetLabel->setText("Пресет: Без названия");
    } else {
        currentPresetLabel->setText("Пресет: " + currentPresetName);
    }
}

void MainWindow::onMultiVoiceClicked() {
    if (!multiVoiceDialog) {
        multiVoiceDialog = new MultiVoiceDialog(synth.getVoiceLayers(),
                                                synth.isSyncAllWavesWithMain(),
                                                this);
        multiVoiceDialog->setAttribute(Qt::WA_DeleteOnClose);

        connect(multiVoiceDialog, &MultiVoiceDialog::layersChanged, this, [this](const QVector<VoiceLayerConfig>& layers) {
            synth.setVoiceLayers(layers);

            int activeCount = 0;
            for (const auto& l : layers) {
                if (l.enabled) activeCount++;
            }
            multiVoiceButton->setText(QString("Голоса (%1)").arg(activeCount));
        });

        connect(multiVoiceDialog, &MultiVoiceDialog::syncWithMainChanged, this, [this](bool enabled) {
            synth.setSyncAllWavesWithMain(enabled);
        });
    }

    multiVoiceDialog->show();
    multiVoiceDialog->raise();
    multiVoiceDialog->activateWindow();
}

void MainWindow::openPresetAccountDialog(int initialTab, bool focusSaveField) {
    if (!accountDialog) {
        accountDialog = new AccountDialog(firebaseManager,
                                          mixerPanel->getPresetsDirectory(),
                                          currentPresetName,
                                          initialTab,
                                          focusSaveField,
                                          this);
        accountDialog->setAttribute(Qt::WA_DeleteOnClose);

        connect(accountDialog, &AccountDialog::requestSaveCurrentPreset, this, [this](const QString& presetName) {
            if (!mixerPanel->savePresetByName(presetName)) {
                QMessageBox::warning(this, "Ошибка", "Не удалось сохранить пресет локально.");
                return;
            }
            setCurrentPresetName(presetName);
            if (accountDialog) {
                accountDialog->notifyLocalPresetSaved(presetName);
            }

            if (firebaseManager->isLoggedIn()) {
                QByteArray presetData = mixerPanel->serializePreset();
                firebaseManager->savePreset(presetName, presetData);
            }
        });

        connect(accountDialog, &AccountDialog::requestLoadPresetData, this, [this](const QString& presetName, const QByteArray& rawData) {
            if (mixerPanel->deserializePreset(rawData)) {
                setCurrentPresetName(presetName);
            } else {
                QMessageBox::warning(this, "Ошибка", "Не удалось загрузить пресет.");
            }
        });
    } else {
        accountDialog->openMode(currentPresetName, initialTab, focusSaveField);
    }

    accountDialog->show();
    accountDialog->raise();
    accountDialog->activateWindow();
}

void MainWindow::onAccountClicked() {
    int tab = firebaseManager->isLoggedIn() ? 0 : 1;
    openPresetAccountDialog(tab, false);
}

void MainWindow::onMidiConnected(const QString& portName) {
    qDebug() << "MIDI connected:" << portName;
}

void MainWindow::onMidiDisconnected() {
    qDebug() << "MIDI disconnected";
}

void MainWindow::centerKeyboardInScroll(QScrollArea* scrollArea) {
    if (!scrollArea || !pianoKeyboard) return;

    QTimer::singleShot(200, this, [this, scrollArea]() {
        QScrollBar* horizontalScrollBar = scrollArea->horizontalScrollBar();
        if (horizontalScrollBar) {
            int currentOctaveShift = mixerPanel->getOctaveShift();
            int centerPosition = pianoKeyboard->getOctaveCenterPosition(currentOctaveShift);
            int scrollAreaWidth = scrollArea->viewport()->width();

            int scrollPosition = centerPosition - (scrollAreaWidth / 2);
            scrollPosition = std::max(0, std::min(scrollPosition,
                                                  horizontalScrollBar->maximum()));

            horizontalScrollBar->setValue(scrollPosition);
        }
    });
}

void MainWindow::onOctaveShiftChanged(int shift) {
    pianoKeyboard->setOctaveShift(shift);

    QTimer::singleShot(100, this, [this]() {
        centerKeyboardInScroll(pianoScrollArea);
    });
}

void MainWindow::showEvent(QShowEvent *event) {
    QMainWindow::showEvent(event);
    QTimer::singleShot(100, this, [this]() {
        setFocus();
        activateWindow();
        raise();
    });
}

void MainWindow::focusInEvent(QFocusEvent *event) {
    QMainWindow::focusInEvent(event);
}

void MainWindow::focusOutEvent(QFocusEvent *event) {
    QMainWindow::focusOutEvent(event);
}

MainWindow::~MainWindow() {
    qApp->removeEventFilter(this);
    cleanup();
}

void MainWindow::cleanup() {
    synth.stop();
}

void MainWindow::onNotePlayed(const QString& noteName, double frequency) {
    activeKeysCount++;
    qDebug() << "Pressed" << noteName << "(" << frequency << "Hz ) -" << activeKeysCount << "keys active";
}

void MainWindow::onNoteStopped(const QString& noteName) {
    (void)noteName;
    activeKeysCount = (activeKeysCount > 0) ? activeKeysCount - 1 : 0;
}

void MainWindow::mousePressEvent(QMouseEvent *event) {
    setFocus();
    activateWindow();
    QMainWindow::mousePressEvent(event);
}
