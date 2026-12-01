#ifndef MULTIVOICE_H
#define MULTIVOICE_H

#include "Oscillator.h"
#include "ADSREnvelope.h"
#include "Params/Constants.h"
#include <vector>

struct OscillatorSettings {
    WaveType waveType = WaveType::Sine;
    double detuneCents = 0.0; // Расстройка в центах
    double semitoneOffset = 0.0; // Смещение в полутонах
    double level = 1.0; // Уровень осциллятора (0.0-1.0)
    QVector<float> customWaveform;
};

class MultiVoice {
private:
    std::vector<Oscillator> oscillators;
    std::vector<OscillatorSettings> oscSettings;
    ADSREnvelope envelope;
    double frequency;
    unsigned long noteId;
    bool wasActive;

public:
    MultiVoice(int numOscillators = Constants::DEFAULT_OSCILLATORS_PER_VOICE);

    void setNumOscillators(int num);
    void setOscillatorSettings(int oscIndex, const OscillatorSettings& settings);
    void noteOn(double freq, unsigned long id);
    void noteOff();
    double process();
    bool isActive() const { return envelope.isActive() || wasActive; }
    double getAmplitude() const { return envelope.getCurrentLevel(); }
    double getFrequency() const { return frequency; }

    void setWaveType(WaveType type);
    void setADSREnvelope(double attack, double decay, double sustain, double release);
    void retrigger(double freq, unsigned long id);

    // Для совместимости с существующим кодом
    void setCustomWaveform(const QVector<float>& waveform);
};

#endif
