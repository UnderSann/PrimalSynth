#ifndef OSCILLATOR_H
#define OSCILLATOR_H

#include <cmath>
#include <QVector>
#include "Params/Constants.h"

enum class WaveType { Sine, Square, Saw, Triangle, Custom };
const double MIN_FREQ_LIM = 20.0;
const double MAX_FREQ_LIM = 10000.0;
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
        //Пороговая проверка по частотам
        if (frequency < MIN_FREQ_LIM|| frequency >MAX_FREQ_LIM) return 0.0;

        if (resetRequested) {
            phase = resetPhase;
            resetRequested = false;
        }
        //Сдвиг радианы за сэмпл
        double phaseIncrement = (2.0 * M_PI * frequency) / Constants::SAMPLE_RATE;
        double output = 0.0;

        if (useCustomWaveform && !customWaveform.isEmpty()) {
            double phaseNormalized = phase / (2.0 * M_PI);
            double exactIndex = phaseNormalized * customWaveform.size();

            int index1 = static_cast<int>(exactIndex);
            int index2 = (index1 + 1) % customWaveform.size();

            double fraction = exactIndex - index1;  // Дробная часть (0.0-1.0)

            // Линейная интерполяция между двумя соседними сэмплами
            output = customWaveform[index1] * (1.0 - fraction)
                     + customWaveform[index2] * fraction;
        } else {
            // Стандартные волны
            switch (waveType) {
            case WaveType::Sine:
                output = std::sin(phase) * 0.8;
                break;
            case WaveType::Square:
                output = (std::sin(phase) > 0.0) ? 0.6 : -0.6;
                break;
            case WaveType::Saw:
                output = ((2.0 * (phase / (2.0 * M_PI))) - 1.0) * 0.7;
                break;
            case WaveType::Triangle:
                output = (2.0 * std::abs(2.0 * (phase / (2.0 * M_PI)) - 1.0) - 1.0) * 0.9;
                break;
            case WaveType::Custom:
                // Если выбрана custom но waveform пустой, используем синус
                output = std::sin(phase) * 0.8;
                break;
            }
        }
        // Сдвигаем фазу на рассчитанное значение
        phase += phaseIncrement;
        // Зацикливаем фазу (0-2π)
        if (phase >= 2.0 * M_PI) {
            phase -= 2.0 * M_PI;
        }

        return output;
    }
};

#endif // OSCILLATOR_H
