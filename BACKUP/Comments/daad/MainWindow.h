#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStatusBar>
#include "SynthEngine.h"
#include "PianoKeyboard.h"
#include "MixerPanel.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
protected:
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;    // Добавьте
    void focusOutEvent(QFocusEvent *event) override;   // Добавьте

private slots:
    void onNotePlayed(const QString& noteName, double frequency);
    void onNoteStopped(const QString& noteName);
    void updateActiveKeysDisplay();

private:
    void setupUI();
    void cleanup();

    SynthEngine synth;
    PianoKeyboard* pianoKeyboard;
    MixerPanel* mixerPanel;
    // УДАЛИТЬ эту строку: QStatusBar* statusBar; // конфликт с методом statusBar()

    int activeKeysCount;
};

#endif // MAINWINDOW_H
