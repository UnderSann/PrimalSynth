#ifndef MIXERPANEL_H
#define MIXERPANEL_H

#include <QWidget>
#include <QComboBox>
#include <QSlider>
#include <QLabel>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QValidator>
#include <QRegularExpressionValidator>
#include "SynthEngine.h"
#include "ADSRArea.h"

class MixerPanel : public QWidget {
    Q_OBJECT
public:
    explicit MixerPanel(SynthEngine* synthEngine, QWidget* parent = nullptr);

    double getTuningFrequency() const { return tuningFrequency; }
    int getOctaveShift() const { return octaveShift; }

signals:
    void waveformChanged(WaveType type);
    void volumeChanged(double volume);
    void tuningChanged(double frequency);
    void octaveShiftChanged(int shift);
    void requestKeyboardFocus();

private slots:
    void onWaveformChanged(int index);
    void onVolumeChanged(int value);
    void onEnvelopeChanged(double attack, double decay, double sustain, double release);
    void onOctaveShiftChanged(int index);
    void onTuningChanged(); // Добавляем объявление

private:
    void setupUI();

    SynthEngine* synth;
    QComboBox* waveformCombo;
    QSlider* volumeSlider;
    QLabel* volumeLabel;
    ADSRArea* adsrArea;

    // Новые элементы для настройки
    QComboBox* octaveShiftCombo;
    QLineEdit* tuningEdit; // Добавляем объявление
    QLabel* tuningLabel;
    double tuningFrequency;
    int octaveShift;
};

#endif // MIXERPANEL_H
