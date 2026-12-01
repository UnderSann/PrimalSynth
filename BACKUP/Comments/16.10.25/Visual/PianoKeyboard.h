#ifndef PIANOKEYBOARD_H
#define PIANOKEYBOARD_H

#include <QWidget>
#include <QHBoxLayout>
#include <QMap>
#include <QSet>
#include "SynthEngine.h"
#include "PianoKey.h"

class PianoKeyboard : public QWidget {
    Q_OBJECT
public:
    explicit PianoKeyboard(SynthEngine* synthEngine, QWidget* parent = nullptr);
    ~PianoKeyboard();

    void setTuningFrequency(double frequency);
    void setOctaveShift(int shift);
    void setKeyboardFocus();
    void setupKeyboard();
    void handleKeyPress(int key);
    void handleKeyRelease(int key);
    void stopAllNotes(); // Новый метод

signals:
    void notePlayed(const QString& noteName, double frequency);
    void noteStopped(const QString& noteName);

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

    QList<double> allFrequencies;
    QList<QString> allNoteNames;
    QList<bool> isBlackKeyFlags;

    QList<PianoKey*> whiteKeys;
    QList<PianoKey*> blackKeys;
    QList<PianoKey*> allKeys;

    QMap<int, int> keyMap; // scancode -> key index
    QSet<int> pressedKeys;

    // Новые параметры
    double tuningFrequency;
    int octaveShift;

    static const int TOTAL_KEYS = 88;
};

#endif // PIANOKEYBOARD_H
