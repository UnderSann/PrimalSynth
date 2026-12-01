#include "PianoKeyboard.h"
#include <QDebug>
#include <cmath>
#include <QScrollArea>

PianoKeyboard::PianoKeyboard(SynthEngine* synthEngine, QWidget* parent)
    : QWidget(parent), synth(synthEngine)
{
    // Создаем layout для клавиатуры
    keyboardLayout = new QHBoxLayout(this);
    keyboardLayout->setSpacing(0);
    keyboardLayout->setContentsMargins(0, 0, 0, 0); // Убираем отступы для полной ширины

    // Генерируем частоты и создаем клавиатуру
    generateFrequencies();
    createPianoKeys();
    setupPianoKeyMapping();

    setFocusPolicy(Qt::StrongFocus);

    // Устанавливаем фиксированную высоту, но полную ширину
    setFixedHeight(220);
    setMinimumWidth(2000); // Минимальная ширина для 88 клавиш
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

PianoKeyboard::~PianoKeyboard() {
    qDeleteAll(allKeys);
}

void PianoKeyboard::generateFrequencies() {
    allFrequencies.clear();
    allNoteNames.clear();
    isBlackKeyFlags.clear();

    // Паттерн черных клавиш в октаве (true = черная)
    const bool octavePattern[12] = {
        false,  // C  (0) - белая
        true,   // C# (1) - черная
        false,  // D  (2) - белая
        true,   // D# (3) - черная
        false,  // E  (4) - белая
        false,  // F  (5) - белая
        true,   // F# (6) - черная
        false,  // G  (7) - белая
        true,   // G# (8) - черная
        false,  // A  (9) - белая
        true,   // A# (10) - черная
        false   // B  (11) - белая
    };

    // Названия нот в одной октаве
    const QString noteNames[12] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };

    // Генерация частот для 88 КЛАВИШ (A0 до C8)
    for (int i = 0; i < TOTAL_KEYS; i++) {
        // Расчет ноты: начинаем с A0
        int noteIndex = (i + 9) % 12;  // Сдвиг чтобы начать с A
        int octave = (i + 9) / 12;

        // Расчет частоты по формуле: f = 27.5 * 2^(n/12)
        double frequency = 27.5 * pow(2.0, i / 12.0);

        allFrequencies.append(frequency);
        allNoteNames.append(QString("%1%2").arg(noteNames[noteIndex]).arg(octave));
        isBlackKeyFlags.append(octavePattern[noteIndex]);
    }

    qDebug() << "Generated FULL piano keyboard with" << TOTAL_KEYS << "keys";
    qDebug() << "First key:" << allNoteNames.first() << allFrequencies.first() << "Hz";
    qDebug() << "Last key:" << allNoteNames.last() << allFrequencies.last() << "Hz";
}

void PianoKeyboard::createPianoKeys() {
    whiteKeys.clear();
    blackKeys.clear();
    allKeys.clear();

    // Сначала создаем все белые клавиши
    int whiteKeyCount = 0;
    for (int i = 0; i < TOTAL_KEYS; i++) {
        if (!isBlackKeyFlags[i]) {
            PianoKey* key = new PianoKey(allNoteNames[i], allFrequencies[i], false, this);
            key->setProperty("keyIndex", i);
            whiteKeys.append(key);
            allKeys.append(key);
            keyboardLayout->addWidget(key);

            connect(key, &PianoKey::pressed, this, [this, i]() { onKeyPressed(i); });
            connect(key, &PianoKey::released, this, [this, i]() { onKeyReleased(i); });

            whiteKeyCount++;
        }
    }

    qDebug() << "Created" << whiteKeyCount << "white keys";

    // Теперь создаем черные клавиши
    int blackKeyCount = 0;
    for (int i = 0; i < TOTAL_KEYS; i++) {
        if (isBlackKeyFlags[i]) {
            PianoKey* key = new PianoKey(allNoteNames[i], allFrequencies[i], true, this);
            key->setProperty("keyIndex", i);
            blackKeys.append(key);
            allKeys.append(key);
            blackKeyCount++;

            connect(key, &PianoKey::pressed, this, [this, i]() { onKeyPressed(i); });
            connect(key, &PianoKey::released, this, [this, i]() { onKeyReleased(i); });
        }
    }

    qDebug() << "Created" << blackKeyCount << "black keys";

    // Позиционируем черные клавиши
    positionBlackKeys();
}

