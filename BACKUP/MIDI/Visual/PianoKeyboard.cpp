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
void PianoKeyboard::stopAllNotes() {
    // Останавливаем все ноты в синтезаторе по keyIndex (а не по frequency)
    for (int i = 0; i < TOTAL_KEYS; i++) {
        synth->noteOff(i);
    }

    // Сбрасываем визуальное состояние всех клавиш
    for (PianoKey* key : allKeys) {
        key->setPressed(false);
    }

    // Очищаем множество нажатых клавиш
    pressedKeys.clear();
    qDebug() << "All notes stopped - octave shift";
}
double PianoKeyboard::calculateFrequency(int index) const {
    const int A4_INDEX = 48;

    // Расчет полутонов от A4
    double semitonesFromA4 = index - A4_INDEX;

    // Применяем пользовательскую настройку
    double baseFrequency = tuningFrequency;

    return baseFrequency * std::pow(2.0, semitonesFromA4 / 12.0);
}
void PianoKeyboard::onMidiNoteOn(int note, int velocity) {
    int keyIndex = note - 21;

    if (keyIndex >= 0 && keyIndex < TOTAL_KEYS) {
        midiActiveNotes.insert(keyIndex);

        // Визуально подсвечиваем клавишу
        for (PianoKey* keyWidget : allKeys) {
            if (keyWidget->property("keyIndex").toInt() == keyIndex) {
                keyWidget->setPressed(true);
                break;
            }
        }

        qDebug() << "MIDI Note On -> Key:" << keyIndex << allNoteNames[keyIndex];
    }
}

void PianoKeyboard::onMidiNoteOff(int note) {
    int keyIndex = note - 21;

    if (keyIndex >= 0 && keyIndex < TOTAL_KEYS) {
        midiActiveNotes.remove(keyIndex);

        // Снимаем визуальное выделение
        for (PianoKey* keyWidget : allKeys) {
            if (keyWidget->property("keyIndex").toInt() == keyIndex) {
                keyWidget->setPressed(false);
                break;
            }
        }

        qDebug() << "MIDI Note Off -> Key:" << keyIndex << allNoteNames[keyIndex];
    }
}
int PianoKeyboard::getOctaveCenterPosition(int octaveShift) const {
    // Определяем центральную ноту для каждой октавы
    // C4 (индекс 39) - это центральная нота при octaveShift = 0

    int centerNoteIndex = 48 + ((octaveShift) * 12)+5; // C4 + сдвиг октавы

    // Ограничиваем индекс в пределах клавиатуры
    centerNoteIndex = std::max(0, std::min(centerNoteIndex, TOTAL_KEYS - 1));

    // Находим соответствующую белую клавишу
    int whiteKeyIndex = 0;
    for (int i = 0; i <= centerNoteIndex; i++) {
        if (!isBlackKeyFlags[i]) {
            whiteKeyIndex++;
        }
    }

    // Вычисляем позицию в пикселях (предполагая ширину белой клавиши 52px)
    int centerPosition = (whiteKeyIndex - 1) * 52 - 26; // Центр клавиши

    qDebug() << "Octave center for shift" << octaveShift << ":"
             << "note index:" << centerNoteIndex
             << "white key:" << whiteKeyIndex
             << "position:" << centerPosition;

    return centerPosition;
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

// ОСТАВЛЯЕМ ТОЛЬКО ОДИН ЭКЗЕМПЛЯР ЭТОГО МЕТОДА
void PianoKeyboard::setTuningFrequency(double frequency) {
    if (frequency >= 415.0 && frequency <= 460.0) {
        tuningFrequency = frequency;
        // Перегенерируем частоты
        for (int i = 0; i < TOTAL_KEYS; i++) {
            allFrequencies[i] = calculateFrequency(i);
        }
        qDebug() << "Tuning updated to:" << tuningFrequency << "Hz";
        qDebug() << "Middle A:" << allNoteNames[49] << allFrequencies[49] << "Hz";
        updateActiveNotesFrequencies();
    }
}

void PianoKeyboard::onTuningChanged(double frequency) {
    setTuningFrequency(frequency);
}

void PianoKeyboard::updateActiveNotesFrequencies() {
    // Передаем лямбду для получения новых частот по keyIndex
    synth->updateActiveNotesFrequencies([this](int keyIndex) {
        if (keyIndex >= 0 && keyIndex < allFrequencies.size()) {
            double newFrequency = allFrequencies[keyIndex];
            qDebug() << "Updating frequency for key" << keyIndex << "to" << newFrequency << "Hz";
            return newFrequency;
        }
        return 0.0;
    });
}

void PianoKeyboard::setOctaveShift(int shift) {
    if (shift >= -3 && shift <= 3) {
        // СНАЧАЛА останавливаем все ноты
        stopAllNotes();

        // ПОТОМ меняем октаву
        octaveShift = shift;

        qDebug() << "Octave shift updated to:" << octaveShift << "octaves";
        qDebug() << "Now keys will be shifted by:" << (octaveShift * 12) << "positions";
    }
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

    using namespace Constants::PianoMapping;

    // ПРОСТОЙ СПОСОБ: один цикл для всего
    for (size_t i = 0; i < MAPPING_COUNT; i++) {
        const KeyMapping& mapping = KEY_MAPPINGS[i];
        keyMap[mapping.keyCode] = mapping.midiNote;

        // Для отладки можно выводить описание
        qDebug() << "Mapped:" << mapping.description;
    }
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
    if (index >= 0 && index < allFrequencies.size()) {
        // ИСПРАВЛЯЕМ: передаем ДВА аргумента - keyIndex и frequency
        synth->noteOn(index, allFrequencies[index]);
        emit notePlayed(allNoteNames[index], allFrequencies[index]);
        qDebug() << "Key pressed:" << index << allNoteNames[index] << "at" << allFrequencies[index] << "Hz";
    } else {
        qDebug() << "Key out of range:" << index;
    }
}

void PianoKeyboard::onKeyReleased(int index) {
    if (index >= 0 && index < allFrequencies.size()) {
        // ИСПРАВЛЯЕМ: передаем keyIndex
        synth->noteOff(index);
        emit noteStopped(allNoteNames[index]);
        qDebug() << "Key released:" << index << allNoteNames[index];
    }
}
