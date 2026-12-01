#include "NoteFrequencies.h"

QVector<Note> NoteFrequencies::getWhiteKeys(int startOctave, int endOctave) {
    QVector<Note> whiteKeys;
    for (const Note& note : OCTAVE_C4) {
        if (!note.isBlackKey && note.octave >= startOctave && note.octave <= endOctave) {
            whiteKeys.append(note);
        }
    }
    return whiteKeys;
}

QVector<Note> NoteFrequencies::getBlackKeys(int startOctave, int endOctave) {
    QVector<Note> blackKeys;
    for (const Note& note : OCTAVE_C4) {
        if (note.isBlackKey && note.octave >= startOctave && note.octave <= endOctave) {
            blackKeys.append(note);
        }
    }
    return blackKeys;
}

Note NoteFrequencies::getNoteByName(const QString& name) {
    for (const Note& note : OCTAVE_C4) {
        if (note.name + QString::number(note.octave) == name) {
            return note;
        }
    }
    return Note{"C", 261.63, false, 4}; // fallback
}

double NoteFrequencies::getFrequency(const QString& noteName) {
    return getNoteByName(noteName).frequency;
}
