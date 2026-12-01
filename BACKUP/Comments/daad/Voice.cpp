#include "Voice.h"
#include <cmath>

// Используем static чтобы избежать конфликтов
template<typename T>
static T clamp(const T& value, const T& low, const T& high) {
    return (value < low) ? low : ((value > high) ? high : value);
}

Voice::Voice()
    : frequency(0.0)
    , noteId(0)
    , lastOutput(0.0)
    , smoothingFactor(0.01) // Коэффициент сглаживания для избежания щелчков
{
    envelope.setSampleRate(Constants::SAMPLE_RATE);
    envelope.setParameters(
        Constants::DEFAULT_ATTACK_MS,
        Constants::DEFAULT_DECAY_MS,
        Constants::DEFAULT_SUSTAIN,
        Constants::DEFAULT_RELEASE_MS
        );
}

void Voice::noteOn(double freq, unsigned long id) {
    // Если это повторное нажатие той же ноты, не сбрасываем осциллятор
    if (frequency != freq || !envelope.isActive()) {
        frequency = freq;
        oscillator.reset();
    }
    noteId = id;
    envelope.noteOn();
}

void Voice::noteOff() {
    envelope.noteOff();
}

double Voice::process() {
    if (!envelope.isActive()) {
        // Плавное затухание последнего сэмпла
        lastOutput = lastOutput * 0.99;
        if (std::abs(lastOutput) < 0.0001) {
            lastOutput = 0.0;
        }
        return lastOutput;
    }

    double sample = oscillator.process(frequency);
    double amplitude = envelope.process();
    double output = sample * amplitude * Constants::OSCILLATOR_LEVEL;

    // Плавная интерполяция между сэмплами для избежания щелчков
    if (std::abs(output - lastOutput) > 0.1) {
        output = lastOutput + (output - lastOutput) * smoothingFactor;
    }

    lastOutput = output;
    return output;
}

void Voice::setADSREnvelope(double attack, double decay, double sustain, double release) {
    envelope.setParameters(attack, decay, sustain, release);
}
