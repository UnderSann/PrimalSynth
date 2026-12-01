#include "PianoKeyboard.h"
#include <QDebug>
#include <cmath>

PianoKeyboard::PianoKeyboard(SynthEngine* synthEngine, QWidget* parent)
    : QWidget(parent), synth(synthEngine)
{
    keyboardLayout = new QHBoxLayout(this);
    keyboardLayout->setSpacing(0);
    keyboardLayout->setContentsMargins(10, 0, 10, 0);

    generateFullKeyboard();      // ✅ теперь объявлена
    setupPianoKeyMapping();

    setFocusPolicy(Qt::StrongFocus);
}

PianoKeyboard::~PianoKeyboard() = default;

// ============================================================
// Генерация всех 88 клавиш
// ============================================================
void PianoKeyboard::generateFullKeyboard()
{
    const int totalKeys = 88;
    const int startMidi = 21;
    const double A4_FREQ = 440.0;
    const int A4_MIDI = 69;

    whiteKeys.clear();
    blackKeys.clear();

    QVector<int> blackPattern = {1, 3, 6, 8, 10};

    int whiteIndex = 0;
    for (int midi = startMidi; midi < startMidi + totalKeys; ++midi) {
        double freq = A4_FREQ * pow(2.0, (midi - A4_MIDI) / 12.0);
        int noteInOctave = midi % 12;
        bool isBlack = blackPattern.contains(noteInOctave);

        QString noteName;
        switch (noteInOctave) {
        case 0: noteName = "C"; break;
        case 1: noteName = "C#"; break;
        case 2: noteName = "D"; break;
        case 3: noteName = "D#"; break;
        case 4: noteName = "E"; break;
        case 5: noteName = "F"; break;
        case 6: noteName = "F#"; break;
        case 7: noteName = "G"; break;
        case 8: noteName = "G#"; break;
        case 9: noteName = "A"; break;
        case 10: noteName = "A#"; break;
        case 11: noteName = "B"; break;
        }

        if (!isBlack) {
            auto* whiteKey = new PianoKey(noteName, freq, false, this);
            whiteKeys.append(whiteKey);
            keyboardLayout->addWidget(whiteKey);

            connect(whiteKey, &PianoKey::pressed, this, [this, whiteIndex]() { onWhiteKeyPressed(whiteIndex); });
            connect(whiteKey, &PianoKey::released, this, [this, whiteIndex]() { onWhiteKeyReleased(whiteIndex); });
            whiteIndex++;
        } else {
            auto* blackKey = new PianoKey(noteName, freq, true, this);
            blackKeys.append(blackKey);
            blackKey->raise();
            blackKey->show();

            connect(blackKey, &PianoKey::pressed, this, [this, blackKey]() { onBlackKeyPressed(blackKeys.indexOf(blackKey)); });
            connect(blackKey, &PianoKey::released, this, [this, blackKey]() { onBlackKeyReleased(blackKeys.indexOf(blackKey)); });
        }
    }
}

// ============================================================
// Раскладка черных клавиш при изменении размера
// ============================================================
void PianoKeyboard::resizeEvent(QResizeEvent*)
{
    int whiteCounter = 0;
    for (int i = 0; i < whiteKeys.size(); ++i) {
        int notePattern = i % 7;
        if (notePattern == 0 || notePattern == 1 || notePattern == 3 || notePattern == 4 || notePattern == 5) {
            if (whiteCounter < blackKeys.size()) {
                auto* white = whiteKeys[i];
                auto* black = blackKeys[whiteCounter];
                int blackX = white->x() + white->width() * 0.7;
                black->move(blackX, 0);
                black->raise();
                whiteCounter++;
            }
        }
    }
}

// ============================================================
// Работа с клавиатурой
// ============================================================
void PianoKeyboard::setKeyboardFocus() {
    setFocus();
    activateWindow();
}

void PianoKeyboard::handleKeyPress(int key) {
    if (keyMap.contains(key) && !pressedKeys.contains(key)) {
        pressedKeys.insert(key);
        int index = keyMap[key];
        bool black = isBlackKey[key];

        if (black && index < blackKeys.size()) blackKeys[index]->setPressDepth(5);
        else if (!black && index < whiteKeys.size()) whiteKeys[index]->setPressDepth(5);

        if (black) onBlackKeyPressed(index);
        else onWhiteKeyPressed(index);
    }
}

void PianoKeyboard::handleKeyRelease(int key) {
    if (keyMap.contains(key) && pressedKeys.contains(key)) {
        pressedKeys.remove(key);
        int index = keyMap[key];
        bool black = isBlackKey[key];

        if (black && index < blackKeys.size()) blackKeys[index]->setPressDepth(0);
        else if (!black && index < whiteKeys.size()) whiteKeys[index]->setPressDepth(0);

        if (black) onBlackKeyReleased(index);
        else onWhiteKeyReleased(index);
    }
}

// ============================================================
// Взаимодействие с синтезатором
// ============================================================
void PianoKeyboard::onWhiteKeyPressed(int index) {
    if (index >= whiteKeys.size()) return;
    synth->noteOn(whiteKeys[index]->frequency());
}

void PianoKeyboard::onWhiteKeyReleased(int index) {
    if (index >= whiteKeys.size()) return;
    synth->noteOff(whiteKeys[index]->frequency());
}

void PianoKeyboard::onBlackKeyPressed(int index) {
    if (index >= blackKeys.size()) return;
    synth->noteOn(blackKeys[index]->frequency());
}

void PianoKeyboard::onBlackKeyReleased(int index) {
    if (index >= blackKeys.size()) return;
    synth->noteOff(blackKeys[index]->frequency());
}

// ============================================================
// Заглушка для будущего маппинга клавиатуры
// ============================================================
void PianoKeyboard::setupPianoKeyMapping() {
    keyMap.clear();
    isBlackKey.clear();
}
