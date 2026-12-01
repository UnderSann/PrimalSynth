#include "MixerPanel.h"
#include <QDebug>

MixerPanel::MixerPanel(SynthEngine* synthEngine, QWidget* parent)
    : QWidget(parent), synth(synthEngine) {
    setupUI();
}

void MixerPanel::setupUI() {
    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // Основные контролы синтезатора
    QGroupBox* synthGroup = new QGroupBox("Synth Controls", this);
    QHBoxLayout* synthLayout = new QHBoxLayout(synthGroup);

    // Waveform selector
    synthLayout->addWidget(new QLabel("Waveform:", this));
    waveformCombo = new QComboBox(this);
    waveformCombo->addItems({"Sine", "Square", "Saw", "Triangle"});
    connect(waveformCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MixerPanel::onWaveformChanged);
    synthLayout->addWidget(waveformCombo);

    // Volume slider
    synthLayout->addWidget(new QLabel("Volume:", this));
    volumeSlider = new QSlider(Qt::Horizontal, this);
    volumeSlider->setRange(0, 100);
    volumeSlider->setValue(25);
    volumeSlider->setFixedWidth(100);
    connect(volumeSlider, &QSlider::valueChanged, this, &MixerPanel::onVolumeChanged);
    synthLayout->addWidget(volumeSlider);

    volumeLabel = new QLabel("25%", this);
    synthLayout->addWidget(volumeLabel);

    synthLayout->addStretch();

    // ADSR контролы
    adsrArea = new ADSRArea(this);
    connect(adsrArea, &ADSRArea::envelopeChanged,
            this, &MixerPanel::onEnvelopeChanged);

    mainLayout->addWidget(synthGroup);
    mainLayout->addWidget(adsrArea);

    // Применяем начальные настройки
    synth->setVolume(0.25);

}

void MixerPanel::onWaveformChanged(int index) {
    WaveType type = static_cast<WaveType>(index);
    synth->setWaveType(type);
    emit waveformChanged(type);
}

void MixerPanel::onVolumeChanged(int value) {
    volumeLabel->setText(QString("%1%").arg(value));
    double volume = value / 100.0;
    synth->setVolume(volume);
    emit volumeChanged(volume);
}

void MixerPanel::onEnvelopeChanged(double attack, double decay, double sustain, double release) {
    synth->setADSREnvelope(attack, decay, sustain, release);
}
