#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QScrollArea>
#include <QKeyEvent>
#include <QMouseEvent>
#include "SynthEngine.h"
#include "MixerPanel.h"
#include "PianoKeyboard.h"
#include "MidiManager.h"
#include "MidiArea.h"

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
    //void onTuningChanged(double frequency);
    void onOctaveShiftChanged(int shift);

    // MIDI slots
    //void onMidiNoteOn(int note, int velocity);
   // void onMidiNoteOff(int note);
    void onMidiConnected(const QString& portName);
    void onMidiDisconnected();

private:
    void setupUI();
    void cleanup();
    void centerKeyboardInScroll(QScrollArea* scrollArea);

    // Изменяем порядок: сначала простые типы, потом указатели
    int activeKeysCount;
    SynthEngine synth;

    // Затем указатели в том порядке, в котором они инициализируются
    MixerPanel* mixerPanel;
    PianoKeyboard* pianoKeyboard;
    MidiManager* midiManager;  // Перемещаем перед MidiArea
    MidiArea* midiArea;
};

#endif // MAINWINDOW_H
