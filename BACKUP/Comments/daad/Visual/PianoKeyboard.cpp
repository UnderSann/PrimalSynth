#include "PianoKeyboard.h"
#include <QDebug>
#include <QApplication>

PianoKeyboard::PianoKeyboard(SynthEngine* synthEngine, QWidget* parent)
    : QWidget(parent), synth(synthEngine) {
    keyboardLayout = new QHBoxLayout(this);
    keyboardLayout->setSpacing(0);
    keyboardLayout->setContentsMargins(10, 0, 10, 0);

    // Инициализация частот для полной октавы C4-B4 + C5
    whiteKeyFreqs = {261.63, 293.66, 329.63, 349.23, 392.00, 440.00, 493.88, 523.25};
    blackKeyFreqs = {277.18, 311.13, 369.99, 415.30, 466.16};
    whiteKeyLabels = {"C", "D", "E", "F", "G", "A", "B", "C"};
    blackKeyLabels = {"C#", "D#", "F#", "G#", "A#"};

    setupKeyboard();
    setupPianoKeyMapping(); // Классическая раскладка пианино

    setFocusPolicy(Qt::StrongFocus);
}

PianoKeyboard::~PianoKeyboard() {
    qDeleteAll(whiteKeyButtons);
    qDeleteAll(blackKeyButtons);
}

void PianoKeyboard::setKeyboardFocus() {
    setFocus();
    activateWindow();
}

void PianoKeyboard::setupKeyboard() {
    createWhiteKeys();
    createBlackKeys();
    setupKeyAppearance();
}

void PianoKeyboard::createWhiteKeys() {
    for (int i = 0; i < whiteKeyFreqs.size(); ++i) {
        QPushButton* whiteKey = createKeyButton(whiteKeyLabels[i], false);
        whiteKeyButtons.append(whiteKey);
        keyboardLayout->addWidget(whiteKey);

        // Подключаем сигналы мыши
        connect(whiteKey, &QPushButton::pressed, this, [this, i]() {
            onWhiteKeyPressed(i);
        });

        connect(whiteKey, &QPushButton::released, this, [this, i]() {
            onWhiteKeyReleased(i);
        });

        // Добавляем место для черных клавиш между белыми
        if (i < whiteKeyFreqs.size() - 1) {
            if (i != 2 && i != 6) { // Между E-F и B-C нет черных клавиш
                QWidget* blackKeyContainer = new QWidget(this);
                QVBoxLayout* containerLayout = new QVBoxLayout(blackKeyContainer);
                containerLayout->setContentsMargins(0, 0, 0, 0);
                containerLayout->setSpacing(0);

                // Пустое пространство над черной клавишей
                containerLayout->addSpacerItem(new QSpacerItem(1, 90, QSizePolicy::Fixed, QSizePolicy::Fixed));
                keyboardLayout->addWidget(blackKeyContainer);
            } else {
                // Просто отступ между белыми клавишами где нет черных
                keyboardLayout->addSpacing(10);
            }
        }
    }
}

void PianoKeyboard::createBlackKeys() {
    int blackKeyIndex = 0;

    // Проходим по всем контейнерам для черных клавиш
    for (int i = 0; i < keyboardLayout->count(); ++i) {
        QLayoutItem* item = keyboardLayout->itemAt(i);
        if (item && item->widget()) {
            QWidget* widget = item->widget();
            if (widget->layout()) { // Это контейнер для черной клавиши
                QVBoxLayout* containerLayout = qobject_cast<QVBoxLayout*>(widget->layout());
                if (containerLayout && blackKeyIndex < blackKeyFreqs.size()) {
                    QPushButton* blackKey = createKeyButton(blackKeyLabels[blackKeyIndex], true);
                    blackKeyButtons.append(blackKey);
                    containerLayout->addWidget(blackKey);

                    connect(blackKey, &QPushButton::pressed, this, [this, blackKeyIndex]() {
                        onBlackKeyPressed(blackKeyIndex);
                    });

                    connect(blackKey, &QPushButton::released, this, [this, blackKeyIndex]() {
                        onBlackKeyReleased(blackKeyIndex);
                    });

                    blackKeyIndex++;
                }
            }
        }
    }
}

QPushButton* PianoKeyboard::createKeyButton(const QString& text, bool isBlackKey) {
    QPushButton* button = new QPushButton(text, this);
    button->setCheckable(true);

    if (isBlackKey) {
        button->setFixedSize(36, 120);
        button->setStyleSheet(
            "QPushButton {"
            "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #222, stop:1 #000);"
            "    border: 1px solid #000;"
            "    border-radius: 0 0 4px 4px;"
            "    color: white;"
            "    font-weight: bold;"
            "    font-size: 10px;"
            "}"
            "QPushButton:pressed {"
            "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #444, stop:1 #222);"
            "}"
            "QPushButton:checked {"
            "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #446, stop:1 #224);"
            "}"
            );
    } else {
        button->setFixedSize(52, 200);
        button->setStyleSheet(
            "QPushButton {"
            "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #fff, stop:1 #eee);"
            "    border: 1px solid #999;"
            "    border-radius: 0 0 6px 6px;"
            "    color: #333;"
            "    font-weight: bold;"
            "}"
            "QPushButton:pressed {"
            "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #e8e8ff, stop:1 #d8d8ff);"
            "}"
            "QPushButton:checked {"
            "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #e8e8ff, stop:1 #d8d8ff);"
            "}"
            );
    }

    return button;
}

void PianoKeyboard::setupKeyAppearance() {
    // Стили уже установлены в createKeyButton
}

