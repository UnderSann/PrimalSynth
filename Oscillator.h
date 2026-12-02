#ifndef OSCILLATOR_H
#define OSCILLATOR_H

#include <cmath>
#include <algorithm>
#include <array>
#include <QVector>
#include "Params/Constants.h"

enum class WaveType { Sine, Square, Saw, Triangle, Custom };

inline constexpr double MIN_FREQ_LIM = 20.0;
inline constexpr double MAX_FREQ_LIM = 10000.0;

class Oscillator {
private:
    static constexpr int SINE_TABLE_SIZE = 2048;

    double phase;          // Нормализованная фаза [0.0, 1.0)
    WaveType waveType;
    bool resetRequested;
    double resetPhase;

    QVector<float> customWaveform;
    bool useCustomWaveform;

    static const std::array<double, SINE_TABLE_SIZE>& getSineTable() {
        static const std::array<double, SINE_TABLE_SIZE> table = []() {
            std::array<double, SINE_TABLE_SIZE> t{};
            for (int i = 0; i < SINE_TABLE_SIZE; ++i) {
                t[i] = std::sin(2.0 * M_PI * static_cast<double>(i) / SINE_TABLE_SIZE);
            }
            return t;
        }();
        return table;
    }

    // Подавление элайзинга на резких скачках (PolyBLEP)
    static double polyBlep(double t, double dt) {
        if (t < dt) {
            t /= dt;
            return t + t - t * t - 1.0;
        } else if (t > 1.0 - dt) {
            t = (t - 1.0) / dt;
            return t * t + t + t + 1.0;
        }
        return 0.0;
    }

public:
    Oscillator()
        : phase(0.0)
        , waveType(WaveType::Sine)
        , resetRequested(false)
        , resetPhase(0.0)
        , useCustomWaveform(false) {}

    // Быстрый табличный синус по нормализованной фазе [0.0, 1.0)
    static double fastSine(double normalizedPhase) {
        const auto& table = getSineTable();
        double exactIndex = normalizedPhase * SINE_TABLE_SIZE;
        int index1 = static_cast<int>(exactIndex) & (SINE_TABLE_SIZE - 1);
        int index2 = (index1 + 1) & (SINE_TABLE_SIZE - 1);
        double frac = exactIndex - static_cast<int>(exactIndex);
        return table[index1] + frac * (table[index2] - table[index1]);
    }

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

    void resetToPhase(double newPhaseRadians) {
        resetRequested = true;
        double norm = newPhaseRadians / (2.0 * M_PI);
        resetPhase = norm - std::floor(norm);
    }

    double process(double frequency) {
        // Ограничиваем частоту вместо резкого обрыва в 0.0 (без щелчков)
        frequency = std::clamp(frequency, MIN_FREQ_LIM, MAX_FREQ_LIM);

        if (resetRequested) {
            phase = resetPhase;
            resetRequested = false;
        }

        double dt = frequency / Constants::SAMPLE_RATE;
        double output = 0.0;

        if (useCustomWaveform && !customWaveform.isEmpty()) {
            int size = customWaveform.size();
            double exactIndex = phase * size;
            int index1 = static_cast<int>(exactIndex) % size;
            int index2 = (index1 + 1) % size;
            double fraction = exactIndex - static_cast<int>(exactIndex);

            output = customWaveform[index1] * (1.0 - fraction)
                     + customWaveform[index2] * fraction;
        } else {
            switch (waveType) {
            case WaveType::Sine:
            case WaveType::Custom:
                output = fastSine(phase) * 0.8;
                break;

            case WaveType::Square: {
                double val = (phase < 0.5) ? 1.0 : -1.0;
                val += polyBlep(phase, dt);
                double shifted = phase + 0.5;
                if (shifted >= 1.0) shifted -= 1.0;
                val -= polyBlep(shifted, dt);
                output = val * 0.6;
                break;
            }

            case WaveType::Saw: {
                double val = 2.0 * phase - 1.0;
                val -= polyBlep(phase, dt);
                output = val * 0.7;
                break;
            }

            case WaveType::Triangle:
                output = (2.0 * std::abs(2.0 * phase - 1.0) - 1.0) * 0.9;
                break;
            }
        }

        phase += dt;
        if (phase >= 1.0) {
            phase -= 1.0;
        }

        return output;
    }
};

#endif // OSCILLATOR_H
