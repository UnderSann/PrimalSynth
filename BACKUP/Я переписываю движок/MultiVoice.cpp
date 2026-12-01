#include "MultiVoice.h"
#include <cmath>

template<typename T>
T clamp(const T& value, const T& low, const T& high) {
    return (value < low) ? low : ((value > high) ? high : value);
}

MultiVoice::MultiVoice(int numOscillators)
    : frequency(0.0), noteId(0), wasActive(false) {

    setNumOscillators(numOscillators);
    envelope.setSampleRate(Constants::SAMPLE_RATE);

    // Устанавливаем стандартные параметры ADSR
    envelope.setParameters(
        Constants::DEFAULT_ATTACK_MS,
        Constants::DEFAULT_DECAY_MS,
        Constants::DEFAULT_SUSTAIN,
        Constants::DEFAULT_RELEASE_MS
        );
}

void MultiVoice::setNumOscillators(int num) {
    oscillators.resize(num);
    oscSettings.resize(num);

    for (auto& settings : oscSettings) {
        settings = OscillatorSettings();
    }
}

void MultiVoice::setOscillatorSettings(int oscIndex, const OscillatorSettings& settings) {
    if (oscIndex >= 0 && oscIndex < static_cast<int>(oscSettings.size())) {
        oscSettings[oscIndex] = settings;
        oscillators[oscIndex].setWaveType(settings.waveType);
        if (settings.waveType == WaveType::Custom && !settings.customWaveform.isEmpty()) {
            oscillators[oscIndex].setCustomWaveform(settings.customWaveform);
        }
    }
}

void MultiVoice::noteOn(double freq, unsigned long id) {
    frequency = freq;
    noteId = id;
    envelope.noteOn();
    wasActive = true;

    for (auto& osc : oscillators) {
        osc.reset();
    }
}

void MultiVoice::retrigger(double freq, unsigned long id) {
    frequency = freq;
    noteId = id;
    envelope.noteOn();
    wasActive = true;
}

void MultiVoice::noteOff() {
    envelope.noteOff();
}

double MultiVoice::process() {
    if (!envelope.isActive()) {
        if (wasActive) {
            wasActive = false;
            frequency = 0.0;
        }
        return 0.0;
    }

    double mixedSample = 0.0;

    for (size_t i = 0; i < oscillators.size(); ++i) {
        // Рассчитываем частоту с учетом расстройки
        double oscFrequency = frequency;
        if (oscSettings[i].semitoneOffset != 0.0) {
            oscFrequency *= std::pow(2.0, oscSettings[i].semitoneOffset / 12.0);
        }
        if (oscSettings[i].detuneCents != 0.0) {
            oscFrequency *= std::pow(2.0, oscSettings[i].detuneCents / 1200.0);
        }

        double sample = oscillators[i].process(oscFrequency);
        mixedSample += sample * oscSettings[i].level;
    }

    // Нормализуем если осцилляторов больше 1
    if (oscillators.size() > 1) {
        mixedSample /= std::sqrt(oscillators.size());
    }

    double amplitude = envelope.process();
    return mixedSample * amplitude * Constants::OSCILLATOR_LEVEL;
}

void MultiVoice::setWaveType(WaveType type) {
    for (size_t i = 0; i < oscillators.size(); ++i) {
        oscillators[i].setWaveType(type);
        oscSettings[i].waveType = type;
    }
}

void MultiVoice::setADSREnvelope(double attack, double decay, double sustain, double release) {
    envelope.setParameters(attack, decay, sustain, release);
}

void MultiVoice::setCustomWaveform(const QVector<float>& waveform) {
    for (size_t i = 0; i < oscillators.size(); ++i) {
        oscillators[i].setCustomWaveform(waveform);
        if (!waveform.isEmpty()) {
            oscSettings[i].waveType = WaveType::Custom;
        }
    }
}
