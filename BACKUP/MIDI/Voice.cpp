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
    envelope.noteOn();
    wasActive = true;
}

void Voice::noteOff() {
    envelope.noteOff();
}

void Voice::retrigger(double freq, unsigned long id) {
    frequency = freq;
    noteId = id;
    envelope.noteOn();
    wasActive = true;
}
void Voice::updateFrequency(double newFreq) {
    if (isActive()) {
        frequency = newFreq;
        //qDebug() << "Voice frequency updated to:" << newFreq << "Hz";
    }
}
double Voice::process() {
    if (!envelope.isActive()) {
        if (wasActive) {
            wasActive = false;
            frequency = 0.0;
        }
        return 0.0;
    }

    double sample = oscillator.process(frequency);
    double amplitude = envelope.process();

    // Только компенсация частоты, без лишних умножений
    double frequencyCompensation = calculateFrequencyCompensation(frequency);
    double output = sample * amplitude * Constants::OSCILLATOR_LEVEL * frequencyCompensation;

    return output;
}

double Voice::calculateFrequencyCompensation(double freq) {
    const double REFERENCE_FREQ = 440.0;
    const double COMPENSATION_FACTOR = 0.5; // Вернул нормальное значение

    if (freq <= REFERENCE_FREQ) {
        return 1.0;
    } else {
        double ratio = freq / REFERENCE_FREQ;
        return 1.0 / std::pow(ratio, COMPENSATION_FACTOR);
    }
}

void Voice::setADSREnvelope(double attack, double decay, double sustain, double release) {
    envelope.setParameters(attack, decay, sustain, release);
}
