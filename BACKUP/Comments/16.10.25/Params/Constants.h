#ifndef CONSTANTS_H
#define CONSTANTS_H

namespace Constants {
// Audio settings
const unsigned int SAMPLE_RATE = 44100;
const unsigned int BUFFER_FRAMES = 256;
const int POLYPHONY_VOICES = 10;

// Gain staging
//const double OSCILLATOR_LEVEL = 0.8;    // Увеличил для лучшего звука
const double ENVELOPE_MAX_LEVEL = 1.0;
const double MASTER_MAX_LEVEL = 0.5;    // Увеличил мастер уровень

constexpr double OSCILLATOR_LEVEL = 0.7;        // Уменьшен базовый уровень
constexpr double MAX_PEAK_LEVEL = 0.9;          // Максимальный пиковый уровень
constexpr double SAFE_HEADROOM = 0.1;           // Запас до клиппинга

// ADSR defaults (в миллисекундах)
const double DEFAULT_ATTACK_MS = 50.0;
const double DEFAULT_DECAY_MS = 100.0;
const double DEFAULT_SUSTAIN = 0.7;
const double DEFAULT_RELEASE_MS = 200.0;

// Voice management
const double VOICE_STEAL_THRESHOLD = 0.1; // Порог для "кражи" голосов
}

#endif // CONSTANTS_H
