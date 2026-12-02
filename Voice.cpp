#include "Voice.h"
#include <cmath>

Voice::Voice()
    : frequency(0.0)
    , baseFrequency(0.0)
    , cachedFreqCompensation(1.0)
    , noteId(0)
    , wasActive(false)
    , velocity(1.0) {

    envelope.setSampleRate(Constants::SAMPLE_RATE);
    envelope.setParameters(
        Constants::DEFAULT_ATTACK_MS,
        Constants::DEFAULT_DECAY_MS,
        Constants::DEFAULT_SUSTAIN,
        Constants::DEFAULT_RELEASE_MS
        );

    lfo.setParameters(0.0, 0.0);
}

void Voice::noteOn(double freq, unsigned long id, double vel) {
    frequency = freq;
    baseFrequency = freq;
    cachedFreqCompensation = calculateFrequencyCompensation(baseFrequency);
    noteId = id;
    velocity = std::clamp(vel, 0.0, 1.0);
    envelope.noteOn();
    wasActive = true;
}

void Voice::noteOff() {
    envelope.noteOff();
}

void Voice::updateFrequency(double newFreq) {
    if (isActive()) {
        frequency = newFreq;
    }
}

void Voice::setBaseFrequency(double freq) {
    baseFrequency = freq;
    cachedFreqCompensation = calculateFrequencyCompensation(baseFrequency);
}

double Voice::process() {
    if (!envelope.isActive()) {
        if (wasActive) {
            wasActive = false;
            frequency = 0.0;
            baseFrequency = 0.0;
            cachedFreqCompensation = 1.0;
        }
        return 0.0;
    }

    double modulatedFreq = frequency;
    if (lfo.depth > 0.0) {
        double modulation = lfo.process();
        modulatedFreq = frequency * (1.0 + modulation);
    }

    double sample = oscillator.process(modulatedFreq);
    double amplitude = envelope.process();

    return sample * amplitude * velocity * cachedFreqCompensation;
}

double Voice::calculateFrequencyCompensation(double freq) {
    constexpr double REFERENCE_FREQ = 440.0;
    constexpr double COMPENSATION_FACTOR = 0.5;

    if (freq <= REFERENCE_FREQ) {
        return 1.0;
    }
    return 1.0 / std::pow(freq / REFERENCE_FREQ, COMPENSATION_FACTOR);
}

void Voice::setADSREnvelope(double attack, double decay, double sustain, double release) {
    envelope.setParameters(attack, decay, sustain, release);
}
