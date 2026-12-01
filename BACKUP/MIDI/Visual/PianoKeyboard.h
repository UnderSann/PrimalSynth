#ifndef PIANOKEYBOARD_H
#define PIANOKEYBOARD_H

#include <QWidget>
#include <QHBoxLayout>
#include <QSet>
#include <QMap>
#include "SynthEngine.h"
#include "PianoKey.h"

class PianoKeyboard : public QWidget {
    Q_OBJECT
public:
    explicit PianoKeyboard(SynthEngine* synthEngine, QWidget* parent = nullptr);
    ~PianoKeyboard();

    void setTuningFrequency(double frequency);
    void setOctaveShift(int shift);
    double getTuningFrequency() const { return tuningFrequency; }
    int getOctaveShift() const { return octaveShift; }

    // ДЕЛАЕМ ПУБЛИЧНЫМ
    int getOctaveCenterPosition(int octaveShift) const;

    void setKeyboardFocus();
    void setupKeyboard();
    void handleKeyPress(int key);
    void handleKeyRelease(int key);

    // ДОБАВЛЯЕМ метод для обновления активных нот
    void updateActiveNotesFrequencies();

public slots:
    void onTuningChanged(double frequency);
    //MIDI
    void onMidiNoteOn(int note, int velocity);  // ДОБАВЛЯЕМ
    void onMidiNoteOff(int note);               // ДОБАВЛЯЕМ

signals:
    void notePlayed(const QString& noteName, double frequency);
    void noteStopped(const QString& noteName);

private slots:
    void onKeyPressed(int index);
    void onKeyReleased(int index);

private:
    void setupUI();
    void generateFrequencies();
    void createPianoKeys();
    void positionBlackKeys();
    void setupPianoKeyMapping();
    double calculateFrequency(int index) const;
    void stopAllNotes();

    SynthEngine* synth;
    QHBoxLayout* keyboardLayout;
    //MIDI
    QSet<int> midiActiveNotes; // Для отслеживания MIDI-нот

    QVector<double> allFrequencies;
    QVector<QString> allNoteNames;
    QVector<bool> isBlackKeyFlags;

    QVector<PianoKey*> whiteKeys;
    QVector<PianoKey*> blackKeys;
    QVector<PianoKey*> allKeys;

    QMap<int, int> keyMap; // keyCode -> visualIndex
    QSet<int> pressedKeys;

    double tuningFrequency;
    int octaveShift;

    static const int TOTAL_KEYS = 88;
};

#endif // PIANOKEYBOARD_H
