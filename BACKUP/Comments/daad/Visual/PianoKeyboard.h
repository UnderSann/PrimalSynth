#ifndef PIANOKEYBOARD_H
#define PIANOKEYBOARD_H

#include <QWidget>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVector>
#include <QMap>
#include <QSet>
#include <QSpacerItem>
#include <QKeyEvent>
#include "SynthEngine.h"

class PianoKeyboard : public QWidget {
    Q_OBJECT
public:
    explicit PianoKeyboard(SynthEngine* synthEngine, QWidget* parent = nullptr);
    ~PianoKeyboard();

    void setupKeyboard();

    // Обработка внешних событий клавиатуры
    void handleKeyPress(int key);
    void handleKeyRelease(int key);

    // Установка фокуса для клавиатуры
    void setKeyboardFocus();

signals:
    void notePlayed(const QString& noteName, double frequency);
    void noteStopped(const QString& noteName);

private slots:
    void onWhiteKeyPressed(int index);
    void onWhiteKeyReleased(int index);
    void onBlackKeyPressed(int index);
    void onBlackKeyReleased(int index);

private:
    void createWhiteKeys();
    void createBlackKeys();
    void setupKeyAppearance();
    QPushButton* createKeyButton(const QString& text, bool isBlackKey);
    void setupPianoKeyMapping(); // Добавляем объявление метода

    SynthEngine* synth;
    QHBoxLayout* keyboardLayout;

    QVector<QPushButton*> whiteKeyButtons;
    QVector<QPushButton*> blackKeyButtons;

    // Частоты для октавы C4-C5
    QVector<double> whiteKeyFreqs;
    QVector<double> blackKeyFreqs;
    QStringList whiteKeyLabels;
    QStringList blackKeyLabels;

    QMap<int, int> keyMap;       // Qt::Key -> index in key vectors
    QMap<int, bool> isBlackKey;  // Qt::Key -> is black key
    QSet<int> pressedKeys;       // Currently pressed physical keys
};

#endif // PIANOKEYBOARD_H
