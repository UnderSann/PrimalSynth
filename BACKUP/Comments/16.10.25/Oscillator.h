#ifndef OSCILLATOR_H
#define OSCILLATOR_H

#include <cmath>
#include "Params/Constants.h"

enum class WaveType { Sine, Square, Saw, Triangle };

class Oscillator {
private:
    double phase;
    WaveType waveType;
    bool resetRequested;
    double resetPhase;

public:
    Oscillator() : phase(0.0), waveType(WaveType::Sine), resetRequested(false), resetPhase(0.0) {}

    void setWaveType(WaveType type) { waveType = type; }
    void reset() {
        resetRequested = true;
        resetPhase = 0.0;
    }

    void resetToPhase(double newPhase) {
        resetRequested = true;
        resetPhase = newPhase;
    }

    double process(double frequency) {
        if (frequency < 20.0 || frequency > 10000.0) return 0.0;

        if (resetRequested) {
            phase = resetPhase;
            resetRequested = false;
        }

        double phaseIncrement = (2.0 * M_PI * frequency) / Constants::SAMPLE_RATE;
        double output = 0.0;

        // Нормальные уровни осцилляторов
        switch (waveType) {
        case WaveType::Sine:
            output = std::sin(phase);
            break;
        case WaveType::Square:
            output = (std::sin(phase) > 0.0) ? 0.8 : -0.8;
            break;
        case WaveType::Saw:
            output = (2.0 * (phase / (2.0 * M_PI))) - 1.0;
            break;
        case WaveType::Triangle:
            output = 2.0 * std::abs(2.0 * (phase / (2.0 * M_PI)) - 1.0) - 1.0;
            break;
        }

        phase += phaseIncrement;
        if (phase >= 2.0 * M_PI) {
            phase -= 2.0 * M_PI;
        }

        return output;
    }
};

#endif // OSCILLATOR_H
