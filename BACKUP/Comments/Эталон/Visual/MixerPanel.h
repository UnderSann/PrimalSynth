#ifndef MIXERPANEL_H
#define MIXERPANEL_H

#include <QWidget>
#include <QComboBox>
#include <QSlider>
#include <QLabel>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include "SynthEngine.h"
#include "ADSRArea.h"

class MixerPanel : public QWidget {
    Q_OBJECT
public:
    explicit MixerPanel(SynthEngine* synthEngine, QWidget* parent = nullptr);

signals:
    void waveformChanged(WaveType type);
    void volumeChanged(double volume);
    void requestKeyboardFocus();

private slots:
    void onWaveformChanged(int index);
    void onVolumeChanged(int value);
    void onEnvelopeChanged(double attack, double decay, double sustain, double release);

private:
    void setupUI();

    SynthEngine* synth;
    QComboBox* waveformCombo;
    QSlider* volumeSlider;
    QLabel* volumeLabel;
    ADSRArea* adsrArea;
};

#endif // MIXERPANEL_H
