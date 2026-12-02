#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QScrollArea>
#include <QPushButton>
#include <QLabel>
#include <QPointer>
#include <QKeyEvent>
#include <QMouseEvent>
#include "SynthEngine.h"
#include "MixerPanel.h"
#include "PianoKeyboard.h"
#include "MidiManager.h"
#include "MidiArea.h"
#include "FirebaseManager.h"

class AccountDialog;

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
    void onOctaveShiftChanged(int shift);
    void onMidiConnected(const QString& portName);
    void onMidiDisconnected();
    void onAccountClicked();

private:
    void setupUI();
    void cleanup();
    void centerKeyboardInScroll(QScrollArea* scrollArea);
    void openPresetAccountDialog(int initialTab, bool focusSaveField);
    void setCurrentPresetName(const QString& name);

    int activeKeysCount;
    SynthEngine synth;

    QString currentPresetName;
    QLabel* currentPresetLabel;
    FirebaseManager* firebaseManager;
    QPointer<AccountDialog> accountDialog;
    QPushButton* accountButton;
    QScrollArea* mixerScrollArea;
    MixerPanel* mixerPanel;
    QScrollArea* pianoScrollArea;
    PianoKeyboard* pianoKeyboard;
    MidiManager* midiManager;
    MidiArea* midiArea;
};

#endif // MAINWINDOW_H
