#ifndef OSCILLATOR_H
#define OSCILLATOR_H

#include <cmath>
#include "Params/Constants.h"

enum class WaveType { Sine, Square, Saw, Triangle };

class Oscillator {
private:
    double phase;
    WaveType waveType;
    double phaseSmoothing; // Новая настройка: сглаживание фазы (0.0 - 1.0)

public:
    Oscillator() : phase(0.0), waveType(WaveType::Sine), phaseSmoothing(0.0) {}

    void setWaveType(WaveType type) { waveType = type; }
    void reset() { phase = 0.0; }
    void setPhaseSmoothing(double smoothing) {
        phaseSmoothing = (smoothing < 0.0) ? 0.0 : ((smoothing > 1.0) ? 1.0 : smoothing);
    }

    double process(double frequency) {
        if (frequency < 20.0 || frequency > 10000.0) return 0.0;

        double phaseIncrement = (2.0 * M_PI * frequency) / Constants::SAMPLE_RATE;
        double output = 0.0;

        // Сглаженная фаза для избежания щелчков
        double smoothedPhase = phase;
        if (phaseSmoothing > 0.001) {
            // Плавный переход между периодами
            double wrapPoint = 2.0 * M_PI - 0.1; // За 0.1 радиана до конца
            if (phase > wrapPoint) {
                double t = (phase - wrapPoint) / 0.1; // 0..1
                double smooth = 0.5 - 0.5 * cos(t * M_PI); // Smooth step
                smoothedPhase = wrapPoint + (phase - wrapPoint) * (1.0 - smooth * phaseSmoothing);
            }
        }

        switch (waveType) {
        case WaveType::Sine:
            output = std::sin(phase);
            break;

        case WaveType::Square:
        {
            // Сглаженная квадратная волна
            double square = (std::sin(smoothedPhase) > 0.0) ? 0.5 : -0.5;

            if (phaseSmoothing > 0.001) {
                // Плавный переход через ноль
                double transitionWidth = 0.1 * phaseSmoothing;
                double t = std::abs(std::sin(phase * 0.5)); // 0..1 вблизи перехода
                if (t < transitionWidth) {
                    double blend = t / transitionWidth;
                    blend = 0.5 - 0.5 * cos(blend * M_PI); // Smooth interpolation
                    double sine = std::sin(phase) * 0.5;
                    output = sine * blend + square * (1.0 - blend);
                } else {
                    output = square;
                }
            } else {
                output = square;
            }
        }
        break;

        case WaveType::Saw:
        {
            // Сглаженная пилообразная волна
            double saw = (2.0 * (smoothedPhase / (2.0 * M_PI))) - 1.0;

            if (phaseSmoothing > 0.001) {
                // Плавный сброс пилы
                if (phase > 6.0) { // Близко к концу периода
                    double t = (phase - 6.0) / 0.283; // 6.0..2*PI
                    double blend = 0.5 - 0.5 * cos(t * M_PI);
                    double oldSaw = (2.0 * (phase / (2.0 * M_PI))) - 1.0;
                    output = oldSaw * (1.0 - blend) + saw * blend;
                } else {
                    output = saw;
                }
            } else {
                output = saw;
            }
        }
        break;

        case WaveType::Triangle:
            output = 2.0 * std::abs(2.0 * (smoothedPhase / (2.0 * M_PI)) - 1.0) - 1.0;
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
