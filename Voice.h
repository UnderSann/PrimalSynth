#ifndef VOICE_H
#define VOICE_H

#include "Oscillator.h"
#include "ADSREnvelope.h"
#include "Params/Constants.h"
#include <QDebug>

class Voice {
private:
    double frequency;
    double baseFrequency;
    unsigned long noteId;
    bool wasActive;
    double velocity;

    Oscillator oscillator;
    ADSREnvelope envelope;

    struct LFO {
        double phase;
        double frequency;
        double depth;

        double process() {
            phase += (2.0 * M_PI * frequency) / Constants::SAMPLE_RATE;
            if (phase >= 2.0 * M_PI) phase -= 2.0 * M_PI;
            return std::sin(phase) * depth;
        }

        void setParameters(double freq, double dep) {
            frequency = freq;
            depth = dep;
        }
    } lfo;

public:
    Voice();

    void noteOn(double freq, unsigned long id, double vel = 1.0);
    void noteOff();
    void updateFrequency(double newFreq);

    bool isActive() const { return envelope.isActive(); }
    double getAmplitude() const { return envelope.getCurrentLevel(); }

    double process();
    void setADSREnvelope(double attack, double decay, double sustain, double release);
    void setWaveType(WaveType type) { oscillator.setWaveType(type); }
    void setCustomWaveform(const QVector<float>& waveform) { oscillator.setCustomWaveform(waveform); }

    void setVelocity(double vel) { velocity = clamp(vel, 0.0, 1.0); }
    double getVelocity() const { return velocity; }
    void setModulation(double rate, double depth) { lfo.setParameters(rate, depth); }
    void setFrequency(double freq) { frequency = freq; }
    void getFrequency(double freq) { frequency = freq; }
    void setBaseFrequency(double freq) { baseFrequency = freq; }
    double getBaseFrequency() const { return baseFrequency; }

    void startSustainDecay() { envelope.startSustainDecay(); }
    bool isInSustainDecayPhase() const { return envelope.isInSustainDecayPhase(); }
    bool isInReleasePhase() const { return envelope.isInReleasePhase(); }
    ADSREnvelope::State getEnvelopeState() const { return envelope.getState(); }




    // LFO методы
    double getLFORate() const { return lfo.frequency; }
    double getLFODepth() const { return lfo.depth; }

private:
    double calculateFrequencyCompensation(double freq);

    template<typename T>
    T clamp(const T& value, const T& low, const T& high) {
        return (value < low) ? low : ((value > high) ? high : value);
    }
};

#endif // VOICE_H
