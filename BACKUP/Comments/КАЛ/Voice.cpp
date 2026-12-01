#include "Voice.h"
#include <cmath>

template<typename T>
T clamp(const T& value, const T& low, const T& high) {
    return (value < low) ? low : ((value > high) ? high : value);
}

Voice::Voice()
    : frequency(0.0)
    , noteId(0)
    , wasActive(false) {

    envelope.setSampleRate(Constants::SAMPLE_RATE);
    envelope.setParameters(
        Constants::DEFAULT_ATTACK_MS,
        Constants::DEFAULT_DECAY_MS,
        Constants::DEFAULT_SUSTAIN,
        Constants::DEFAULT_RELEASE_MS
        );
}

void Voice::noteOn(double freq, unsigned long id) {
    frequency = freq;
    noteId = id;
    //oscillator.reset();
    envelope.noteOn();
    wasActive = true;
}

void Voice::noteOff() {
    envelope.noteOff();
}

double Voice::process() {
    if (!envelope.isActive()) {
        if (wasActive) {
            wasActive = false;
            frequency = 0.0; // Сбрасываем частоту когда голос не активен
        }
        return 0.0;
    }

    double sample = oscillator.process(frequency);
    double amplitude = envelope.process();
    double output = sample * amplitude * Constants::OSCILLATOR_LEVEL;

    return output;
}

void Voice::setADSREnvelope(double attack, double decay, double sustain, double release) {
    envelope.setParameters(attack, decay, sustain, release);
}
