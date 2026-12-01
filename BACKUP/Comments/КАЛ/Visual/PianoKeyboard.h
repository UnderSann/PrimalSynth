#ifndef PIANOKEYBOARD_H
#define PIANOKEYBOARD_H

#include <QWidget>
#include <QHBoxLayout>
#include <QVector>
#include <QMap>
#include <QSet>
#include "SynthEngine.h"
#include "PianoKey.h"

class PianoKeyboard : public QWidget {
    Q_OBJECT

public:
    explicit PianoKeyboard(SynthEngine* synthEngine, QWidget* parent = nullptr);
    ~PianoKeyboard();

    void setKeyboardFocus();
    void handleKeyPress(int key);
    void handleKeyRelease(int key);
signals:
    void notePlayed(const QString& noteName, double frequency);
    void noteStopped(const QString& noteName);

protected:
    void resizeEvent(QResizeEvent* event) override;
private:
    void generateFullKeyboard();
    void setupPianoKeyMapping();

    void onWhiteKeyPressed(int index);
    void onWhiteKeyReleased(int index);
    void onBlackKeyPressed(int index);
    void onBlackKeyReleased(int index);

    SynthEngine* synth;
    QHBoxLayout* keyboardLayout;

    QVector<PianoKey*> whiteKeys;
    QVector<PianoKey*> blackKeys;
    QMap<int, int> keyMap;
    QMap<int, bool> isBlackKey;
    QSet<int> pressedKeys;
};

#endif // PIANOKEYBOARD_H