void PianoKeyboard::positionBlackKeys() {
    int whiteKeyIndex = 0;
    int blackKeyIndex = 0;

    // Проходим по всем клавишам и позиционируем черные относительно белых
    for (int i = 0; i < TOTAL_KEYS && blackKeyIndex < blackKeys.size(); i++) {
        if (isBlackKeyFlags[i]) {
            // Находим позицию для черной клавиши
            if (whiteKeyIndex > 0 && whiteKeyIndex < whiteKeys.size()) {
                // Черные клавиши располагаются между белыми
                int whiteKeyWidth = 52;
                int blackKeyWidth = 32;

                // Вычисляем позицию
                int xPos = (whiteKeyIndex - 1) * whiteKeyWidth + whiteKeyWidth - blackKeyWidth / 2;
                blackKeys[blackKeyIndex]->move(xPos, 0);
                blackKeys[blackKeyIndex]->raise();
                blackKeys[blackKeyIndex]->show();

                blackKeyIndex++;
            }
        } else {
            whiteKeyIndex++;
        }
    }

    qDebug() << "Positioned" << blackKeyIndex << "black keys";
}

void PianoKeyboard::setupPianoKeyMapping() {
    keyMap.clear();
    pressedKeys.clear();

    // ПОЛНАЯ РАСКЛАДКА ДЛЯ 88 КЛАВИШ - НАЧИНАЕТСЯ С C

    // ОСНОВНАЯ РАСКЛАДКА - октава C4
    // cvbnm,./ = C D E F G A B C D E (C4-E5)
    keyMap[44] = 39;  // c -> C4 (index 39)
    keyMap[45] = 41;  // v -> D4 (index 41)
    keyMap[46] = 43;  // b -> E4 (index 43)
    keyMap[47] = 44;  // n -> F4 (index 44)
    keyMap[48] = 46;  // m -> G4 (index 46)
    keyMap[49] = 48;  // , -> A4 (index 48)
    keyMap[50] = 50;  // . -> B4 (index 50)
    keyMap[51] = 51;  // / -> C5 (index 51)
    keyMap[52] = 53;  // u -> D5 (index 53)
    keyMap[53] = 55;  // i -> E5 (index 55)


    // dfghjkl; = C# D# F# G# A# C# D# (C#4-D#5)
    keyMap[31] = 40;  // d -> C#4 (index 40)
    keyMap[32] = 42;  // f -> D#4 (index 42)
    keyMap[34] = 45;  // g -> F#4 (index 45)
    keyMap[35] = 47;  // h -> G#4 (index 47)
    keyMap[36] = 49;  // j -> A#4 (index 49)
    keyMap[38] = 52;  // k -> C#5 (index 52)
    keyMap[39] = 54;  // l -> D#5 (index 54)

    keyMap[16] = 51;  // c -> C4 (index 39)
    keyMap[17] = 53;  // v -> D4 (index 41)
    keyMap[18] = 55;  // b -> E4 (index 43)
    keyMap[19] = 56;  // n -> F4 (index 44)
    keyMap[20] = 58;  // m -> G4 (index 46)
    keyMap[21] = 60;  // , -> A4 (index 48)
    keyMap[22] = 62;  // . -> B4 (index 50)
    keyMap[23] = 63;  // / -> C5 (index 51)
    keyMap[24] = 65;  // u -> D5 (index 53)
    keyMap[25] = 67;  // i -> E5 (index 55)
    keyMap[26] = 68;  // i -> E5 (index 55)
    keyMap[27] = 70;  // i -> E5 (index 55)

    keyMap[3] = 52;  // d -> C#4 (index 40)
    keyMap[4] = 54;  // f -> D#4 (index 42)
    keyMap[6] = 57;  // g -> F#4 (index 45)
    keyMap[7] = 59;  // h -> G#4 (index 47)
    keyMap[8] = 61;  // j -> A#4 (index 49)
    keyMap[10] = 64;  // k -> C#5 (index 52)
    keyMap[11] = 66;  // l -> D#5 (index 54)
        keyMap[13] = 69;  // l -> D#5 (index 54)
    // dfghjkl; = C# D# F# G# A# C# D# (C#4-D#5)
    /*
    keyMap[21] = 40;  // d -> C#4 (index 40)
    keyMap[22] = 42;  // f -> D#4 (index 42)
    keyMap[24] = 45;  // g -> F#4 (index 45)
    keyMap[25] = 47;  // h -> G#4 (index 47)
    keyMap[26] = 49;  // j -> A#4 (index 49)
    keyMap[28] = 52;  // k -> C#5 (index 52)
    keyMap[29] = 54;  // l -> D#5 (index 54)
    keyMap[30] = 56;  // l -> D#5 (index 54)

    // ВТОРАЯ ОКТАВА - октава C5 и выше
    // qwertyuiop[ = C D E F G A B C D E F (C5-F6)
    keyMap[24] = 51;  // q -> C5 (index 51)
    keyMap[25] = 53;  // w -> D5 (index 53)
    keyMap[26] = 55;  // e -> E5 (index 55)
    keyMap[27] = 56;  // r -> F5 (index 56)
    keyMap[28] = 58;  // t -> G5 (index 58)
    keyMap[29] = 60;  // y -> A5 (index 60)
    keyMap[30] = 62;  // u -> B5 (index 62)
    keyMap[31] = 63;  // i -> C6 (index 63)
    keyMap[32] = 65;  // o -> D6 (index 65)
    keyMap[33] = 67;  // p -> E6 (index 67)
    keyMap[34] = 68;  // [ -> F6 (index 68)

    // Черные клавиши второй октавы
    // 2356790- = C# D# F# G# A# C# D# F# (C#5-F#6)
    keyMap[16] = 52;  // 2 -> C#5 (index 52)
    keyMap[17] = 54;  // 3 -> D#5 (index 54)
    keyMap[19] = 57;  // 5 -> F#5 (index 57)
    keyMap[20] = 59;  // 6 -> G#5 (index 59)
    keyMap[21] = 61;  // 7 -> A#5 (index 61)
    keyMap[23] = 64;  // 9 -> C#6 (index 64)
    keyMap[24] = 66;  // 0 -> D#6 (index 66)
    keyMap[26] = 69;  // - -> F#6 (index 69)
*/
    qDebug() << "Keyboard mapping initialized with" << keyMap.size() << "keys";
}

