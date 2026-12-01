#ifndef MIDIAREA_H
#define MIDIAREA_H

#include <QWidget>
#include <QHBoxLayout>
#include <QLabel>
#include <QComboBox>
#include <QPushButton>
#include "MidiManager.h"

class MidiArea : public QWidget
{
    Q_OBJECT

public:
    explicit MidiArea(MidiManager* midiManager, QWidget *parent = nullptr);
    ~MidiArea();

    void refreshPorts();

signals:
    void midiConnected(const QString& portName);
    void midiDisconnected();
    void midiError(const QString& error);

private slots:
    void onPortSelected(int index);
    void onRefreshClicked();

private:
    void setupUI();
    void updateStatus(const QString& message);

    MidiManager* midiManager;
    QComboBox* midiPortCombo;
    QPushButton* refreshButton;
    QLabel* statusLabel;
};

#endif // MIDIAREA_H
