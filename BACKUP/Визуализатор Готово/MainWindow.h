#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QScrollArea>
#include <QKeyEvent> // ДОБАВЬТЕ ЭТУ СТРОКУ
#include <QMouseEvent> // ДОБАВЬТЕ И ЭТУ СТРОКУ

// Другие includes...
#include "SynthEngine.h"
#include "MixerPanel.h"
#include "PianoKeyboard.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private slots:
    void onNotePlayed(const QString& noteName, double frequency);
    void onNoteStopped(const QString& noteName);
    void onTuningChanged(double frequency);
    void onOctaveShiftChanged(int shift);
    void updateActiveKeysDisplay();

private:
    void setupUI();
    void cleanup();
    void centerKeyboardInScroll(QScrollArea* scrollArea);

    SynthEngine synth;
    MixerPanel* mixerPanel;
    PianoKeyboard* pianoKeyboard;
    int activeKeysCount;
};

#endif // MAINWINDOW_H
