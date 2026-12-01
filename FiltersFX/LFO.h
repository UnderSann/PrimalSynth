#ifndef LFO_H
#define LFO_H

#include <cmath>
#include "Params/Constants.h"

enum class LFOWaveform { Sine, Triangle, Square, Saw };

class LFO {
private:
    double phase;
    double frequency;
    double sampleRate;
    LFOWaveform waveform;

public:
    LFO() : phase(0.0), frequency(Constants::DEFAULT_LFO_RATE),
        sampleRate(Constants::SAMPLE_RATE), waveform(LFOWaveform::Sine) {}

    void setFrequency(double freq) {
        frequency = clamp(freq, Constants::LFO_MIN_RATE, Constants::LFO_MAX_RATE);
    }
    void setSampleRate(double sr) { sampleRate = sr; }
    void setWaveform(LFOWaveform wave) { waveform = wave; }

    double getFrequency() const { return frequency; }
    LFOWaveform getWaveform() const { return waveform; }

    double process() {
        double output = 0.0;

        switch (waveform) {
        case LFOWaveform::Sine:
            output = std::sin(phase * 2.0 * M_PI);
            break;
        case LFOWaveform::Triangle:
            output = 2.0 * std::abs(2.0 * (phase - std::floor(phase + 0.5))) - 1.0;
            break;
        case LFOWaveform::Square:
            output = (phase < 0.5) ? 1.0 : -1.0;
            break;
        case LFOWaveform::Saw:
            output = 2.0 * phase - 1.0;
            break;
        }

        phase += frequency / sampleRate;
        if (phase >= 1.0) phase -= 1.0;

        return output;
    }

    void reset() { phase = 0.0; }

private:
    template<typename T>
    T clamp(const T& value, const T& low, const T& high) {
        return (value < low) ? low : ((value > high) ? high : value);
    }
};

#endif
