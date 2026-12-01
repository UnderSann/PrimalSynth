#include "PianoKeyboard.h"
#include <QDebug>
#include <cmath>

PianoKeyboard::PianoKeyboard(SynthEngine* synthEngine, QWidget* parent)
    : QWidget(parent), synth(synthEngine), tuningFrequency(440.0), octaveShift(0) {
    // Создаем layout для клавиатуры
    keyboardLayout = new QHBoxLayout(this);
    keyboardLayout->setSpacing(0);
    keyboardLayout->setContentsMargins(0, 0, 0, 0);

    // Генерируем частоты и создаем клавиатуру
    generateFrequencies();
    createPianoKeys();
    setupPianoKeyMapping();

    setFocusPolicy(Qt::StrongFocus);

    // Устанавливаем фиксированную высоту, но полную ширину
    setFixedHeight(220);
    setMinimumWidth(2000);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

PianoKeyboard::~PianoKeyboard() {
    qDeleteAll(allKeys);
}

double PianoKeyboard::calculateFrequency(int index) const {
    const int A4_INDEX = 49;

    // Расчет полутонов от A4
    double semitonesFromA4 = index - A4_INDEX;

    // Применяем пользовательскую настройку
    double baseFrequency = tuningFrequency;

    // УБИРАЕМ сдвиг октав отсюда - теперь он применяется в onKeyPressed/onKeyReleased
    // semitonesFromA4 += octaveShift * 12; // УДАЛИ ЭТУ СТРОКУ

    // Расчет частоты: f = base * 2^(n/12)
    return baseFrequency * std::pow(2.0, semitonesFromA4 / 12.0);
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

        // Используем новую функцию расчета частоты
        double frequency = calculateFrequency(i);

        allFrequencies.append(frequency);
        allNoteNames.append(QString("%1%2").arg(noteNames[noteIndex]).arg(octave));
        isBlackKeyFlags.append(octavePattern[noteIndex]);
    }

    qDebug() << "Generated piano keyboard with tuning:" << tuningFrequency << "Hz, octave shift:" << octaveShift;
    qDebug() << "First key:" << allNoteNames.first() << allFrequencies.first() << "Hz";
    qDebug() << "Last key:" << allNoteNames.last() << allFrequencies.last() << "Hz";
}

void PianoKeyboard::setTuningFrequency(double frequency) {
    stopAllNotes();
    if (frequency >= 415.0 && frequency <= 460.0) {

        // Очищаем множество нажатых клавиш
        pressedKeys.clear();

        tuningFrequency = frequency;
        // Перегенерируем частоты
        for (int i = 0; i < TOTAL_KEYS; i++) {
            allFrequencies[i] = calculateFrequency(i);
        }
        qDebug() << "Tuning updated to:" << tuningFrequency << "Hz";

        // Обновляем отладочную информацию
        qDebug() << "Middle A:" << allNoteNames[49] << allFrequencies[49] << "Hz";

    }
}

void PianoKeyboard::setOctaveShift(int shift) {
    // Ограничиваем сдвиг разумными пределами (-3 до +3 октавы)
    stopAllNotes();
    if (shift >= -3 && shift <= 3) {
        octaveShift = shift;

        // НЕ перегенерируем частоты - они остаются базовыми
        // for (int i = 0; i < TOTAL_KEYS; i++) {
        //     allFrequencies[i] = calculateFrequency(i);
        // }

        qDebug() << "Octave shift updated to:" << octaveShift << "octaves";
        qDebug() << "Now keys will be shifted by:" << (octaveShift * 12) << "positions";
    }
}
void PianoKeyboard::stopAllNotes() {
    // Останавливаем все ноты в синтезаторе
    for (int i = 0; i < allFrequencies.size(); i++) {
        synth->noteOff(allFrequencies[i]);
    }

    // Сбрасываем визуальное состояние всех клавиш
    for (PianoKey* key : allKeys) {
        key->setPressed(false);
    }

    // Очищаем множество нажатых клавиш
    pressedKeys.clear();

    qDebug() << "All notes stopped";
}
// Остальные методы остаются без изменений...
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
}

