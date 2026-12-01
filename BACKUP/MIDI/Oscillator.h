#ifndef OSCILLATOR_H
#define OSCILLATOR_H

#include <cmath>
#include <QVector>
#include "Params/Constants.h"

enum class WaveType { Sine, Square, Saw, Triangle, Custom };

class Oscillator {
private:
    double phase;
    WaveType waveType;
    bool resetRequested;
    double resetPhase;

    // Для пользовательских волн
    QVector<float> customWaveform;
    bool useCustomWaveform;

public:
    Oscillator() : phase(0.0), waveType(WaveType::Sine), resetRequested(false),
        resetPhase(0.0), useCustomWaveform(false) {}

    void setWaveType(WaveType type) {
        waveType = type;
        useCustomWaveform = (type == WaveType::Custom);
    }

    void setCustomWaveform(const QVector<float>& waveform) {
        customWaveform = waveform;
        useCustomWaveform = !waveform.isEmpty();
        if (!waveform.isEmpty()) {
            waveType = WaveType::Custom;
        }
    }

    const QVector<float>& getCustomWaveform() const { return customWaveform; }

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

        if (useCustomWaveform && !customWaveform.isEmpty()) {
            // Используем пользовательскую волну
            double phaseNormalized = phase / (2.0 * M_PI);
            int sampleIndex = phaseNormalized * customWaveform.size();
            output = customWaveform[sampleIndex % customWaveform.size()];
        } else {
            // Стандартные волны
            switch (waveType) {
            case WaveType::Sine:
                output = std::sin(phase) * 0.8;          // -2 dB
                break;
            case WaveType::Square:
                output = (std::sin(phase) > 0.0) ? 0.6 : -0.6; // -4 dB
                break;
            case WaveType::Saw:
                output = ((2.0 * (phase / (2.0 * M_PI))) - 1.0) * 0.7; // -3 dB
                break;
            case WaveType::Triangle:
                output = (2.0 * std::abs(2.0 * (phase / (2.0 * M_PI)) - 1.0) - 1.0) * 0.9; // -1 dB
                break;
            case WaveType::Custom:
                // Если выбрана custom но waveform пустой, используем синус
                output = std::sin(phase) * 0.8;
                break;
            }
        }

        phase += phaseIncrement;
        if (phase >= 2.0 * M_PI) {
            phase -= 2.0 * M_PI;
        }

        return output;
    }
};

#endif // OSCILLATOR_H
