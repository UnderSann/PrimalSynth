#ifndef PIANOKEYBOARD_H
#define PIANOKEYBOARD_H

#include <QWidget>
#include <QHBoxLayout>
#include <QSet>
#include "SynthEngine.h"
#include "PianoKey.h"
#include "Constants.h"

class PianoKeyboard : public QWidget {
    Q_OBJECT

public:
    explicit PianoKeyboard(SynthEngine* synthEngine, QWidget* parent = nullptr);
    ~PianoKeyboard();

    void setTuningFrequency(double frequency);
    void setOctaveShift(int shift);
    void stopAllNotes();
    void setKeyboardFocus();
    void setupKeyboard();
    void handleKeyPress(int key);
    void handleKeyRelease(int key);

    // Добавляем метод для получения позиции центра выбранной октавы
    int getOctaveCenterPosition(int octaveShift) const;

private slots:
    void onKeyPressed(int index);
    void onKeyReleased(int index);

private:
    void generateFrequencies();
    void createPianoKeys();
    void positionBlackKeys();
    void setupPianoKeyMapping();
    double calculateFrequency(int index) const;

    SynthEngine* synth;
    QHBoxLayout* keyboardLayout;
    QVector<PianoKey*> whiteKeys;
    QVector<PianoKey*> blackKeys;
    QVector<PianoKey*> allKeys;
    QVector<double> allFrequencies;
    QVector<QString> allNoteNames;
    QVector<bool> isBlackKeyFlags;
    QMap<int, int> keyMap;
    QSet<int> pressedKeys;

    double tuningFrequency;
    int octaveShift;

    static const int TOTAL_KEYS = 88;

signals:
    void notePlayed(const QString& noteName, double frequency);
    void noteStopped(const QString& noteName);
};

#endif // PIANOKEYBOARD_H
