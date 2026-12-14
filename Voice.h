#ifndef VOICE_H
#define VOICE_H

#include "Oscillator.h"
#include "ADSREnvelope.h"
#include "Params/Constants.h"
#include <QString>
#include <QVector>
#include <QPointF>
#include <array>
#include <algorithm>
#include <cmath>

struct VoiceLayerConfig {
    QString name = "Голос 1";
    bool enabled = true;
    WaveType waveType = WaveType::Sine;
    QVector<QPointF> customWavePoints;
    QVector<float> customWaveform;
    double volume = 1.0;

    // Относительная частота: freqRatio * 2^((semitones + cents / 100.0) / 12.0)
    double freqRatio = 1.0;
    int semitones = 0;
    double cents = 0.0;

    // Линейное отклонение в Герцах (+ / - Гц от частоты ноты)
    double freqOffsetHz = 0.0;

    // ADSR
    double attackMs = Constants::DEFAULT_ATTACK_MS;
    double decayMs = Constants::DEFAULT_DECAY_MS;
    double sustain = Constants::DEFAULT_SUSTAIN;
    double releaseMs = Constants::DEFAULT_RELEASE_MS;

    // LFO
    double lfoRate = Constants::DEFAULT_LFO_RATE;
    double lfoDepth = Constants::DEFAULT_LFO_DEPTH;

    double computedFreqMultiplier() const {
        return freqRatio * std::pow(2.0, (semitones + cents / 100.0) / 12.0);
    }
};

class Voice {
private:
    struct LFO {
        double phase = 0.0;
        double frequency = 0.0;
        double depth = 0.0;

        double process() {
            phase += frequency / Constants::SAMPLE_RATE;
            if (phase >= 1.0) phase -= 1.0;
            return Oscillator::fastSine(phase) * depth;
        }

        void setParameters(double freq, double dep) {
            frequency = freq;
            depth = dep;
        }
    };

    struct VoiceLayer {
        bool enabled = false;
        double freqMultiplier = 1.0;
        double freqOffsetHz = 0.0;
        double volume = 1.0;
        Oscillator oscillator;
        ADSREnvelope envelope;
        LFO lfo;
    };

    double frequency;
    double baseFrequency;
    double cachedFreqCompensation;
    double layerNormGain;
    unsigned long noteId;
    bool wasActive;
    double velocity;

    std::array<VoiceLayer, Constants::MAX_HARMONIC_VOICES> layers;
    int layerCount;

public:
    Voice();

    void noteOn(double freq, unsigned long id, double vel = 1.0);
    void noteOff();
    void updateFrequency(double newFreq);

    bool isActive() const;
    double getAmplitude() const;

    double process();

    // Многоголосая конфигурация
    void setLayerConfigs(const QVector<VoiceLayerConfig>& configs);

    // Методы совместимости (управляют базовым слоем 0)
    void setADSREnvelope(double attack, double decay, double sustain, double release);
    void setWaveType(WaveType type);
    void setCustomWaveform(const QVector<float>& waveform);
    void setModulation(double rate, double depth);

    void setVelocity(double vel) { velocity = std::clamp(vel, 0.0, 1.0); }
    double getVelocity() const { return velocity; }
    void setFrequency(double freq) { frequency = freq; }
    void setBaseFrequency(double freq);
    double getBaseFrequency() const { return baseFrequency; }

    void startSustainDecay();
    bool isInSustainDecayPhase() const { return layers[0].envelope.isInSustainDecayPhase(); }
    bool isInReleasePhase() const { return layers[0].envelope.isInReleasePhase(); }
    ADSREnvelope::State getEnvelopeState() const { return layers[0].envelope.getState(); }

    double getLFORate() const { return layers[0].lfo.frequency; }
    double getLFODepth() const { return layers[0].lfo.depth; }

private:
    void recalculateNormGain();
    static double calculateFrequencyCompensation(double freq);
};

#endif // VOICE_H