void PianoKeyboard::setupPianoKeyMapping() {
    keyMap.clear();
    pressedKeys.clear();

    // Раскладка клавиатуры (оставляем вашу существующую)
    keyMap[44] = 39;  // c -> C4
    keyMap[45] = 41;  // v -> D4
    keyMap[46] = 43;  // b -> E4
    keyMap[47] = 44;  // n -> F4
    keyMap[48] = 46;  // m -> G4
    keyMap[49] = 48;  // , -> A4
    keyMap[50] = 50;  // . -> B4
    keyMap[51] = 51;  // / -> C5
    keyMap[52] = 53;  // u -> D5
    keyMap[53] = 55;  // i -> E5

    keyMap[31] = 40;  // d -> C#4
    keyMap[32] = 42;  // f -> D#4
    keyMap[34] = 45;  // g -> F#4
    keyMap[35] = 47;  // h -> G#4
    keyMap[36] = 49;  // j -> A#4
    keyMap[38] = 52;  // k -> C#5
    keyMap[39] = 54;  // l -> D#5

    keyMap[16] = 51;  // c -> C4
    keyMap[17] = 53;  // v -> D4
    keyMap[18] = 55;  // b -> E4
    keyMap[19] = 56;  // n -> F4
    keyMap[20] = 58;  // m -> G4
    keyMap[21] = 60;  // , -> A4
    keyMap[22] = 62;  // . -> B4
    keyMap[23] = 63;  // / -> C5
    keyMap[24] = 65;  // u -> D5
    keyMap[25] = 67;  // i -> E5
    keyMap[26] = 68;  // o -> F5
    keyMap[27] = 70;  // p -> G5

    keyMap[3] = 52;   // 2 -> C#5
    keyMap[4] = 54;   // 3 -> D#5
    keyMap[6] = 57;   // 5 -> F#5
    keyMap[7] = 59;   // 6 -> G#5
    keyMap[8] = 61;   // 7 -> A#5
    keyMap[10] = 64;  // 9 -> C#6
    keyMap[11] = 66;  // 0 -> D#6
    keyMap[13] = 69;  // = -> F#6
}

void PianoKeyboard::setKeyboardFocus() {
    setFocus();
    activateWindow();
    /*
    raise();
    setFocusPolicy(Qt::StrongFocus);
    setFocus();*/
}

void PianoKeyboard::setupKeyboard() {
    // Уже реализовано в конструкторе
}

void PianoKeyboard::handleKeyPress(int key) {
    if (keyMap.contains(key) && !pressedKeys.contains(key)) {
        int visualIndex = keyMap[key] + (octaveShift * 12);  // СДВИГАЕМ ВИЗУАЛЬНЫЙ ИНДЕКС

        if (visualIndex >= 0 && visualIndex < allKeys.size()) {
            pressedKeys.insert(key);

            for (PianoKey* keyWidget : allKeys) {
                if (keyWidget->property("keyIndex").toInt() == visualIndex) {
                    keyWidget->setPressed(true);
                    onKeyPressed(visualIndex);  // Передаем уже сдвинутый индекс
                    break;
                }
            }
        }
    }
}

void PianoKeyboard::handleKeyRelease(int key) {
    if (keyMap.contains(key) && pressedKeys.contains(key)) {
        int visualIndex = keyMap[key] + (octaveShift * 12);  // СДВИГАЕМ ВИЗУАЛЬНЫЙ ИНДЕКС

        if (visualIndex >= 0 && visualIndex < allKeys.size()) {
            pressedKeys.remove(key);

            for (PianoKey* keyWidget : allKeys) {
                if (keyWidget->property("keyIndex").toInt() == visualIndex) {
                    keyWidget->setPressed(false);
                    onKeyReleased(visualIndex);  // Передаем уже сдвинутый индекс
                    break;
                }
            }
        }
    }
}

void PianoKeyboard::onKeyPressed(int index) {
    // Теперь index УЖЕ сдвинут, используем его как есть
    if (index >= 0 && index < allFrequencies.size()) {
        synth->noteOn(allFrequencies[index]);
        emit notePlayed(allNoteNames[index], allFrequencies[index]);
        qDebug() << "Key pressed:" << index << allNoteNames[index];
    } else {
        qDebug() << "Key out of range:" << index;
    }
}

void PianoKeyboard::onKeyReleased(int index) {
    // Теперь index УЖЕ сдвинут, используем его как есть
    if (index >= 0 && index < allFrequencies.size()) {
        synth->noteOff(allFrequencies[index]);
        emit noteStopped(allNoteNames[index]);
        qDebug() << "Key released:" << index << allNoteNames[index];
    }
}
