//NoteFrequences.h
#ifndef NOTEFREQUENCIES_H
#define NOTEFREQUENCIES_H

#include <QVector>
#include <QString>
#include <QMap>

struct Note {
    QString name;
    double frequency;
    bool isBlackKey;
    int octave;
};

namespace NoteFrequencies {

// Полная октава C4-C5
const QVector<Note> OCTAVE_C4 = {
    {"C", 261.63, false, 4},
    {"C#", 277.18, true, 4},
    {"D", 293.66, false, 4},
    {"D#", 311.13, true, 4},
    {"E", 329.63, false, 4},
    {"F", 349.23, false, 4},
    {"F#", 369.99, true, 4},
    {"G", 392.00, false, 4},
    {"G#", 415.30, true, 4},
    {"A", 440.00, false, 4},
    {"A#", 466.16, true, 4},
    {"B", 493.88, false, 4},
    {"C", 523.25, false, 5}
};

// Получить все белые клавиши для октавы
QVector<Note> getWhiteKeys(int startOctave = 4, int endOctave = 5);

// Получить все черные клавиши для октавы
QVector<Note> getBlackKeys(int startOctave = 4, int endOctave = 5);

// Получить ноту по имени (например "C4", "A#4")
Note getNoteByName(const QString& name);

// Получить частоту по имени ноты
double getFrequency(const QString& noteName);
}

#endif // NOTEFREQUENCIES_H