void PianoKeyboard::setupPianoKeyMapping() {
    keyMap.clear();
    isBlackKey.clear();

    // КЛАССИЧЕСКАЯ РАСКЛАДКА ПИАНИНО (как в реальных пиано-синтезаторах)
    // Белые клавиши: Z X C V B N M - нижний ряд
    keyMap[Qt::Key_Z] = 0; isBlackKey[Qt::Key_Z] = false; // C
    keyMap[Qt::Key_X] = 1; isBlackKey[Qt::Key_X] = false; // D
    keyMap[Qt::Key_C] = 2; isBlackKey[Qt::Key_C] = false; // E
    keyMap[Qt::Key_V] = 3; isBlackKey[Qt::Key_V] = false; // F
    keyMap[Qt::Key_B] = 4; isBlackKey[Qt::Key_B] = false; // G
    keyMap[Qt::Key_N] = 5; isBlackKey[Qt::Key_N] = false; // A
    keyMap[Qt::Key_M] = 6; isBlackKey[Qt::Key_M] = false; // B
    keyMap[Qt::Key_Comma] = 7; isBlackKey[Qt::Key_Comma] = false; // C5

    // Черные клавиши: S D G H J - верхний ряд
    keyMap[Qt::Key_S] = 0; isBlackKey[Qt::Key_S] = true;  // C#
    keyMap[Qt::Key_D] = 1; isBlackKey[Qt::Key_D] = true;  // D#
    keyMap[Qt::Key_G] = 2; isBlackKey[Qt::Key_G] = true;  // F#
    keyMap[Qt::Key_H] = 3; isBlackKey[Qt::Key_H] = true;  // G#
    keyMap[Qt::Key_J] = 4; isBlackKey[Qt::Key_J] = true;  // A#

    // Альтернативная раскладка (для 2-й октавы или дополнительных клавиш)
    keyMap[Qt::Key_Q] = 0; isBlackKey[Qt::Key_Q] = false; // C
    keyMap[Qt::Key_W] = 1; isBlackKey[Qt::Key_W] = false; // D
    keyMap[Qt::Key_E] = 2; isBlackKey[Qt::Key_E] = false; // E
    keyMap[Qt::Key_R] = 3; isBlackKey[Qt::Key_R] = false; // F
    keyMap[Qt::Key_T] = 4; isBlackKey[Qt::Key_T] = false; // G
    keyMap[Qt::Key_Y] = 5; isBlackKey[Qt::Key_Y] = false; // A
    keyMap[Qt::Key_U] = 6; isBlackKey[Qt::Key_U] = false; // B
    keyMap[Qt::Key_I] = 7; isBlackKey[Qt::Key_I] = false; // C5

    keyMap[Qt::Key_2] = 0; isBlackKey[Qt::Key_2] = true;  // C#
    keyMap[Qt::Key_3] = 1; isBlackKey[Qt::Key_3] = true;  // D#
    keyMap[Qt::Key_5] = 2; isBlackKey[Qt::Key_5] = true;  // F#
    keyMap[Qt::Key_6] = 3; isBlackKey[Qt::Key_6] = true;  // G#
    keyMap[Qt::Key_7] = 4; isBlackKey[Qt::Key_7] = true;  // A#
}

void PianoKeyboard::handleKeyPress(int key) {
    // Игнорируем клавиши, которые используются для переключения раскладки
    if (key == Qt::Key_Shift || key == Qt::Key_Control || key == Qt::Key_Alt ||
        key == Qt::Key_AltGr || key == Qt::Key_CapsLock) {
        return;
    }

    if (keyMap.contains(key) && !pressedKeys.contains(key)) {
        pressedKeys.insert(key);

        int index = keyMap[key];
        bool isBlack = isBlackKey[key];

        if (isBlack && index < blackKeyButtons.size()) {
            blackKeyButtons[index]->setChecked(true);
            onBlackKeyPressed(index);
        } else if (!isBlack && index < whiteKeyButtons.size()) {
            whiteKeyButtons[index]->setChecked(true);
            onWhiteKeyPressed(index);
        }
    }
}

void PianoKeyboard::handleKeyRelease(int key) {
    if (keyMap.contains(key) && pressedKeys.contains(key)) {
        pressedKeys.remove(key);

        int index = keyMap[key];
        bool isBlack = isBlackKey[key];

        if (isBlack && index < blackKeyButtons.size()) {
            blackKeyButtons[index]->setChecked(false);
            onBlackKeyReleased(index);
        } else if (!isBlack && index < whiteKeyButtons.size()) {
            whiteKeyButtons[index]->setChecked(false);
            onWhiteKeyReleased(index);
        }
    }
}

void PianoKeyboard::onWhiteKeyPressed(int index) {
    if (index < whiteKeyFreqs.size()) {
        double frequency = whiteKeyFreqs[index];
        QString noteName = whiteKeyLabels[index];
        synth->noteOn(frequency);
        emit notePlayed(noteName, frequency);
    }
}

void PianoKeyboard::onWhiteKeyReleased(int index) {
    if (index < whiteKeyFreqs.size()) {
        double frequency = whiteKeyFreqs[index];
        QString noteName = whiteKeyLabels[index];
        synth->noteOff(frequency);
        emit noteStopped(noteName);
    }
}

void PianoKeyboard::onBlackKeyPressed(int index) {
    if (index < blackKeyFreqs.size()) {
        double frequency = blackKeyFreqs[index];
        QString noteName = blackKeyLabels[index];
        synth->noteOn(frequency);
        emit notePlayed(noteName, frequency);
    }
}

void PianoKeyboard::onBlackKeyReleased(int index) {
    if (index < blackKeyFreqs.size()) {
        double frequency = blackKeyFreqs[index];
        QString noteName = blackKeyLabels[index];
        synth->noteOff(frequency);
        emit noteStopped(noteName);
    }
}
