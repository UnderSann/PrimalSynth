#include "PianoKeyboard.h"
#include <QDebug>

PianoKeyboard::PianoKeyboard(SynthEngine* synthEngine, QWidget* parent)
    : QWidget(parent), synth(synthEngine)
{
    keyboardLayout = new QHBoxLayout(this);
    keyboardLayout->setSpacing(0);
    keyboardLayout->setContentsMargins(10, 0, 10, 0);

    // Частоты и подписи клавиш
    whiteKeyFreqs = {261.63, 293.66, 329.63, 349.23, 392.00, 440.00, 493.88, 523.25};
    blackKeyFreqs = {277.18, 311.13, 369.99, 415.30, 466.16};
    whiteKeyLabels = {"C", "D", "E", "F", "G", "A", "B", "C"};
    blackKeyLabels = {"C#", "D#", "F#", "G#", "A#"};

    setupKeyboard();
    setupPianoKeyMapping();

    setFocusPolicy(Qt::StrongFocus);
}

PianoKeyboard::~PianoKeyboard() = default;

void PianoKeyboard::setKeyboardFocus() {
    setFocus();
    activateWindow();
}

void PianoKeyboard::setupKeyboard() {
    createWhiteKeys();
    createBlackKeys();
}

void PianoKeyboard::createWhiteKeys() {
    for (int i = 0; i < whiteKeyFreqs.size(); ++i) {
        auto* key = new PianoKey(whiteKeyLabels[i], whiteKeyFreqs[i], false, this);
        whiteKeys.append(key);
        keyboardLayout->addWidget(key);

        connect(key, &PianoKey::pressed, this, [this, i]() { onWhiteKeyPressed(i); });
        connect(key, &PianoKey::released, this, [this, i]() { onWhiteKeyReleased(i); });
    }
}

void PianoKeyboard::createBlackKeys() {
    // Смещения черных клавиш относительно левого края
    static const QVector<int> blackOffsets = {35, 85, 185, 235, 285};

    for (int i = 0; i < blackKeyFreqs.size(); ++i) {
        auto* key = new PianoKey(blackKeyLabels[i], blackKeyFreqs[i], true, this);
        blackKeys.append(key);
        key->raise();           // поверх белых
        key->move(blackOffsets[i], 0);

        connect(key, &PianoKey::pressed, this, [this, i]() { onBlackKeyPressed(i); });
        connect(key, &PianoKey::released, this, [this, i]() { onBlackKeyReleased(i); });
    }
}

void PianoKeyboard::setupPianoKeyMapping() {
    keyMap.clear();
    isBlackKey.clear();

    // Белые клавиши
    keyMap[44] = 0; isBlackKey[44] = false; // Z -> C
    keyMap[45] = 1; isBlackKey[45] = false; // X -> D
    keyMap[46] = 2; isBlackKey[46] = false; // C -> E
    keyMap[47] = 3; isBlackKey[47] = false; // V -> F
    keyMap[48] = 4; isBlackKey[48] = false; // B -> G
    keyMap[49] = 5; isBlackKey[49] = false; // N -> A
    keyMap[50] = 6; isBlackKey[50] = false; // M -> B
    keyMap[51] = 7; isBlackKey[51] = false; // , -> C5

    // Черные клавиши
    keyMap[31] = 0; isBlackKey[31] = true;  // S -> C#
    keyMap[32] = 1; isBlackKey[32] = true;  // D -> D#
    keyMap[34] = 2; isBlackKey[34] = true;  // G -> F#
    keyMap[35] = 3; isBlackKey[35] = true;  // H -> G#
    keyMap[36] = 4; isBlackKey[36] = true;  // J -> A#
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

void PianoKeyboard::onWhiteKeyPressed(int index) {
    if (index >= whiteKeyFreqs.size()) return;
    synth->noteOn(whiteKeyFreqs[index]);
    emit notePlayed(whiteKeyLabels[index], whiteKeyFreqs[index]);
}

void PianoKeyboard::onWhiteKeyReleased(int index) {
    if (index >= whiteKeyFreqs.size()) return;
    synth->noteOff(whiteKeyFreqs[index]);
    emit noteStopped(whiteKeyLabels[index]);
}

void PianoKeyboard::onBlackKeyPressed(int index) {
    if (index >= blackKeyFreqs.size()) return;
    synth->noteOn(blackKeyFreqs[index]);
    emit notePlayed(blackKeyLabels[index], blackKeyFreqs[index]);
}

void PianoKeyboard::onBlackKeyReleased(int index) {
    if (index >= blackKeyFreqs.size()) return;
    synth->noteOff(blackKeyFreqs[index]);
    emit noteStopped(blackKeyLabels[index]);
}