void PianoKeyboard::setKeyboardFocus() {
    setFocus();
    activateWindow();
}

void PianoKeyboard::setupKeyboard() {
    // Уже реализовано в конструкторе
}

void PianoKeyboard::handleKeyPress(int key) {
    if (keyMap.contains(key) && !pressedKeys.contains(key)) {
        int keyIndex = keyMap[key];

        if (keyIndex >= 0 && keyIndex < allKeys.size()) {
            pressedKeys.insert(key);

            qDebug() << "Key PRESS: code" << key << "->" << allNoteNames[keyIndex] << "index" << keyIndex;

            for (PianoKey* keyWidget : allKeys) {
                if (keyWidget->property("keyIndex").toInt() == keyIndex) {
                    keyWidget->setPressed(true);
                    onKeyPressed(keyIndex);
                    break;
                }
            }
        }
    }
}

void PianoKeyboard::handleKeyRelease(int key) {
    if (keyMap.contains(key) && pressedKeys.contains(key)) {
        int keyIndex = keyMap[key];

        if (keyIndex >= 0 && keyIndex < allKeys.size()) {
            pressedKeys.remove(key);

            for (PianoKey* keyWidget : allKeys) {
                if (keyWidget->property("keyIndex").toInt() == keyIndex) {
                    keyWidget->setPressed(false);
                    onKeyReleased(keyIndex);
                    break;
                }
            }
        }
    }
}

void PianoKeyboard::onKeyPressed(int index) {
    if (index < allFrequencies.size()) {
        synth->noteOn(allFrequencies[index]);
        emit notePlayed(allNoteNames[index], allFrequencies[index]);
    }
}

void PianoKeyboard::onKeyReleased(int index) {
    if (index < allFrequencies.size()) {
        synth->noteOff(allFrequencies[index]);
        emit noteStopped(allNoteNames[index]);
    }
}
